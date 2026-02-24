#pragma once
#include <QGraphicsObject>
#include <QVector>
#include "core/Graph.h"
#include "core/Types.h"

class PinItem;

class NodeItem : public QGraphicsObject {
  Q_OBJECT
public:
  explicit NodeItem(NodeId id, Graph* graph, QGraphicsItem* parent = nullptr);

  QRectF boundingRect() const override;
  void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

  NodeId Id() const { return id_; }
  void RebuildPins();
  PinItem* FindPin(PinId id) const;

signals:
  void RequestRun(NodeId id, int times);

protected:
  void contextMenuEvent(QGraphicsSceneContextMenuEvent* event) override;
  QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;

private:
  NodeId id_ = 0;
  Graph* graph_ = nullptr;
  QVector<PinItem*> pins_;
  QVector<QString> inputLabels_;
  QVector<QString> outputLabels_;
  qreal width_ = 180;
  qreal height_ = 80;
};
