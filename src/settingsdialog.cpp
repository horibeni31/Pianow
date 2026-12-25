#include "src/settingsdialog.h"
#include "src/midicontroller.h"
#include "src/settings.h"
#include "ui_settingsdialog.h"
#include <QMessageBox>

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent), _ui(new Ui::SettingsDialog()) {
  _ui->setupUi(this);

  const PracticeOptions options = Settings::getInstance()->practiceOptions();
  for (int fifths = Key::MIN_FIFTHS; fifths <= Key::MAX_FIFTHS; fifths++)
    _ui->cmbKey->addItem(tr("%1 major").arg(Key(fifths).name()), fifths);
  _ui->cmbKey->setCurrentIndex(_ui->cmbKey->findData(options.fifths));
  _ui->cmbStaff->setCurrentIndex(options.staff);
  _ui->cmbChords->setCurrentIndex(options.chordLevel);
  _ui->chkWide->setChecked(options.wideRange);
  _ui->chkChromatic->setChecked(options.chromatic);
  _ui->chkNames->setChecked(options.showNames);

  MidiController *midi = MidiController::GetInstance();
  for (const std::string &device : midi->getDevices())
    _ui->comboBox->addItem(QString::fromStdString(device));

  if (_ui->comboBox->count() == 0) {
    _ui->comboBox->addItem(tr("No devices found"));
    _ui->comboBox->setEnabled(false);
    return;
  }
  // Nothing is selected if no device is open.
  _ui->comboBox->setCurrentIndex(_ui->comboBox->findText(
      QString::fromStdString(midi->connectedDevice())));
}
SettingsDialog::~SettingsDialog() { delete _ui; }

void SettingsDialog::accept() {
  // Only a new choice is saved. The current device may be a stand-in for the
  // preferred one while that is unplugged.
  const std::string device = _ui->comboBox->currentText().toStdString();
  if (_ui->comboBox->isEnabled() && !device.empty() &&
      device != MidiController::GetInstance()->connectedDevice()) {
    if (!MidiController::GetInstance()->Connect(device)) {
      QMessageBox::warning(this, tr("Can't connect"),
                           tr("Pianow couldn't open %1. Check that it's plugged "
                              "in and not in use by another program.")
                               .arg(_ui->comboBox->currentText()));
      return;
    }
    Settings::getInstance()->setMidiDevice(device);
  }

  PracticeOptions options;
  options.staff = PracticeOptions::Staff(_ui->cmbStaff->currentIndex());
  options.fifths = _ui->cmbKey->currentData().toInt();
  options.chordLevel = Chord::Level(_ui->cmbChords->currentIndex());
  options.wideRange = _ui->chkWide->isChecked();
  options.chromatic = _ui->chkChromatic->isChecked();
  options.showNames = _ui->chkNames->isChecked();
  Settings::getInstance()->setPracticeOptions(options);
  QDialog::accept();
}
