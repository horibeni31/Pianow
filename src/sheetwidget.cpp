#include "src/sheetwidget.h"
#include "src/notation.h"
#include "src/songplayer.h"
#include "src/theme.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace {
const double GAP = 9; // between two staff lines, everything scales with it
const double MARGIN = GAP * 2;
const double STAFF_HEIGHT = GAP * 4;
const double STAFF_DISTANCE = GAP * 6.5; // from the treble to the bass staff
const double STEM = GAP * 3.3;
const double STEM_X = GAP * 0.56; // from the middle of the head
const double LINE = 1;

const int TREBLE_TOP = 38; // F5, see Note::step()
const int BASS_TOP = 26;   // A3
const int PEDAL_DOWN = 64;

int topStep(Hand hand) { return hand == Hand::RIGHT ? TREBLE_TOP : BASS_TOP; }
int middleStep(Hand hand) { return topStep(hand) - 4; }

int flagCount(int value) {
  return value >= 32 ? 3 : value >= 16 ? 2 : value >= 8 ? 1 : 0;
}

std::vector<int> stepsOf(const ScoreEvent &event, int octaves) {
  std::vector<int> ret;
  for (const ScoreHead &head : event.heads)
    ret.push_back(head.note.step() - octaves * 7);
  return ret;
}

std::vector<int> accidentalColumns(const ScoreEvent &event) {
  std::vector<bool> has;
  for (const ScoreHead &head : event.heads)
    has.push_back(head.accidental);
  return Notation::accidentalColumns(stepsOf(event, 0), has);
}

double headerWidth(const Score &score) {
  return GAP * (5 + score.key.signature().size() * 0.95);
}

void setSerif(QPainter &painter, double size, bool bold, bool italic) {
  QFont font("Georgia");
  font.setStyleHint(QFont::Serif);
  font.setPixelSize(int(size));
  font.setBold(bold);
  font.setItalic(italic);
  painter.setFont(font);
}

void drawFlags(QPainter &painter, const QPointF &end, int count, bool stemDown,
               const QColor &color) {
  const double s = stemDown ? -1 : 1; // the direction back to the head
  painter.setPen(Qt::NoPen);
  painter.setBrush(color);
  for (int i = 0; i < count; i++) {
    const QPointF p = end + QPointF(0, s * i * GAP * 0.8);
    QPainterPath path(p);
    path.cubicTo(p + QPointF(GAP * 0.1, s * GAP * 0.9),
                 p + QPointF(GAP * 1.3, s * GAP * 1.1),
                 p + QPointF(GAP * 0.85, s * GAP * 2.4));
    path.cubicTo(p + QPointF(GAP * 1.0, s * GAP * 1.5),
                 p + QPointF(GAP * 0.4, s * GAP * 1.2),
                 p + QPointF(0, s * GAP * 0.9));
    painter.drawPath(path);
  }
}
} // namespace

SheetWidget::SheetWidget(QWidget *parent) : QWidget(parent) {
  setMinimumHeight(200);
  setCursor(Qt::PointingHandCursor);
}

void SheetWidget::setPlayer(const SongPlayer *player) {
  _player = player;
  _score.reset(player ? new Score(player->song()) : nullptr);
  layOut();
  follow();
}

void SheetWidget::setSingleLine(bool single) {
  _singleLine = single;
  _followed = -1e9;
  if (!single) {
    setMinimumHeight(200);
    setMaximumHeight(QWIDGETSIZE_MAX);
  }
  layOut();
  follow();
}

const ScoreStaff &SheetWidget::staff(size_t bar, Hand hand) const {
  return hand == Hand::RIGHT ? _score->bars[bar].right : _score->bars[bar].left;
}

// ---- Layout

double SheetWidget::meterWidth(const ScoreBar &bar) const {
  return bar.showMeter ? GAP * 2.6 : 0;
}

