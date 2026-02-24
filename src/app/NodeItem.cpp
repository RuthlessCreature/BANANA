#include "NodeItem.h"
#include "PinItem.h"
#include <QPainter>
#include <QMenu>
#include <QGraphicsSceneContextMenuEvent>
#include <algorithm>

NodeItem::NodeItem(NodeId id, Graph* graph, QGraphicsItem* parent)
  : QGraphicsObject(parent), id_(id), graph_(graph) {
  setFlags(ItemIsMovable | ItemIsSelectable | ItemSendsGeometryChanges);
  RebuildPins();
}

QRectF NodeItem::boundingRect() const {
  return QRectF(0, 0, width_, height_);
}

void NodeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
  painter->setPen(QPen(QColor("#C8C8C8"), 1));
  painter->setBrush(QBrush(QColor("#FFFFFF")));
  painter->drawRect(boundingRect());

  painter->setPen(QPen(QColor("#1F2328")));
  const NodeInstance* node = graph_ ? graph_->GetNode(id_) : nullptr;
  QString title = node ? QString::fromStdString(node->Def()->label) : "Node";
  painter->drawText(QRectF(8, 4, width_ - 16, 20), Qt::AlignLeft | Qt::AlignVCenter, title);

  painter->setPen(QPen(QColor("#5A5F66")));
  for (int i = 0; i < inputLabels_.size(); ++i) {
    painter->drawText(QPointF(12, 32 + i * 18), inputLabels_[i]);
  }
  for (int i = 0; i < outputLabels_.size(); ++i) {
    painter->drawText(QRectF(0, 26 + i * 18, width_ - 12, 20),
                      Qt::AlignRight | Qt::AlignVCenter, outputLabels_[i]);
  }
}

void NodeItem::RebuildPins() {
  qDeleteAll(pins_);
  pins_.clear();
  inputLabels_.clear();
  outputLabels_.clear();

  const NodeInstance* node = graph_ ? graph_->GetNode(id_) : nullptr;
  if (!node) return;

  auto pins = node->BuildPins();
  int inIndex = 0;
  int outIndex = 0;
  for (const auto& p : pins) {
    PinDirection dir = (p.dir == ParamDir::Out) ? PinDirection::Out : PinDirection::In;
    PinItem* pinItem = new PinItem(p.id, dir, p.type, this);
    pins_.push_back(pinItem);

    QString label = QString::fromStdString(node->Def()->params[p.paramIndex].name);
    if (dir == PinDirection::In) {
      pinItem->setPos(0, 30 + inIndex * 18);
      inputLabels_.push_back(label);
      inIndex++;
    } else {
      pinItem->setPos(width_, 30 + outIndex * 18);
      outputLabels_.push_back(label);
      outIndex++;
    }
  }

  int rows = std::max(inputLabels_.size(), outputLabels_.size());
  prepareGeometryChange();
  height_ = 30 + rows * 18 + 12;
  update();
}

PinItem* NodeItem::FindPin(PinId id) const {
  for (PinItem* p : pins_) {
    if (p && p->Id() == id) return p;
  }
  return nullptr;
}

void NodeItem::contextMenuEvent(QGraphicsSceneContextMenuEvent* event) {
  QMenu menu;
  QAction* runOnce = menu.addAction("Run Once");
  QAction* run10 = menu.addAction("Run x10");
  QAction* chosen = menu.exec(event->screenPos());
  if (chosen == runOnce) emit RequestRun(id_, 1);
  if (chosen == run10) emit RequestRun(id_, 10);
}

QVariant NodeItem::itemChange(GraphicsItemChange change, const QVariant& value) {
  if (change == ItemPositionHasChanged) {
    for (PinItem* p : pins_) {
      if (p) p->UpdateLinks();
    }
  }
  return QGraphicsObject::itemChange(change, value);
}
