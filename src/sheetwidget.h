#ifndef SHEET_WIDGET_H
#define SHEET_WIDGET_H
#include "src/score.h"
#include <QWidget>
#include <map>
#include <memory>
#include <vector>

class SongPlayer;

// Shows a song as sheet music that scrolls along with it. Click on a note to
// jump there.
class SheetWidget : public QWidget {
  Q_OBJECT
public:
  SheetWidget(QWidget *parent = nullptr);

  // The player must outlive this widget. Call follow() when it has changed.
  void setPlayer(const SongPlayer *player);
  void follow();
  // Makes the widget just high enough for one line of music.
  void setSingleLine(bool single);

  const Score *score() const { return _score.get(); }

signals:
  void seekRequested(double time);

protected:
  void paintEvent(QPaintEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;
  void wheelEvent(QWheelEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;

private:
  struct BarLayout {
    double left;
    double right;
    std::map<int, double> columns; // horizontal positions, by unit in the bar
  };
  // A line of music: two staves over the width of the widget.
  struct System {
    size_t firstBar;
    size_t lastBar; // inclusive
    double top;
    double height;
    double treble; // the top line of the treble staff
  };

  void layOut();
  std::map<int, double> naturalColumns(const ScoreBar &bar, double *width) const;
  double meterWidth(const ScoreBar &bar) const;
  size_t systemAt(size_t bar) const;
  size_t barAt(double beat) const;
  double xAt(size_t bar, double beat) const;
  double yAt(const System &system, Hand hand, int step) const;

  void drawSystem(QPainter &painter, const System &system);
  void drawStaves(QPainter &painter, const System &system);
  void drawBar(QPainter &painter, const System &system, size_t bar, Hand hand);
  void drawRest(QPainter &painter, const ScoreEvent &event, double x,
                double middle);
  void drawHeads(QPainter &painter, const System &system, size_t bar, Hand hand,
                 const ScoreEvent &event, double x, bool stemDown);
  void drawTies(QPainter &painter, const System &system, size_t bar, Hand hand,
                size_t event, bool stemDown);
  void drawOctaves(QPainter &painter, const System &system, Hand hand);
  void drawPedal(QPainter &painter, const System &system);
  QColor colorOf(const ScoreHead &head) const;
  const ScoreStaff &staff(size_t bar, Hand hand) const;

  const SongPlayer *_player = nullptr;
  std::unique_ptr<Score> _score;
  std::vector<BarLayout> _bars;
  std::vector<System> _systems;
  bool _singleLine = false;
  double _scroll = 0;
  double _followed = -1e9; // the position that was scrolled to
};

#endif