// Positions from the left edge of the bar, before it's stretched to fill the
// line.
std::map<int, double> SheetWidget::naturalColumns(const ScoreBar &bar,
                                                  double *width) const {
  struct Extra {
    double before = 0; // accidentals
    double after = 0;  // dots and heads on the far side of the stem
  };
  std::map<int, Extra> extras;
  extras[0];
  for (const ScoreStaff *staff : {&bar.right, &bar.left}) {
    for (const ScoreEvent &event : staff->events) {
      Extra &extra = extras[event.start];
      for (int column : accidentalColumns(event))
        extra.before = std::max(extra.before, (column + 1) * GAP);
      const std::vector<bool> aside =
          Notation::headsAside(stepsOf(event, 0), false);
      if (std::count(aside.begin(), aside.end(), true) > 0) {
        extra.after = std::max(extra.after, GAP);
        extra.before += GAP * 0.6;
      }
      if (event.dotted)
        extra.after = std::max(extra.after, GAP * 0.7);
    }
  }

  std::map<int, double> ret;
  double x = GAP * 1.6;
  for (auto it = extras.begin(); it != extras.end(); ++it) {
    const auto next = std::next(it);
    const int length =
        (next == extras.end() ? bar.length : next->first) - it->first;
    x += it->second.before;
    ret[it->first] = x;
    x += it->second.after + GAP * (1.2 + 1.25 * std::log2(1 + length / 6.0));
  }
  *width = x;
  return ret;
}

void SheetWidget::layOut() {
  _bars.clear();
  _systems.clear();
  if (!_score || _score->bars.empty())
    return;
  const std::vector<ScoreBar> &bars = _score->bars;
  const double left = MARGIN + headerWidth(*_score);
  const double available = std::max(GAP * 20, width() - MARGIN - left);

  std::vector<double> widths;
  for (const ScoreBar &bar : bars) {
    BarLayout layout;
    double width;
    layout.columns = naturalColumns(bar, &width);
    widths.push_back(width);
    _bars.push_back(layout);
  }

  double y = GAP;
  for (size_t first = 0; first < bars.size();) {
    double used = widths[first], fixed = meterWidth(bars[first]);
    size_t last = first;
    while (last + 1 < bars.size() &&
           used + fixed + widths[last + 1] + meterWidth(bars[last + 1]) <=
               available) {
      last++;
      used += widths[last];
      fixed += meterWidth(bars[last]);
    }
    double stretch = (available - fixed) / used;
    if (last + 1 == bars.size())
      stretch = std::min(stretch, 1.3); // the last line may stay short

    int highest = TREBLE_TOP, lowest = BASS_TOP - 8;
    double x = left;
    for (size_t i = first; i <= last; i++) {
      BarLayout &layout = _bars[i];
      layout.left = x;
      x += meterWidth(bars[i]);
      for (auto &column : layout.columns)
        column.second = x + column.second * stretch;
      x += widths[i] * stretch;
      layout.right = x;
      for (Hand hand : {Hand::RIGHT, Hand::LEFT}) {
        const ScoreStaff &s = staff(i, hand);
        const int sign = s.octaves < 0 ? 5 : 0; // room for 8vb
        lowest = std::min(lowest, BASS_TOP - 8 - sign);
        for (const ScoreEvent &event : s.events) {
          for (int step : stepsOf(event, s.octaves)) {
            if (hand == Hand::RIGHT)
              highest = std::max(highest, step);
            else
              lowest = std::min(lowest, step - sign);
          }
        }
      }
    }

    System system;
    system.firstBar = first;
    system.lastBar = last;
    system.top = y;
    // Room for stems, octave signs and the pedal.
    system.treble = y + GAP * (4 + (highest - TREBLE_TOP) / 2.0);
    system.height = system.treble - y + STAFF_HEIGHT * 2 + STAFF_DISTANCE +
                    GAP * (5 + (BASS_TOP - 8 - lowest) / 2.0);
    y += system.height;
    _systems.push_back(system);
    first = last + 1;
  }

  if (_singleLine) {
    double height = 0;
    for (const System &system : _systems)
      height = std::max(height, system.height);
    setFixedHeight(int(height));
  }
}

size_t SheetWidget::systemAt(size_t bar) const {
  size_t i = 0;
  while (i + 1 < _systems.size() && _systems[i].lastBar < bar)
    i++;
  return i;
}

