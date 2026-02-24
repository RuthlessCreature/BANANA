#pragma once
#include <QGraphicsView>
#include <QHash>
#include "core/Graph.h"
#include "core/NodeRegistry.h"

class NodeItem;
class PinItem;
class LinkItem;

class CanvasView : public QGraphicsView {
  Q_OBJECT
public:
  explicit CanvasView(Graph* graph, NodeRegistry* registry, QWidget* parent = nullptr);

  void ClearScene();
  void BuildFromGraph(const QHash<NodeId, QPointF>& positions);
  void RefreshNode(NodeId id);
  void RemoveLinks(const std::vector<LinkId>& ids);
  QHash<NodeId, QPointF> NodePositions() const;
  void SetNodePositions(const QHash<NodeId, QPointF>& pos);
  void SetReadOnly(bool ro) { readOnly_ = ro; }

public slots:
  void GroupSelectionAsSubgraph();

signals:
  void NodeSelected(NodeId id);
  void RequestRunNode(NodeId id, int times);
  void LogMessage(const QString& text);
  void RegistryChanged();

protected:
  void dragEnterEvent(QDragEnterEvent* event) override;
  void dragMoveEvent(QDragMoveEvent* event) override;
  void dropEvent(QDropEvent* event) override;
  void mousePressEvent(QMouseEvent* event) override;
  void mouseMoveEvent(QMouseEvent* event) override;
  void mouseReleaseEvent(QMouseEvent* event) override;
  void keyPressEvent(QKeyEvent* event) override;

private:
  NodeId CreateNode(const NodeDefinition* def, const QPointF& pos);
  void CreateLink(PinItem* from, PinItem* to);
  void OnSelectionChanged();
  QByteArray SerializeSelection() const;
  void PasteSelection(const QByteArray& data);

  Graph* graph_ = nullptr;
  NodeRegistry* registry_ = nullptr;
  QHash<NodeId, NodeItem*> nodes_;
  QHash<LinkId, LinkItem*> links_;
  QHash<PinId, PinItem*> pins_;
  LinkItem* tempLink_ = nullptr;
  PinItem* dragFrom_ = nullptr;
  bool readOnly_ = false;
};
