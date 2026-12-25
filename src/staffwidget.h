#ifndef STAFF_H
#define STAFF_H
#include "src/key.h"
#include "src/midimessage.h"
#include <QWidget>
#include <set>
#include <vector>

namespace Ui {
class StaffWidget;
}

// A grand staff tall enough for all 88 keys.
class StaffWidget : public QWidget {
  Q_OBJECT
public:
  StaffWidget(QWidget *parent = nullptr);
  ~StaffWidget();

  void setKey(const Key &key);
  // Shows notes from left to right. Those in the same column are one chord.
  void setNotes(const std::vector<std::vector<Note>> &columns);
  // The column to play now. The ones before it have been played.
  void setCurrent(int column);
  // Stops showing a held key as wrong after the current column has changed.
  void acceptKey(int midiId);

protected:
  void paintEvent(QPaintEvent *event) override;

private slots:
  void onMidiEvent(const MidiMessage &message);
  void onConnectionChanged();

private:
  // A note as it's drawn: position, color and whether to write its accidental.
  struct Glyph {
    Note note;
    bool accidental;
    QColor color;
  };
  // Returns the horizontal position where the notes can start.
  double drawKeySignature(QPainter &painter, double x);
  // Draws notes on a shared stem.
  void drawChord(std::vector<Glyph> glyphs, QPainter &painter, double x,
                 const QColor &stemColor);
  void drawLedgerLines(int step, QPainter &painter, double x);
  // Vertical center of a note, in the widget's coordinates.
  double noteY(int step) const;

  double _gap = 0; // distance between two staff lines

  Key _key;
  std::vector<std::vector<Note>> _columns;
  int _current = 0;
  std::set<int> _pressed; // MIDI ids
  std::set<int> _accepted;
  Ui::StaffWidget *_ui;
};
#endif
