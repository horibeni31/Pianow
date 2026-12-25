#ifndef SONG_H
#define SONG_H
#include <QByteArray>
#include <QString>
#include <vector>

enum class Hand { LEFT, RIGHT };

struct SongNote {
  int midiId;
  double start; // in seconds
  double end;
  int velocity;
  Hand hand;
};

// The sustain pedal from this time on: 0 is up, 127 is fully down.
struct PedalChange {
  double time; // in seconds
  int value;
};

struct Bar {
  double time; // in seconds
  // The meter, such as 3/4
  int beats;
  int unit;
};

// The speed from this time on.
struct Tempo {
  double time; // in seconds
  double beat; // in quarter notes
  double secondsPerBeat;
};

// The contents of a MIDI file that matter for a piano player.
struct Song {
  std::vector<SongNote> notes; // by start time
  std::vector<PedalChange> pedal; // by time
  std::vector<Bar> bars;          // by time
  std::vector<Tempo> tempos;      // by time
  int fifths = 0; // the key as written in the file, see Key. 0 if unknown
  double duration = 0;

  // Reads a standard MIDI file. Without any playable notes the result is empty
  // and error tells why.
  static Song parse(const QByteArray &data, QString *error);
  static Song load(const QString &path, QString *error);

  // Converts between seconds and quarter notes. Two per second if the tempo
  // isn't known.
  double beatAt(double time) const;
  double timeAt(double beat) const;
};

#endif
