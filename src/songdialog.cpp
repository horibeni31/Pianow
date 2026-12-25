#include "src/songdialog.h"
#include "src/midicontroller.h"
#include "src/settings.h"
#include "src/theme.h"
#include "ui_songdialog.h"
#include <QShortcut>
#include <QSignalBlocker>

namespace {
const int SPEEDS[] = {25, 50, 75, 100, 125, 150};
const int SLIDER_STEPS = 10; // per second

QString timeText(double seconds) {
  const int whole = qMax(0, int(seconds));
  return QString("%1:%2").arg(whole / 60).arg(whole % 60, 2, 10, QChar('0'));
}
} // namespace

SongDialog::SongDialog(const Song &song, const QString &title, QWidget *parent)
    : QDialog(parent), _ui(new Ui::SongDialog()),
      _player(song, Settings::getInstance()->songOptions()) {
  _ui->setupUi(this);
  setWindowFlag(Qt::WindowMaximizeButtonHint);
  setWindowTitle(tr("%1 – Pianow").arg(title));
  _ui->lblSong->setText(title);

  const SongOptions options = _player.options();
  for (int speed : SPEEDS)
    _ui->cmbSpeed->addItem(tr("%1% speed").arg(speed), speed);
  _ui->cmbSpeed->setCurrentIndex(
      qMax(0, _ui->cmbSpeed->findData(options.speed)));
  _ui->cmbHands->setCurrentIndex(options.hands);
  _ui->chkWait->setChecked(options.wait);
  _ui->chkPlayRest->setChecked(options.playRest);
  _ui->slider->setMaximum(int(song.duration * SLIDER_STEPS));

  const auto changed =
      static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged);
  connect(_ui->cmbSpeed, changed, this, &SongDialog::onOptionsChanged);
  connect(_ui->cmbHands, changed, this, &SongDialog::onOptionsChanged);
  _ui->cmbView->setCurrentIndex(int(Settings::getInstance()->songView()));
  connect(_ui->cmbView, changed, this, &SongDialog::onViewChanged);
  connect(_ui->sheet, &SheetWidget::seekRequested, this, &SongDialog::seek);
  connect(_ui->chkWait, &QCheckBox::toggled, this,
          &SongDialog::onOptionsChanged);
  connect(_ui->chkPlayRest, &QCheckBox::toggled, this,
          &SongDialog::onOptionsChanged);
  connect(new QShortcut(Qt::Key_Space, this), &QShortcut::activated, this,
          &SongDialog::on_btnPlay_clicked);

  MidiController *midi = MidiController::GetInstance();
  connect(midi, &MidiController::midiEvent, this, &SongDialog::onMidiEvent);
  connect(midi, &MidiController::connectionChanged, this,
          &SongDialog::onConnectionChanged);

  _timer.setTimerType(Qt::PreciseTimer);
  _timer.setInterval(16);
  connect(&_timer, &QTimer::timeout, this, &SongDialog::onTick);

  _ui->fallingNotes->setPlayer(&_player);
  _ui->fallingNotes->setShowNames(
      Settings::getInstance()->practiceOptions().showNames);
  _ui->sheet->setPlayer(&_player);
  onViewChanged();
  onOptionsChanged();
}

SongDialog::~SongDialog() {
  silence();
  delete _ui;
}

void SongDialog::setPlaying(bool playing) {
  if (playing) {
    _sinceTick.start();
    _timer.start();
  } else {
    _timer.stop();
    silence();
  }
  _ui->btnPlay->setText(playing ? tr("Pause") : tr("Play"));
  showState();
}

void SongDialog::silence() {
  for (int id : _sounding)
    MidiController::GetInstance()->Send(id, 0);
  _sounding.clear();
  setPedal(0);
}

void SongDialog::setPedal(int value) {
  if (value == _pedal)
    return;
  MidiController::GetInstance()->SendPedal(value);
  _pedal = value;
}

void SongDialog::on_btnPlay_clicked() {
  if (_player.finished())
    _player.restart();
  setPlaying(!_timer.isActive());
}

