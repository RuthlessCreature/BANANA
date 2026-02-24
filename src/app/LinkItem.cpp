#include "LinkItem.h"
#include "PinItem.h"
#include <QPen>

LinkItem::LinkItem(PinItem* from, PinItem* to) : from_(from), to_(to) {
  setPen(QPen(QColor("#0078D4"), 2.0));
  setZValue(-1);
  setFlags(QGraphicsItem::ItemIsSelectable);
  if (from_) from_->AddLink(this);
  if (to_) to_->AddLink(this);
  UpdatePath();
}

LinkItem::~LinkItem() {
  if (from_) from_->RemoveLink(this);
  if (to_) to_->RemoveLink(this);
}

void LinkItem::SetToPin(PinItem* to) {
  if (to_ == to) return;
  if (to_) to_->RemoveLink(this);
  to_ = to;
  if (to_) to_->AddLink(this);
  UpdatePath();
}

void LinkItem::SetTempEnd(const QPointF& scenePos) {
  hasTemp_ = true;
  tempEnd_ = scenePos;
  UpdatePath();
}

void LinkItem::UpdatePath() {
  if (!from_) return;
  QPointF start = from_->scenePos();
  QPointF end = hasTemp_ ? tempEnd_ : (to_ ? to_->scenePos() : start);

  QPainterPath path;
  path.moveTo(start);
  QPointF c1 = start + QPointF(60, 0);
  QPointF c2 = end - QPointF(60, 0);
  path.cubicTo(c1, c2, end);
  setPath(path);
}
