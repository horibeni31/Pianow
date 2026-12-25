#ifndef DEVICE_SELECTION_H
#define DEVICE_SELECTION_H
#include <string>
#include <vector>

// Finds a device by name, ignoring RtMidi's port number if there is no exact
// match. Returns its index, or -1.
int findDevice(const std::vector<std::string> &devices,
               const std::string &name);

// A virtual port that returns what is sent to it, not a piano.
bool isLoopback(const std::string &name);

// Picks the device to listen to: the preferred one if it's there, otherwise the
// current one, otherwise the most likely piano. System loopbacks are the last
// resort. Returns an empty string if there are no devices.
std::string chooseDevice(const std::vector<std::string> &devices,
                         const std::string &preferred,
                         const std::string &current);

#endif
