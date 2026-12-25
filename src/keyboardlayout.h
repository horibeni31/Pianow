#ifndef KEYBOARD_LAYOUT_H
#define KEYBOARD_LAYOUT_H
#include "src/note.h"

// An 88 key piano.
const int FIRST_KEY = 21; // A0
const int LAST_KEY = 108; // C8
const int WHITE_KEYS = 52;

inline bool isBlackKey(int midiId) {
  return Note::getNote(midiId).accidental == SHARP;
}

struct KeySpan {
  double x;
  double width;
};

// Where a key is on a keyboard of the given width.
inline KeySpan keySpan(int midiId, double keyboardWidth) {
  const double white = keyboardWidth / WHITE_KEYS;
  const double x =
      (Note::getNote(midiId).step() - Note::getNote(FIRST_KEY).step()) * white;
  if (isBlackKey(midiId))
    return {x + white * 0.7, white * 0.6};
  return {x, white};
}

#endif
