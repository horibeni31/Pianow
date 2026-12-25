#ifndef PRACTICE_DIALOG_H
#define PRACTICE_DIALOG_H
#include "src/exercise.h"
#include "src/midimessage.h"
#include <QDialog>
#include <QElapsedTimer>
#include <set>

namespace Ui {
class PracticeDialog;
}

// Shows an exercise and waits until it's played correctly, step by step.
class PracticeDialog : public QDialog {
  Q_OBJECT
public:
  PracticeDialog(PracticeMode mode, QWidget *parent = nullptr);
  ~PracticeDialog();

private slots:
  void onMidiEvent(const MidiMessage &message);
  void onConnectionChanged();

private:
  const Step &step() const { return _exercise[_current]; }
  void nextExercise();
  void startStep(size_t index);
  void stepPlayed();
  void wrongKeyPressed(int midiId);
  void showName(bool visible);

  Ui::PracticeDialog *_ui;
  const PracticeMode _mode;
  const PracticeOptions _options;

  Exercise _exercise;
  size_t _current = 0;
  std::set<int> _held;
  // The whole exercise has been played. The next one is shown once the keys of
  // the last step are released.
  bool _finished = false;
  bool _stepMissed = false;
  // A wrong key was already counted since all keys were last up. A wrong chord
  // is one mistake, not one per key.
  bool _chordMissed = false;
  QElapsedTimer _stepTime;
  int _errors = 0;
  int _successes = 0;
};

#endif
