#include "src/keyboardwidget.h"
#include "src/keyboardlayout.h"
#include "src/midicontroller.h"
#include "src/theme.h"
#include <QPainter>

namespace {
const int FELT_HEIGHT = 5;
} // namespace

KeyboardWidget::KeyboardWidget(QWidget *parent) : QWidget(parent) {
  connect(MidiController::GetInstance(), &MidiController::midiEvent, this,
          &KeyboardWidget::onMidiEvent);
  connect(MidiController::GetInstance(), &MidiController::connectionChanged,
          this, &KeyboardWidget::onConnectionChanged);
}

QSize KeyboardWidget::sizeHint() const { return QSize(WHITE_KEYS * 14, 96); }

void KeyboardWidget::setGoal(const std::set<int> &midiIds) {
  _goal = midiIds;
  _judging = true;
  update();
}

void KeyboardWidget::clearGoal() {
  _goal.clear();
  _judging = false;
  update();
}

void KeyboardWidget::setHints(const std::map<int, QColor> &colors) {
  _hints = colors;
  update();
}

void KeyboardWidget::acceptKey(int midiId) {
  _accepted.insert(midiId);
  update();
}

void KeyboardWidget::onConnectionChanged() {
  _pressed.clear();
  _accepted.clear();
  update();
}

void KeyboardWidget::onMidiEvent(const MidiMessage &message) {
  _accepted.erase(message.note.midiId());
  if (message.pressed)
    _pressed.insert(message.note.midiId());
  else
    _pressed.erase(message.note.midiId());
  update();
}

QColor KeyboardWidget::keyColor(int midiId, const QColor &idle) const {
  if (!_pressed.count(midiId)) {
    const auto hint = _hints.find(midiId);
    return hint == _hints.end() ? idle : hint->second;
  }
  if (!_judging)
    return Theme::PRESSED;
  return _goal.count(midiId) || _accepted.count(midiId) ? Theme::CORRECT : Theme::WRONG;
}

void KeyboardWidget::paintEvent(QPaintEvent *) {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  const double keyHeight = height() - FELT_HEIGHT;

  painter.fillRect(rect(), Theme::INK);

  QFont font = painter.font();
  font.setPixelSize(qBound(7, int(keySpan(FIRST_KEY, width()).width * 0.6), 13));
  painter.setFont(font);

  for (int id = FIRST_KEY; id <= LAST_KEY; id++) {
    if (isBlackKey(id))
      continue;
    const KeySpan span = keySpan(id, width());
    const QRectF key(span.x, FELT_HEIGHT, span.width, keyHeight);
    const QColor color = keyColor(id, Theme::IVORY);
    painter.setPen(QPen(Theme::KEY_EDGE, 1));
    painter.setBrush(color);
    // Starts above the visible area, so only the lower corners are round.
    painter.drawRoundedRect(key.adjusted(0, -4, 0, -1), 2.5, 2.5);

    const Note note = Note::getNote(id);
    if (note.pitch == C) {
      painter.setPen(color == Theme::IVORY ? QColor(0x6A, 0x6C, 0x74)
                                            : QColor(Qt::white));
      painter.drawText(key.adjusted(-4, 0, 4, -5),
                       Qt::AlignHCenter | Qt::AlignBottom, note.getStr());
    }
  }

  for (int id = FIRST_KEY; id <= LAST_KEY; id++) {
    if (!isBlackKey(id))
      continue;
    const KeySpan span = keySpan(id, width());
    painter.setPen(QPen(Theme::INK, 1));
    painter.setBrush(keyColor(id, Theme::INK));
    painter.drawRoundedRect(
        QRectF(span.x, FELT_HEIGHT - 4, span.width, keyHeight * 0.62), 2, 2);
  }

  painter.fillRect(QRect(0, 0, width(), FELT_HEIGHT), Theme::FELT);
}
