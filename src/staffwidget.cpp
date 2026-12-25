#include "src/staffwidget.h"
#include "src/midicontroller.h"
#include "src/notation.h"
#include "src/theme.h"
#include "ui_staffwidget.h"
#include <QPainter>
#include <algorithm>
#include <map>

namespace {
// Notes are placed by "step": the number of white keys above C0. Every step is
// half a gap on the staff, lines are the even steps around middle C.
const int TOP_STEP = 57;   // just above C8
const int GAPS = 28;       // visible height, down to below A0
const int MIDDLE_C = 28;
const int TREBLE_TOP = 38; // F5
const int TREBLE_MIDDLE = 34;
const int BASS_MIDDLE = 22;
const int BASS_BOTTOM = 18; // G2
} // namespace

StaffWidget::StaffWidget(QWidget *parent)
    : QWidget(parent), _ui(new Ui::StaffWidget()) {
  _ui->setupUi(this);
  connect(MidiController::GetInstance(), &MidiController::midiEvent, this,
          &StaffWidget::onMidiEvent);
  connect(MidiController::GetInstance(), &MidiController::connectionChanged,
          this, &StaffWidget::onConnectionChanged);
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

  Notation::drawClef(painter, Notation::TREBLE, left + _gap * 0.7, noteY(32),
                     _gap); // G4
  Notation::drawClef(painter, Notation::BASS, left + _gap * 0.6, noteY(24),
                     _gap); // F3
  const double notesLeft = drawKeySignature(painter, left + _gap * 6);
  if (_columns.empty())
    return;

  // One column is centered, more are spread over the staff.
  const int count = int(_columns.size());
  double x = qMax(width() / 2.0, notesLeft + _gap * 4);
  double spacing = 0;
  if (count > 1) {
    x = notesLeft + _gap * 2;
    spacing = (right - _gap * 2 - x) / (count - 1);
    const double top = noteY(TREBLE_TOP + 5);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::CURRENT);
    painter.drawRoundedRect(QRectF(x + _current * spacing - _gap * 1.2, top,
                                   _gap * 2.4,
                                   noteY(BASS_BOTTOM - 5) - top),
                            4, 4);
  }

  // An accidental counts for the rest of the bar, so it's only written when it
  // differs from the last one on the same line, or from the key.
  std::map<int, Accidental> written;
  for (int i = 0; i < count; i++) {
    std::vector<Glyph> glyphs;
    bool allPlayed = true;
    for (const Note &n : _columns[i]) {
      const auto last = written.find(n.step());
      const Accidental expected =
          last == written.end() ? _key.accidental(n.pitch) : last->second;
      written[n.step()] = n.accidental;

      const int id = n.midiId();
      const bool played =
          i < _current || (i == _current && _pressed.count(id) > 0 &&
                           _accepted.count(id) == 0);
      allPlayed = allPlayed && played;
      glyphs.push_back({n, n.accidental != expected,
                        played ? Theme::CORRECT : Theme::INK});
    }
    drawChord(glyphs, painter, x + i * spacing,
              allPlayed ? Theme::CORRECT : Theme::INK);
  }

  // Wrong notes go beside the goal, so they can't cover it.
  std::set<int> goal;
  for (const Note &n : _columns[_current])
    goal.insert(n.midiId());
  std::vector<Glyph> wrongBass, wrongTreble;
  for (int id : _pressed) {
    if (goal.count(id) || _accepted.count(id))
      continue;
    const Note n = _key.spell(id);
    (n.step() < MIDDLE_C ? wrongBass : wrongTreble)
        .push_back({n, !_key.contains(n), Theme::WRONG});
  }
  const double wrongX = x + _current * spacing +
                        _gap * (count > 1 ? 1.4 : 4);
  drawChord(wrongBass, painter, wrongX, Theme::WRONG);
  drawChord(wrongTreble, painter, wrongX, Theme::WRONG);
}

double StaffWidget::drawKeySignature(QPainter &painter, double x) {
  for (int step : Notation::signatureSteps(_key)) {
    const Accidental accidental = _key.accidental(Pitch(step % 7));
    for (int s : {step, step - 14})
      Notation::drawAccidental(painter, accidental, QPointF(x, noteY(s)), _gap,
                               Theme::INK);
    x += _gap * 0.95;
  }
  return x;
}

void StaffWidget::drawLedgerLines(int step, QPainter &painter, double x) {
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
}

void StaffWidget::drawChord(std::vector<Glyph> glyphs, QPainter &painter,
                            double x, const QColor &stemColor) {
  if (glyphs.empty())
    return;
  std::stable_sort(glyphs.begin(), glyphs.end(),
                   [](const Glyph &a, const Glyph &b) {
                     return a.note.step() < b.note.step();
                   });
  const int low = glyphs.front().note.step();
  const int high = glyphs.back().note.step();

  // The stem points towards the middle of the staff.
  const int middle = low >= MIDDLE_C ? TREBLE_MIDDLE : BASS_MIDDLE;
  const bool stemDown = low + high >= 2 * middle;
  const double side = stemDown ? -1 : 1;
  painter.setPen(QPen(stemColor, qMax(1.2, _gap / 9)));
  painter.drawLine(
      QPointF(x + side * _gap * 0.56, noteY(stemDown ? high : low)),
      QPointF(x + side * _gap * 0.56,
              noteY(stemDown ? low : high) - side * _gap * 3.3));

  std::vector<int> steps;
  std::vector<bool> hasAccidental;
  for (const Glyph &glyph : glyphs) {
    steps.push_back(glyph.note.step());
    hasAccidental.push_back(glyph.accidental);
  }
  const std::vector<bool> aside = Notation::headsAside(steps, stemDown);
  const std::vector<int> columns =
      Notation::accidentalColumns(steps, hasAccidental);
  const bool anyAside = std::count(aside.begin(), aside.end(), true) > 0;
  const double leftmost = stemDown && anyAside ? x - _gap * 1.12 : x;

  for (size_t i = 0; i < glyphs.size(); i++) {
    const double headX = aside[i] ? x + side * _gap * 1.12 : x;
    drawLedgerLines(steps[i], painter, headX);
    Notation::drawHead(painter, QPointF(headX, noteY(steps[i])), _gap,
                       glyphs[i].color);
    if (glyphs[i].accidental)
      Notation::drawAccidental(
          painter, glyphs[i].note.accidental,
          QPointF(leftmost - _gap * (1.5 + columns[i]), noteY(steps[i])), _gap,
          glyphs[i].color);
  }
}

void StaffWidget::onMidiEvent(const MidiMessage &message) {
  const int id = message.note.midiId();
  _accepted.erase(id);
  if (message.pressed)
    _pressed.insert(id);
  else
    _pressed.erase(id);
  update();
}

void StaffWidget::onConnectionChanged() {
  _pressed.clear();
  _accepted.clear();
  update();
}

void StaffWidget::setKey(const Key &key) {
  _key = key;
  update();
}

void StaffWidget::setNotes(const std::vector<std::vector<Note>> &columns) {
  _columns = columns;
  _current = 0;
  update();
}

void StaffWidget::setCurrent(int column) {
  _current = column;
  update();
}

void StaffWidget::acceptKey(int midiId) {
  _accepted.insert(midiId);
  update();
}
