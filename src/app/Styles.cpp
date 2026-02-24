#include "Styles.h"
#include <QPalette>

void Styles::Apply(QApplication& app) {
  QPalette pal;
  pal.setColor(QPalette::Window, QColor("#F3F3F3"));
  pal.setColor(QPalette::WindowText, QColor("#1F2328"));
  pal.setColor(QPalette::Base, QColor("#FFFFFF"));
  pal.setColor(QPalette::AlternateBase, QColor("#EDEDED"));
  pal.setColor(QPalette::Text, QColor("#1F2328"));
  pal.setColor(QPalette::Button, QColor("#EDEDED"));
  pal.setColor(QPalette::ButtonText, QColor("#1F2328"));
  pal.setColor(QPalette::Highlight, QColor("#0078D4"));
  pal.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
  app.setPalette(pal);

  app.setStyleSheet(
    "QWidget { font-family: 'Segoe UI', 'Noto Sans'; }"
    "QMainWindow { background: #F3F3F3; }"
    "QGraphicsView { background: #F3F3F3; border: 1px solid #C8C8C8; }"
    "QLineEdit, QTreeWidget, QTableWidget, QPlainTextEdit { background: #FFFFFF; border: 1px solid #C8C8C8; }"
    "QHeaderView::section { background: #EDEDED; border: 1px solid #C8C8C8; }"
    "QPushButton { background: #EDEDED; border: 1px solid #C8C8C8; padding: 4px 8px; }"
    "QPushButton:pressed { background: #D6D6D6; }"
    "QSplitter::handle { background: #D6D6D6; }"
  );
}
