#ifndef CHORD_IDENTIFICATION_H
#define CHORD_IDENTIFICATION_H
#include "src/chord.h"
#include "src/midimessage.h"
#include <QDialog>
#include <set>

namespace Ui {
class NoteIdentification;
}

// Chord practice. Has the same layout as NoteIdentification.
class ChordIdentification : public QDialog {
  Q_OBJECT
public:
  ChordIdentification(QWidget *parent = nullptr);
  ~ChordIdentification();

private slots:
  void onMidiEvent(const MidiMessage &message);

private:
  void setGoal(const Chord &goal);
  void nextGoal();
  void showMistake(const Note &played);

  Ui::NoteIdentification *_ui;
  Chord _goal;
  std::set<int> _held;
  // The goal has been played. The next one is shown once all keys are released.
  bool _goalPlayed = false;
  // A wrong key was already counted in this attempt, which lasts until all keys
  // are released. A wrong chord is one mistake, not one per key.
  bool _missed = false;
  int _errors = 0;
  int _successes = 0;
};

#endif
