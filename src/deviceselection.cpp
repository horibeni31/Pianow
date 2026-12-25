#include "src/deviceselection.h"
#include <algorithm>
#include <regex>

namespace {
// RtMidi appends port numbers to names ("Piano:Piano MIDI 1 24:0" with ALSA,
// "Piano 1" on Windows). They can change when a device is plugged in again.
std::string withoutPortNumber(const std::string &name) {
  return std::regex_replace(name, std::regex("\\s\\d+(:\\d+)?$"), "");
}
} // namespace

bool isLoopback(const std::string &name) {
  return name.find("Midi Through") != std::string::npos ||
         name.find("loopMIDI") != std::string::npos;
}

int findDevice(const std::vector<std::string> &devices,
               const std::string &name) {
  if (name.empty())
    return -1;
  for (size_t i = 0; i < devices.size(); i++) {
    if (devices[i] == name)
      return int(i);
  }
  for (size_t i = 0; i < devices.size(); i++) {
    if (withoutPortNumber(devices[i]) == withoutPortNumber(name))
      return int(i);
  }
  return -1;
}

std::string chooseDevice(const std::vector<std::string> &devices,
                         const std::string &preferred,
                         const std::string &current) {
  const int index = findDevice(devices, preferred);
  if (index >= 0)
    return devices[index];
  if (devices.empty())
    return std::string();

  const bool currentExists =
      std::find(devices.begin(), devices.end(), current) != devices.end();
  if (currentExists && !isLoopback(current))
    return current;
  for (const std::string &device : devices) {
    if (!isLoopback(device))
      return device;
  }
  return currentExists ? current : devices.front();
}
