#ifndef MIDI_INPUT_H
#define MIDI_INPUT_H
#include "src/midimessage.h"
#include <QObject>
#include <RtMidi.h>
#include <memory>
#include <string>
#include <vector>

class MidiController : public QObject {
  Q_OBJECT
public:
  static MidiController *GetInstance();

  // Opens the input port with the given name. Returns false if there is no such
  // port or it could not be opened.
  bool Connect(const std::string &device);
  // Follows devices being plugged in and out: opens the best one if the list
  // of devices has changed. Call it regularly.
  void Refresh(const std::string &preferred);
  void Disconnect();

  // Plays a key on the connected device, or releases it if velocity is 0. Does
  // nothing if the device has no input.
  void Send(int midiId, int velocity);
  // The sustain pedal: 0 is up, 127 is fully down.
  void SendPedal(int value);
  bool CanSend() const { return rtmidiout && rtmidiout->isPortOpen(); }

  std::vector<std::string> getDevices();
  // Name of the open port, empty when not connected.
  const std::string &connectedDevice() const { return _connectedDevice; }

signals:
  // Emitted from RtMidi's thread, so receivers get it through a queued
  // connection.
  void midiEvent(const MidiMessage &message);
  // Another device was opened, or the current one closed. Keys held on it won't
  // report their release.
  void connectionChanged();

private:
  MidiController();
  bool openPort(unsigned int port, const std::string &name);
  void sendMessage(int status, int first, int second);
  void openOutput(const std::string &name);
  static void midi_event_handler(double deltatime,
                                 std::vector<unsigned char> *message,
                                 void *userData);

  std::unique_ptr<RtMidiIn> rtmidiin; // null if MIDI is unavailable
  std::unique_ptr<RtMidiOut> rtmidiout; // null if MIDI is unavailable
  std::string _connectedDevice;
  std::vector<std::string> _knownDevices;
};
#endif
