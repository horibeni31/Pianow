#include "src/notation.h"
#include <QPainter>
#include <QPixmapCache>
#include <cstdlib>

void Notation::drawClef(QPainter &painter, Clef clef, double x, double lineY,
                        double gap) {
  // Heights, and how far down the marked line is.
  const double height = gap * (clef == TREBLE ? 7 : 3.6);
  const double line = clef == TREBLE ? 0.65 : 0.31;
  const double ratio = painter.device()->devicePixelRatioF();

  // Scaled beforehand: QPainter alone leaves jagged edges when shrinking this
  // much.
  const QString key =
      QString("clef-%1-%2").arg(clef).arg(qRound(height * ratio));
  QPixmap pixmap;
  if (!QPixmapCache::find(key, &pixmap)) {
    const QImage image(clef == TREBLE ? ":/resources/treble.png"
                                      : ":/resources/bass.png");
    pixmap = QPixmap::fromImage(image.scaledToHeight(
        qMax(1, qRound(height * ratio)), Qt::SmoothTransformation));
    QPixmapCache::insert(key, pixmap);
  }
  if (pixmap.isNull())
    return;
  const QSizeF size(height * pixmap.width() / pixmap.height(), height);
  painter.drawPixmap(QRectF(QPointF(x, lineY - height * line), size), pixmap,
                     QRectF(pixmap.rect()));
}

void Notation::drawAccidental(QPainter &painter, Accidental accidental,
                              const QPointF &center, double gap,
                              const QColor &color) {
  QFont font = painter.font();
  font.setPixelSize(qMax(1, int(gap * 1.7)));
  font.setBold(false);
  font.setItalic(false);
  painter.setFont(font);
  painter.setPen(color);
  const QChar symbol(accidental == SHARP  ? 0x266F
                     : accidental == FLAT ? 0x266D
                                          : 0x266E);
  painter.drawText(QRectF(center.x() - gap * 0.75, center.y() - gap * 1.5,
                          gap * 1.5, gap * 3),
                   Qt::AlignCenter, symbol);
}

void Notation::drawHead(QPainter &painter, const QPointF &center, double gap,
                        const QColor &color, bool open) {
  painter.save();
  painter.translate(center);
  painter.rotate(-18);
  if (open) {
    painter.setPen(QPen(color, gap * 0.2));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QPointF(0, 0), gap * 0.56, gap * 0.36);
  } else {
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawEllipse(QPointF(0, 0), gap * 0.64, gap * 0.46);
  }
  painter.restore();
}

std::vector<int> Notation::signatureSteps(const Key &key) {
  const int highest = key.fifths() > 0 ? 39 : 37; // G5, E5
  std::vector<int> ret;
  for (Pitch pitch : key.signature()) {
    int step = highest;
    while (step % 7 != pitch)
      step--;
    ret.push_back(step);
  }
  return ret;
}

std::vector<bool> Notation::headsAside(const std::vector<int> &steps,
                                       bool stemDown) {
  std::vector<bool> ret(steps.size(), false);
  bool aside = false;
  for (size_t i = 1; i < steps.size(); i++) {
    // Counted from the end of the chord that the stem starts at.
    const size_t n = stemDown ? steps.size() - 1 - i : i;
    const size_t previous = stemDown ? n + 1 : n - 1;
    aside = !aside && std::abs(steps[n] - steps[previous]) <= 1;
    ret[n] = aside;
  }
  return ret;
}

std::vector<int>
Notation::accidentalColumns(const std::vector<int> &steps,
                            const std::vector<bool> &hasAccidental) {
  std::vector<int> ret(steps.size(), -1);
  std::vector<int> lowest; // in each column
  // From the top, which is the usual order.
  for (size_t i = steps.size(); i-- > 0;) {
    if (!hasAccidental[i])
      continue;
    size_t column = 0;
    while (column < lowest.size() && lowest[column] - steps[i] < 5)
      column++;
    if (column == lowest.size())
      lowest.push_back(steps[i]);
    lowest[column] = steps[i];
    ret[i] = int(column);
  }
  return ret;
}
