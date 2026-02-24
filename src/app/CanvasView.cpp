#include "CanvasView.h"
#include "NodeItem.h"
#include "PinItem.h"
#include "LinkItem.h"
#include "core/Subgraph.h"
#include <QGraphicsScene>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QKeyEvent>
#include <QGuiApplication>
#include <QClipboard>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

static const char* kMimeType = "application/x-banananode";
static const char* kCopyMimeType = "application/x-bananagraph";

static QJsonValue ValueToJsonLocal(const Value& v, const TypeId& type) {
  if (!v.IsValid()) return QJsonValue();
  if (type.name == "int") return QJsonValue(v.As<int>());
  if (type.name == "double") return QJsonValue(v.As<double>());
  if (type.name == "bool") return QJsonValue(v.As<bool>());
  if (type.name == "string") return QJsonValue(QString::fromStdString(v.As<std::string>()));
  return QJsonValue();
}

static Value JsonToValueLocal(const QJsonValue& v, const TypeId& type) {
  if (type.name == "int" && v.isDouble()) return Value(static_cast<int>(v.toDouble()));
  if (type.name == "double" && v.isDouble()) return Value(v.toDouble());
  if (type.name == "bool" && v.isBool()) return Value(v.toBool());
  if (type.name == "string" && v.isString()) return Value(v.toString().toStdString());
  return Value();
}

CanvasView::CanvasView(Graph* graph, NodeRegistry* registry, QWidget* parent)
  : QGraphicsView(parent), graph_(graph), registry_(registry) {
  auto* sc = new QGraphicsScene(this);
  setScene(sc);
  setDragMode(QGraphicsView::RubberBandDrag);
  setAcceptDrops(true);
  setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

  connect(sc, &QGraphicsScene::selectionChanged, this, &CanvasView::OnSelectionChanged);
}

void CanvasView::ClearScene() {
  scene()->clear();
  nodes_.clear();
  links_.clear();
  pins_.clear();
  tempLink_ = nullptr;
  dragFrom_ = nullptr;
}

void CanvasView::BuildFromGraph(const QHash<NodeId, QPointF>& positions) {
  if (!graph_) return;
  ClearScene();

  for (const auto& kv : graph_->NodeMap()) {
    NodeItem* item = new NodeItem(kv.first, graph_);
    item->setPos(positions.value(kv.first, QPointF(0, 0)));
    scene()->addItem(item);
    nodes_[kv.first] = item;
    connect(item, &NodeItem::RequestRun, this, &CanvasView::RequestRunNode);

    for (const auto& p : graph_->GetNode(kv.first)->BuildPins()) {
      PinItem* pinItem = item->FindPin(p.id);
      if (pinItem) pins_[p.id] = pinItem;
    }
  }

  for (const auto& kv : graph_->LinkMap()) {
    PinItem* from = pins_.value(kv.second.from, nullptr);
    PinItem* to = pins_.value(kv.second.to, nullptr);
    if (!from || !to) continue;
    LinkItem* link = new LinkItem(from, to);
    link->SetLinkId(kv.first);
    scene()->addItem(link);
    links_[kv.first] = link;
  }
}

void CanvasView::RefreshNode(NodeId id) {
  NodeItem* item = nodes_.value(id, nullptr);
  if (!item || !graph_) return;

  for (auto it = pins_.begin(); it != pins_.end();) {
    if (it.value() && it.value()->parentItem() == item) {
      it = pins_.erase(it);
    } else {
      ++it;
    }
  }
  item->RebuildPins();
  const NodeInstance* node = graph_->GetNode(id);
  if (!node) return;
  for (const auto& p : node->BuildPins()) {
    PinItem* pinItem = item->FindPin(p.id);
    if (pinItem) pins_[p.id] = pinItem;
  }
}

void CanvasView::RemoveLinks(const std::vector<LinkId>& ids) {
  for (LinkId id : ids) {
    LinkItem* item = links_.value(id, nullptr);
    if (item) {
      if (item->From()) item->From()->RemoveLink(item);
      if (item->To()) item->To()->RemoveLink(item);
      scene()->removeItem(item);
      delete item;
      links_.remove(id);
    }
  }
}

