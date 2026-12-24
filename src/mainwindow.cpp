#include "src/mainwindow.h"
#include "src/chord.h"
#include "src/chordidentification.h"
#include "src/midicontroller.h"
#include "src/noteidentification.h"
#include "src/settings.h"
#include "src/settingsdialog.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), _ui(new Ui::MainWindow()) {
  _ui->setupUi(this);

  MidiController *midi = MidiController::GetInstance();
  connect(midi, &MidiController::midiEvent, this, &MainWindow::onMidiEvent);
  if (!midi->Connect(Settings::getInstance()->midiDevice()))
    midi->ConnectDefault();
  updateStatus();
}

void MainWindow::updateStatus() {
  const std::string &device = MidiController::GetInstance()->connectedDevice();
  _ui->lblStatus->setText(
      device.empty()
          ? tr("No MIDI device connected. Plug one in, then choose it in Settings.")
          : tr("Listening to %1").arg(QString::fromStdString(device)));
}

void MainWindow::on_btnSettings_clicked() {
  SettingsDialog sd(this);
  sd.exec();
  updateStatus();
}

void MainWindow::on_btnExit_clicked() { close(); }

void MainWindow::on_btnStart_clicked() {
  NoteIdentification nd(this);
  nd.exec();
}

void MainWindow::on_btnChords_clicked() {
  ChordIdentification cd(this);
  cd.exec();
}

void MainWindow::onMidiEvent(const MidiMessage &message) {
  if (message.pressed)
    _held.insert(message.note.midiId());
  else
    _held.erase(message.note.midiId());
  _ui->lblChord->setText(Chord::identify(_held));
}

MainWindow::~MainWindow() { delete _ui; }