size_t SheetWidget::barAt(double beat) const {
  const std::vector<ScoreBar> &bars = _score->bars;
  // A note is often played slightly before its bar.
  const auto it = std::upper_bound(
      bars.begin(), bars.end(), beat + 0.1,
      [](double b, const ScoreBar &bar) { return b < bar.beat; });
  return it == bars.begin() ? 0 : it - bars.begin() - 1;
}

double SheetWidget::xAt(size_t bar, double beat) const {
  const BarLayout &layout = _bars[bar];
  const double unit =
      std::max(0.0, (beat - _score->bars[bar].beat) * QUARTER);
  const auto next = layout.columns.upper_bound(int(std::floor(unit)));
  const auto column = std::prev(next);
  const double end =
      next == layout.columns.end() ? _score->bars[bar].length : next->first;
  const double endX = next == layout.columns.end() ? layout.right : next->second;
  const double part = std::min(1.0, (unit - column->first) /
                                        std::max(1.0, end - column->first));
  return column->second + (endX - column->second) * part;
}

double SheetWidget::yAt(const System &system, Hand hand, int step) const {
  const double top =
      hand == Hand::RIGHT ? system.treble
                          : system.treble + STAFF_HEIGHT + STAFF_DISTANCE;
  return top + (topStep(hand) - step) * GAP / 2;
}

// ---- Interaction

void SheetWidget::follow() {
  update();
  if (_systems.empty() || _player->position() == _followed)
    return;
  const bool jump = std::abs(_player->position() - _followed) > 1;
  _followed = _player->position();

  const double beat = _player->song().beatAt(std::max(0.0, _followed));
  const System &last = _systems.back();
  double target = _systems[systemAt(barAt(beat))].top;
  if (!_singleLine)
    target = std::max(0.0, std::min(target - GAP, last.top + last.height -
                                                      height()));
  // Glides to the next line while playing.
  _scroll = jump || std::abs(target - _scroll) < 0.5
                ? target
                : _scroll + (target - _scroll) * 0.2;
}

void SheetWidget::resizeEvent(QResizeEvent *) {
  layOut();
  _followed = -1e9;
  if (_player)
    follow();
}

void SheetWidget::wheelEvent(QWheelEvent *event) {
  if (_systems.empty())
    return;
  const System &last = _systems.back();
  _scroll = std::max(0.0, std::min(_scroll - event->angleDelta().y() / 2.0,
                                   last.top + last.height - height()));
  update();
}

void SheetWidget::mousePressEvent(QMouseEvent *event) {
  const double y = event->localPos().y() + _scroll;
  const double x = event->localPos().x();
  for (const System &system : _systems) {
    if (y < system.top || y >= system.top + system.height)
      continue;
    size_t bar = system.firstBar;
    while (bar < system.lastBar && _bars[bar].right < x)
      bar++;
    // The closest column.
    int unit = 0;
    for (const auto &column : _bars[bar].columns) {
      if (std::abs(column.second - x) <
          std::abs(_bars[bar].columns[unit] - x))
        unit = column.first;
    }
    // From the first note there, which may be slightly before the beat.
    const Song &song = _player->song();
    double time = song.timeAt(_score->bars[bar].beat + double(unit) / QUARTER);
    for (Hand hand : {Hand::RIGHT, Hand::LEFT}) {
      for (const ScoreEvent &e : staff(bar, hand).events) {
        if (e.start != unit)
          continue;
        for (const ScoreHead &head : e.heads) {
          // Not for a tied note, it started long ago.
          const double start = song.notes[head.songNote].start;
          if (std::abs(start - time) < 0.25)
            time = std::min(time, start);
        }
      }
    }
    emit seekRequested(time);
    return;
  }
}

// ---- Drawing