QHash<NodeId, QPointF> CanvasView::NodePositions() const {
  QHash<NodeId, QPointF> out;
  for (auto it = nodes_.begin(); it != nodes_.end(); ++it) {
    out[it.key()] = it.value()->pos();
  }
  return out;
}

void CanvasView::SetNodePositions(const QHash<NodeId, QPointF>& pos) {
  for (auto it = pos.begin(); it != pos.end(); ++it) {
    if (nodes_.contains(it.key())) {
      nodes_[it.key()]->setPos(it.value());
    }
  }
}

void CanvasView::dragEnterEvent(QDragEnterEvent* event) {
  if (readOnly_) return;
  if (event->mimeData()->hasFormat(kMimeType)) event->acceptProposedAction();
}

void CanvasView::dragMoveEvent(QDragMoveEvent* event) {
  if (readOnly_) return;
  if (event->mimeData()->hasFormat(kMimeType)) event->acceptProposedAction();
}

void CanvasView::dropEvent(QDropEvent* event) {
  if (readOnly_) return;
  if (!registry_ || !event->mimeData()->hasFormat(kMimeType)) return;
  QString id = QString::fromUtf8(event->mimeData()->data(kMimeType));
  const NodeDefinition* def = registry_->Find(id.toStdString());
  if (!def) return;
  CreateNode(def, mapToScene(event->position().toPoint()));
  event->acceptProposedAction();
}

void CanvasView::mousePressEvent(QMouseEvent* event) {
  if (!readOnly_ && event->button() == Qt::LeftButton) {
    QGraphicsItem* item = itemAt(event->pos());
    PinItem* pin = dynamic_cast<PinItem*>(item);
    if (pin && pin->Direction() == PinDirection::Out) {
      dragFrom_ = pin;
      tempLink_ = new LinkItem(pin, nullptr);
      scene()->addItem(tempLink_);
      tempLink_->SetTempEnd(mapToScene(event->pos()));
      return;
    }
  }
  QGraphicsView::mousePressEvent(event);
}

void CanvasView::mouseMoveEvent(QMouseEvent* event) {
  if (tempLink_) {
    tempLink_->SetTempEnd(mapToScene(event->pos()));
    return;
  }
  QGraphicsView::mouseMoveEvent(event);
}

void CanvasView::mouseReleaseEvent(QMouseEvent* event) {
  if (tempLink_) {
    QGraphicsItem* item = itemAt(event->pos());
    PinItem* pin = dynamic_cast<PinItem*>(item);
    if (pin && pin->Direction() == PinDirection::In) {
      CreateLink(dragFrom_, pin);
    }
    scene()->removeItem(tempLink_);
    delete tempLink_;
    tempLink_ = nullptr;
    dragFrom_ = nullptr;
    return;
  }
  QGraphicsView::mouseReleaseEvent(event);
}

void CanvasView::keyPressEvent(QKeyEvent* event) {
  if (readOnly_) { QGraphicsView::keyPressEvent(event); return; }
  if (event->matches(QKeySequence::Copy)) {
    QByteArray data = SerializeSelection();
    if (!data.isEmpty()) {
      auto* mime = new QMimeData();
      mime->setData(kCopyMimeType, data);
      QGuiApplication::clipboard()->setMimeData(mime);
    }
    return;
  }
  if (event->matches(QKeySequence::Paste)) {
    const QMimeData* mime = QGuiApplication::clipboard()->mimeData();
    if (mime && mime->hasFormat(kCopyMimeType)) {
      PasteSelection(mime->data(kCopyMimeType));
    }
    return;
  }
  if (event->key() == Qt::Key_Delete) {
    QList<QGraphicsItem*> selected = scene()->selectedItems();
    for (QGraphicsItem* item : selected) {
      if (NodeItem* node = dynamic_cast<NodeItem*>(item)) {
        std::vector<LinkId> removed = graph_->RemoveNode(node->Id());
        RemoveLinks(removed);
        nodes_.remove(node->Id());
        scene()->removeItem(node);
        delete node;
      } else if (LinkItem* link = dynamic_cast<LinkItem*>(item)) {
        graph_->RemoveLink(link->Id());
        if (link->From()) link->From()->RemoveLink(link);
        if (link->To()) link->To()->RemoveLink(link);
        links_.remove(link->Id());
        scene()->removeItem(link);
        delete link;
      }
    }
    return;
  }
  QGraphicsView::keyPressEvent(event);
}

