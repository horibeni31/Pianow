#include "src/song.h"
#include "src/keyboardlayout.h"
#include <QCoreApplication>
#include <QFile>
#include <algorithm>
#include <map>

namespace {
const int DRUM_CHANNEL = 9;
const int SUSTAIN_PEDAL = 64; // controller number
const int DEFAULT_TEMPO = 500000; // microseconds per quarter note
const size_t MAX_BARS = 100000;   // only a damaged file has more

// Reads past the end return zeros, check atEnd().
class Reader {
public:
  Reader(const QByteArray &data) : _data(data) {}
  bool atEnd() const { return _pos >= _data.size(); }
  int peek() const { return atEnd() ? 0 : quint8(_data[_pos]); }
  int byte() {
    const int ret = peek();
    _pos++;
    return ret;
  }
  quint32 number(int bytes) {
    quint32 ret = 0;
    while (bytes-- > 0)
      ret = ret << 8 | quint32(byte());
    return ret;
  }
  // Seven bits per byte, the high bit marks that more follow.
  int variable() {
    int ret = 0;
    for (int i = 0; i < 4; i++) {
      const int b = byte();
      ret = ret << 7 | (b & 0x7F);
      if (!(b & 0x80))
        break;
    }
    return ret;
  }
  QByteArray bytes(quint32 count) {
    const int available = std::max(0, int(_data.size()) - _pos);
    const int size = int(std::min(count, quint32(available)));
    const QByteArray ret = _data.mid(_pos, size);
    _pos += size;
    return ret;
  }

private:
  const QByteArray _data;
  int _pos = 0;
};

struct RawNote {
  int midiId;
  qint64 start;
  qint64 end;
  int velocity;
};

// The notes of one channel in one track, usually one hand.
struct Part {
  QString name;
  std::vector<RawNote> notes;

  double averagePitch() const {
    double sum = 0;
    for (const RawNote &note : notes)
      sum += note.midiId;
    return sum / notes.size();
  }
};

struct RawPedal {
  qint64 tick;
  int source; // tells tracks and channels apart
  int value;
};

struct File {
  std::vector<Part> parts;
  std::vector<RawPedal> pedal;
  int tracks = 0;
  std::map<qint64, int> tempos;    // by tick
  std::map<qint64, std::pair<int, int>> meters; // by tick
  int fifths = 0;
};

void readTrack(const QByteArray &data, File &file) {
  Reader reader(data);
  std::map<int, Part> channels;
  std::map<std::pair<int, int>, RawNote> open; // by channel and key
  QString name;
  qint64 tick = 0;
  int status = 0;
  const int track = file.tracks++;

  const auto close = [&](std::pair<int, int> key) {
    const auto it = open.find(key);
    if (it == open.end())
      return;
    it->second.end = tick;
    channels[key.first].notes.push_back(it->second);
    open.erase(it);
  };

  while (!reader.atEnd()) {
    tick += reader.variable();
    // Without a new status byte the last one still counts.
    if (reader.peek() & 0x80)
      status = reader.byte();

    if (status == 0xFF) {
      const int type = reader.byte();
      const QByteArray content = reader.bytes(quint32(reader.variable()));
      Reader value(content);
      if (type == 0x03 && name.isEmpty()) {
        name = QString::fromUtf8(content);
      } else if (type == 0x51 && content.size() == 3) {
        file.tempos[tick] = std::max(1, int(value.number(3)));
      } else if (type == 0x58 && content.size() >= 2) {
        const int beats = value.byte();
        const int unit = value.byte(); // as a power of two
        if (beats > 0 && unit <= 6)
          file.meters[tick] = {beats, 1 << unit};
      } else if (type == 0x59 && content.size() == 2 && file.fifths == 0) {
        file.fifths = std::max(-7, std::min(7, int(qint8(value.byte()))));
      } else if (type == 0x2F) {
        break;
      }
      continue;
    }
    if (status == 0xF0 || status == 0xF7) {
      reader.bytes(quint32(reader.variable()));
      continue;
    }

    const int type = status & 0xF0;
    const int channel = status & 0x0F;
    const int first = reader.byte() & 0x7F;
    // Program changes and channel pressure have only one data byte.
    const int second =
        type == 0xC0 || type == 0xD0 ? 0 : reader.byte() & 0x7F;
    if (type == 0xB0 && first == SUSTAIN_PEDAL && channel != DRUM_CHANNEL)
      file.pedal.push_back({tick, track * 16 + channel, second});
    if (type != 0x80 && type != 0x90)
      continue;
    // Also when a key is struck again without having been released.
    close({channel, first});
    if (type == 0x90 && second > 0 && channel != DRUM_CHANNEL &&
        first >= FIRST_KEY && first <= LAST_KEY)
      open[{channel, first}] = RawNote{first, tick, tick, second};
  }
  while (!open.empty())
    close(open.begin()->first);

  for (auto &channel : channels) {
    channel.second.name = name;
    file.parts.push_back(channel.second);
  }
}

// Converts ticks to seconds.
class Clock {
public:
  Clock(const std::map<qint64, int> &tempos, int division) {
    if (division < 0) {
      // Film time: a fixed number of ticks per second, no tempo. Quarter notes
      // are made up, half a second each.
      const int ticksPerSecond = -(division >> 8) * (division & 0xFF);
      _ticksPerQuarter = std::max(1.0, ticksPerSecond / 2.0);
      _changes[0] = {0, 0.5 / _ticksPerQuarter};
      return;
    }
    _ticksPerQuarter = std::max(1, division);
    const double quarter = _ticksPerQuarter * 1e6;
    _changes[0] = {0, DEFAULT_TEMPO / quarter};
    for (const auto &tempo : tempos) {
      // Before adding the change, which would be found by seconds().
      const double start = seconds(tempo.first);
      _changes[tempo.first] = {start, tempo.second / quarter};
    }
  }

