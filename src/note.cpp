#include "note.h"
#include <cctype>
#include <cstdlib>
#include <string>
Note::Note(Pitch p, int o, Accidental accidental) {
  this->octave = o;
  this->pitch = p;
  this->accidental = accidental;
}
bool Note::operator==(const Note &other) const {
  return this->octave == other.octave && this->pitch == other.pitch &&
         this->accidental == other.accidental;
}
int Note::midiId() const {
  static const int semitones[] = {0, 2, 4, 5, 7, 9, 11};
  int id = (octave + 1) * 12 + semitones[pitch];
  if (accidental == SHARP)
    id++;
  if (accidental == FLAT)
    id--;
  return id;
}
Note Note::getNote(int midiId) {

  Note note;
  note.octave = midiId / 12 - 1;
  std::string lookup = "cCdDefFgGaAb";
  std::string pitchLookup = "CDEFGAB";
  char p = lookup[midiId % 12];
  note.pitch = (Pitch)(pitchLookup.find(std::toupper(p)));
  note.accidental =
      (int)(lookup[midiId % 12]) < 97 ? Accidental::SHARP : Accidental::NORMAL;
  return note;
}
Note Note::getRandom() {

  return Note((Pitch)(rand() % 7), 4, Accidental::NORMAL);
}
QString Note::name() const {
  QString ret;
  switch (pitch) {

  case C:
    ret += "C";
    break;
  case D:
    ret += "D";
    break;
  case E:
    ret += "E";
    break;
  case F:
    ret += "F";
    break;
  case G:
    ret += "G";
    break;
  case A:
    ret += "A";
    break;
  case B:
    ret += "B";
    break;
  }
  switch (accidental) {
  case FLAT:
    ret += "b";
    break;
  case SHARP:
    ret += "#";
    break;
  case NORMAL:
  default:
    break;
  }
  return ret;
}
QString Note::getStr() const { return name() + QString::number(octave); }