NodeId CanvasView::CreateNode(const NodeDefinition* def, const QPointF& pos) {
  if (!graph_) return 0;
  NodeId id = graph_->AddNode(def);
  NodeItem* item = new NodeItem(id, graph_);
  item->setPos(pos);
  scene()->addItem(item);
  nodes_[id] = item;
  for (const auto& p : graph_->GetNode(id)->BuildPins()) {
    PinItem* pinItem = item->FindPin(p.id);
    if (pinItem) pins_[p.id] = pinItem;
  }
  connect(item, &NodeItem::RequestRun, this, &CanvasView::RequestRunNode);
  return id;
}

void CanvasView::CreateLink(PinItem* from, PinItem* to) {
  if (!from || !to || !graph_) return;
  if (from->Type() != to->Type()) {
    emit LogMessage("Type mismatch: link rejected.");
    return;
  }
  LinkId id = graph_->AddLink(from->Id(), to->Id());
  if (id == 0) {
    emit LogMessage("Link rejected.");
    return;
  }
  LinkItem* link = new LinkItem(from, to);
  link->SetLinkId(id);
  scene()->addItem(link);
  links_[id] = link;
}

void CanvasView::OnSelectionChanged() {
  QList<QGraphicsItem*> selected = scene()->selectedItems();
  for (QGraphicsItem* item : selected) {
    if (NodeItem* node = dynamic_cast<NodeItem*>(item)) {
      emit NodeSelected(node->Id());
      return;
    }
  }
  emit NodeSelected(0);
}

