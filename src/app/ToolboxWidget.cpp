#include "ToolboxWidget.h"
#include <QLineEdit>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QMimeData>
#include <QDrag>

static const char* kMimeType = "application/x-banananode";

ToolboxWidget::ToolboxWidget(QWidget* parent) : QWidget(parent) {
  search_ = new QLineEdit(this);
  search_->setPlaceholderText("Search modules...");

  tree_ = new ToolboxTreeWidget(this);
  tree_->setHeaderHidden(true);
  tree_->setDragEnabled(true);
  tree_->setSelectionMode(QAbstractItemView::SingleSelection);

  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(search_);
  layout->addWidget(tree_);

  connect(search_, &QLineEdit::textChanged, this, &ToolboxWidget::FilterTree);
}

void ToolboxWidget::SetRegistry(NodeRegistry* registry) {
  registry_ = registry;
  BuildTree();
}

void ToolboxWidget::BuildTree() {
  tree_->clear();
  if (!registry_) return;

  std::unordered_map<std::string, QTreeWidgetItem*> categories;
  for (const NodeDefinition* def : registry_->All()) {
    QTreeWidgetItem* catItem = nullptr;
    auto it = categories.find(def->category);
    if (it == categories.end()) {
      catItem = new QTreeWidgetItem(tree_, QStringList(QString::fromStdString(def->category)));
      categories[def->category] = catItem;
    } else {
      catItem = it->second;
    }

    QTreeWidgetItem* item = new QTreeWidgetItem(catItem, QStringList(QString::fromStdString(def->label)));
    item->setData(0, Qt::UserRole, QString::fromStdString(def->id));
  }
  tree_->expandAll();
}

void ToolboxWidget::FilterTree(const QString& text) {
  for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
    QTreeWidgetItem* cat = tree_->topLevelItem(i);
    bool anyVisible = false;
    for (int j = 0; j < cat->childCount(); ++j) {
      QTreeWidgetItem* child = cat->child(j);
      bool match = child->text(0).contains(text, Qt::CaseInsensitive);
      child->setHidden(!match && !text.isEmpty());
      anyVisible = anyVisible || match || text.isEmpty();
    }
    cat->setHidden(!anyVisible);
  }
}

ToolboxTreeWidget::ToolboxTreeWidget(QWidget* parent) : QTreeWidget(parent) {}

void ToolboxTreeWidget::startDrag(Qt::DropActions supportedActions) {
  QTreeWidgetItem* item = currentItem();
  if (!item || item->childCount() > 0) return;

  QString nodeId = item->data(0, Qt::UserRole).toString();
  if (nodeId.isEmpty()) return;

  auto* mime = new QMimeData();
  mime->setData(kMimeType, nodeId.toUtf8());

  auto* drag = new QDrag(this);
  drag->setMimeData(mime);
  drag->exec(supportedActions, Qt::CopyAction);
}
