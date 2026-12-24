#include "src/settingsdialog.h"
#include "src/midicontroller.h"
#include "src/settings.h"
#include "ui_settingsdialog.h"
#include <QMessageBox>
#include <QPushButton>

SettingsDialog::SettingsDialog(QWidget *parent)
    : QDialog(parent), _ui(new Ui::SettingsDialog()) {
  _ui->setupUi(this);

  MidiController *midi = MidiController::GetInstance();
  for (const std::string &device : midi->getDevices())
    _ui->comboBox->addItem(QString::fromStdString(device));

  if (_ui->comboBox->count() == 0) {
    _ui->comboBox->addItem(tr("No devices found"));
    _ui->comboBox->setEnabled(false);
    _ui->buttonBox->button(QDialogButtonBox::Ok)->setEnabled(false);
    return;
  }
  const int current = _ui->comboBox->findText(
      QString::fromStdString(midi->connectedDevice()));
  if (current >= 0)
    _ui->comboBox->setCurrentIndex(current);
}
SettingsDialog::~SettingsDialog() { delete _ui; }

void SettingsDialog::accept() {
  const std::string device = _ui->comboBox->currentText().toStdString();
  if (!MidiController::GetInstance()->Connect(device)) {
    QMessageBox::warning(this, tr("Can't connect"),
                         tr("Pianow couldn't open %1. Check that it's plugged "
                            "in and not in use by another program.")
                             .arg(_ui->comboBox->currentText()));
    return;
  }
  Settings::getInstance()->setMidiDevice(device);
  QDialog::accept();
}
