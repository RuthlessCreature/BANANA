#include "ProjectSerializer.h"
#include "core/Subgraph.h"
#include "core/Types.h"
#include <QFile>
#include <typeinfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

static QJsonValue ValueToJson(const Value& v, const TypeId& type) {
  if (!v.IsValid()) return QJsonValue();
  if (type.name == "int") return QJsonValue(v.As<int>());
  if (type.name == "double") return QJsonValue(v.As<double>());
  if (type.name == "bool") return QJsonValue(v.As<bool>());
  if (type.name == "string") return QJsonValue(QString::fromStdString(v.As<std::string>()));
  return QJsonValue();
}

static Value JsonToValue(const QJsonValue& v, const TypeId& type) {
  if (type.name == "int" && v.isDouble()) return Value(static_cast<int>(v.toDouble()));
  if (type.name == "double" && v.isDouble()) return Value(v.toDouble());
  if (type.name == "bool" && v.isBool()) return Value(v.toBool());
  if (type.name == "string" && v.isString()) return Value(v.toString().toStdString());
  return Value();
}

static TypeId TypeFromName(const std::string& name) {
  if (name == "int") return Types::Int();
  if (name == "double") return Types::Double();
  if (name == "bool") return Types::Bool();
  if (name == "string") return Types::String();
  return {typeid(void), name};
}

static QJsonObject SerializeGraph(const Graph& graph) {
  QJsonObject g;
  QJsonArray nodes;
  for (const auto& kv : graph.NodeMap()) {
    const NodeInstance& node = kv.second;
    QJsonObject n;
    n["id"] = static_cast<int>(node.Id());
    n["type"] = QString::fromStdString(node.Def()->id);

    QJsonArray params;
    for (int i = 0; i < static_cast<int>(node.Def()->params.size()); ++i) {
      const ParamSpec& ps = node.Def()->params[i];
      QJsonObject p;
      p["name"] = QString::fromStdString(ps.name);
      p["type"] = QString::fromStdString(ps.type.name);
      p["value"] = ValueToJson(node.GetParamValue(i), ps.type);
      p["expose"] = node.IsExposePin(i);
      params.append(p);
    }
    n["params"] = params;
    nodes.append(n);
  }
  g["nodes"] = nodes;

  QJsonArray links;
  for (const auto& kv : graph.LinkMap()) {
    PinKey f = DecodePinId(kv.second.from);
    PinKey t = DecodePinId(kv.second.to);
    const NodeInstance* fn = graph.GetNode(f.nodeId);
    const NodeInstance* tn = graph.GetNode(t.nodeId);
    if (!fn || !tn) continue;
    QJsonObject l;
    l["fromNode"] = static_cast<int>(f.nodeId);
    l["fromParamIndex"] = f.paramIndex;
    l["toNode"] = static_cast<int>(t.nodeId);
    l["toParamIndex"] = t.paramIndex;
    links.append(l);
  }
  g["links"] = links;
  return g;
}

static bool DeserializeGraph(const QJsonObject& g, Graph* graph, const NodeRegistry& registry) {
  if (!graph) return false;
  graph->Clear();

  QJsonArray nodes = g["nodes"].toArray();
  QJsonArray links = g["links"].toArray();

  for (const QJsonValue& v : nodes) {
    QJsonObject n = v.toObject();
    NodeId id = static_cast<NodeId>(n["id"].toInt());
    QString type = n["type"].toString();
    const NodeDefinition* def = registry.Find(type.toStdString());
    if (!def) continue;

    graph->AddNodeWithId(def, id);
    NodeInstance* node = graph->GetNodeMutable(id);
    if (!node) continue;

    QJsonArray params = n["params"].toArray();
    for (const QJsonValue& pv : params) {
      QJsonObject p = pv.toObject();
      QString name = p["name"].toString();
      bool expose = p["expose"].toBool();

      int index = -1;
      for (int i = 0; i < static_cast<int>(def->params.size()); ++i) {
        if (def->params[i].name == name.toStdString()) { index = i; break; }
      }
      if (index < 0) continue;

      Value v = JsonToValue(p["value"], def->params[index].type);
      node->SetParamValue(index, v);
      node->SetExposePin(index, expose);
    }
  }

  for (const QJsonValue& v : links) {
    QJsonObject l = v.toObject();
    NodeId fromNode = static_cast<NodeId>(l["fromNode"].toInt());
    NodeId toNode = static_cast<NodeId>(l["toNode"].toInt());
    int fromIdx = l["fromParamIndex"].toInt();
    int toIdx = l["toParamIndex"].toInt();
    PinId fromPin = EncodePinId(fromNode, fromIdx, ParamDir::Out);
    PinId toPin = EncodePinId(toNode, toIdx, ParamDir::In);
    graph->AddLink(fromPin, toPin);
  }

  return true;
}

