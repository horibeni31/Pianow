#ifndef NOTE_IDENTIFICATION_H
#define NOTE_IDENTIFICATION_H
#include "src/midimessage.h"
#include "src/note.h"
#include <QDialog>

namespace Ui {
class NoteIdentification;
}

class NoteIdentification : public QDialog {
  Q_OBJECT
public:
  NoteIdentification(QWidget *parent = nullptr);
  ~NoteIdentification();

private slots:
  void onMidiEvent(const MidiMessage &message);

private:
  void setGoal(const Note &goal);

  Ui::NoteIdentification *_ui;
  Note _goal;
  // The goal has been played and its key is still down. The next goal is shown
  // once it's released.
  bool _goalPlayed = false;
  int _errors = 0;
  int _successes = 0;
};

#endif