void CanvasView::GroupSelectionAsSubgraph() {
  if (readOnly_ || !graph_ || !registry_) return;

  QList<QGraphicsItem*> selected = scene()->selectedItems();
  QSet<NodeId> nodesSel;
  QRectF bounds;
  bool first = true;

  for (QGraphicsItem* item : selected) {
    if (NodeItem* node = dynamic_cast<NodeItem*>(item)) {
      nodesSel.insert(node->Id());
      QRectF r = node->sceneBoundingRect();
      if (first) { bounds = r; first = false; }
      else bounds = bounds.united(r);
    }
  }

  if (nodesSel.isEmpty()) return;

  struct InLink { PinId from; PinKey to; };
  struct OutLink { PinKey from; PinId to; };
  std::vector<Link> internalLinks;
  std::vector<InLink> inbound;
  std::vector<OutLink> outbound;

  for (const auto& kv : graph_->LinkMap()) {
    PinKey f = DecodePinId(kv.second.from);
    PinKey t = DecodePinId(kv.second.to);
    bool fSel = nodesSel.contains(f.nodeId);
    bool tSel = nodesSel.contains(t.nodeId);
    if (fSel && tSel) internalLinks.push_back(kv.second);
    else if (!fSel && tSel) inbound.push_back({kv.second.from, t});
    else if (fSel && !tSel) outbound.push_back({f, kv.second.to});
  }

  auto sg = std::make_shared<Subgraph>();
  QHash<NodeId, NodeId> idMap;

  for (NodeId id : nodesSel) {
    const NodeInstance* old = graph_->GetNode(id);
    if (!old) continue;
    NodeId newId = sg->graph.AddNode(old->Def());
    idMap[id] = newId;
    NodeInstance* ni = sg->graph.GetNodeMutable(newId);
    for (int i = 0; i < static_cast<int>(old->Def()->params.size()); ++i) {
      ni->SetParamValue(i, old->GetParamValue(i));
      ni->SetExposePin(i, old->IsExposePin(i));
    }
  }

  for (const auto& link : internalLinks) {
    PinKey f = DecodePinId(link.from);
    PinKey t = DecodePinId(link.to);
    if (!idMap.contains(f.nodeId) || !idMap.contains(t.nodeId)) continue;
    PinId fromPin = EncodePinId(idMap[f.nodeId], f.paramIndex, ParamDir::Out);
    PinId toPin = EncodePinId(idMap[t.nodeId], t.paramIndex, ParamDir::In);
    sg->graph.AddLink(fromPin, toPin);
  }

  int inCount = 1;
  for (const auto& in : inbound) {
    const NodeInstance* target = graph_->GetNode(in.to.nodeId);
    if (!target) continue;
    std::string name = "in_" + std::to_string(inCount++);
    sg->inputs.push_back({name, target->Def()->params[in.to.paramIndex].type,
                          ParamDir::In, idMap[in.to.nodeId], in.to.paramIndex});
  }

  int outCount = 1;
  for (const auto& out : outbound) {
    const NodeInstance* source = graph_->GetNode(out.from.nodeId);
    if (!source) continue;
    std::string name = "out_" + std::to_string(outCount++);
    sg->outputs.push_back({name, source->Def()->params[out.from.paramIndex].type,
                           ParamDir::Out, idMap[out.from.nodeId], out.from.paramIndex});
  }

  static int s_subgraphCounter = 1;
  int index = s_subgraphCounter++;
  std::string defId = "subgraph." + std::to_string(index);
  std::string label = "Subgraph " + std::to_string(index);
  NodeDefinition def = BuildSubgraphDefinition(defId, label, "Subgraph", sg);
  registry_->Register(def);
  emit RegistryChanged();

  std::vector<LinkId> removedLinks;
  for (NodeId id : nodesSel) {
    if (nodes_.contains(id)) {
      NodeItem* item = nodes_[id];
      for (auto it = pins_.begin(); it != pins_.end();) {
        if (it.value() && it.value()->parentItem() == item) {
          it = pins_.erase(it);
        } else {
          ++it;
        }
      }
      scene()->removeItem(item);
      delete item;
      nodes_.remove(id);
    }
    std::vector<LinkId> removed = graph_->RemoveNode(id);
    removedLinks.insert(removedLinks.end(), removed.begin(), removed.end());
  }
  RemoveLinks(removedLinks);

  QPointF pos = bounds.center();
  NodeId subId = CreateNode(registry_->Find(defId), pos);
  if (subId == 0) return;

  int inputCount = static_cast<int>(sg->inputs.size());
  for (int i = 0; i < static_cast<int>(inbound.size()); ++i) {
    PinId toPin = EncodePinId(subId, i, ParamDir::In);
    PinItem* fromItem = pins_.value(inbound[i].from, nullptr);
    PinItem* toItem = pins_.value(toPin, nullptr);
    if (fromItem && toItem) CreateLink(fromItem, toItem);
  }

  for (int i = 0; i < static_cast<int>(outbound.size()); ++i) {
    PinId fromPin = EncodePinId(subId, inputCount + i, ParamDir::Out);
    PinItem* fromItem = pins_.value(fromPin, nullptr);
    PinItem* toItem = pins_.value(outbound[i].to, nullptr);
    if (fromItem && toItem) CreateLink(fromItem, toItem);
  }
}

QByteArray CanvasView::SerializeSelection() const {
  QList<QGraphicsItem*> selected = scene()->selectedItems();
  QSet<NodeId> nodesSel;
  QRectF bounds;
  bool first = true;

  for (QGraphicsItem* item : selected) {
    if (NodeItem* node = dynamic_cast<NodeItem*>(item)) {
      nodesSel.insert(node->Id());
      QRectF r = node->sceneBoundingRect();
      if (first) { bounds = r; first = false; }
      else bounds = bounds.united(r);
    }
  }

  if (nodesSel.isEmpty()) return {};

  QJsonObject root;
  QJsonArray nodes;
  QHash<NodeId, int> indexMap;
  int idx = 0;
  for (NodeId id : nodesSel) {
    const NodeInstance* node = graph_->GetNode(id);
    if (!node) continue;
    indexMap[id] = idx++;

    QJsonObject n;
    n["type"] = QString::fromStdString(node->Def()->id);
    QPointF pos = nodes_.value(id)->pos();
    n["pos"] = QJsonArray({pos.x() - bounds.left(), pos.y() - bounds.top()});

    QJsonArray params;
    for (int i = 0; i < static_cast<int>(node->Def()->params.size()); ++i) {
      const ParamSpec& ps = node->Def()->params[i];
      QJsonObject p;
      p["name"] = QString::fromStdString(ps.name);
      p["expose"] = node->IsExposePin(i);
      p["value"] = ValueToJsonLocal(node->GetParamValue(i), ps.type);
      params.append(p);
    }
    n["params"] = params;
    nodes.append(n);
  }
  root["nodes"] = nodes;

  QJsonArray links;
  for (const auto& kv : graph_->LinkMap()) {
    PinKey f = DecodePinId(kv.second.from);
    PinKey t = DecodePinId(kv.second.to);
    if (!nodesSel.contains(f.nodeId) || !nodesSel.contains(t.nodeId)) continue;
    const NodeInstance* fn = graph_->GetNode(f.nodeId);
    const NodeInstance* tn = graph_->GetNode(t.nodeId);
    if (!fn || !tn) continue;
    QJsonObject l;
    l["fromIndex"] = indexMap.value(f.nodeId);
    l["fromParam"] = QString::fromStdString(fn->Def()->params[f.paramIndex].name);
    l["toIndex"] = indexMap.value(t.nodeId);
    l["toParam"] = QString::fromStdString(tn->Def()->params[t.paramIndex].name);
    links.append(l);
  }
  root["links"] = links;

  QJsonDocument doc(root);
  return doc.toJson(QJsonDocument::Compact);
}