void SheetWidget::paintEvent(QPaintEvent *) {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setRenderHint(QPainter::SmoothPixmapTransform);
  painter.fillRect(rect(), Theme::PAPER);
  if (_systems.empty())
    return;
  painter.translate(0, -_scroll);

  const double beat =
      _player->song().beatAt(std::max(0.0, _player->position()));
  const size_t bar = barAt(beat);
  const System &current = _systems[systemAt(bar)];
  const double top = current.treble - GAP * 2;
  painter.setPen(Qt::NoPen);
  painter.setBrush(Theme::CURRENT);
  painter.drawRoundedRect(QRectF(xAt(bar, beat) - GAP * 1.1, top, GAP * 2.2,
                                 STAFF_HEIGHT * 2 + STAFF_DISTANCE + GAP * 4),
                          3, 3);

  for (const System &system : _systems) {
    if (system.top + system.height > _scroll && system.top < _scroll + height())
      drawSystem(painter, system);
  }
}

QColor SheetWidget::colorOf(const ScoreHead &head) const {
  switch (_player->state(head.songNote)) {
  case SongPlayer::HIT:
    return Theme::CORRECT;
  case SongPlayer::MISSED:
    return Theme::WRONG;
  default:
    return _player->isPracticed(_player->song().notes[head.songNote])
               ? Theme::INK
               : Theme::STAFF_LINE;
  }
}

void SheetWidget::drawSystem(QPainter &painter, const System &system) {
  drawStaves(painter, system);
  for (Hand hand : {Hand::RIGHT, Hand::LEFT}) {
    for (size_t bar = system.firstBar; bar <= system.lastBar; bar++)
      drawBar(painter, system, bar, hand);
    drawOctaves(painter, system, hand);
  }
  drawPedal(painter, system);
}

void SheetWidget::drawStaves(QPainter &painter, const System &system) {
  const double right = _bars[system.lastBar].right;
  const double bottom = system.treble + STAFF_HEIGHT * 2 + STAFF_DISTANCE;
  for (Hand hand : {Hand::RIGHT, Hand::LEFT}) {
    painter.setPen(QPen(Theme::STAFF_LINE, LINE));
    for (int i = 0; i < 5; i++) {
      const double y = yAt(system, hand, topStep(hand) - i * 2);
      painter.drawLine(QPointF(MARGIN, y), QPointF(right, y));
    }

    const bool treble = hand == Hand::RIGHT;
    Notation::drawClef(painter, treble ? Notation::TREBLE : Notation::BASS,
                       MARGIN + GAP * 0.5, yAt(system, hand, treble ? 32 : 24),
                       GAP);
    double x = MARGIN + GAP * 4.8;
    for (int step : Notation::signatureSteps(_score->key)) {
      Notation::drawAccidental(
          painter, _score->key.accidental(Pitch(step % 7)),
          QPointF(x, yAt(system, hand, treble ? step : step - 14)), GAP,
          Theme::INK);
      x += GAP * 0.95;
    }

    for (size_t i = system.firstBar; i <= system.lastBar; i++) {
      const ScoreBar &bar = _score->bars[i];
      if (!bar.showMeter)
        continue;
      setSerif(painter, GAP * 2.6, true, false);
      painter.setPen(Theme::INK);
      const double y = yAt(system, hand, topStep(hand));
      const QRectF box(_bars[i].left + GAP * 0.3, y, GAP * 2.6, GAP * 2);
      painter.drawText(box, Qt::AlignCenter | Qt::TextDontClip,
                       QString::number(bar.beats));
      painter.drawText(box.translated(0, GAP * 2),
                       Qt::AlignCenter | Qt::TextDontClip,
                       QString::number(bar.unit));
    }
  }

  painter.setPen(QPen(Theme::INK, LINE));
  painter.drawLine(QPointF(MARGIN, system.treble), QPointF(MARGIN, bottom));
  for (size_t i = system.firstBar; i <= system.lastBar; i++) {
    const double x = _bars[i].right;
    painter.drawLine(QPointF(x, system.treble), QPointF(x, bottom));
  }
  if (system.lastBar + 1 == _bars.size()) {
    painter.setPen(QPen(Theme::INK, GAP * 0.4));
    painter.drawLine(QPointF(right + GAP * 0.5, system.treble),
                     QPointF(right + GAP * 0.5, bottom));
  }
}

