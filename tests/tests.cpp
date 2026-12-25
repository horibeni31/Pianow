#include "src/chord.h"
#include "src/deviceselection.h"
#include "src/exercise.h"
#include "src/key.h"
#include "src/mainwindow.h"
#include "src/midicontroller.h"
#include "src/practicedialog.h"
#include "src/practicestats.h"
#include "src/progressdialog.h"
#include "src/score.h"
#include "src/settings.h"
#include "src/settingsdialog.h"
#include "src/sheetwidget.h"
#include "src/song.h"
#include "src/songdialog.h"
#include "src/songplayer.h"
#include "src/theme.h"
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSettings>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

namespace {
QStringList names(const std::vector<Note> &notes) {
  QStringList ret;
  for (const Note &note : notes)
    ret << note.getStr();
  return ret;
}

QStringList names(const std::vector<Chord> &chords) {
  QStringList ret;
  for (const Chord &chord : chords)
    ret << chord.getStr();
  return ret;
}

void press(int id, bool pressed = true) {
  emit MidiController::GetInstance()->midiEvent(
      MidiMessage(Note::getNote(id), pressed));
}
void release(int id) { press(id, false); }

QString text(const QWidget &window, const char *label) {
  return window.findChild<QLabel *>(label)->text();
}

QByteArray chunk(const char *type, const QByteArray &content) {
  QByteArray ret(type);
  for (int shift : {24, 16, 8, 0})
    ret.append(char(content.size() >> shift));
  return ret + content;
}
// A MIDI file with 96 ticks per quarter note, from tracks in hexadecimal.
QByteArray midiFile(const QList<QByteArray> &tracks) {
  QByteArray ret = chunk("MThd", QByteArray::fromHex("000100010060"));
  for (const QByteArray &track : tracks)
    ret += chunk("MTrk", QByteArray::fromHex(track));
  return ret;
}

// Right hand: C4, then E4 and G4 together. Left hand: C3 all along.
Song testSong() {
  Song song;
  song.notes = {{48, 0, 3, 80, Hand::LEFT},
                {60, 0, 1, 80, Hand::RIGHT},
                {64, 1, 2, 80, Hand::RIGHT},
                {67, 1.01, 2, 80, Hand::RIGHT}};
  song.bars = {{0, 4, 4}, {2, 4, 4}};
  song.duration = 3;
  return song;
}

// Half a second per quarter note, so beats are easy to count.
Song songInBeats(const std::vector<Bar> &meters, int bars) {
  Song song;
  double beat = 0;
  for (int i = 0; i < bars; i++) {
    Bar bar = meters[std::min(size_t(i), meters.size() - 1)];
    bar.time = beat / 2;
    song.bars.push_back(bar);
    beat += 4.0 * bar.beats / bar.unit;
  }
  song.duration = beat / 2;
  return song;
}
void addNote(Song &song, int id, double beat, double beats,
             Hand hand = Hand::RIGHT) {
  song.notes.push_back({id, beat / 2, (beat + beats) / 2, 80, hand});
}

// Such as "C4:4 r:8 E4+G4:8. A4:2~", with ~ for a tie and 3 for a triplet.
QString written(const ScoreStaff &staff) {
  QStringList ret;
  for (const ScoreEvent &event : staff.events) {
    QStringList heads;
    for (const ScoreHead &head : event.heads)
      heads << head.note.getStr() + (head.accidental ? "!" : "");
    ret << (heads.isEmpty() ? QString("r") : heads.join("+")) + ":" +
               (event.wholeBar ? QString("bar")
                               : QString::number(event.value)) +
               (event.dotted ? "." : "") +
               (event.tuplet ? QString("(%1)").arg(event.tuplet) : "") +
               (event.tied ? "~" : "");
  }
  return ret.join(" ");
}

// Set PIANOW_SCREENSHOTS to a folder to look at the windows.
void screenshot(QWidget &window, const QString &name) {
  const QString folder = qEnvironmentVariable("PIANOW_SCREENSHOTS");
  if (folder.isEmpty())
    return;
  window.show();
  QCoreApplication::processEvents();
  window.grab().save(folder + "/" + name + ".png");
}

// The MIDI id of a displayed name, such as "Eb4".
int idOf(const QString &name) {
  for (int id = 21; id <= 108; id++) {
    for (int fifths : {0, Key::MIN_FIFTHS + 0, Key::MAX_FIFTHS + 0}) {
      if (Key(fifths).spell(id).getStr() == name)
        return id;
    }
  }
  return -1;
}
} // namespace

