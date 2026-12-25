#ifndef EXERCISE_H
#define EXERCISE_H
#include "src/chord.h"
#include "src/key.h"
#include "src/note.h"
#include "src/practicestats.h"
#include <QString>
#include <set>
#include <vector>

enum class PracticeMode { NOTES, CHORDS, MELODIES, SCALES };

struct PracticeOptions {
  enum Staff { TREBLE, BASS, BOTH };

  Staff staff = TREBLE;
  bool wideRange = false; // ledger lines too, from C2 to C6
  bool chromatic = false; // sharps and flats outside the key
  bool showNames = true;
  int fifths = 0; // see Key
  Chord::Level chordLevel = Chord::TRIADS;
};

// Notes to play together.
struct Step {
  std::vector<Note> notes;
  QString name; // shown as the answer
  QString id;   // in PracticeStats

  std::set<int> midiIds() const;
};

// Steps to play one after another.
typedef std::vector<Step> Exercise;

// The notes that can be asked, from the lowest upwards.
std::vector<Note> notePool(const PracticeOptions &options);

// Picks at random, preferring what the player has trouble with. The result
// always differs from the previous exercise.
Exercise makeExercise(PracticeMode mode, const PracticeOptions &options,
                      const PracticeStats &stats,
                      const Exercise &previous = Exercise());

#endif
