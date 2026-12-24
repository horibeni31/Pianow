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
  // Opens the most likely piano: the first port that isn't a system loopback,
  // or the first port of any kind.
  bool ConnectDefault();
  void Disconnect();

  std::vector<std::string> getDevices();
  // Name of the open port, empty when not connected.
  const std::string &connectedDevice() const { return _connectedDevice; }

signals:
  // Emitted from RtMidi's thread, so receivers get it through a queued
  // connection.
  void midiEvent(const MidiMessage &message);

private:
  MidiController();
  bool openPort(unsigned int port, const std::string &name);
  static void midi_event_handler(double deltatime,
                                 std::vector<unsigned char> *message,
                                 void *userData);

  std::unique_ptr<RtMidiIn> rtmidiin; // null if MIDI is unavailable
  std::string _connectedDevice;
};
#endif
