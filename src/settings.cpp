#include "src/settings.h"
#include <QSettings>
#include <QStandardPaths>

namespace {
const char *const MIDI_DEVICE_KEY = "midiDevice";
const char *const STAFF_KEY = "practice/staff";
const char *const WIDE_RANGE_KEY = "practice/wideRange";
const char *const CHROMATIC_KEY = "practice/chromatic";
const char *const SHOW_NAMES_KEY = "practice/showNames";
const char *const FIFTHS_KEY = "practice/fifths";
const char *const CHORD_LEVEL_KEY = "practice/chordLevel";
const char *const HANDS_KEY = "song/hands";
const char *const SPEED_KEY = "song/speed";
const char *const WAIT_KEY = "song/wait";
const char *const PLAY_REST_KEY = "song/playRest";
const char *const VIEW_KEY = "song/view";
const char *const SONG_FOLDER_KEY = "song/folder";
} // namespace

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

PracticeOptions Settings::practiceOptions() const {
  const QSettings settings;
  const PracticeOptions defaults;
  // Out of range numbers can only come from an edited file.
  const auto number = [&](const char *key, int fallback, int min, int max) {
    return qBound(min, settings.value(key, fallback).toInt(), max);
  };
  PracticeOptions options;
  options.staff = PracticeOptions::Staff(number(
      STAFF_KEY, defaults.staff, PracticeOptions::TREBLE, PracticeOptions::BOTH));
  options.wideRange =
      settings.value(WIDE_RANGE_KEY, defaults.wideRange).toBool();
  options.chromatic =
      settings.value(CHROMATIC_KEY, defaults.chromatic).toBool();
  options.showNames =
      settings.value(SHOW_NAMES_KEY, defaults.showNames).toBool();
  options.fifths = number(FIFTHS_KEY, defaults.fifths, int(Key::MIN_FIFTHS),
                          int(Key::MAX_FIFTHS));
  options.chordLevel = Chord::Level(number(CHORD_LEVEL_KEY, defaults.chordLevel,
                                           Chord::TRIADS, Chord::SEVENTHS));
  return options;
}

void Settings::setPracticeOptions(const PracticeOptions &options) {
  QSettings settings;
  settings.setValue(STAFF_KEY, int(options.staff));
  settings.setValue(WIDE_RANGE_KEY, options.wideRange);
  settings.setValue(CHROMATIC_KEY, options.chromatic);
  settings.setValue(SHOW_NAMES_KEY, options.showNames);
  settings.setValue(FIFTHS_KEY, options.fifths);
  settings.setValue(CHORD_LEVEL_KEY, int(options.chordLevel));
}

SongOptions Settings::songOptions() const {
  const QSettings settings;
  const SongOptions defaults;
  SongOptions options;
  options.hands = SongOptions::Hands(
      qBound(int(SongOptions::BOTH),
             settings.value(HANDS_KEY, defaults.hands).toInt(),
             int(SongOptions::NONE)));
  options.speed =
      qBound(10, settings.value(SPEED_KEY, defaults.speed).toInt(), 200);
  options.wait = settings.value(WAIT_KEY, defaults.wait).toBool();
  options.playRest = settings.value(PLAY_REST_KEY, defaults.playRest).toBool();
  return options;
}

void Settings::setSongOptions(const SongOptions &options) {
  QSettings settings;
  settings.setValue(HANDS_KEY, int(options.hands));
  settings.setValue(SPEED_KEY, options.speed);
  settings.setValue(WAIT_KEY, options.wait);
  settings.setValue(PLAY_REST_KEY, options.playRest);
}

SongView Settings::songView() const {
  return SongView(qBound(int(SongView::FALLING_NOTES),
                         QSettings().value(VIEW_KEY).toInt(),
                         int(SongView::SHEET)));
}

void Settings::setSongView(SongView view) {
  QSettings().setValue(VIEW_KEY, int(view));
}

QString Settings::songFolder() const {
  return QSettings()
      .value(SONG_FOLDER_KEY,
             QStandardPaths::writableLocation(QStandardPaths::HomeLocation))
      .toString();
}

void Settings::setSongFolder(const QString &folder) {
  QSettings().setValue(SONG_FOLDER_KEY, folder);
}