  double seconds(qint64 tick) const {
    const auto change = std::prev(_changes.upper_bound(tick));
    return change->second.start +
           (tick - change->first) * change->second.secondsPerTick;
  }

  double ticksPerQuarter() const { return _ticksPerQuarter; }
  std::vector<Tempo> tempos() const {
    std::vector<Tempo> ret;
    for (const auto &change : _changes)
      ret.push_back({change.second.start, change.first / _ticksPerQuarter,
                     change.second.secondsPerTick * _ticksPerQuarter});
    return ret;
  }

private:
  struct Change {
    double start;
    double secondsPerTick;
  };
  std::map<qint64, Change> _changes;
  double _ticksPerQuarter;
};

std::vector<Bar> findBars(const File &file, const Clock &clock,
                          qint64 lastTick) {
  std::vector<Bar> ret;
  std::map<qint64, std::pair<int, int>> meters = file.meters;
  meters.insert({0, {4, 4}});
  for (auto it = meters.begin(); it != meters.end(); ++it) {
    const auto next = std::next(it);
    const qint64 end = next == meters.end() ? std::max(lastTick, qint64(1))
                                            : next->first;
    const int beats = it->second.first, unit = it->second.second;
    const double length =
        std::max(1.0, clock.ticksPerQuarter() * 4 * beats / unit);
    for (int i = 0; it->first + i * length < end && ret.size() < MAX_BARS; i++)
      ret.push_back({clock.seconds(qint64(it->first + i * length)), beats, unit});
  }
  return ret;
}

// Fills in the hand of each note: by the name of its track if that tells, or
// else by how high it is.
void addNotes(const std::vector<Part> &parts, const Clock &clock, Song &song) {
  double split = 60; // middle C
  if (parts.size() > 1) {
    double low = 127, high = 0;
    for (const Part &part : parts) {
      low = std::min(low, part.averagePitch());
      high = std::max(high, part.averagePitch());
    }
    split = (low + high) / 2;
  }
  for (const Part &part : parts) {
    const bool left = part.name.contains("left", Qt::CaseInsensitive);
    const bool right = part.name.contains("right", Qt::CaseInsensitive);
    for (const RawNote &note : part.notes) {
      bool isRight = right;
      if (left == right)
        isRight = (parts.size() > 1 ? part.averagePitch() : note.midiId) >= split;
      const double start = clock.seconds(note.start);
      song.notes.push_back({note.midiId, start,
                            std::max(start + 0.03, clock.seconds(note.end)),
                            note.velocity, isRight ? Hand::RIGHT : Hand::LEFT});
    }
  }
}

// A piano has one pedal, but files often repeat it for each hand. It's as far
// down as any of them says.
std::vector<PedalChange> mergePedal(std::vector<RawPedal> changes,
                                    const Clock &clock) {
  std::stable_sort(
      changes.begin(), changes.end(),
      [](const RawPedal &a, const RawPedal &b) { return a.tick < b.tick; });
  std::vector<PedalChange> ret;
  std::map<int, int> values; // by source
  int current = 0;
  for (const RawPedal &change : changes) {
    values[change.source] = change.value;
    int highest = 0;
    for (const auto &value : values)
      highest = std::max(highest, value.second);
    if (highest != current)
      ret.push_back({clock.seconds(change.tick), highest});
    current = highest;
  }
  return ret;
}

QString tr(const char *text) {
  return QCoreApplication::translate("Song", text);
}
} // namespace

