#include "src/noteidentification.h"
#include "src/midicontroller.h"
#include "ui_noteidentification.h"

NoteIdentification::NoteIdentification(QWidget *parent)
    : QDialog(parent), _ui(new Ui::NoteIdentification()) {
  _ui->setupUi(this);
  connect(MidiController::GetInstance(), &MidiController::midiEvent, this,
          &NoteIdentification::onMidiEvent);
  setGoal(Note::getRandom());
}
NoteIdentification::~NoteIdentification() { delete _ui; }

void NoteIdentification::setGoal(const Note &goal) {
  _goal = goal;
  _goalPlayed = false;
  _ui->lblGoal->setText(_goal.getStr());
  _ui->staff->AddNote(_goal, true);
  _ui->keyboard->setGoal({_goal.midiId()});
}

void NoteIdentification::onMidiEvent(const MidiMessage &message) {
  const bool isGoal = message.note == _goal;

  if (_goalPlayed) {
    if (isGoal && !message.pressed) {
      _ui->staff->RemoveNote(_goal, true);
      // Never ask for the same note twice in a row, it looks like nothing
      // happened.
      Note next = Note::getRandom();
      while (next == _goal)
        next = Note::getRandom();
      setGoal(next);
    }
    return;
  }
  if (!message.pressed)
    return;

  if (isGoal) {
    _goalPlayed = true;
    _successes++;
    _ui->lblPassed->setText(QString::number(_successes));
    _ui->lblHint->setText(tr("Correct"));
  } else {
    _errors++;
    _ui->lblError->setText(QString::number(_errors));
    _ui->lblHint->setText(tr("That was %1, try again").arg(message.note.getStr()));
  }
}
