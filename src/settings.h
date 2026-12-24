#ifndef SETTINGS_H
#define SETTINGS_H
#include <string>

// User preferences, kept between runs.
class Settings {
public:
  static Settings *getInstance();

  std::string midiDevice() const;
  void setMidiDevice(const std::string &device);

private:
  Settings() {}
};

#endif
