#include "src/midicontroller.h"
#include <iostream>
#include <regex>

namespace {
// RtMidi appends port numbers to names ("Piano:Piano MIDI 1 24:0" with ALSA,
// "Piano 1" on Windows). They can change when a device is plugged in again.
std::string withoutPortNumber(const std::string &name) {
  return std::regex_replace(name, std::regex("\\s\\d+(:\\d+)?$"), "");
}
} // namespace

MidiController *MidiController::GetInstance() {
  static MidiController instance;
  return &instance;
}

MidiController::MidiController() {
  try {
    rtmidiin.reset(new RtMidiIn());
    rtmidiin->setCallback(&midi_event_handler, this);
    rtmidiin->ignoreTypes(true, true, true);
  } catch (const RtMidiError &e) {
    std::cerr << "MIDI is unavailable: " << e.getMessage() << std::endl;
    rtmidiin.reset();
  }
}

bool MidiController::openPort(unsigned int port, const std::string &name) {
  Disconnect();
  try {
    rtmidiin->openPort(port);
  } catch (const RtMidiError &e) {
    std::cerr << "Could not open " << name << ": " << e.getMessage()
              << std::endl;
  }
  if (!rtmidiin->isPortOpen())
    return false;
  _connectedDevice = name;
  return true;
}

bool MidiController::Connect(const std::string &device) {
  if (device.empty())
    return false;
  const std::vector<std::string> devices = getDevices();
  for (size_t i = 0; i < devices.size(); i++) {
    if (devices[i] == device)
      return openPort(i, devices[i]);
  }
  for (size_t i = 0; i < devices.size(); i++) {
    if (withoutPortNumber(devices[i]) == withoutPortNumber(device))
      return openPort(i, devices[i]);
  }
  return false;
}

bool MidiController::ConnectDefault() {
  const std::vector<std::string> devices = getDevices();
  if (devices.empty())
    return false;
  for (size_t i = 0; i < devices.size(); i++) {
    if (devices[i].find("Midi Through") == std::string::npos)
      return openPort(i, devices[i]);
  }
  return openPort(0, devices[0]);
}

void MidiController::Disconnect() {
  if (rtmidiin && rtmidiin->isPortOpen())
    rtmidiin->closePort();
  _connectedDevice.clear();
}

void MidiController::midi_event_handler(double, std::vector<unsigned char> *message,
                                        void *userData) {
  if (message->size() < 3)
    return;
  // The high nibble is the message type, the low one is the channel.
  const int type = message->at(0) & 0xF0;
  const bool noteOn = type == 0x90;
  const bool noteOff = type == 0x80;
  if (!noteOn && !noteOff)
    return;

  // A note on with zero velocity also means the key was released.
  const bool pressed = noteOn && message->at(2) != 0;
  emit static_cast<MidiController *>(userData)->midiEvent(
      MidiMessage(Note::getNote(message->at(1)), pressed));
}

std::vector<std::string> MidiController::getDevices() {
  std::vector<std::string> ret;
  if (!rtmidiin)
    return ret;
  try {
    const unsigned int count = rtmidiin->getPortCount();
    for (unsigned int i = 0; i < count; i++)
      ret.push_back(rtmidiin->getPortName(i));
  } catch (const RtMidiError &e) {
    std::cerr << "Could not list MIDI devices: " << e.getMessage() << std::endl;
  }
  return ret;
}
