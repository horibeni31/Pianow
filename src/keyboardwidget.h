#ifndef KEYBOARD_WIDGET_H
#define KEYBOARD_WIDGET_H
#include "src/midimessage.h"
#include <QColor>
#include <QWidget>
#include <map>
#include <set>

// An 88 key piano keyboard showing the keys that are held down.
class KeyboardWidget : public QWidget {
  Q_OBJECT
public:
  KeyboardWidget(QWidget *parent = nullptr);

  // From then on, held keys are colored as right or wrong.
  void setGoal(const std::set<int> &midiIds);
  void clearGoal();
  // Colors a held key as right until it's released, whatever the goal is.
  void acceptKey(int midiId);
  // Colors for keys that aren't held.
  void setHints(const std::map<int, QColor> &colors);

  QSize sizeHint() const override;

protected:
  void paintEvent(QPaintEvent *event) override;

private slots:
  void onMidiEvent(const MidiMessage &message);
  void onConnectionChanged();

private:
  QColor keyColor(int midiId, const QColor &idle) const;

  std::set<int> _pressed;
  std::set<int> _accepted;
  std::set<int> _goal;
  bool _judging = false;
  std::map<int, QColor> _hints;
};

#endif
