#include "src/chordidentification.h"
#include "src/midicontroller.h"
#include "ui_noteidentification.h"

ChordIdentification::ChordIdentification(QWidget *parent)
    : QDialog(parent), _ui(new Ui::NoteIdentification()) {
  _ui->setupUi(this);
  setWindowTitle(tr("Chord practice – Pianow"));
  _ui->lblHint->setText(tr("Play this chord"));
  connect(MidiController::GetInstance(), &MidiController::midiEvent, this,
          &ChordIdentification::onMidiEvent);
  setGoal(Chord::getRandom());
}
ChordIdentification::~ChordIdentification() { delete _ui; }

void ChordIdentification::setGoal(const Chord &goal) {
  _goal = goal;
  _goalPlayed = false;
  _missed = false;
  _ui->lblGoal->setText(_goal.getStr());
  for (const Note &note : _goal.notes())
    _ui->staff->AddNote(note, true);
  _ui->keyboard->setGoal(_goal.midiIds());
}

void ChordIdentification::nextGoal() {
  for (const Note &note : _goal.notes())
    _ui->staff->RemoveNote(note, true);
  // Never ask for the same chord twice in a row.
  Chord next = Chord::getRandom();
  while (next.getStr() == _goal.getStr())
    next = Chord::getRandom();
  setGoal(next);
}

void ChordIdentification::showMistake(const Note &played) {
  const QString chord = Chord::identify(_held);
  if (chord == _goal.getStr())
    _ui->lblHint->setText(tr("Right chord, but not in the position shown"));
  else if (!chord.isEmpty())
    _ui->lblHint->setText(tr("That was %1, try again").arg(chord));
  else if (!_goal.midiIds().count(played.midiId()))
    _ui->lblHint->setText(
        tr("%1 isn't one of the notes, try again").arg(played.getStr()));
}

void ChordIdentification::onMidiEvent(const MidiMessage &message) {
  const int id = message.note.midiId();
  if (message.pressed)
    _held.insert(id);
  else
    _held.erase(id);

  if (_goalPlayed) {
    if (_held.empty())
      nextGoal();
    return;
  }

  if (_held == _goal.midiIds()) {
    _goalPlayed = true;
    _successes++;
    _ui->lblPassed->setText(QString::number(_successes));
    _ui->lblHint->setText(tr("Correct"));
    return;
  }
  if (_held.empty())
    _missed = false;
  if (!message.pressed)
    return;

  if (!_missed && !_goal.midiIds().count(id)) {
    _missed = true;
    _errors++;
    _ui->lblError->setText(QString::number(_errors));
  }
  if (_missed)
    showMistake(message.note);
}
