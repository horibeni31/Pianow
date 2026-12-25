#ifndef NOTE_H
#define NOTE_H
#include <QString>
enum Accidental { FLAT, SHARP, NORMAL };
enum Pitch {

  C,
  D,
  E,
  F,
  G,
  A,
  B
};
struct Note {
  Pitch pitch = C;
  int octave = 4;
  Accidental accidental = NORMAL;
  Note(Pitch p, int o, Accidental accidental);
  Note() {}

  // Without the octave, such as "C#".
  QString name() const;
  // With the octave, such as "C#4".
  QString getStr() const;
  bool operator==(const Note &other) const;
  int midiId() const;
  // Position on the staff: the number of white keys above C0.
  int step() const { return octave * 7 + pitch; }
  static Note getNote(int midiId);
};

#endif