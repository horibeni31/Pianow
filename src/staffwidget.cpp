#include "src/staffwidget.h"
#include "src/midicontroller.h"
#include "src/theme.h"
#include "ui_staffwidget.h"
#include <QPainter>
#include <algorithm>

namespace {
// Notes are placed by "step": the number of white keys above C0. Every step is
// half a gap on the staff, lines are the even steps around middle C.
int stepOf(const Note &n) { return n.octave * 7 + n.pitch; }

const int TOP_STEP = 57;   // just above C8
const int GAPS = 28;       // visible height, down to below A0
const int MIDDLE_C = 28;
const int TREBLE_TOP = 38; // F5
const int TREBLE_MIDDLE = 34;
const int BASS_MIDDLE = 22;
const int BASS_BOTTOM = 18; // G2

bool contains(const std::vector<Note> &notes, const Note &n) {
  // Compares keys: a goal's Eb is played as a D#.
  return std::any_of(notes.begin(), notes.end(), [&](const Note &other) {
    return other.midiId() == n.midiId();
  });
}

// Scales the image first: QPainter alone leaves jagged edges when shrinking
// this much.
void drawClef(QPainter &painter, const QImage &image, const QPointF &topLeft,
              double height) {
  const QSizeF size(height * image.width() / image.height(), height);
  const QImage scaled = image.scaled(
      (size * painter.device()->devicePixelRatioF()).toSize(),
      Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
  painter.drawImage(QRectF(topLeft, size), scaled);
}
} // namespace

StaffWidget::StaffWidget(QWidget *parent)
    : QWidget(parent), _ui(new Ui::StaffWidget()) {
  _ui->setupUi(this);
  connect(MidiController::GetInstance(), &MidiController::midiEvent, this,
          &StaffWidget::onMidiEvent);
  this->treble = QImage(":/resources/treble.png");
  this->bass = QImage(":/resources/bass.png");
}
StaffWidget::~StaffWidget() { delete _ui; }

double StaffWidget::noteY(int step) const {
  return (TOP_STEP - step) * _gap / 2;
}

void StaffWidget::paintEvent(QPaintEvent *) {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setRenderHint(QPainter::SmoothPixmapTransform);
  _gap = double(height()) / GAPS;

  painter.setPen(Qt::NoPen);
  painter.setBrush(Theme::PAPER);
  painter.drawRoundedRect(rect(), 6, 6);

  const double left = _gap * 1.5;
  const double right = width() - _gap * 1.5;
  painter.setPen(QPen(Theme::STAFF_LINE, qMax(1.0, _gap / 14)));
  for (int step = BASS_BOTTOM; step <= TREBLE_TOP; step += 2) {
    if (step != MIDDLE_C)
      painter.drawLine(QPointF(left, noteY(step)), QPointF(right, noteY(step)));
  }
  for (double x : {left, right})
    painter.drawLine(QPointF(x, noteY(TREBLE_TOP)),
                     QPointF(x, noteY(BASS_BOTTOM)));

  // The treble clef curls around the G line, the bass clef's dots surround the
  // F line.
  const double trebleHeight = _gap * 7;
  drawClef(painter, treble,
           QPointF(left + _gap * 0.7, noteY(32) - trebleHeight * 0.65),
           trebleHeight);
  const double bassHeight = _gap * 3.6;
  drawClef(painter, bass,
           QPointF(left + _gap * 0.6, noteY(24) - bassHeight * 0.31),
           bassHeight);

  const double x = width() / 2.0;
  drawFixNotes(painter, x);
  // Wrong notes go beside the goal, so they can't cover it.
  for (const Note &n : pressedNotes) {
    if (contains(fixNotes, n))
      continue;
    drawStem(stepOf(n), stepOf(n), painter, x + _gap * 3.5, Theme::WRONG);
    drawNote(n, painter, x + _gap * 3.5, Theme::WRONG);
  }
}

void StaffWidget::drawFixNotes(QPainter &painter, double x) {
  if (fixNotes.empty())
    return;
  int low = stepOf(fixNotes.front());
  int high = low;
  bool allPressed = true;
  for (const Note &n : fixNotes) {
    low = std::min(low, stepOf(n));
    high = std::max(high, stepOf(n));
    allPressed = allPressed && contains(pressedNotes, n);
  }
  drawStem(low, high, painter, x, allPressed ? Theme::CORRECT : Theme::INK);

  // Every other accidental moves aside, neighbouring ones would overlap.
  bool shift = false;
  for (const Note &n : fixNotes) {
    drawNote(n, painter, x,
             contains(pressedNotes, n) ? Theme::CORRECT : Theme::INK,
             shift ? _gap : 0);
    if (n.accidental != Accidental::NORMAL)
      shift = !shift;
  }
}

void StaffWidget::drawStem(int low, int high, QPainter &painter, double x,
                           const QColor &color) {
  // The stem points towards the middle of the staff.
  const int middle = low >= MIDDLE_C ? TREBLE_MIDDLE : BASS_MIDDLE;
  const bool stemDown = low + high >= 2 * middle;
  const double side = stemDown ? -1 : 1;
  painter.setPen(QPen(color, qMax(1.2, _gap / 9)));
  painter.drawLine(
      QPointF(x + side * _gap * 0.56, noteY(stemDown ? high : low)),
      QPointF(x + side * _gap * 0.56,
              noteY(stemDown ? low : high) - side * _gap * 3.3));
}

void StaffWidget::drawNote(const Note &n, QPainter &painter, double x,
                           const QColor &color, double accidentalShift) {
  const int step = stepOf(n);
  const double y = noteY(step);

  // ledger lines
  painter.setPen(QPen(Theme::INK, qMax(1.0, _gap / 12)));
  auto ledger = [&](int s) {
    painter.drawLine(QPointF(x - _gap, noteY(s)), QPointF(x + _gap, noteY(s)));
  };
  for (int s = TREBLE_TOP + 2; s <= step; s += 2)
    ledger(s);
  for (int s = BASS_BOTTOM - 2; s >= step; s -= 2)
    ledger(s);
  if (step == MIDDLE_C)
    ledger(step);

  painter.save();
  painter.translate(x, y);
  painter.rotate(-18);
  painter.setPen(Qt::NoPen);
  painter.setBrush(color);
  painter.drawEllipse(QPointF(0, 0), _gap * 0.64, _gap * 0.46);
  painter.restore();

  if (n.accidental != Accidental::NORMAL) {
    QFont font = painter.font();
    font.setPixelSize(qMax(1, int(_gap * 1.7)));
    painter.setFont(font);
    painter.setPen(color);
    painter.drawText(QRectF(x - _gap * 2.4 - accidentalShift, y - _gap * 1.5, _gap * 1.5, _gap * 3),
                     Qt::AlignCenter,
                     QChar(n.accidental == Accidental::SHARP ? 0x266F : 0x266D));
  }
}

void StaffWidget::onMidiEvent(const MidiMessage &message) {
  if (message.pressed)
    AddNote(message.note);
  else
    RemoveNote(message.note);
}

void StaffWidget::AddNote(Note n, bool fixed) {
  std::vector<Note> &notes = fixed ? fixNotes : pressedNotes;
  if (!contains(notes, n))
    notes.push_back(n);
  update();
}

void StaffWidget::RemoveNote(Note n, bool fixed) {
  // The note may be missing: a key held since before this widget existed.
  std::vector<Note> &notes = fixed ? fixNotes : pressedNotes;
  notes.erase(std::remove(notes.begin(), notes.end(), n), notes.end());
  update();
}
