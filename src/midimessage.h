#ifndef MIDI_MESSAGE_H
#define MIDI_MESSAGE_H

#include "src/note.h"
#include <QMetaType>

struct MidiMessage {
  Note note;
  bool pressed = false;
  MidiMessage(Note n, bool pressed);
  MidiMessage();
};
Q_DECLARE_METATYPE(MidiMessage)

#endif