bool ProjectSerializer::Save(const QString& path, const Graph& graph,
                             const QHash<NodeId, QPointF>& positions,
                             const NodeRegistry& registry) {
  QJsonObject root;
  root["version"] = 1;

  QJsonArray nodes;
  for (const auto& kv : graph.NodeMap()) {
    const NodeInstance& node = kv.second;
    QJsonObject n;
    n["id"] = static_cast<int>(node.Id());
    n["type"] = QString::fromStdString(node.Def()->id);
    QPointF pos = positions.value(node.Id(), QPointF(0, 0));
    n["pos"] = QJsonArray({pos.x(), pos.y()});

    QJsonArray params;
    for (int i = 0; i < static_cast<int>(node.Def()->params.size()); ++i) {
      const ParamSpec& ps = node.Def()->params[i];
      QJsonObject p;
      p["name"] = QString::fromStdString(ps.name);
      p["type"] = QString::fromStdString(ps.type.name);
      p["value"] = ValueToJson(node.GetParamValue(i), ps.type);
      p["expose"] = node.IsExposePin(i);
      params.append(p);
    }
    n["params"] = params;
    nodes.append(n);
  }
  root["nodes"] = nodes;

  QJsonArray links;
  for (const auto& kv : graph.LinkMap()) {
    PinKey f = DecodePinId(kv.second.from);
    PinKey t = DecodePinId(kv.second.to);
    const NodeInstance* fn = graph.GetNode(f.nodeId);
    const NodeInstance* tn = graph.GetNode(t.nodeId);
    if (!fn || !tn) continue;
    QJsonObject l;
    l["fromNode"] = static_cast<int>(f.nodeId);
    l["fromParam"] = QString::fromStdString(fn->Def()->params[f.paramIndex].name);
    l["toNode"] = static_cast<int>(t.nodeId);
    l["toParam"] = QString::fromStdString(tn->Def()->params[t.paramIndex].name);
    links.append(l);
  }
  root["links"] = links;

  QJsonArray customDefs;
  for (const NodeDefinition* def : registry.All()) {
    if (!def->subgraph) continue;
    QJsonObject d;
    d["id"] = QString::fromStdString(def->id);
    d["label"] = QString::fromStdString(def->label);
    d["category"] = QString::fromStdString(def->category);

    QJsonObject sgObj;
    sgObj["graph"] = SerializeGraph(def->subgraph->graph);

    QJsonArray inputs;
    for (const auto& p : def->subgraph->inputs) {
      QJsonObject o;
      o["name"] = QString::fromStdString(p.name);
      o["type"] = QString::fromStdString(p.type.name);
      o["node"] = static_cast<int>(p.innerNode);
      o["paramIndex"] = p.innerParamIndex;
      inputs.append(o);
    }
    sgObj["inputs"] = inputs;

    QJsonArray outputs;
    for (const auto& p : def->subgraph->outputs) {
      QJsonObject o;
      o["name"] = QString::fromStdString(p.name);
      o["type"] = QString::fromStdString(p.type.name);
      o["node"] = static_cast<int>(p.innerNode);
      o["paramIndex"] = p.innerParamIndex;
      outputs.append(o);
    }
    sgObj["outputs"] = outputs;
    d["subgraph"] = sgObj;

    customDefs.append(d);
  }
  root["customDefs"] = customDefs;

  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
  QJsonDocument doc(root);
  file.write(doc.toJson(QJsonDocument::Indented));
  return true;
}

