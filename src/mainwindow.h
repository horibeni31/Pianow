#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "src/midimessage.h"
#include <QMainWindow>
#include <set>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  MainWindow(QWidget *parent = nullptr);
  ~MainWindow();
private slots:
  void on_btnSettings_clicked();
  void on_btnExit_clicked();
  void on_btnStart_clicked();
  void on_btnChords_clicked();
  void onMidiEvent(const MidiMessage &message);

private:
  void updateStatus();
  Ui::MainWindow *_ui;
  std::set<int> _held;
};

#endif
