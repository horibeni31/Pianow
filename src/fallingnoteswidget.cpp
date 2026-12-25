#include "src/fallingnoteswidget.h"
#include "src/keyboardlayout.h"
#include "src/songplayer.h"
#include "src/theme.h"
#include <QPainter>

namespace {
const double VISIBLE_SECONDS = 3.5;
const int PEDAL_WIDTH = 8;
const int PEDAL_DOWN = 64; // from here on, a plain on/off pedal is down
}

FallingNotesWidget::FallingNotesWidget(QWidget *parent) : QWidget(parent) {
  setMinimumHeight(200);
}

void FallingNotesWidget::setPlayer(const SongPlayer *player) {
  _player = player;
  update();
}

void FallingNotesWidget::setShowNames(bool show) {
  _showNames = show;
  update();
}

void FallingNotesWidget::paintEvent(QPaintEvent *) {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.fillRect(rect(), Theme::LANE);

  // The octaves, to follow a note down to its key.
  painter.setPen(QPen(Theme::LANE_LINE, 1));
  for (int id = FIRST_KEY; id <= LAST_KEY; id++) {
    if (id % 12 != 0)
      continue;
    const double x = keySpan(id, width()).x;
    painter.drawLine(QPointF(x, 0), QPointF(x, height()));
  }
  if (!_player)
    return;

  const double now = _player->position();
  const auto yOf = [&](double time) {
    return height() * (1 - (time - now) / VISIBLE_SECONDS);
  };
  for (const Bar &bar : _player->song().bars) {
    const double y = yOf(bar.time);
    if (bar.time >= now && bar.time <= now + VISIBLE_SECONDS)
      painter.drawLine(QPointF(0, y), QPointF(width(), y));
  }

  const std::vector<SongNote> &notes = _player->song().notes;
  // Black keys last, they are in front.
  for (bool black : {false, true}) {
    for (size_t i = 0; i < notes.size(); i++) {
      const SongNote &note = notes[i];
      if (note.start > now + VISIBLE_SECONDS)
        break;
      if (note.end < now || isBlackKey(note.midiId) != black)
        continue;

      QColor color =
          note.hand == Hand::RIGHT ? Theme::RIGHT_HAND : Theme::LEFT_HAND;
      if (_player->state(i) == SongPlayer::HIT)
        color = Theme::CORRECT;
      else if (_player->state(i) == SongPlayer::MISSED)
        color = Theme::WRONG;
      if (black)
        color = color.darker(125);
      if (!_player->isPracticed(note))
        color.setAlpha(90);

      const KeySpan span = keySpan(note.midiId, width());
      // A small gap keeps repeated notes apart.
      const double bottom = yOf(note.start);
      const double top = qMin(yOf(note.end) + 2, bottom - 3);
      const QRectF bar(span.x + 1, top, span.width - 2, bottom - top);
      painter.setPen(Qt::NoPen);
      painter.setBrush(color);
      painter.drawRoundedRect(bar, 3, 3);

      const int fontSize = qMin(12, int(span.width * 0.62));
      if (_showNames && fontSize >= 7 && bar.height() > fontSize + 4) {
        QFont font = painter.font();
        font.setPixelSize(fontSize);
        painter.setFont(font);
        painter.setPen(Qt::white);
        painter.drawText(bar.adjusted(-4, 0, 4, -2),
                         Qt::AlignHCenter | Qt::AlignBottom,
                         Note::getNote(note.midiId).name());
      }
    }
  }

  if (!_player->song().pedal.empty())
    drawPedal(painter, now, now + VISIBLE_SECONDS);
}

void FallingNotesWidget::drawPedal(QPainter &painter, double from, double to) {
  painter.fillRect(QRect(0, 0, PEDAL_WIDTH, height()), Theme::LANE_LINE);
  painter.setPen(Qt::NoPen);
  painter.setBrush(Theme::PEDAL);
  const std::vector<PedalChange> &changes = _player->song().pedal;
  for (size_t i = 0; i < changes.size() && changes[i].time < to; i++) {
    const double end = i + 1 < changes.size() ? changes[i + 1].time
                                              : _player->song().duration;
    if (changes[i].value < PEDAL_DOWN || end <= from)
      continue;
    const double bottom = height() * (1 - (changes[i].time - from) / (to - from));
    const double top = height() * (1 - (end - from) / (to - from));
    // The gap shows a short lift between two presses.
    painter.drawRect(QRectF(0, top + 2, PEDAL_WIDTH, qMax(1.0, bottom - top - 2)));
  }

  QFont font = painter.font();
  font.setPixelSize(11);
  painter.setFont(font);
  painter.setPen(Theme::PEDAL);
  painter.drawText(QRectF(PEDAL_WIDTH + 4, height() - 20, 60, 16),
                   Qt::AlignLeft | Qt::AlignVCenter, tr("Pedal"));
}
