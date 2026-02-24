#include "PropertyPanel.h"
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>

PropertyPanel::PropertyPanel(Graph* graph, QWidget* parent)
  : QWidget(parent), graph_(graph) {
  table_ = new QTableWidget(this);
  table_->setColumnCount(3);
  table_->setHorizontalHeaderLabels({"Param", "Value", "Expose"});
  table_->horizontalHeader()->setStretchLastSection(true);
  table_->verticalHeader()->setVisible(false);
  table_->setSelectionMode(QAbstractItemView::NoSelection);

  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(table_);

  connect(table_, &QTableWidget::cellChanged, this, &PropertyPanel::OnItemChanged);
}

void PropertyPanel::SetNode(NodeId id) {
  current_ = id;
  QSignalBlocker blocker(table_);
  building_ = true;
  table_->clearContents();
  table_->setRowCount(0);
  if (!graph_ || id == 0) { building_ = false; return; }

  const NodeInstance* node = graph_->GetNode(id);
  if (!node) { building_ = false; return; }
  int rows = static_cast<int>(node->Def()->params.size());
  table_->setRowCount(rows);

  for (int i = 0; i < rows; ++i) {
    const ParamSpec& ps = node->Def()->params[i];
    auto* nameItem = new QTableWidgetItem(QString::fromStdString(ps.name));
    nameItem->setFlags(Qt::ItemIsEnabled);

    auto* valueItem = new QTableWidgetItem(QString::fromStdString(node->GetParamValue(i).ToString()));
    if (ps.dir == ParamDir::Out) {
      valueItem->setFlags(Qt::ItemIsEnabled);
    }

    auto* exposeItem = new QTableWidgetItem();
    exposeItem->setCheckState(node->IsExposePin(i) ? Qt::Checked : Qt::Unchecked);
    if (ps.dir != ParamDir::In) {
      exposeItem->setFlags(Qt::ItemIsEnabled);
    }

    table_->setItem(i, 0, nameItem);
    table_->setItem(i, 1, valueItem);
    table_->setItem(i, 2, exposeItem);
  }

  building_ = false;
}

void PropertyPanel::OnItemChanged(int row, int col) {
  if (building_ || !graph_ || current_ == 0) return;

  NodeInstance* node = graph_->GetNodeMutable(current_);
  if (!node) return;

  if (row < 0 || row >= static_cast<int>(node->Def()->params.size())) return;
  QTableWidgetItem* item = table_->item(row, col);
  if (!item) return;

  const ParamSpec& ps = node->Def()->params[row];

  if (col == 1 && ps.dir == ParamDir::In) {
    QString text = item->text();
    Value v = Value::FromString(text.toStdString(), ps.type);
    node->SetParamValue(row, v);
    emit NodeUpdated(current_);
    return;
  }

  if (col == 2 && ps.dir == ParamDir::In) {
    bool expose = item->checkState() == Qt::Checked;
    node->SetExposePin(row, expose);
    if (!expose) {
      PinId pid = EncodePinId(node->Id(), row, ParamDir::In);
      std::vector<LinkId> removed = graph_->RemoveLinksByPin(pid);
      if (!removed.empty()) emit LinksRemoved(removed);
    }
    emit NodeUpdated(current_);
    return;
  }
}
