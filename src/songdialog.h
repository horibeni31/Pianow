#ifndef SONG_DIALOG_H
#define SONG_DIALOG_H
#include "src/midimessage.h"
#include "src/songplayer.h"
#include <QDialog>
#include <QElapsedTimer>
#include <QTimer>
#include <set>

namespace Ui {
class SongDialog;
}

// Practice a song with falling notes, sheet music or both.
class SongDialog : public QDialog {
  Q_OBJECT
public:
  SongDialog(const Song &song, const QString &title, QWidget *parent = nullptr);
  ~SongDialog();

private slots:
  void on_btnPlay_clicked();
  void on_btnRestart_clicked();
  void on_slider_valueChanged(int value);
  void onOptionsChanged();
  void onViewChanged();
  void seek(double time);
  void onTick();
  void onMidiEvent(const MidiMessage &message);
  void onConnectionChanged();

private:
  void setPlaying(bool playing);
  void setPedal(int value);
  void silence();
  void showState();

  Ui::SongDialog *_ui;
  SongPlayer _player;
  QTimer _timer;
  QElapsedTimer _sinceTick;
  std::set<int> _sounding; // keys the piano was told to play
  int _pedal = 0;          // where the piano was told to hold it
};

#endif
