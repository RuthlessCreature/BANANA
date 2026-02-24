#pragma once
#include <QGraphicsPathItem>
#include "core/Graph.h"

class PinItem;

class LinkItem : public QGraphicsPathItem {
public:
  LinkItem(PinItem* from, PinItem* to = nullptr);
  ~LinkItem() override;

  void SetToPin(PinItem* to);
  void SetTempEnd(const QPointF& scenePos);
  void UpdatePath();

  PinItem* From() const { return from_; }
  PinItem* To() const { return to_; }

  void SetLinkId(LinkId id) { id_ = id; }
  LinkId Id() const { return id_; }

private:
  PinItem* from_ = nullptr;
  PinItem* to_ = nullptr;
  QPointF tempEnd_;
  bool hasTemp_ = false;
  LinkId id_ = 0;
};
