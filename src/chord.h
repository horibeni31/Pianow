#ifndef CHORD_H
#define CHORD_H

#include "src/note.h"
#include <QString>
#include <set>
#include <vector>

// A chord in root position.
class Chord {
public:
  Chord() {} // C major

  // Names the chord formed by the given keys, such as "Am7" or "C/E" for an
  // inversion. Returns an empty string if they don't form a known chord.
  static QString identify(const std::set<int> &midiIds);
  // A major or minor triad on a white key, starting between C4 and B4.
  static Chord getRandom();

  // From the root upwards, spelled as written: C minor has an Eb, not a D#.
  std::vector<Note> notes() const;
  std::set<int> midiIds() const;
  QString getStr() const;

private:
  Chord(const Note &root, int quality) : _root(root), _quality(quality) {}

  Note _root;
  int _quality = 0; // index in the table of qualities
};

#endif
