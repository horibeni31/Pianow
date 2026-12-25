#ifndef SCORE_H
#define SCORE_H
#include "src/key.h"
#include "src/song.h"
#include <vector>

// Written notes work in units, 24 to a quarter note. That fits both 32nds and
// triplets.
const int QUARTER = 24;

struct ScoreHead {
  Note note;
  bool accidental; // whether to write it
  size_t songNote; // index in Song::notes
};

// A chord, a single note, or a rest if there are no heads.
struct ScoreEvent {
  int start;  // in units from the start of the bar
  int length; // in units
  int value;  // 1 for a whole note, 4 for a quarter and so on
  bool dotted = false;
  int tuplet = 0; // 3 or 6 when in a triplet or sextuplet
  bool tied = false; // to the next event
  bool wholeBar = false; // a rest in the middle of an empty bar
  std::vector<ScoreHead> heads; // from the lowest
};

struct ScoreStaff {
  std::vector<ScoreEvent> events;
  // Written this many octaves lower than played (8va), or higher if negative.
  int octaves = 0;
};

struct ScoreBar {
  double beat; // where it starts, see Song::beatAt()
  int length;  // in units
  int beats;
  int unit;
  int beam; // notes are beamed together within this many units
  bool showMeter;
  ScoreStaff right;
  ScoreStaff left;
};

// Sheet music for a song: the right hand on the treble staff, the left hand on
// the bass staff. Performances are never exact, so the rhythm is rounded to
// what was most likely meant, and each hand is written as one voice.
struct Score {
  Key key;
  std::vector<ScoreBar> bars;

  explicit Score(const Song &song);
};

#endif
