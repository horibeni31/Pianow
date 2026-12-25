#include "src/practicedialog.h"
#include "src/midicontroller.h"
#include "src/settings.h"
#include "ui_practicedialog.h"

PracticeDialog::PracticeDialog(PracticeMode mode, QWidget *parent)
    : QDialog(parent), _ui(new Ui::PracticeDialog()), _mode(mode),
      _options(Settings::getInstance()->practiceOptions()) {
  _ui->setupUi(this);
  switch (_mode) {
  case PracticeMode::NOTES:
    setWindowTitle(tr("Note practice – Pianow"));
    _ui->lblHint->setText(tr("Play this note"));
    break;
  case PracticeMode::CHORDS:
    setWindowTitle(tr("Chord practice – Pianow"));
    _ui->lblHint->setText(tr("Play this chord"));
    break;
  case PracticeMode::MELODIES:
    setWindowTitle(tr("Melody practice – Pianow"));
    _ui->lblHint->setText(tr("Play the marked note"));
    break;
  case PracticeMode::SCALES:
    setWindowTitle(tr("Scale practice – Pianow"));
    _ui->lblHint->setText(
        tr("%1 major, play the marked note").arg(Key(_options.fifths).name()));
    break;
  }

  MidiController *midi = MidiController::GetInstance();
  connect(midi, &MidiController::midiEvent, this, &PracticeDialog::onMidiEvent);
  connect(midi, &MidiController::connectionChanged, this,
          &PracticeDialog::onConnectionChanged);
  _ui->staff->setKey(Key(_options.fifths));
  nextExercise();
}
PracticeDialog::~PracticeDialog() { delete _ui; }

void PracticeDialog::nextExercise() {
  _exercise = makeExercise(_mode, _options, *PracticeStats::getInstance(),
                           _exercise);
  _finished = false;
  std::vector<std::vector<Note>> columns;
  for (const Step &s : _exercise)
    columns.push_back(s.notes);
  _ui->staff->setNotes(columns);
  startStep(0);
}

void PracticeDialog::startStep(size_t index) {
  _current = index;
  _stepMissed = false;
  _chordMissed = false;
  _ui->staff->setCurrent(int(index));
  _ui->keyboard->setGoal(step().midiIds());
  showName(_options.showNames);
  _stepTime.start();
}

void PracticeDialog::showName(bool visible) {
  _ui->lblGoal->setText(visible ? step().name : QString("?"));
}

void PracticeDialog::stepPlayed() {
  PracticeStats::getInstance()->record(step().id, _stepMissed,
                                       _stepTime.elapsed());
  _successes++;
  _ui->lblPassed->setText(QString::number(_successes));
  _ui->lblHint->setText(tr("Correct"));

  if (_current + 1 == _exercise.size()) {
    _finished = true;
    showName(true);
    return;
  }
  // These keys may be held while the next note is played.
  for (int id : step().midiIds()) {
    _ui->staff->acceptKey(id);
    _ui->keyboard->acceptKey(id);
  }
  startStep(_current + 1);
}

void PracticeDialog::wrongKeyPressed(int midiId) {
  const bool isChord = step().notes.size() > 1;
  if (!isChord || !_chordMissed) {
    _errors++;
    _ui->lblError->setText(QString::number(_errors));
  }
  _stepMissed = true;
  _chordMissed = true;
  showName(true);

  const QString note = Key(_options.fifths).spell(midiId).getStr();
  _ui->lblHint->setText(
      isChord ? tr("%1 isn't one of the notes, try again").arg(note)
              : tr("That was %1, try again").arg(note));
}

void PracticeDialog::onMidiEvent(const MidiMessage &message) {
  const int id = message.note.midiId();
  if (message.pressed)
    _held.insert(id);
  else
    _held.erase(id);

  const std::set<int> goal = step().midiIds();
  if (_finished) {
    for (int key : goal) {
      if (_held.count(key))
        return;
    }
    nextExercise();
    return;
  }

  // Single notes may overlap with others, chords must be exact.
  const bool isChord = goal.size() > 1;
  if (isChord ? _held == goal : message.pressed && goal.count(id) > 0) {
    stepPlayed();
    return;
  }
  if (_held.empty())
    _chordMissed = false;
  if (!message.pressed)
    return;

  if (!goal.count(id))
    wrongKeyPressed(id);
  if (isChord && _chordMissed) {
    const QString played = Chord::identify(_held);
    if (played == step().name)
      _ui->lblHint->setText(tr("Right chord, but not in the position shown"));
    else if (!played.isEmpty())
      _ui->lblHint->setText(tr("That was %1, try again").arg(played));
  }
}

void PracticeDialog::onConnectionChanged() {
  // The keys that were held won't report their release anymore.
  _held.clear();
  _chordMissed = false;
  if (_finished)
    nextExercise();
}
