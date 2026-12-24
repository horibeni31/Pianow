#include "src/theme.h"
#include <QApplication>
#include <QFile>
#include <QStyleFactory>

void Theme::apply(QApplication &app) {
  // A fixed base style, so the desktop's own theme can't clash with ours.
  app.setStyle(QStyleFactory::create("Fusion"));
  QFile file(":/resources/style.qss");
  if (file.open(QFile::ReadOnly))
    app.setStyleSheet(QString::fromUtf8(file.readAll()));
}
