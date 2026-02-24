#pragma once
#include <QGraphicsEllipseItem>
#include <QVector>
#include "core/Graph.h"
#include "core/Types.h"

class LinkItem;

enum class PinDirection { In, Out };

class PinItem : public QGraphicsEllipseItem {
public:
  PinItem(PinId id, PinDirection dir, const TypeId& type, QGraphicsItem* parent = nullptr);

  PinId Id() const { return id_; }
  PinDirection Direction() const { return dir_; }
  const TypeId& Type() const { return type_; }

  void AddLink(LinkItem* link);
  void RemoveLink(LinkItem* link);
  void UpdateLinks();

private:
  PinId id_;
  PinDirection dir_;
  TypeId type_;
  QVector<LinkItem*> links_;
};
