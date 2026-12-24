#include "src/keyboardwidget.h"
#include "src/midicontroller.h"
#include "src/theme.h"
#include <QPainter>

namespace {
const int FIRST_KEY = 21; // A0
const int LAST_KEY = 108; // C8
const int WHITE_KEYS = 52;
const int FELT_HEIGHT = 5;

bool isBlack(int midiId) { return Note::getNote(midiId).accidental == SHARP; }
} // namespace

KeyboardWidget::KeyboardWidget(QWidget *parent) : QWidget(parent) {
  connect(MidiController::GetInstance(), &MidiController::midiEvent, this,
          &KeyboardWidget::onMidiEvent);
}

QSize KeyboardWidget::sizeHint() const { return QSize(WHITE_KEYS * 14, 96); }

void KeyboardWidget::setGoal(const std::set<int> &midiIds) {
  _goal = midiIds;
  update();
}

void KeyboardWidget::onMidiEvent(const MidiMessage &message) {
  if (message.pressed)
    _pressed.insert(message.note.midiId());
  else
    _pressed.erase(message.note.midiId());
  update();
}

QColor KeyboardWidget::pressedColor(int midiId) const {
  if (_goal.empty())
    return Theme::PRESSED;
  return _goal.count(midiId) ? Theme::CORRECT : Theme::WRONG;
}

void KeyboardWidget::paintEvent(QPaintEvent *) {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  const double keyWidth = double(width()) / WHITE_KEYS;
  const double keyHeight = height() - FELT_HEIGHT;

  painter.fillRect(rect(), Theme::INK);

  QFont font = painter.font();
  font.setPixelSize(qBound(7, int(keyWidth * 0.6), 13));
  painter.setFont(font);

  int white = 0;
  for (int id = FIRST_KEY; id <= LAST_KEY; id++) {
    if (isBlack(id))
      continue;
    const QRectF key(white++ * keyWidth, FELT_HEIGHT, keyWidth, keyHeight);
    const bool pressed = _pressed.count(id) > 0;
    painter.setPen(QPen(Theme::KEY_EDGE, 1));
    painter.setBrush(pressed ? pressedColor(id) : Theme::IVORY);
    // Starts above the visible area, so only the lower corners are round.
    painter.drawRoundedRect(key.adjusted(0, -4, 0, -1), 2.5, 2.5);

    const Note note = Note::getNote(id);
    if (note.pitch == C) {
      painter.setPen(pressed ? QColor(Qt::white) : QColor(0x6A, 0x6C, 0x74));
      painter.drawText(key.adjusted(-4, 0, 4, -5),
                       Qt::AlignHCenter | Qt::AlignBottom, note.getStr());
    }
  }

  white = 0;
  for (int id = FIRST_KEY; id <= LAST_KEY; id++) {
    if (!isBlack(id)) {
      white++;
      continue;
    }
    const double w = keyWidth * 0.6;
    painter.setPen(QPen(Theme::INK, 1));
    painter.setBrush(_pressed.count(id) ? pressedColor(id) : Theme::INK);
    painter.drawRoundedRect(
        QRectF(white * keyWidth - w / 2, FELT_HEIGHT - 4, w, keyHeight * 0.62),
        2, 2);
  }

  painter.fillRect(QRect(0, 0, width(), FELT_HEIGHT), Theme::FELT);
}
