#ifndef SONG_PLAYER_H
#define SONG_PLAYER_H
#include "src/song.h"
#include <vector>

struct SongOptions {
  enum Hands { BOTH, RIGHT, LEFT, NONE };

  Hands hands = BOTH; // the ones to practice
  int speed = 100;    // percent
  bool wait = true;   // stop until the right keys are played
  bool playRest = true; // send the other notes and the pedal to the piano
};

// Moves through a song and compares it with what is played. Knows nothing
// about real time or MIDI devices, so it can be tested.
class SongPlayer {
public:
  enum State {
    PENDING,
    HIT,
    MISSED,
    SKIPPED // jumped over
  };
  enum Result { RIGHT, WRONG, IGNORED };
  // Something the piano should do: a key of the hand that isn't practiced, or
  // the pedal.
  struct Event {
    enum Type { KEY, PEDAL };
    Type type;
    int midiId; // of a key
    int value;  // velocity or pedal position, 0 to release
  };

  SongPlayer(const Song &song, const SongOptions &options);

  const Song &song() const { return _song; }
  const SongOptions &options() const { return _options; }
  void setOptions(const SongOptions &options);

  // Lets time pass. Returns what the piano should play meanwhile.
  std::vector<Event> advance(double seconds);
  Result press(int midiId);
  void seek(double position);
  void restart();

  // In seconds of the song. Negative before the first note.
  double position() const { return _position; }
  bool finished() const;

  State state(size_t note) const { return _states[note]; }
  bool isPracticed(const SongNote &note) const;
  // Where the piano's pedal should be now. Always up when both hands are
  // practiced, it's the player's own then.
  int pedal() const;
  // Notes whose keys should be down now: still to be played, or played by the
  // piano.
  std::vector<size_t> current() const;

  int hits() const;
  // Notes that were not played in time, and wrong keys.
  int mistakes() const;

private:
  const Song _song;
  SongOptions _options;
  std::vector<State> _states;
  double _position;
  int _wrongKeys = 0;
};

#endif
