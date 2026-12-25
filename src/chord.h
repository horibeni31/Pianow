#ifndef CHORD_H
#define CHORD_H

#include "src/key.h"
#include "src/note.h"
#include <QString>
#include <set>
#include <vector>

class Chord {
public:
  enum Level { TRIADS, INVERSIONS, SEVENTHS };

  // Names the chord formed by the given keys, such as "Am7" or "C/E" for an
  // inversion. Returns an empty string if they don't form a known chord.
  static QString identify(const std::set<int> &midiIds);

  // The chords to practice in a key, with their lowest note in the seven steps
  // from lowestStep. Each level includes the previous ones. Without chromatic,
  // they only have notes of the key.
  static std::vector<Chord> all(Level level, const Key &key, bool chromatic,
                                int lowestStep);

  // From the lowest upwards, spelled as written: C minor has an Eb, not a D#.
  std::vector<Note> notes() const;
  QString getStr() const;

private:
  Chord(const Note &root, int quality, int inversion)
      : _root(root), _quality(quality), _inversion(inversion) {}
  bool needsDoubleAccidental() const;

  Note _root;
  int _quality;   // index in the table of qualities
  int _inversion; // index of the lowest note
};

#endif
