#include "src/settings.h"
#include <QSettings>

static const char *const MIDI_DEVICE_KEY = "midiDevice";

Settings *Settings::getInstance() {
  static Settings instance;
  return &instance;
}

void Settings::setMidiDevice(const std::string &device) {
  QSettings().setValue(MIDI_DEVICE_KEY, QString::fromStdString(device));
}

std::string Settings::midiDevice() const {
  return QSettings().value(MIDI_DEVICE_KEY).toString().toStdString();
}