void SheetWidget::drawBar(QPainter &painter, const System &system, size_t bar,
                          Hand hand) {
  const ScoreStaff &s = staff(bar, hand);
  const BarLayout &layout = _bars[bar];
  const int beam = _score->bars[bar].beam;
  const std::vector<ScoreEvent> &events = s.events;

  for (size_t first = 0; first < events.size();) {
    const ScoreEvent &event = events[first];
    if (event.heads.empty()) {
      const double x = event.wholeBar
                           ? (layout.columns.begin()->second + layout.right -
                              GAP * 1.6) / 2
                           : layout.columns.at(event.start);
      drawRest(painter, event, x, yAt(system, hand, middleStep(hand)));
      first++;
      continue;
    }

    // The notes that share a beam.
    size_t last = first;
    while (flagCount(event.value) > 0 && last + 1 < events.size() &&
           !events[last + 1].heads.empty() &&
           flagCount(events[last + 1].value) > 0 &&
           events[last + 1].start / beam == event.start / beam)
      last++;

    int low = 1000, high = -1000;
    for (size_t i = first; i <= last; i++) {
      const std::vector<int> steps = stepsOf(events[i], s.octaves);
      low = std::min(low, steps.front());
      high = std::max(high, steps.back());
    }
    const bool stemDown = low + high >= 2 * middleStep(hand);
    const double side = stemDown ? -1 : 1;

    // Where the stems end. A beam connects them, at a slight angle.
    std::vector<double> xs, ends;
    for (size_t i = first; i <= last; i++) {
      const std::vector<int> steps = stepsOf(events[i], s.octaves);
      const double y =
          yAt(system, hand, stemDown ? steps.front() : steps.back());
      const double middle = yAt(system, hand, middleStep(hand));
      // Stems of notes far from the staff reach its middle.
      ends.push_back(stemDown ? std::max(y + STEM, middle)
                              : std::min(y - STEM, middle));
      xs.push_back(layout.columns.at(events[i].start) + side * STEM_X);
    }
    if (last > first) {
      const double width = xs.back() - xs.front();
      const double slope =
          qBound(-GAP, ends.back() - ends.front(), GAP) / width;
      double base = ends.front();
      for (size_t i = 0; i < xs.size(); i++) {
        const double needed = ends[i] - slope * (xs[i] - xs.front());
        base = stemDown ? std::max(base, needed) : std::min(base, needed);
      }
      for (size_t i = 0; i < xs.size(); i++)
        ends[i] = base + slope * (xs[i] - xs.front());
    }

    for (size_t i = first; i <= last; i++) {
      const ScoreEvent &e = events[i];
      const QColor stemColor = colorOf(e.heads.front());
      if (e.value > 1) {
        const std::vector<int> steps = stepsOf(e, s.octaves);
        painter.setPen(QPen(stemColor, GAP * 0.13));
        painter.drawLine(
            QPointF(xs[i - first], ends[i - first]),
            QPointF(xs[i - first],
                    yAt(system, hand, stemDown ? steps.back() : steps.front())));
      }
      if (first == last)
        drawFlags(painter, QPointF(xs[0], ends[0]), flagCount(e.value),
                  stemDown, stemColor);
      drawHeads(painter, system, bar, hand, e, layout.columns.at(e.start),
                stemDown);
      drawTies(painter, system, bar, hand, i, stemDown);
    }

    // Beams: one for eighths, two for sixteenths and so on.
    if (last > first) {
      const QColor color = _player->isPracticed(
                               _player->song().notes[event.heads[0].songNote])
                               ? Theme::INK
                               : Theme::STAFF_LINE;
      painter.setPen(Qt::NoPen);
      painter.setBrush(color);
      const double slope =
          (ends.back() - ends.front()) / (xs.back() - xs.front());
      const auto drawBeam = [&](double x1, double x2, int level) {
        const auto y = [&](double x) {
          return ends.front() + slope * (x - xs.front()) +
                 side * level * GAP * 0.75;
        };
        const QPointF thickness(0, side * GAP * 0.45);
        const QPointF a(x1, y(x1)), b(x2, y(x2));
        painter.drawPolygon(QPolygonF({a, b, b + thickness, a + thickness}));
      };
      for (int level = 0; level < 3; level++) {
        for (size_t i = first; i <= last; i++) {
          if (flagCount(events[i].value) <= level)
            continue;
          size_t to = i;
          while (to < last && flagCount(events[to + 1].value) > level)
            to++;
          const double x = xs[i - first];
          if (to > i)
            drawBeam(x, xs[to - first], level);
          else // alone among longer notes: a stub towards a neighbour
            drawBeam(x, x + (i > first ? -1 : 1) * GAP, level);
          i = to;
        }
      }
    }
    first = last + 1;
  }

  // The number over triplets, once for each quarter note.
  for (size_t i = 0; i < events.size(); i++) {
    if (!events[i].tuplet)
      continue;
    size_t last = i;
    int high = topStep(hand);
    const int quarter = events[i].start / QUARTER;
    for (size_t j = i; j < events.size() && events[j].tuplet &&
                       events[j].start / QUARTER == quarter;
         j++) {
      last = j;
      for (int step : stepsOf(events[j], s.octaves))
        high = std::max(high, step);
    }
    const double left = layout.columns.at(events[i].start) - GAP * 0.6;
    const double right = layout.columns.at(events[last].start) + GAP * 0.6;
    // Above the stems, if they point up.
    const double y = yAt(system, hand, high) - GAP * 1.4;
    const double top =
        std::min(y, yAt(system, hand, topStep(hand)) - GAP * 1.4);
    setSerif(painter, GAP * 1.4, false, true);
    painter.setPen(Theme::INK);
    const double middle = (left + right) / 2;
    painter.drawText(QRectF(middle - GAP, top - GAP, GAP * 2, GAP * 2),
                     Qt::AlignCenter, QString::number(events[i].tuplet));
    painter.setPen(QPen(Theme::STAFF_LINE, LINE));
    if (right - left > GAP * 3) {
      painter.drawPolyline(QPolygonF({{left, top + GAP * 0.5},
                                      {left, top},
                                      {middle - GAP * 0.8, top}}));
      painter.drawPolyline(QPolygonF({{middle + GAP * 0.8, top},
                                      {right, top},
                                      {right, top + GAP * 0.5}}));
    }
    i = last;
  }
}

