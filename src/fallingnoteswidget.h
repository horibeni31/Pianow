#ifndef FALLING_NOTES_WIDGET_H
#define FALLING_NOTES_WIDGET_H
#include <QWidget>

class QPainter;
class SongPlayer;

// Shows a song as bars that fall towards the keyboard below. A note starts when
// its bar reaches the lower edge. The strip on the left is the sustain pedal.
class FallingNotesWidget : public QWidget {
  Q_OBJECT
public:
  FallingNotesWidget(QWidget *parent = nullptr);

  // The player must outlive this widget. Call update() when it has changed.
  void setPlayer(const SongPlayer *player);
  void setShowNames(bool show);

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  void drawPedal(QPainter &painter, double from, double to);
  const SongPlayer *_player = nullptr;
  bool _showNames = false;
};

#endif
