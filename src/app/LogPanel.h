#pragma once
#include <QWidget>

class QPlainTextEdit;

class LogPanel : public QWidget {
  Q_OBJECT
public:
  explicit LogPanel(QWidget* parent = nullptr);
  void Append(const QString& text);

private:
  QPlainTextEdit* edit_ = nullptr;
};