void SheetWidget::drawHeads(QPainter &painter, const System &system, size_t bar,
                            Hand hand, const ScoreEvent &event, double x,
                            bool stemDown) {
  const std::vector<int> steps = stepsOf(event, staff(bar, hand).octaves);
  const std::vector<bool> aside = Notation::headsAside(steps, stemDown);
  const std::vector<int> columns = accidentalColumns(event);
  const bool anyAside = std::count(aside.begin(), aside.end(), true) > 0;
  const double leftmost = stemDown && anyAside ? x - GAP * 1.12 : x;
  const double rightmost = !stemDown && anyAside ? x + GAP * 1.12 : x;
  const int top = topStep(hand);

  for (size_t i = 0; i < steps.size(); i++) {
    const double headX = aside[i] ? x + (stemDown ? -1 : 1) * GAP * 1.12 : x;
    painter.setPen(QPen(Theme::STAFF_LINE, LINE));
    const auto ledger = [&](int step) {
      const double y = yAt(system, hand, step);
      painter.drawLine(QPointF(headX - GAP, y), QPointF(headX + GAP, y));
    };
    for (int step = top + 2; step <= steps[i]; step += 2)
      ledger(step);
    for (int step = top - 10; step >= steps[i]; step -= 2)
      ledger(step);

    const QColor color = colorOf(event.heads[i]);
    const double y = yAt(system, hand, steps[i]);
    Notation::drawHead(painter, QPointF(headX, y), GAP, color,
                       event.value <= 2);
    if (event.heads[i].accidental)
      Notation::drawAccidental(
          painter, event.heads[i].note.accidental,
          QPointF(leftmost - GAP * (1.4 + columns[i]), y), GAP, color);
    if (event.dotted) {
      // In a space, dots on a line are hard to see.
      const double dotY = steps[i] % 2 == top % 2 ? y - GAP / 2 : y;
      painter.setPen(Qt::NoPen);
      painter.setBrush(color);
      painter.drawEllipse(QPointF(rightmost + GAP * 1.15, dotY), GAP * 0.2,
                          GAP * 0.2);
    }
  }
}

