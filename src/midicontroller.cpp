#include "src/midicontroller.h"
#include "src/deviceselection.h"
#include <iostream>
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
  try {
    rtmidiout.reset(new RtMidiOut());
  } catch (const RtMidiError &e) {
    std::cerr << "MIDI output is unavailable: " << e.getMessage() << std::endl;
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
  openOutput(name);
  emit connectionChanged();
  return true;
}

void MidiController::openOutput(const std::string &name) {
  // A loopback would return our own notes as if they were played.
  if (!rtmidiout || isLoopback(name))
    return;
  try {
    std::vector<std::string> outputs;
    const unsigned int count = rtmidiout->getPortCount();
    for (unsigned int i = 0; i < count; i++)
      outputs.push_back(rtmidiout->getPortName(i));
    const int index = findDevice(outputs, name);
    if (index >= 0)
      rtmidiout->openPort(index);
  } catch (const RtMidiError &e) {
    std::cerr << "Could not open the output of " << name << ": "
              << e.getMessage() << std::endl;
  }
}

void MidiController::Send(int midiId, int velocity) {
  sendMessage(velocity > 0 ? 0x90 : 0x80, midiId, velocity);
}

void MidiController::SendPedal(int value) { sendMessage(0xB0, 64, value); }

void MidiController::sendMessage(int status, int first, int second) {
  if (!CanSend())
    return;
  const std::vector<unsigned char> message = {
      (unsigned char)status, (unsigned char)first, (unsigned char)second};
  try {
    rtmidiout->sendMessage(&message);
  } catch (const RtMidiError &e) {
    std::cerr << "Could not send to the piano: " << e.getMessage() << std::endl;
  }
}

bool MidiController::Connect(const std::string &device) {
  const std::vector<std::string> devices = getDevices();
  const int index = findDevice(devices, device);
  return index >= 0 && openPort(index, devices[index]);
}

void MidiController::Refresh(const std::string &preferred) {
  const std::vector<std::string> devices = getDevices();
  // Without a change there is nothing new to try: a device that is in use by
  // another program would only fail again.
  if (devices == _knownDevices)
    return;
  _knownDevices = devices;

  const std::string device =
      chooseDevice(devices, preferred, _connectedDevice);
  if (device == _connectedDevice)
    return;
  if (device.empty())
    Disconnect();
  else
    Connect(device);
}

void MidiController::Disconnect() {
  if (rtmidiin && rtmidiin->isPortOpen())
    rtmidiin->closePort();
  if (rtmidiout && rtmidiout->isPortOpen())
    rtmidiout->closePort();
  if (_connectedDevice.empty())
    return;
  _connectedDevice.clear();
  emit connectionChanged();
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
