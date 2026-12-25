#include "src/score.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace {
// Ways to divide a quarter note.
struct Grid {
  int step;       // in units
  double penalty; // how much worse the simpler ones must fit
};
const Grid SIXTEENTHS = {6, 0};
const Grid GRIDS[] = {SIXTEENTHS, {8, 0.045}, {3, 0.05}, {4, 0.065}};
const double SAME_TIME = 0.06; // in quarter notes

bool isTriplet(int grid) { return grid == 8 || grid == 4; }

Key findKey(const Song &song) {
  // Many programs write C major when they don't know, so that is checked too.
  if (song.fifths != 0)
    return Key(song.fifths);
  int counts[12] = {};
  for (const SongNote &note : song.notes)
    counts[note.midiId % 12]++;
  int best = 0, bestCount = -1;
  // The simplest first, it wins a tie.
  for (int i = 0; i <= Key::MAX_FIFTHS * 2; i++) {
    const int fifths = i % 2 ? (i + 1) / 2 : -i / 2;
    const Key key(fifths);
    int count = 0;
    for (int step = 28; step < 35; step++)
      count += counts[key.noteAt(step).midiId() % 12];
    if (count > bestCount) {
      best = fifths;
      bestCount = count;
    }
  }
  return Key(best);
}

// Rounds a position within a quarter note, in quarters, to units.
int roundTo(int grid, double position) {
  return int(std::floor(position * QUARTER / grid + 0.5)) * grid;
}

int findGrid(std::vector<double> positions) {
  std::sort(positions.begin(), positions.end());
  int best = SIXTEENTHS.step;
  double bestCost = 1e9;
  for (const Grid &grid : GRIDS) {
    double cost = 0;
    for (size_t i = 0; i < positions.size(); i++) {
      const int rounded = roundTo(grid.step, positions[i]);
      cost += std::abs(positions[i] - double(rounded) / QUARTER);
      if (i > 0 && positions[i] - positions[i - 1] > SAME_TIME &&
          rounded == roundTo(grid.step, positions[i - 1]))
        cost += 0.2; // two notes would become a chord
    }
    cost = cost / positions.size() + grid.penalty;
    if (cost < bestCost) {
      best = grid.step;
      bestCost = cost;
    }
  }
  return best;
}

// Writes one hand.
class Writer {
public:
  Writer(const Song &song, Hand hand, const Key &key,
         std::vector<ScoreBar> &bars)
      : _song(song), _hand(hand), _key(key), _bars(bars) {
    int start = 0;
    for (const ScoreBar &bar : bars) {
      _starts.push_back(start);
      start += bar.length;
    }
    _end = start;
  }

  void write() {
    const std::map<int, std::vector<size_t>> chords = findChords();
    int position = 0;
    for (auto it = chords.begin(); it != chords.end(); ++it) {
      const auto next = std::next(it);
      const int limit = next == chords.end() ? _end : next->first;
      add(position, it->first, {});
      position = findEnd(it->first, limit, it->second);
      add(it->first, position, it->second);
    }
    add(position, _end, {});
    for (ScoreBar &bar : _bars) {
      setOctaves(staff(bar));
      setAccidentals(staff(bar));
    }
  }

private:
  ScoreStaff &staff(ScoreBar &bar) const {
    return _hand == Hand::RIGHT ? bar.right : bar.left;
  }
  size_t barAt(int position) const {
    return std::upper_bound(_starts.begin(), _starts.end(), position) -
           _starts.begin() - 1;
  }
  size_t barAtBeat(double beat) const {
    const auto it = std::upper_bound(
        _bars.begin(), _bars.end(), beat,
        [](double b, const ScoreBar &bar) { return b < bar.beat; });
    return it == _bars.begin() ? 0 : it - _bars.begin() - 1;
  }
  int gridAt(int position) const {
    const size_t bar = barAt(position);
    const int quarter = (position - _starts[bar]) / QUARTER;
    const auto it = _grids.find(_starts[bar] + quarter * QUARTER);
    return it == _grids.end() ? SIXTEENTHS.step : it->second;
  }