void SheetWidget::drawRest(QPainter &painter, const ScoreEvent &event, double x,
                           double middle) {
  const QColor color = Theme::INK;
  painter.setPen(Qt::NoPen);
  painter.setBrush(color);
  if (event.value == 1) {
    painter.drawRect(QRectF(x - GAP * 0.7, middle - GAP, GAP * 1.4, GAP * 0.5));
  } else if (event.value == 2) {
    painter.drawRect(
        QRectF(x - GAP * 0.7, middle - GAP * 0.5, GAP * 1.4, GAP * 0.5));
  } else if (event.value == 4) {
    const auto at = [&](double dx, double dy) {
      return QPointF(x + dx * GAP, middle + dy * GAP);
    };
    QPainterPath path(at(-0.3, -1.5));
    path.lineTo(at(0.45, -0.55));
    path.quadTo(at(-0.1, -0.1), at(0.5, 0.75));
    path.quadTo(at(-0.35, 0.45), at(0.1, 1.5));
    path.quadTo(at(-1.0, 0.6), at(0.05, 0.4));
    path.lineTo(at(-0.5, -0.35));
    path.quadTo(at(0.1, -0.8), at(-0.3, -1.5));
    painter.drawPath(path);
  } else {
    const int flags = flagCount(event.value);
    const double top = middle - GAP * (flags > 1 ? 1.5 : 0.5);
    const double height = GAP * (1.0 + flags * 0.8);
    const QPointF start(x + GAP * 0.5, top), end(x - GAP * 0.1, top + height);
    for (int i = 0; i < flags; i++) {
      const QPointF p = start + (end - start) * (i * GAP * 0.9 / height);
      painter.setPen(Qt::NoPen);
      painter.setBrush(color);
      painter.drawEllipse(p + QPointF(-GAP * 0.85, GAP * 0.1), GAP * 0.24,
                          GAP * 0.24);
      QPainterPath hook(p + QPointF(-GAP * 0.85, GAP * 0.3));
      hook.quadTo(p + QPointF(-GAP * 0.3, GAP * 0.5), p);
      painter.setPen(QPen(color, GAP * 0.16));
      painter.setBrush(Qt::NoBrush);
      painter.drawPath(hook);
    }
    painter.setPen(QPen(color, GAP * 0.16));
    painter.drawLine(start, end);
  }
}

void SheetWidget::drawTies(QPainter &painter, const System &system, size_t bar,
                           Hand hand, size_t index, bool stemDown) {
  const ScoreStaff &s = staff(bar, hand);
  const ScoreEvent &event = s.events[index];
  const double x = _bars[bar].columns.at(event.start);

  const auto draw = [&](double from, double to) {
    const std::vector<int> steps = stepsOf(event, s.octaves);
    for (size_t i = 0; i < steps.size(); i++) {
      // Away from the stem, and outwards in a chord.
      const bool up = steps.size() == 1 ? stemDown : i >= steps.size() / 2;
      const double d = up ? -1 : 1;
      const double y = yAt(system, hand, steps[i]) + d * GAP * 0.55;
      const double middle = (from + to) / 2;
      QPainterPath path(QPointF(from, y));
      path.quadTo(QPointF(middle, y + d * GAP * 1.1), QPointF(to, y));
      path.quadTo(QPointF(middle, y + d * GAP * 0.8), QPointF(from, y));
      painter.setPen(QPen(colorOf(event.heads[i]), 0.6));
      painter.setBrush(colorOf(event.heads[i]));
      painter.drawPath(path);
    }
  };

  if (event.tied) {
    double to = _bars[bar].right;
    if (index + 1 < s.events.size())
      to = _bars[bar].columns.at(s.events[index + 1].start) - GAP * 0.5;
    else if (bar < system.lastBar)
      to = _bars[bar + 1].columns.begin()->second - GAP * 0.5;
    draw(x + GAP * 0.5, to);
  }
  // The rest of a tie from the line above.
  if (index == 0 && bar == system.firstBar && bar > 0 &&
      !staff(bar - 1, hand).events.empty() &&
      staff(bar - 1, hand).events.back().tied)
    draw(_bars[bar].left - GAP * 0.5, x - GAP * 0.5);
}

