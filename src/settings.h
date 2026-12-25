#ifndef SETTINGS_H
#define SETTINGS_H
#include "src/exercise.h"
#include "src/songplayer.h"
#include <QString>
#include <string>

// What to show while practicing a song.
enum class SongView { FALLING_NOTES, BOTH, SHEET };

// User preferences, kept between runs.
class Settings {
public:
  static Settings *getInstance();

  std::string midiDevice() const;
  void setMidiDevice(const std::string &device);

  PracticeOptions practiceOptions() const;
  void setPracticeOptions(const PracticeOptions &options);

  SongOptions songOptions() const;
  void setSongOptions(const SongOptions &options);
  SongView songView() const;
  void setSongView(SongView view);
  // Where the last song was opened.
  QString songFolder() const;
  void setSongFolder(const QString &folder);

private:
  Settings() {}
};

#endif