void CanvasView::PasteSelection(const QByteArray& data) {
  if (!registry_ || !graph_) return;
  QJsonDocument doc = QJsonDocument::fromJson(data);
  if (!doc.isObject()) return;

  QJsonObject root = doc.object();
  QJsonArray nodes = root["nodes"].toArray();
  QJsonArray links = root["links"].toArray();

  QHash<int, NodeId> newIds;
  QPointF offset(20, 20);

  for (int i = 0; i < nodes.size(); ++i) {
    QJsonObject n = nodes[i].toObject();
    QString type = n["type"].toString();
    const NodeDefinition* def = registry_->Find(type.toStdString());
    if (!def) continue;

    QPointF pos(0, 0);
    QJsonArray p = n["pos"].toArray();
    if (p.size() == 2) pos = QPointF(p[0].toDouble(), p[1].toDouble());
    NodeId newId = CreateNode(def, pos + offset);
    if (newId == 0) continue;
    newIds[i] = newId;

    NodeInstance* inst = graph_->GetNodeMutable(newId);
    QJsonArray params = n["params"].toArray();
    for (const QJsonValue& pv : params) {
      QJsonObject po = pv.toObject();
      QString name = po["name"].toString();
      bool expose = po["expose"].toBool();
      int index = -1;
      for (int k = 0; k < static_cast<int>(def->params.size()); ++k) {
        if (def->params[k].name == name.toStdString()) { index = k; break; }
      }
      if (index < 0) continue;
      Value v = JsonToValueLocal(po["value"], def->params[index].type);
      inst->SetParamValue(index, v);
      inst->SetExposePin(index, expose);
    }
    RefreshNode(newId);
  }

  for (const QJsonValue& v : links) {
    QJsonObject l = v.toObject();
    int fromIndex = l["fromIndex"].toInt();
    int toIndex = l["toIndex"].toInt();
    QString fromParam = l["fromParam"].toString();
    QString toParam = l["toParam"].toString();

    if (!newIds.contains(fromIndex) || !newIds.contains(toIndex)) continue;
    NodeId fromNode = newIds[fromIndex];
    NodeId toNode = newIds[toIndex];

    const NodeInstance* fn = graph_->GetNode(fromNode);
    const NodeInstance* tn = graph_->GetNode(toNode);
    if (!fn || !tn) continue;

    int fromIdx = -1;
    int toIdx = -1;
    for (int i = 0; i < static_cast<int>(fn->Def()->params.size()); ++i) {
      if (fn->Def()->params[i].name == fromParam.toStdString()) { fromIdx = i; break; }
    }
    for (int i = 0; i < static_cast<int>(tn->Def()->params.size()); ++i) {
      if (tn->Def()->params[i].name == toParam.toStdString()) { toIdx = i; break; }
    }
    if (fromIdx < 0 || toIdx < 0) continue;

    PinId fromPin = EncodePinId(fromNode, fromIdx, ParamDir::Out);
    PinId toPin = EncodePinId(toNode, toIdx, ParamDir::In);
    PinItem* fromItem = pins_.value(fromPin, nullptr);
    PinItem* toItem = pins_.value(toPin, nullptr);
    if (fromItem && toItem) CreateLink(fromItem, toItem);
  }
}
