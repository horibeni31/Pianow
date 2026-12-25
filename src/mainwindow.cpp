#include "src/mainwindow.h"
#include "src/chord.h"
#include "src/midicontroller.h"
#include "src/practicedialog.h"
#include "src/practicestats.h"
#include "src/progressdialog.h"
#include "src/settings.h"
#include "src/settingsdialog.h"
#include "src/songdialog.h"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), _ui(new Ui::MainWindow()) {
  _ui->setupUi(this);

  MidiController *midi = MidiController::GetInstance();
  connect(midi, &MidiController::midiEvent, this, &MainWindow::onMidiEvent);
  connect(midi, &MidiController::connectionChanged, this,
          &MainWindow::onConnectionChanged);
  refreshDevices();
  QTimer *timer = new QTimer(this);
  connect(timer, &QTimer::timeout, this, &MainWindow::refreshDevices);
  timer->start(1000);
  updateStatus();
}

void MainWindow::updateStatus() {
  const std::string &device = MidiController::GetInstance()->connectedDevice();
  _ui->lblStatus->setText(
      device.empty()
          ? tr("No MIDI device connected. Plug one in to start.")
          : tr("Listening to %1").arg(QString::fromStdString(device)));
}

void MainWindow::on_btnSettings_clicked() {
  SettingsDialog sd(this);
  sd.exec();
}

void MainWindow::on_btnExit_clicked() { close(); }

void MainWindow::on_btnStart_clicked() { practice(PracticeMode::NOTES); }
void MainWindow::on_btnChords_clicked() { practice(PracticeMode::CHORDS); }
void MainWindow::on_btnMelodies_clicked() { practice(PracticeMode::MELODIES); }
void MainWindow::on_btnScales_clicked() { practice(PracticeMode::SCALES); }

void MainWindow::practice(PracticeMode mode) {
  PracticeDialog dialog(mode, this);
  dialog.exec();
}

void MainWindow::on_btnSong_clicked() {
  const QString path = QFileDialog::getOpenFileName(
      this, tr("Open a song"), Settings::getInstance()->songFolder(),
      tr("MIDI files (*.mid *.midi *.MID *.MIDI);;All files (*)"));
  if (path.isEmpty())
    return;
  const QFileInfo file(path);
  Settings::getInstance()->setSongFolder(file.path());

  QString error;
  const Song song = Song::load(path, &error);
  if (song.notes.empty()) {
    QMessageBox::warning(
        this, tr("Can't open song"),
        tr("Pianow couldn't open %1. %2").arg(file.fileName(), error));
    return;
  }
  SongDialog dialog(song, file.completeBaseName(), this);
  dialog.exec();
}

void MainWindow::on_btnProgress_clicked() {
  ProgressDialog dialog(*PracticeStats::getInstance(), this);
  dialog.exec();
}

void MainWindow::refreshDevices() {
  MidiController::GetInstance()->Refresh(Settings::getInstance()->midiDevice());
}

void MainWindow::onConnectionChanged() {
  _held.clear();
  _ui->lblChord->clear();
  updateStatus();
}

void MainWindow::onMidiEvent(const MidiMessage &message) {
  if (message.pressed)
    _held.insert(message.note.midiId());
  else
    _held.erase(message.note.midiId());
  _ui->lblChord->setText(Chord::identify(_held));
}

MainWindow::~MainWindow() { delete _ui; }
