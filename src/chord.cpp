#include "src/chord.h"
#include <cstdlib>

namespace {
struct Interval {
  int degree; // letters above the root
  int semitones;
};
struct Quality {
  const char *suffix;
  std::vector<Interval> intervals;
};

// getRandom() relies on major and minor being the first two.
const std::vector<Quality> QUALITIES = {
    {"", {{0, 0}, {2, 4}, {4, 7}}},
    {"m", {{0, 0}, {2, 3}, {4, 7}}},
    {"dim", {{0, 0}, {2, 3}, {4, 6}}},
    {"aug", {{0, 0}, {2, 4}, {4, 8}}},
    {"sus2", {{0, 0}, {1, 2}, {4, 7}}},
    {"sus4", {{0, 0}, {3, 5}, {4, 7}}},
    {"7", {{0, 0}, {2, 4}, {4, 7}, {6, 10}}},
    {"maj7", {{0, 0}, {2, 4}, {4, 7}, {6, 11}}},
    {"m7", {{0, 0}, {2, 3}, {4, 7}, {6, 10}}},
    {"m(maj7)", {{0, 0}, {2, 3}, {4, 7}, {6, 11}}},
    {"dim7", {{0, 0}, {2, 3}, {4, 6}, {6, 9}}},
    {"m7b5", {{0, 0}, {2, 3}, {4, 6}, {6, 10}}},
};

Note above(const Note &root, const Interval &interval) {
  const int id = root.midiId() + interval.semitones;
  const int letter = root.pitch + interval.degree;
  Note note(Pitch(letter % 7), root.octave + letter / 7, NORMAL);
  switch (id - note.midiId()) {
  case 0:
    return note;
  case 1:
    note.accidental = SHARP;
    return note;
  case -1:
    note.accidental = FLAT;
    return note;
  default: // would need a double accidental
    return Note::getNote(id);
  }
}

// The usual name of a chord's root: Eb rather than D#, but C#m and Db major.
Note spellRoot(int pitchClass, const Quality &quality) {
  const bool minor = quality.intervals[1].semitones == 3;
  Note root = Note::getNote(60 + pitchClass);
  const bool flat = pitchClass == 3 || pitchClass == 10 ||
                    (!minor && (pitchClass == 1 || pitchClass == 8));
  if (flat)
    root = Note(Pitch(root.pitch + 1), root.octave, FLAT);
  return root;
}
} // namespace

QString Chord::identify(const std::set<int> &midiIds) {
  std::set<int> pitchClasses;
  for (int id : midiIds)
    pitchClasses.insert(id % 12);
  if (pitchClasses.size() < 3)
    return QString();

  // Some chords share their notes (Csus2 and Gsus4), so the lowest key is the
  // first candidate for the root.
  const int bass = *midiIds.begin() % 12;
  std::vector<int> roots = {bass};
  for (int pitchClass : pitchClasses) {
    if (pitchClass != bass)
      roots.push_back(pitchClass);
  }

  for (int rootClass : roots) {
    for (size_t i = 0; i < QUALITIES.size(); i++) {
      std::set<int> expected;
      for (const Interval &interval : QUALITIES[i].intervals)
        expected.insert((rootClass + interval.semitones) % 12);
      if (expected != pitchClasses)
        continue;

      const Chord chord(spellRoot(rootClass, QUALITIES[i]), int(i));
      if (rootClass == bass)
        return chord.getStr();
      for (const Note &note : chord.notes()) {
        if (note.midiId() % 12 == bass)
          return chord.getStr() + "/" + note.name();
      }
    }
  }
  return QString();
}

Chord Chord::getRandom() { return Chord(Note::getRandom(), rand() % 2); }

std::vector<Note> Chord::notes() const {
  std::vector<Note> ret;
  for (const Interval &interval : QUALITIES[_quality].intervals)
    ret.push_back(above(_root, interval));
  return ret;
}

std::set<int> Chord::midiIds() const {
  std::set<int> ret;
  for (const Note &note : notes())
    ret.insert(note.midiId());
  return ret;
}

QString Chord::getStr() const {
  return _root.name() + QUALITIES[_quality].suffix;
}