class Tests : public QObject {
  Q_OBJECT
private:
  QTemporaryDir _dir;

private slots:
  void initTestCase() {
    // Keeps the user's own settings and progress out of the tests.
    QCoreApplication::setOrganizationName("PianowTests");
    QCoreApplication::setApplicationName("PianowTests");
    QStandardPaths::setTestModeEnabled(true);
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, _dir.path());
    QFile::remove(
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
        "/progress.json");
    Theme::apply(*qApp);
  }
  void init() {
    Settings::getInstance()->setPracticeOptions(PracticeOptions());
    srand(1);
  }

  void identifiesChords_data() {
    QTest::addColumn<QList<int>>("ids");
    QTest::addColumn<QString>("name");
    QTest::newRow("major") << QList<int>{60, 64, 67} << "C";
    QTest::newRow("inversion") << QList<int>{64, 67, 72} << "C/E";
    QTest::newRow("flat bass") << QList<int>{63, 67, 72} << "Cm/Eb";
    QTest::newRow("Db major") << QList<int>{61, 65, 68} << "Db";
    QTest::newRow("C#m") << QList<int>{61, 64, 68} << "C#m";
    QTest::newRow("doubled") << QList<int>{36, 60, 64, 67, 70, 72} << "C7";
    QTest::newRow("m7") << QList<int>{57, 60, 64, 67} << "Am7";
    QTest::newRow("dim7") << QList<int>{59, 62, 65, 68} << "Bdim7";
    QTest::newRow("sus2") << QList<int>{60, 62, 67} << "Csus2";
    QTest::newRow("sus4") << QList<int>{55, 60, 62} << "Gsus4";
    QTest::newRow("two notes") << QList<int>{60, 67} << "";
    QTest::newRow("cluster") << QList<int>{60, 61, 62} << "";
    QTest::newRow("nothing") << QList<int>{} << "";
  }
  void identifiesChords() {
    QFETCH(QList<int>, ids);
    QFETCH(QString, name);
    QCOMPARE(Chord::identify(std::set<int>(ids.begin(), ids.end())), name);
  }

  void chordsToPractice() {
    QCOMPARE(names(Chord::all(Chord::TRIADS, Key(0), false, 28)),
             QStringList({"C", "F", "G", "Dm", "Em", "Am", "Bdim"}));
    QCOMPARE(Chord::all(Chord::INVERSIONS, Key(0), false, 28).size(),
             size_t(21));
    QCOMPARE(Chord::all(Chord::SEVENTHS, Key(0), false, 28).size(),
             size_t(21 + 28));
    QCOMPARE(names(Chord::all(Chord::TRIADS, Key(0), true, 28)).count("Cm"), 1);

    for (int fifths = Key::MIN_FIFTHS; fifths <= Key::MAX_FIFTHS; fifths++) {
      for (const Chord &chord :
           Chord::all(Chord::SEVENTHS, Key(fifths), true, 16)) {
        const std::vector<Note> notes = chord.notes();
        std::set<int> ids;
        for (size_t i = 0; i < notes.size(); i++) {
          ids.insert(notes[i].midiId());
          if (i > 0)
            QVERIFY(notes[i].midiId() > notes[i - 1].midiId());
        }
        QVERIFY(notes.front().step() >= 16 && notes.front().step() < 23);
        // Compared by sound: Gb and F# are the same keys.
        QVERIFY(!Chord::identify(ids).isEmpty());
      }
    }
  }

  void keys() {
    QCOMPARE(Key(2).name(), QString("D"));
    QCOMPARE(Key(-3).name(), QString("Eb"));
    QCOMPARE(Key(-6).name(), QString("Gb"));
    QCOMPARE(Key(6).name(), QString("F#"));
    QCOMPARE(Key(2).signature(), std::vector<Pitch>({F, C}));
    QCOMPARE(Key(-2).signature(), std::vector<Pitch>({B, E}));
    QCOMPARE(Key(-1).spell(70).getStr(), QString("Bb4"));
    QCOMPARE(Key(-1).spell(61).getStr(), QString("Db4"));
    QCOMPARE(Key(0).spell(61).getStr(), QString("C#4"));
    QCOMPARE(Key(-6).spell(71).getStr(), QString("Cb5"));
    QCOMPARE(Key(6).spell(65).getStr(), QString("E#4"));
    for (int fifths = Key::MIN_FIFTHS; fifths <= Key::MAX_FIFTHS; fifths++) {
      for (int id = 21; id <= 108; id++)
        QCOMPARE(Key(fifths).spell(id).midiId(), id);
    }
  }

  void notePools() {
    PracticeOptions options;
    QStringList notes = names(notePool(options));
    QCOMPARE(notes.first(), QString("C4"));
    QCOMPARE(notes.last(), QString("F5"));
    QCOMPARE(notes.size(), 11);

    options.staff = PracticeOptions::BASS;
    options.wideRange = true;
    notes = names(notePool(options));
    QCOMPARE(notes.first(), QString("C2"));
    QCOMPARE(notes.last(), QString("C4"));

    options.staff = PracticeOptions::TREBLE;
    options.chromatic = true;
    options.fifths = 1;
    notes = names(notePool(options));
    QVERIFY(notes.contains("F#4") && notes.contains("F4"));
    QVERIFY(notes.contains("Bb4") && !notes.contains("Fb4"));
    QCOMPARE(notes.removeDuplicates(), 0);
  }

  void exercises() {
    const PracticeStats stats(_dir.filePath("none.json"));
    for (int fifths = Key::MIN_FIFTHS; fifths <= Key::MAX_FIFTHS; fifths++) {
      for (int staff = 0; staff <= 2; staff++) {
        PracticeOptions options;
        options.fifths = fifths;
        options.staff = PracticeOptions::Staff(staff);
        options.chromatic = staff == 1;

        const Exercise scale =
            makeExercise(PracticeMode::SCALES, options, stats);
        QCOMPARE(scale.size(), size_t(8));
        QCOMPARE(scale.front().notes[0].name(), Key(fifths).name());
        QCOMPARE(std::abs(scale.front().notes[0].midiId() -
                          scale.back().notes[0].midiId()),
                 12);

        const Exercise melody =
            makeExercise(PracticeMode::MELODIES, options, stats);
        QCOMPARE(melody.size(), size_t(8));
        for (size_t i = 1; i < melody.size(); i++) {
          const Note a = melody[i - 1].notes[0], b = melody[i].notes[0];
          QVERIFY(a.midiId() != b.midiId());
          QVERIFY(std::abs(a.step() - b.step()) <= 4);
        }
      }
    }
    Exercise last;
    for (int i = 0; i < 200; i++) {
      const Exercise next = makeExercise(PracticeMode::NOTES,
                                         PracticeOptions(), stats, last);
      QVERIFY(last.empty() || next[0].id != last[0].id);
      last = next;
    }
  }

  void stats() {
    const QString path = _dir.filePath("sub/progress.json");
    {
      PracticeStats stats(path);
      for (int i = 0; i < 5; i++) {
        stats.record("C4", false, 1000);
        stats.record("D4", true, 1000);
        stats.record("E4", false, 5000);
      }
    }
    const PracticeStats stats(path); // saved and loaded
    QCOMPARE(stats.items()["D4"].answers, 5);
    QCOMPARE(stats.days().first().answers, 15);
    QCOMPARE(stats.days().first().missed, 5);
    const std::vector<double> weights = stats.weights({"C4", "D4", "E4"});
    QVERIFY(weights[1] > weights[2] && weights[2] > weights[0]);
    QCOMPARE(stats.weakest(5), std::vector<QString>({"D4", "E4"}));

    int missed = 0;
    for (int i = 0; i < 2000; i++)
      missed += makeExercise(PracticeMode::NOTES, PracticeOptions(),
                             stats)[0].id == "D4";
    QVERIFY(missed > 2000 / 11 * 3 / 2); // clearly more than its share
  }

  void damagedStats() {
    QFile file(_dir.filePath("damaged.json"));
    QVERIFY(file.open(QFile::WriteOnly));
    file.write("{\"items\": [");
    file.close();
    QVERIFY(PracticeStats(file.fileName()).items().isEmpty());
  }

  void devices() {
    const std::string through = "Midi Through:Port-0 14:0";
    const std::string piano = "Piano:MIDI 1 24:0", moved = "Piano:MIDI 1 28:0";
    const std::string other = "Other:MIDI 1 32:0";
    QCOMPARE(chooseDevice({}, piano, piano), std::string());
    QCOMPARE(chooseDevice({through, piano}, "", ""), piano);
    QCOMPARE(chooseDevice({through}, piano, ""), through);
    // The preferred piano comes back, with another port number.
    QCOMPARE(chooseDevice({through, moved}, piano, through), moved);
    QCOMPARE(chooseDevice({through, other, piano}, "", piano), piano);
    QCOMPARE(chooseDevice({through, piano}, "", through), piano);
    QCOMPARE(chooseDevice({through, piano}, through, piano), through);
  }

  void notePractice() {
    PracticeDialog dialog(PracticeMode::NOTES);
    screenshot(dialog, "notes");
    const QString goal = text(dialog, "lblGoal");
    const int id = idOf(goal);
    press(id + 12);
    QCOMPARE(text(dialog, "lblError"), QString("1"));
    release(id + 12);
    press(id);
    QCOMPARE(text(dialog, "lblPassed"), QString("1"));
    QCOMPARE(text(dialog, "lblGoal"), goal);
    release(id);
    QVERIFY(text(dialog, "lblGoal") != goal);
  }

  void hiddenNames() {
    PracticeOptions options;
    options.showNames = false;
    Settings::getInstance()->setPracticeOptions(options);
    PracticeDialog dialog(PracticeMode::NOTES);
    QCOMPARE(text(dialog, "lblGoal"), QString("?"));
    press(21); // A0 is never asked
    release(21);
    const int id = idOf(text(dialog, "lblGoal"));
    QVERIFY(id > 0); // shown after a mistake
    press(id);
    release(id);
    QCOMPARE(text(dialog, "lblPassed"), QString("1"));
    QCOMPARE(text(dialog, "lblGoal"), QString("?"));
  }

  void chordPractice() {
    PracticeOptions options;
    options.fifths = -3;
    options.chordLevel = Chord::SEVENTHS;
    options.chromatic = true;
    options.staff = PracticeOptions::BOTH;
    Settings::getInstance()->setPracticeOptions(options);
    PracticeDialog dialog(PracticeMode::CHORDS);

    // The goal has the lowest note in one of two places, find it by trying.
    const QString goal = text(dialog, "lblGoal");
    std::set<int> ids;
    for (int lowest : {16, 28}) {
      for (const Chord &chord :
           Chord::all(Chord::SEVENTHS, Key(-3), true, lowest)) {
        if (chord.getStr() != goal || text(dialog, "lblPassed") != "0")
          continue;
        ids.clear();
        for (const Note &note : chord.notes())
          ids.insert(note.midiId());
        for (int id : ids)
          press(id);
        screenshot(dialog, "chords");
        if (text(dialog, "lblPassed") == "0") {
          QCOMPARE(text(dialog, "lblError"), QString("1")); // not one per key
          for (int id : ids)
            release(id);
        }
      }
    }
    QCOMPARE(text(dialog, "lblPassed"), QString("1"));
    for (int id : ids) {
      QCOMPARE(text(dialog, "lblGoal"), goal);
      release(id);
    }
    QVERIFY(text(dialog, "lblGoal") != goal);
    for (int id : {60, 61, 62, 66})
      press(id);
    screenshot(dialog, "chords_wrong");
    for (int id : {60, 61, 62, 66})
      release(id);
  }

  void legatoScale() {
    PracticeOptions options;
    options.fifths = 6;
    Settings::getInstance()->setPracticeOptions(options);
    PracticeDialog dialog(PracticeMode::SCALES);
    int previous = -1;
    for (int i = 0; i < 8; i++) {
      const int id = idOf(text(dialog, "lblGoal"));
      press(id); // before releasing the previous one
      if (previous >= 0)
        release(previous);
      previous = id;
      if (i == 3)
        screenshot(dialog, "scales");
    }
    QCOMPARE(text(dialog, "lblPassed"), QString("8"));
    QCOMPARE(text(dialog, "lblError"), QString("0"));
    release(previous);
  }

  void melodyScreenshot() {
    PracticeOptions options;
    options.staff = PracticeOptions::BOTH;
    options.wideRange = options.chromatic = true;
    options.fifths = 2;
    Settings::getInstance()->setPracticeOptions(options);
    PracticeDialog dialog(PracticeMode::MELODIES);
    const int id = idOf(text(dialog, "lblGoal"));
    press(id);
    press(id + 3);
    screenshot(dialog, "melodies");
    release(id);
    release(id + 3);
  }

  void disconnectReleasesKeys() {
    PracticeDialog dialog(PracticeMode::NOTES);
    const QString goal = text(dialog, "lblGoal");
    press(idOf(goal));
    QCOMPARE(text(dialog, "lblGoal"), goal);
    emit MidiController::GetInstance()->connectionChanged();
    QVERIFY(text(dialog, "lblGoal") != goal);
  }

  void settingsDialog() {
    SettingsDialog dialog;
    screenshot(dialog, "settings");
    dialog.findChild<QComboBox *>("cmbStaff")->setCurrentIndex(1);
    dialog.findChild<QComboBox *>("cmbKey")->setCurrentIndex(0);
    dialog.findChild<QCheckBox *>("chkNames")->setChecked(false);
    dialog.accept();
    const PracticeOptions options =
        Settings::getInstance()->practiceOptions();
    QCOMPARE(int(options.staff), int(PracticeOptions::BASS));
    QCOMPARE(options.fifths, -6);
    QVERIFY(!options.showNames);
  }

  void progressDialog() {
    ProgressDialog dialog(PracticeStats(_dir.filePath("sub/progress.json")));
    screenshot(dialog, "progress");
    QCOMPARE(dialog.findChild<QTableWidget *>("tblDays")->rowCount(), 1);
    QCOMPARE(dialog.findChild<QTableWidget *>("tblWeakest")->rowCount(), 2);
    ProgressDialog empty(PracticeStats(_dir.filePath("none.json")));
    QVERIFY(empty.findChild<QTableWidget *>("tblDays")->isHidden());
  }

  void parsesSong() {
    // Half a second per quarter, then a whole one from the second quarter on.
    const QByteArray tempo = "00ff510307a120 00ff58040302 1808"
                             "60ff51030f4240 00ff2f00";
    // Running status, and note on with zero velocity as the release.
    const QByteArray left = "00ff03094c6566742048616e64"
                            "00903050 60 3000 00 3250 60 3200 00ff2f00";
    const QByteArray right = "00ff030a52696768742048616e64"
                             "00913c50 60813c00 00ff2f00";
    QString error;
    const Song song = Song::parse(midiFile({tempo, right, left}), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(song.notes.size(), size_t(3));
    QCOMPARE(song.notes[0].midiId, 60);
    QVERIFY(song.notes[0].hand == Hand::RIGHT);
    QVERIFY(song.notes[1].hand == Hand::LEFT);
    QCOMPARE(song.notes[1].end, 0.5);
    QCOMPARE(song.notes[2].midiId, 50);
    QCOMPARE(song.notes[2].start, 0.5);
    QCOMPARE(song.notes[2].end, 1.5);
    QCOMPARE(song.duration, 1.5);
    QCOMPARE(song.bars.size(), size_t(1)); // 3/4
  }

  void guessesHands() {
    QString error;
    // Two tracks without names, both above middle C.
    Song song = Song::parse(
        midiFile({"00903e5060803e00", "0090485060804800"}), &error);
    QVERIFY(song.notes[0].hand == Hand::LEFT);
    QVERIFY(song.notes[1].hand == Hand::RIGHT);
    // One track: split at middle C.
    song = Song::parse(midiFile({"00903050 003c50 60803000 003c00"}), &error);
    QVERIFY(song.notes[0].hand == Hand::LEFT);
    QVERIFY(song.notes[1].hand == Hand::RIGHT);
  }

  void parsesPedal() {
    // Both hands have it, the left one lifts it later. The other controller is
    // the volume.
    const QByteArray right = "00b0407f 000740 00903c50 60b04000 00903c00";
    const QByteArray left = "00b1407f 00913050 60913000 60b14000";
    QString error;
    const Song song = Song::parse(midiFile({right, left}), &error);
    QCOMPARE(song.pedal.size(), size_t(2));
    QCOMPARE(song.pedal[0].time, 0.0);
    QCOMPARE(song.pedal[0].value, 127);
    QCOMPARE(song.pedal[1].time, 1.0);
    QCOMPARE(song.pedal[1].value, 0);
  }

  void playsPedal() {
    Song song = testSong();
    song.pedal = {{0, 127}, {1, 0}, {1.02, 127}, {2.5, 0}};
    SongOptions options;
    options.hands = SongOptions::NONE;
    SongPlayer player(song, options);
    player.advance(2.5); // to 0.5
    QCOMPARE(player.pedal(), 127);
    // A quick lift isn't lost, even within one step, and comes after the
    // release and before the new note.
    QString order;
    for (const SongPlayer::Event &event : player.advance(1)) {
      if (event.type == SongPlayer::Event::PEDAL)
        order += event.value ? "down " : "up ";
      else
        order += QString("%1%2 ").arg(event.value ? "+" : "-").arg(event.midiId);
    }
    QCOMPARE(order, QString("-60 up +64 +67 down "));

    player.seek(0.5);
    QCOMPARE(player.pedal(), 127);
    player.seek(2.8);
    QCOMPARE(player.pedal(), 0);
    options.hands = SongOptions::BOTH;
    player.setOptions(options);
    player.seek(0.5);
    QCOMPARE(player.pedal(), 0);
    for (const SongPlayer::Event &event : player.advance(0.6))
      QVERIFY(event.type != SongPlayer::Event::PEDAL);
  }

  void damagedSongs() {
    QString error;
    QVERIFY(Song::parse("", &error).notes.empty());
    QVERIFY(!error.isEmpty());
    error.clear();
    QVERIFY(Song::parse("RIFF....", &error).notes.empty());
    QVERIFY(!error.isEmpty());
    error.clear();
    // Only drums.
    QVERIFY(Song::parse(midiFile({"0099245060892400"}), &error).notes.empty());
    QVERIFY(!error.isEmpty());

    // Cut off or altered anywhere, it must not crash or hang.
    const QByteArray whole = midiFile(
        {"00ff510307a12000ff580403021808", "00903c50603c00004050604000"});
    for (int i = 0; i < whole.size(); i++) {
      Song::parse(whole.left(i), &error);
      for (int value : {0x00, 0x7F, 0x80, 0xFF}) {
        QByteArray altered = whole;
        altered[i] = char(value);
        Song::parse(altered, &error);
      }
    }
  }

  void songWaits() {
    SongOptions options;
    options.hands = SongOptions::RIGHT;
    SongPlayer player(testSong(), options);
    player.advance(10);
    QCOMPARE(player.position(), 0.0);
    QCOMPARE(player.press(62), SongPlayer::WRONG);
    QCOMPARE(player.press(60), SongPlayer::RIGHT);
    // The left hand continues with the song.
    const std::vector<SongPlayer::Event> events = player.advance(0.5);
    QCOMPARE(events.size(), size_t(1));
    QCOMPARE(events[0].midiId, 48);
    QCOMPARE(player.press(64), SongPlayer::WRONG); // too early
    player.advance(10);
    QCOMPARE(player.position(), 1.0);
    QCOMPARE(player.current().size(), size_t(3)); // the chord, and C3
    QCOMPARE(player.press(67), SongPlayer::RIGHT);
    player.advance(10);
    QCOMPARE(player.position(), 1.0);
    QCOMPARE(player.press(64), SongPlayer::RIGHT);
    player.advance(10);
    QVERIFY(player.finished());
    QCOMPARE(player.hits(), 3);
    QCOMPARE(player.mistakes(), 2);
  }

  void songKeepsGoing() {
    SongOptions options;
    options.wait = false;
    options.speed = 50;
    SongPlayer player(testSong(), options);
    player.advance(4); // through the lead-in
    QCOMPARE(player.position(), 0.0);
    QCOMPARE(player.press(60), SongPlayer::RIGHT);
    player.advance(1);
    QCOMPARE(player.hits(), 1);
    QCOMPARE(player.mistakes(), 1); // C3
    player.advance(10);
    QVERIFY(player.finished());
    QCOMPARE(player.mistakes(), 3);

    // Jumping back asks again, but only from there.
    player.seek(0.5);
    QCOMPARE(player.press(60), SongPlayer::WRONG);
    QCOMPARE(player.state(2), SongPlayer::PENDING);
    player.restart();
    QCOMPARE(player.hits() + player.mistakes(), 0);
  }

  void songChangesHands() {
    SongOptions options;
    options.hands = SongOptions::NONE;
    SongPlayer player(testSong(), options);
    QCOMPARE(player.advance(3.5).size(), size_t(5)); // C3 is still held
    QCOMPARE(player.press(20), SongPlayer::IGNORED);
    // Notes from before the change aren't waited for.
    options.hands = SongOptions::BOTH;
    player.setOptions(options);
    player.advance(10);
    QVERIFY(player.finished());
    QCOMPARE(player.mistakes(), 0);
  }

  void songDialog() {
    SongOptions options;
    options.hands = SongOptions::RIGHT;
    Settings::getInstance()->setSongOptions(options);
    SongDialog dialog(testSong(), "Test song");
    press(61); // doesn't count while paused
    release(61);
    QCOMPARE(text(dialog, "lblError"), QString("0"));
    dialog.findChild<QSlider *>("slider")->setValue(10);
    dialog.findChild<QPushButton *>("btnPlay")->click();
    press(61);
    press(64);
    press(67);
    QCOMPARE(text(dialog, "lblError"), QString("1"));
    QCOMPARE(text(dialog, "lblPassed"), QString("2"));
    screenshot(dialog, "song_test");
    for (int id : {61, 64, 67})
      release(id);
    dialog.findChild<QComboBox *>("cmbHands")->setCurrentIndex(2);
    QCOMPARE(int(Settings::getInstance()->songOptions().hands),
             int(SongOptions::LEFT));
  }

  void writesRhythm() {
    Song song = songInBeats({{0, 4, 4}}, 3);
    addNote(song, 60, 0.03, 0.9); // a bit late and short: still a quarter
    addNote(song, 64, 0.98, 0.4);
    addNote(song, 67, 1.52, 1.4); // off the beat
    addNote(song, 72, 3, 3);      // into the next bar
    addNote(song, 60, 6, 0.2);    // short, then silence
    const Score score(song);
    QCOMPARE(score.bars.size(), size_t(3));
    QCOMPARE(written(score.bars[0].right),
             QString("C4:4 E4:8 G4:8~ G4:4 C5:4~"));
    QCOMPARE(written(score.bars[1].right), QString("C5:2 C4:8 r:8 r:4"));
    QCOMPARE(written(score.bars[2].right), QString("r:bar"));
    QCOMPARE(written(score.bars[0].left), QString("r:bar"));
  }

  void writesTuplets() {
    Song song = songInBeats({{0, 2, 4}}, 2);
    for (int i = 0; i < 3; i++)
      addNote(song, 60 + i * 2, i / 3.0 + 0.01, 0.3);
    for (int i = 0; i < 4; i++)
      addNote(song, 60 + i, 1 + i / 4.0, 0.25);
    for (int i = 0; i < 6; i++)
      addNote(song, 60 + i % 2 * 2, 2 + i / 6.0, 0.16);
    addNote(song, 60, 3, 0.75);
    addNote(song, 62, 3.75, 0.25);
    const Score score(song);
    QCOMPARE(written(score.bars[0].right),
             QString("C4:8(3) D4:8(3) E4:8(3) C4:16 C#4!:16 D4:16 D#4!:16"));
    QCOMPARE(written(score.bars[1].right),
             QString("C4:16(6) D4:16(6) C4:16(6) D4:16(6) C4:16(6) D4:16(6) "
                     "C4:8. D4:16"));
  }

  void writesCompoundMeter() {
    Song song = songInBeats({{0, 6, 8}, {0, 3, 4}}, 2);
    addNote(song, 60, 0, 1.5);
    for (int i = 0; i < 3; i++)
      addNote(song, 64 + i, 1.5 + i * 0.5, 0.5);
    addNote(song, 60, 3, 3);
    const Score score(song);
    QCOMPARE(written(score.bars[0].right),
             QString("C4:4. E4:8 F4:8 F#4!:8"));
    QCOMPARE(score.bars[0].beam, 36);
    QVERIFY(score.bars[1].showMeter);
    QCOMPARE(written(score.bars[1].right), QString("C4:2."));
  }

  void writesAccidentals() {
    // G major, with an F natural that lasts for the rest of the bar.
    Song song = songInBeats({{0, 4, 4}}, 4);
    const int scale[] = {67, 69, 71, 72, 74, 76, 78, 79};
    for (int i = 0; i < 8; i++)
      addNote(song, scale[i], i, 1);
    const int altered[] = {77, 77, 78, 78, 78};
    for (int i = 0; i < 5; i++)
      addNote(song, altered[i], 8 + i, 1);
    const Score score(song);
    QCOMPARE(score.key.name(), QString("G"));
    QCOMPARE(written(score.bars[1].right), QString("D5:4 E5:4 F#5:4 G5:4"));
    QCOMPARE(written(score.bars[2].right), QString("F5!:4 F5:4 F#5!:4 F#5:4"));
    QCOMPARE(written(score.bars[3].right), QString("F#5:4 r:4 r:2"));
    song.fifths = -2; // the file knows better
    QCOMPARE(Score(song).key.name(), QString("Bb"));
  }

  // Whatever the notes, each bar must be exactly full.
  void barsAddUp() {
    const std::vector<Bar> meters = {{0, 4, 4}, {0, 3, 8}, {0, 7, 8},
                                     {0, 5, 4}, {0, 9, 8}, {0, 3, 16},
                                     {0, 1, 64}, {0, 2, 2}};
    for (int round = 0; round < 200; round++) {
      Song song = songInBeats(meters, 12);
      for (int i = 0; i < 80; i++)
        addNote(song, 21 + rand() % 88, rand() % 4000 / 100.0,
                rand() % 300 / 100.0, rand() % 2 ? Hand::RIGHT : Hand::LEFT);
      std::sort(song.notes.begin(), song.notes.end(),
                [](const SongNote &a, const SongNote &b) {
                  return a.start < b.start;
                });
      const Score score(song);
      for (const ScoreBar &bar : score.bars) {
        for (const ScoreStaff *staff : {&bar.right, &bar.left}) {
          int position = 0;
          for (const ScoreEvent &event : staff->events) {
            QCOMPARE(event.start, position);
            QVERIFY(event.length > 0);
            position += event.length;
          }
          QCOMPARE(position, bar.length);
        }
      }
    }
  }

  void sheetWidget() {
    // A bit of everything, to look at the screenshot.
    Song song = songInBeats({{0, 4, 4}, {0, 4, 4}, {0, 4, 4}, {0, 6, 8},
                             {0, 3, 4}}, 7);
    for (int i = 0; i < 3; i++)
      addNote(song, 64 + i * 2, i / 3.0, 0.33);
    for (int i = 0; i < 6; i++)
      addNote(song, 72 + i % 3, 1 + i / 6.0, 0.16);
    addNote(song, 60, 2, 2);
    addNote(song, 62, 2, 2);
    addNote(song, 64, 2, 2);
    for (int i = 0; i < 8; i++)
      addNote(song, 90 + i * 2, 4 + i / 2.0, 0.5);
    for (int i = 0; i < 8; i++)
      addNote(song, 60 + i, 8 + i / 8.0, 0.12);
    addNote(song, 70, 9.5, 6);
    addNote(song, 71, 9.5, 6);
    addNote(song, 60, 0, 0.75, Hand::LEFT);
    addNote(song, 55, 0.75, 0.25, Hand::LEFT);
    addNote(song, 48, 1, 0.1, Hand::LEFT);
    addNote(song, 24, 4, 1, Hand::LEFT);
    addNote(song, 26, 5, 2.9, Hand::LEFT);
    for (int i = 0; i < 6; i++)
      addNote(song, 50 + i, 12 + i / 2.0, 0.5, Hand::LEFT);
    song.pedal = {{0, 127}, {1.9, 0}, {2, 127}, {7, 0}};
    std::stable_sort(song.notes.begin(), song.notes.end(),
                     [](const SongNote &a, const SongNote &b) {
                       return a.start < b.start;
                     });
    const SongPlayer player(song, SongOptions());
    SheetWidget sheet;
    sheet.resize(900, 700);
    sheet.setPlayer(&player);
    screenshot(sheet, "sheet");
    QCOMPARE(sheet.score()->bars[1].right.octaves, 1);
    QCOMPARE(sheet.score()->bars[1].left.octaves, -1);

    // A click at the left end goes to the first note.
    QSignalSpy seeks(&sheet, &SheetWidget::seekRequested);
    QTest::mouseClick(&sheet, Qt::LeftButton, Qt::NoModifier, QPoint(5, 80));
    QCOMPARE(seeks.count(), 1);
    QCOMPARE(seeks[0][0].toDouble(), 0.0);

    // Nothing to show must not crash either.
    const SongPlayer empty((Song()), SongOptions());
    SheetWidget nothing;
    nothing.setPlayer(&empty);
    nothing.setSingleLine(true);
    nothing.resize(50, 50);
    nothing.grab();
  }

  void songViews() {
    SongDialog dialog(testSong(), "Test song");
    dialog.show();
    QWidget *falling = dialog.findChild<QWidget *>("fallingNotes");
    QWidget *sheet = dialog.findChild<QWidget *>("sheet");
    QComboBox *view = dialog.findChild<QComboBox *>("cmbView");
    QVERIFY(falling->isVisible() && !sheet->isVisible());
    view->setCurrentIndex(1);
    QVERIFY(falling->isVisible() && sheet->isVisible());
    QCoreApplication::processEvents();
    const int line = sheet->height();
    view->setCurrentIndex(2);
    QVERIFY(!falling->isVisible() && sheet->isVisible());
    QCoreApplication::processEvents();
    QVERIFY(sheet->height() > line);
    QVERIFY(Settings::getInstance()->songView() == SongView::SHEET);
    Settings::getInstance()->setSongView(SongView::FALLING_NOTES);
  }

  void homeNamesChords() {
    MainWindow window;
    for (int id : {57, 60, 64, 67})
      press(id);
    QCOMPARE(text(window, "lblChord"), QString("Am7"));
    screenshot(window, "home");
    for (int id : {57, 60, 64, 67})
      release(id);
    QCOMPARE(text(window, "lblChord"), QString());
  }
};

QTEST_MAIN(Tests)
#include "tests.moc"
