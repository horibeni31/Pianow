#include "src/chord.h"
#include <algorithm>

namespace {
struct Interval {
  int degree; // letters above the root
  int semitones;
};
struct Quality {
  const char *suffix;
  std::vector<Interval> intervals;
};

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

      const Note root = spellRoot(rootClass, QUALITIES[i]);
      const std::vector<Interval> &intervals = QUALITIES[i].intervals;
      for (size_t j = 0; j < intervals.size(); j++) {
        if ((rootClass + intervals[j].semitones) % 12 == bass)
          return Chord(root, int(i), int(j)).getStr();
      }
    }
  }
  return QString();
}

std::vector<Chord> Chord::all(Level level, const Key &key, bool chromatic,
                              int lowestStep) {
  // Diminished, half-diminished and the like are only asked where they occur
  // naturally in the key.
  const std::set<QString> common = {"", "m", "7", "maj7", "m7"};
  const std::set<QString> natural = {"", "m", "dim", "7", "maj7", "m7", "m7b5"};

  std::vector<Chord> ret;
  for (size_t quality = 0; quality < QUALITIES.size(); quality++) {
    const QString suffix = QUALITIES[quality].suffix;
    const int size = int(QUALITIES[quality].intervals.size());
    if (!natural.count(suffix) || (size > 3 && level < SEVENTHS))
      continue;
    for (int inversion = 0; inversion < (level < INVERSIONS ? 1 : size);
         inversion++) {
      const int bassDegree = QUALITIES[quality].intervals[inversion].degree;
      for (int step = lowestStep; step < lowestStep + 7; step++) {
        const Chord chord(key.noteAt(step - bassDegree), int(quality),
                          inversion);
        const std::vector<Note> notes = chord.notes();
        const bool inKey =
            std::all_of(notes.begin(), notes.end(),
                        [&](const Note &n) { return key.contains(n); });
        if (inKey || (chromatic && common.count(suffix) &&
                      !chord.needsDoubleAccidental()))
          ret.push_back(chord);
      }
    }
  }
  return ret;
}

std::vector<Note> Chord::notes() const {
  std::vector<Note> ret;
  for (const Interval &interval : QUALITIES[_quality].intervals)
    ret.push_back(above(_root, interval));
  for (int i = 0; i < _inversion; i++)
    ret[i].octave++;
  std::rotate(ret.begin(), ret.begin() + _inversion, ret.end());
  return ret;
}

bool Chord::needsDoubleAccidental() const {
  // above() falls back to another letter for those.
  for (const Interval &interval : QUALITIES[_quality].intervals) {
    if (above(_root, interval).step() != _root.step() + interval.degree)
      return true;
  }
  return false;
}

QString Chord::getStr() const {
  const QString name = _root.name() + QUALITIES[_quality].suffix;
  return _inversion ? name + "/" + notes().front().name() : name;
}