void SongDialog::on_btnRestart_clicked() {
  silence();
  _player.restart();
  showState();
}

void SongDialog::on_slider_valueChanged(int value) {
  // Only when moved by the user, see showState().
  seek(double(value) / SLIDER_STEPS);
}

void SongDialog::seek(double time) {
  silence();
  _player.seek(time);
  showState();
}

void SongDialog::onViewChanged() {
  const SongView view = SongView(_ui->cmbView->currentIndex());
  Settings::getInstance()->setSongView(view);
  _ui->fallingNotes->setVisible(view != SongView::SHEET);
  _ui->sheet->setVisible(view != SongView::FALLING_NOTES);
  _ui->sheet->setSingleLine(view == SongView::BOTH);
}

void SongDialog::onOptionsChanged() {
  SongOptions options;
  options.hands = SongOptions::Hands(_ui->cmbHands->currentIndex());
  options.speed = _ui->cmbSpeed->currentData().toInt();
  options.wait = _ui->chkWait->isChecked();
  options.playRest = _ui->chkPlayRest->isChecked();
  silence();
  _player.setOptions(options);
  Settings::getInstance()->setSongOptions(options);
  if (options.hands == SongOptions::NONE)
    _ui->keyboard->clearGoal();
  else
    _ui->keyboard->setGoal({}); // right keys are accepted one by one
  showState();
}

void SongDialog::onTick() {
  // In nanoseconds: rounding every tick to milliseconds would add up. A long
  // pause means the program was stuck, don't jump ahead.
  const double seconds = qMin(0.25, _sinceTick.nsecsElapsed() / 1e9);
  _sinceTick.start();
  const bool playRest = _player.options().playRest;
  // It may have to go down again after a pause or a jump.
  if (playRest)
    setPedal(_player.pedal());
  for (const SongPlayer::Event &event : _player.advance(seconds)) {
    if (!playRest)
      break;
    if (event.type == SongPlayer::Event::PEDAL) {
      setPedal(event.value);
      continue;
    }
    MidiController::GetInstance()->Send(event.midiId, event.value);
    if (event.value > 0)
      _sounding.insert(event.midiId);
    else
      _sounding.erase(event.midiId);
  }
  if (_player.finished())
    setPlaying(false);
  else
    showState();
}

void SongDialog::onMidiEvent(const MidiMessage &message) {
  if (!message.pressed)
    return;
  const int id = message.note.midiId();
  // While paused, any key is fine.
  if (!_timer.isActive() || _player.press(id) != SongPlayer::WRONG)
    _ui->keyboard->acceptKey(id);
  showState();
}

void SongDialog::onConnectionChanged() {
  _sounding.clear();
  _pedal = 0;
  showState();
}

void SongDialog::showState() {
  std::map<int, QColor> hints;
  for (size_t i : _player.current()) {
    const SongNote &note = _player.song().notes[i];
    hints[note.midiId] =
        note.hand == Hand::RIGHT ? Theme::RIGHT_HAND : Theme::LEFT_HAND;
  }
  _ui->keyboard->setHints(hints);
  _ui->fallingNotes->update();
  _ui->sheet->follow();
  _ui->lblPassed->setText(QString::number(_player.hits()));
  _ui->lblError->setText(QString::number(_player.mistakes()));
  {
    const QSignalBlocker blocker(_ui->slider);
    _ui->slider->setValue(int(_player.position() * SLIDER_STEPS));
  }

  const SongOptions &options = _player.options();
  MidiController *midi = MidiController::GetInstance();
  QString hint = tr("%1 of %2").arg(
      timeText(qMin(_player.position(), _player.song().duration)),
      timeText(_player.song().duration));
  if (_player.finished())
    hint = tr("Finished");
  else if (midi->connectedDevice().empty())
    hint += tr(", no piano connected");
  else if (options.hands != SongOptions::BOTH && options.playRest &&
           !midi->CanSend())
    hint += tr(", this device can't play the other notes");
  _ui->lblHint->setText(hint);
}