  // Groups the notes that start together, by their rounded position.
  std::map<int, std::vector<size_t>> findChords() {
    struct Onset {
      size_t note;
      double position; // within the quarter note
    };
    std::map<int, std::vector<Onset>> quarters; // by position
    for (size_t i = 0; i < _song.notes.size(); i++) {
      const SongNote &note = _song.notes[i];
      if (note.hand != _hand)
        continue;
      const double beat = _song.beatAt(note.start);
      const size_t bar = barAtBeat(beat);
      const double inBar = std::max(0.0, beat - _bars[bar].beat);
      if (inBar * QUARTER > _bars[bar].length + QUARTER)
        continue; // after the last bar
      const int quarter = int(inBar);
      quarters[_starts[bar] + quarter * QUARTER].push_back(
          {i, inBar - quarter});
    }

    std::map<int, std::vector<size_t>> ret;
    for (const auto &quarter : quarters) {
      std::vector<double> positions;
      for (const Onset &onset : quarter.second)
        positions.push_back(onset.position);
      const int grid = findGrid(positions);
      _grids[quarter.first] = grid;
      const size_t bar = barAt(quarter.first);
      const int barEnd = _starts[bar] + _bars[bar].length;
      for (const Onset &onset : quarter.second) {
        const int position = std::min(
            quarter.first + roundTo(grid, onset.position), barEnd);
        if (position < _end)
          ret[position].push_back(onset.note);
      }
    }
    return ret;
  }

  // Players release early, and the pedal hides it. Rests are only written where
  // a note was clearly short.
  int findEnd(int start, int limit, const std::vector<size_t> &notes) const {
    double beat = 0;
    for (size_t i : notes)
      beat = std::max(beat, _song.beatAt(_song.notes[i].end));
    const size_t bar = barAtBeat(beat);
    const int end =
        _starts[bar] + int((beat - _bars[bar].beat) * QUARTER + 0.5);
    const int available = limit - start;
    if (available < QUARTER || (end - start) * 2 >= available)
      return limit;

    const size_t startBar = barAt(start);
    const int quarterEnd =
        start + QUARTER - (start - _starts[startBar]) % QUARTER;
    if (isTriplet(gridAt(start)))
      start = quarterEnd - QUARTER; // only whole quarters from here
    else if (start + QUARTER / 2 >= end)
      return std::min(limit, start + QUARTER / 2);
    for (int length = QUARTER; length < available; length *= 2) {
      if (start + length >= end)
        return std::min(limit, start + length);
    }
    return limit;
  }

  // Writes a chord or rest as notes that fit in the bars.
  void add(int position, int end, const std::vector<size_t> &notes) {
    while (position < end) {
      const size_t index = barAt(position);
      ScoreBar &bar = _bars[index];
      ScoreEvent event;
      event.start = position - _starts[index];
      const int left = std::min(end - position, bar.length - event.start);
      if (notes.empty() && left == bar.length) {
        event.length = left;
        event.value = 1;
        event.wholeBar = true;
      } else {
        setLength(event, left, bar, gridAt(position), notes.empty());
      }
      position += event.length;
      event.tied = !notes.empty() && position < end;
      for (size_t i : notes)
        event.heads.push_back(
            {_key.spell(_song.notes[i].midiId), false, i});
      std::sort(event.heads.begin(), event.heads.end(),
                [](const ScoreHead &a, const ScoreHead &b) {
                  return a.note.midiId() < b.note.midiId();
                });
      // A key can be struck twice in the time of the shortest note.
      event.heads.erase(
          std::unique(event.heads.begin(), event.heads.end(),
                      [](const ScoreHead &a, const ScoreHead &b) {
                        return a.note == b.note;
                      }),
          event.heads.end());
      staff(bar).events.push_back(event);
    }
  }

