#ifndef NOTATION_H
#define NOTATION_H
#include "src/key.h"
#include "src/note.h"
#include <QColor>
#include <QPointF>
#include <vector>

class QPainter;

// Drawing and placement rules shared by the widgets that show a staff. Sizes
// are in gaps: the distance between two staff lines.
namespace Notation {
enum Clef { TREBLE, BASS };

// lineY is the line the clef marks: G4 for treble, F3 for bass.
void drawClef(QPainter &painter, Clef clef, double x, double lineY, double gap);
void drawAccidental(QPainter &painter, Accidental accidental,
                    const QPointF &center, double gap, const QColor &color);
// A note head without its stem. Open ones are for half notes and longer.
void drawHead(QPainter &painter, const QPointF &center, double gap,
              const QColor &color, bool open = false);

// Where the accidentals of a key signature go on the treble staff, as
// Note::step(). The bass staff has them 14 steps lower.
std::vector<int> signatureSteps(const Key &key);

// Neighbouring notes don't fit above each other: tells which ones go to the far
// side of the stem. Steps are ascending.
std::vector<bool> headsAside(const std::vector<int> &steps, bool stemDown);
// Distributes accidentals over columns so they don't overlap, 0 is the closest
// to the notes. Notes without one get -1. Steps are ascending.
std::vector<int> accidentalColumns(const std::vector<int> &steps,
                                   const std::vector<bool> &hasAccidental);
} // namespace Notation

#endif