Song Song::parse(const QByteArray &data, QString *error) {
  Song song;
  Reader reader(data);
  if (reader.bytes(4) != "MThd") {
    *error = tr("This isn't a MIDI file.");
    return song;
  }
  Reader header(reader.bytes(reader.number(4)));
  header.number(4); // format and number of tracks
  const int division = qint16(header.number(2));

  File file;
  while (!reader.atEnd()) {
    const QByteArray type = reader.bytes(4);
    const QByteArray content = reader.bytes(reader.number(4));
    if (type == "MTrk")
      readTrack(content, file);
  }
  if (file.parts.empty()) {
    *error = tr("There are no piano notes in this file.");
    return song;
  }

  const Clock clock(file.tempos, division);
  addNotes(file.parts, clock, song);
  song.pedal = mergePedal(file.pedal, clock);
  std::stable_sort(song.notes.begin(), song.notes.end(),
                   [](const SongNote &a, const SongNote &b) {
                     return a.start < b.start;
                   });
  qint64 lastTick = 0;
  for (const Part &part : file.parts) {
    for (const RawNote &note : part.notes)
      lastTick = std::max(lastTick, note.end);
  }
  for (const SongNote &note : song.notes)
    song.duration = std::max(song.duration, note.end);
  song.bars = findBars(file, clock, lastTick);
  song.tempos = clock.tempos();
  // Seven sharps or flats are easier to read as five of the other kind.
  song.fifths = file.fifths == 7    ? -5
                : file.fifths == -7 ? 5
                                    : file.fifths;
  return song;
}

Song Song::load(const QString &path, QString *error) {
  QFile file(path);
  if (!file.open(QFile::ReadOnly)) {
    *error = file.errorString();
    return Song();
  }
  return parse(file.readAll(), error);
}

double Song::beatAt(double time) const {
  const auto next = std::upper_bound(
      tempos.begin(), tempos.end(), time,
      [](double t, const Tempo &tempo) { return t < tempo.time; });
  if (next == tempos.begin())
    return time * 2;
  const Tempo &tempo = *std::prev(next);
  return tempo.beat + (time - tempo.time) / tempo.secondsPerBeat;
}

double Song::timeAt(double beat) const {
  const auto next = std::upper_bound(
      tempos.begin(), tempos.end(), beat,
      [](double b, const Tempo &tempo) { return b < tempo.beat; });
  if (next == tempos.begin())
    return beat / 2;
  const Tempo &tempo = *std::prev(next);
  return tempo.time + (beat - tempo.beat) * tempo.secondsPerBeat;
}
