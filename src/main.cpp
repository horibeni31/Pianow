#include "src/mainwindow.h"
#include "src/midicontroller.h"
#include "src/midimessage.h"
#include "src/theme.h"
#include <QApplication>
#include <QIcon>
#include <cstdlib>
#include <ctime>

int main(int argc, char *argv[]) {
  QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
  QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
  QApplication app(argc, argv);
  QApplication::setOrganizationName("Pianow");
  QApplication::setApplicationName("Pianow");
  QApplication::setWindowIcon(QIcon(":/resources/icon.png"));
  // Wayland takes the icon from there instead.
  QGuiApplication::setDesktopFileName("pianow");
  qRegisterMetaType<MidiMessage>();
  srand(time(NULL));
  Theme::apply(app);

  // Stop MIDI input while the application still exists.
  QObject::connect(&app, &QApplication::aboutToQuit,
                   [] { MidiController::GetInstance()->Disconnect(); });

  MainWindow mainWindow;
  mainWindow.show();
  return app.exec();
}
