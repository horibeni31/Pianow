#include "src/midimessage.h"

MidiMessage::MidiMessage(Note n, bool pressed) : note(n), pressed(pressed) {}

MidiMessage::MidiMessage() {}