bool ProjectSerializer::Load(const QString& path, Graph* graph,
                             QHash<NodeId, QPointF>* positions,
                             NodeRegistry& registry) {
  if (!graph || !positions) return false;

  QFile file(path);
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return false;
  QByteArray data = file.readAll();
  QJsonDocument doc = QJsonDocument::fromJson(data);
  if (!doc.isObject()) return false;

  QJsonObject root = doc.object();
  QJsonArray customDefs = root["customDefs"].toArray();
  QJsonArray nodes = root["nodes"].toArray();
  QJsonArray links = root["links"].toArray();

  for (const QJsonValue& v : customDefs) {
    QJsonObject d = v.toObject();
    QString id = d["id"].toString();
    QString label = d["label"].toString();
    QString category = d["category"].toString();
    QJsonObject sgObj = d["subgraph"].toObject();

    auto sg = std::make_shared<Subgraph>();
    DeserializeGraph(sgObj["graph"].toObject(), &sg->graph, registry);

    QJsonArray inputs = sgObj["inputs"].toArray();
    for (const QJsonValue& pv : inputs) {
      QJsonObject p = pv.toObject();
      sg->inputs.push_back({
        p["name"].toString().toStdString(),
        TypeFromName(p["type"].toString().toStdString()),
        ParamDir::In,
        static_cast<NodeId>(p["node"].toInt()),
        p["paramIndex"].toInt()
      });
    }

    QJsonArray outputs = sgObj["outputs"].toArray();
    for (const QJsonValue& pv : outputs) {
      QJsonObject p = pv.toObject();
      sg->outputs.push_back({
        p["name"].toString().toStdString(),
        TypeFromName(p["type"].toString().toStdString()),
        ParamDir::Out,
        static_cast<NodeId>(p["node"].toInt()),
        p["paramIndex"].toInt()
      });
    }

    NodeDefinition def = BuildSubgraphDefinition(id.toStdString(), label.toStdString(),
                                                 category.toStdString(), sg);
    registry.Register(def);
  }

  graph->Clear();
  positions->clear();

  for (const QJsonValue& v : nodes) {
    QJsonObject n = v.toObject();
    NodeId id = static_cast<NodeId>(n["id"].toInt());
    QString type = n["type"].toString();
    const NodeDefinition* def = registry.Find(type.toStdString());
    if (!def) continue;

    graph->AddNodeWithId(def, id);
    NodeInstance* node = graph->GetNodeMutable(id);
    if (!node) continue;

    QJsonArray pos = n["pos"].toArray();
    if (pos.size() == 2) {
      (*positions)[id] = QPointF(pos[0].toDouble(), pos[1].toDouble());
    }

    QJsonArray params = n["params"].toArray();
    for (const QJsonValue& pv : params) {
      QJsonObject p = pv.toObject();
      QString name = p["name"].toString();
      bool expose = p["expose"].toBool();

      int index = -1;
      for (int i = 0; i < static_cast<int>(def->params.size()); ++i) {
        if (def->params[i].name == name.toStdString()) { index = i; break; }
      }
      if (index < 0) continue;

      Value v = JsonToValue(p["value"], def->params[index].type);
      node->SetParamValue(index, v);
      node->SetExposePin(index, expose);
    }
  }

  for (const QJsonValue& v : links) {
    QJsonObject l = v.toObject();
    NodeId fromNode = static_cast<NodeId>(l["fromNode"].toInt());
    NodeId toNode = static_cast<NodeId>(l["toNode"].toInt());
    QString fromParam = l["fromParam"].toString();
    QString toParam = l["toParam"].toString();

    const NodeInstance* fn = graph->GetNode(fromNode);
    const NodeInstance* tn = graph->GetNode(toNode);
    if (!fn || !tn) continue;

    int fromIndex = -1;
    int toIndex = -1;
    for (int i = 0; i < static_cast<int>(fn->Def()->params.size()); ++i) {
      if (fn->Def()->params[i].name == fromParam.toStdString()) { fromIndex = i; break; }
    }
    for (int i = 0; i < static_cast<int>(tn->Def()->params.size()); ++i) {
      if (tn->Def()->params[i].name == toParam.toStdString()) { toIndex = i; break; }
    }
    if (fromIndex < 0 || toIndex < 0) continue;

    PinId fromPin = EncodePinId(fromNode, fromIndex, ParamDir::Out);
    PinId toPin = EncodePinId(toNode, toIndex, ParamDir::In);
    graph->AddLink(fromPin, toPin);
  }

  return true;
}
