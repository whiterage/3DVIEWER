#include <QApplication>

#include "view/main_window.h"

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  s21::MainWindow w;
  w.show();
  return app.exec();
}