#pragma once
#include <QWidget>
#include <QTreeWidget>
#include "core/NodeRegistry.h"

class QLineEdit;
class QTreeWidgetItem;

class ToolboxWidget : public QWidget {
  Q_OBJECT
public:
  explicit ToolboxWidget(QWidget* parent = nullptr);
  void SetRegistry(NodeRegistry* registry);

private:
  void BuildTree();
  void FilterTree(const QString& text);

  NodeRegistry* registry_ = nullptr;
  QLineEdit* search_ = nullptr;
  QTreeWidget* tree_ = nullptr;
};

class ToolboxTreeWidget : public QTreeWidget {
  Q_OBJECT
public:
  explicit ToolboxTreeWidget(QWidget* parent = nullptr);

protected:
  void startDrag(Qt::DropActions supportedActions) override;
};
