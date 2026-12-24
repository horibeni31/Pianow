#ifndef KEYBOARD_WIDGET_H
#define KEYBOARD_WIDGET_H
#include "src/midimessage.h"
#include <QWidget>
#include <set>

// An 88 key piano keyboard showing the keys that are held down.
class KeyboardWidget : public QWidget {
  Q_OBJECT
public:
  KeyboardWidget(QWidget *parent = nullptr);

  // With a goal set, held keys are colored as right or wrong.
  void setGoal(int midiId);

  QSize sizeHint() const override;

protected:
  void paintEvent(QPaintEvent *event) override;

private slots:
  void onMidiEvent(const MidiMessage &message);

private:
  QColor pressedColor(int midiId) const;

  std::set<int> _pressed;
  int _goal = -1;
};

#endif
