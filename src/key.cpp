#include "src/key.h"
#include <algorithm>

namespace {
const std::vector<Pitch> SHARPS = {F, C, G, D, A, E, B};
}

Key::Key(int fifths)
    : _fifths(std::max(int(MIN_FIFTHS), std::min(int(MAX_FIFTHS), fifths))) {}

QString Key::name() const { return noteAt(4 * 7 + tonic()).name(); }

Pitch Key::tonic() const {
  // Every fifth is four letters up. The offset keeps the value positive.
  return Pitch((_fifths * 4 + 28) % 7);
}

std::vector<Pitch> Key::signature() const {
  if (_fifths >= 0)
    return std::vector<Pitch>(SHARPS.begin(), SHARPS.begin() + _fifths);
  // Flats are written in the opposite order.
  return std::vector<Pitch>(SHARPS.rbegin(), SHARPS.rbegin() - _fifths);
}

Accidental Key::accidental(Pitch pitch) const {
  const std::vector<Pitch> altered = signature();
  if (std::find(altered.begin(), altered.end(), pitch) == altered.end())
    return NORMAL;
  return _fifths > 0 ? SHARP : FLAT;
}

bool Key::contains(const Note &note) const {
  return note.accidental == accidental(note.pitch);
}

Note Key::noteAt(int step) const {
  const Pitch pitch = Pitch(step % 7);
  return Note(pitch, step / 7, accidental(pitch));
}

Note Key::spell(int midiId) const {
  const Note plain = Note::getNote(midiId);
  // Cb and B# belong to the neighbouring octave, so look a step around.
  for (int step = std::max(0, plain.step() - 1); step <= plain.step() + 1;
       step++) {
    const Note note = noteAt(step);
    if (note.midiId() == midiId)
      return note;
  }
  if (plain.accidental == SHARP && _fifths < 0)
    return Note(Pitch(plain.pitch + 1), plain.octave, FLAT);
  return plain;
}
