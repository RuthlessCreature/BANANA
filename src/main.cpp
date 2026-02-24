#include <QApplication>
#include "app/MainWindow.h"
#include "app/Styles.h"

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);
  Styles::Apply(app);

  MainWindow w;
  w.show();

  return app.exec();
}