  // Picks the longest note that keeps the beats of the bar visible.
  static void setLength(ScoreEvent &event, int left, const ScoreBar &bar,
                        int grid, bool rest) {
    const int inBeat = event.start % bar.beam;
    const int inQuarter = event.start % QUARTER;
    const bool compound = bar.beam != QUARTER;
    std::vector<int> options;
    if (inBeat == 0 && compound) {
      options = {72, 36};
    } else if (inBeat == 0) {
      if (rest) // half rests only in the halves of the bar
        options = event.start % 48 == 0 ? std::vector<int>{96, 48, 24}
                                        : std::vector<int>{24};
      else if (left == 36)
        options = {36};
      else
        options = {96, 72, 48, 24};
    } else if (!compound && !rest && inQuarter == QUARTER / 2 &&
               left == QUARTER) {
      options = {QUARTER}; // off the beat, but common and easy to read
    }

    int length = 0;
    for (int option : options) {
      if (option <= left) {
        length = option;
        break;
      }
    }
    if (length == 0) {
      const int inside = std::min(left, bar.beam - inBeat);
      if (isTriplet(grid) && !compound) {
        options = {16, 8, 4};
        event.tuplet = grid == 8 ? 3 : 6;
      } else {
        options = {24, 18, 12, 6, 3};
        if (rest)
          options = {24, 12, 6, 3};
      }
      length = inside; // if nothing fits, in a damaged file
      for (int option : options) {
        // Short notes start at a multiple of themselves, except dotted ones.
        const bool aligned = option == 18 ? inQuarter % 18 == 0 || inQuarter == 6
                                          : inQuarter % std::min(option, 6) == 0;
        if (option <= inside && (aligned || event.tuplet)) {
          length = option;
          break;
        }
      }
    }

    event.length = length;
    const int written = event.tuplet ? length * 3 / 2 : length;
    event.value = 32;
    for (int value : {1, 2, 4, 8, 16, 32}) {
      const int plain = 4 * QUARTER / value;
      if (written >= plain) {
        event.value = value;
        event.dotted = written == plain * 3 / 2;
        break;
      }
    }
  }

  void setOctaves(ScoreStaff &staff) const {
    int low = 1000, high = -1000;
    for (const ScoreEvent &event : staff.events) {
      for (const ScoreHead &head : event.heads) {
        low = std::min(low, head.note.step());
        high = std::max(high, head.note.step());
      }
    }
    if (high < low)
      return;
    // Up to three or four ledger lines are easier than another octave, and a
    // second octave is rarer still.
    if (_hand == Hand::RIGHT) {
      while (high - staff.octaves * 7 > (staff.octaves ? 50 : 45) &&
             low - staff.octaves * 7 >= 35)
        staff.octaves++;
    } else {
      while (low - staff.octaves * 7 < 10 && high - staff.octaves * 7 <= 19)
        staff.octaves--;
    }
  }

  void setAccidentals(ScoreStaff &staff) {
    std::map<int, Accidental> written; // in this bar, by position on the staff
    for (ScoreEvent &event : staff.events) {
      const bool continued = _tied;
      for (ScoreHead &head : event.heads) {
        if (continued)
          continue;
        const auto last = written.find(head.note.step());
        const Accidental expected = last == written.end()
                                        ? _key.accidental(head.note.pitch)
                                        : last->second;
        head.accidental = head.note.accidental != expected;
        written[head.note.step()] = head.note.accidental;
      }
      _tied = event.tied;
    }
  }

  const Song &_song;
  const Hand _hand;
  const Key _key;
  std::vector<ScoreBar> &_bars;
  std::vector<int> _starts; // of the bars, in units
  int _end;
  std::map<int, int> _grids; // by the start of the quarter note
  bool _tied = false; // whether the previous event was, in setAccidentals()
};
} // namespace

Score::Score(const Song &song) : key(findKey(song)) {
  for (size_t i = 0; i < song.bars.size(); i++) {
    const Bar &from = song.bars[i];
    ScoreBar bar;
    bar.beat = song.beatAt(from.time);
    bar.beats = from.beats;
    bar.unit = from.unit;
    double quarters = 4.0 * from.beats / from.unit;
    // A new meter can cut a bar short.
    if (i + 1 < song.bars.size())
      quarters = song.beatAt(song.bars[i + 1].time) - bar.beat;
    bar.length = std::max(1, int(quarters * QUARTER + 0.5));
    bar.beam = from.unit == 8 && from.beats % 3 == 0 ? QUARTER * 3 / 2 : QUARTER;
    bar.showMeter = i == 0 || from.beats != song.bars[i - 1].beats ||
                    from.unit != song.bars[i - 1].unit;
    bars.push_back(bar);
  }
  if (bars.empty())
    return;
  Writer(song, Hand::RIGHT, key, bars).write();
  Writer(song, Hand::LEFT, key, bars).write();
}