void SheetWidget::drawOctaves(QPainter &painter, const System &system,
                              Hand hand) {
  for (size_t first = system.firstBar; first <= system.lastBar; first++) {
    const int octaves = staff(first, hand).octaves;
    if (octaves == 0)
      continue;
    size_t last = first;
    while (last < system.lastBar && staff(last + 1, hand).octaves == octaves)
      last++;

    const bool above = octaves > 0;
    int extreme = above ? topStep(hand) : topStep(hand) - 8;
    for (size_t bar = first; bar <= last; bar++) {
      for (const ScoreEvent &event : staff(bar, hand).events) {
        for (int step : stepsOf(event, octaves))
          extreme = above ? std::max(extreme, step) : std::min(extreme, step);
      }
    }
    const double y =
        yAt(system, hand, extreme) + (above ? -1 : 1) * GAP * 2.6;
    const double left = _bars[first].columns.begin()->second - GAP;
    const double right = _bars[last].right - GAP;
    const QString text = std::abs(octaves) == 1 ? above ? "8va" : "8vb"
                                                : above ? "15ma" : "15mb";
    setSerif(painter, GAP * 1.6, false, true);
    painter.setPen(Theme::INK);
    painter.drawText(QRectF(left, y - GAP, GAP * 4, GAP * 2),
                     Qt::AlignLeft | Qt::AlignVCenter, text);
    painter.setPen(QPen(Theme::INK, LINE, Qt::DashLine));
    painter.drawLine(QPointF(left + GAP * 3.6, y), QPointF(right, y));
    painter.setPen(QPen(Theme::INK, LINE));
    painter.drawLine(QPointF(right, y),
                     QPointF(right, y + (above ? 1 : -1) * GAP));
    first = last;
  }
}

void SheetWidget::drawPedal(QPainter &painter, const System &system) {
  const Song &song = _player->song();
  const double left = _bars[system.firstBar].columns.begin()->second;
  const double right = _bars[system.lastBar].right;
  const double from = _score->bars[system.firstBar].beat;
  const ScoreBar &lastBar = _score->bars[system.lastBar];
  const double to = lastBar.beat + double(lastBar.length) / QUARTER;
  const double y = system.top + system.height - GAP * 1.2;

  painter.setPen(QPen(Theme::PEDAL, GAP * 0.18));
  for (size_t i = 0; i < song.pedal.size(); i++) {
    if (song.pedal[i].value < PEDAL_DOWN)
      continue;
    const double start = song.beatAt(song.pedal[i].time);
    size_t next = i + 1;
    while (next < song.pedal.size() && song.pedal[next].value >= PEDAL_DOWN)
      next++;
    const double end = next < song.pedal.size()
                           ? song.beatAt(song.pedal[next].time)
                           : to;
    i = next - 1;
    if (end <= from)
      continue;
    if (start >= to)
      break;
    // Small hooks where it goes down and up, none where the line continues.
    const double x1 = start < from ? left : xAt(barAt(start), start);
    const double x2 = end > to ? right : xAt(barAt(end), end);
    const double startX = start < from ? x1 : std::max(left, x1);
    const double endX = std::max(startX, std::min(right, x2) - GAP * 0.3);
    painter.drawLine(QPointF(startX, y), QPointF(endX, y));
    if (start >= from)
      painter.drawLine(QPointF(startX, y), QPointF(startX, y - GAP * 0.8));
    if (end <= to)
      painter.drawLine(QPointF(endX, y), QPointF(endX, y - GAP * 0.8));
  }
}
