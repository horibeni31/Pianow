#ifndef STAFF_H
#define STAFF_H
#include "src/midimessage.h"
#include <QImage>
#include <QWidget>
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

  void AddNote(Note n, bool fixed = false);
  void RemoveNote(Note n, bool fixed = false);

protected:
  void paintEvent(QPaintEvent *event) override;

private slots:
  void onMidiEvent(const MidiMessage &message);

private:
  // accidentalShift moves the accidental further left of the note.
  void drawNote(const Note &n, QPainter &painter, double x, const QColor &color,
                double accidentalShift = 0);
  // Draws the stem shared by all notes between two steps.
  void drawStem(int low, int high, QPainter &painter, double x,
                const QColor &color);
  // Draws the fixed notes as one chord.
  void drawFixNotes(QPainter &painter, double x);
  // Vertical center of a note, in the widget's coordinates.
  double noteY(int step) const;

  double _gap = 0; // distance between two staff lines

  QImage treble;
  QImage bass;
  std::vector<Note> pressedNotes;
  std::vector<Note> fixNotes;
  Ui::StaffWidget *_ui;
};
#endif
