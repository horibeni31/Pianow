#ifndef KEY_H
#define KEY_H
#include "src/note.h"
#include <QString>
#include <vector>

// A major key and its signature.
class Key {
public:
  static const int MIN_FIFTHS = -6; // Gb major
  static const int MAX_FIFTHS = 6;  // F# major

  // The number of sharps in the signature, or of flats when negative.
  explicit Key(int fifths = 0);

  int fifths() const { return _fifths; }
  QString name() const; // of the tonic, such as "Bb"
  Pitch tonic() const;
  Accidental accidental(Pitch pitch) const;
  bool contains(const Note &note) const;

  // The note of this key at a position on the staff.
  Note noteAt(int step) const;
  // Spells a piano key the way this key would write it.
  Note spell(int midiId) const;
  // The letters in the signature, in the order they are written.
  std::vector<Pitch> signature() const;

private:
  int _fifths;
};

#endif
