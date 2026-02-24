#include "PinItem.h"
#include "LinkItem.h"
#include <QBrush>
#include <QPen>

PinItem::PinItem(PinId id, PinDirection dir, const TypeId& type, QGraphicsItem* parent)
  : QGraphicsEllipseItem(parent), id_(id), dir_(dir), type_(type) {
  setRect(-4, -4, 8, 8);
  setBrush(QBrush(QColor("#FFFFFF")));
  setPen(QPen(QColor("#1F2328")));
  setFlag(QGraphicsItem::ItemSendsScenePositionChanges);
}

void PinItem::AddLink(LinkItem* link) {
  if (!links_.contains(link)) links_.push_back(link);
}

void PinItem::RemoveLink(LinkItem* link) {
  links_.removeAll(link);
}

void PinItem::UpdateLinks() {
  for (LinkItem* link : links_) {
    if (link) link->UpdatePath();
  }
}
