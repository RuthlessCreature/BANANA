#pragma once
#include <QWidget>
#include "core/Graph.h"

class QTableWidget;

class PropertyPanel : public QWidget {
  Q_OBJECT
public:
  explicit PropertyPanel(Graph* graph, QWidget* parent = nullptr);
  void SetNode(NodeId id);

signals:
  void NodeUpdated(NodeId id);
  void LinksRemoved(const std::vector<LinkId>& ids);

private slots:
  void OnItemChanged(int row, int col);

private:
  Graph* graph_ = nullptr;
  QTableWidget* table_ = nullptr;
  NodeId current_ = 0;
  bool building_ = false;
};
