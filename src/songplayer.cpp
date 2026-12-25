#include "src/songplayer.h"
#include <algorithm>

namespace {
const double LEAD_IN = 2;     // before the first note
const double LEAD_OUT = 1;    // after the last one
const double TOLERANCE = 0.3; // how early or late a key may be, in real time
} // namespace

SongPlayer::SongPlayer(const Song &song, const SongOptions &options)
    : _song(song), _options(options) {
  restart();
}

void SongPlayer::restart() {
  _wrongKeys = 0;
  _states.assign(_song.notes.size(), PENDING);
  _position = -LEAD_IN;
}

void SongPlayer::setOptions(const SongOptions &options) {
  const bool handsChanged = options.hands != _options.hands;
  _options = options;
  // The new hand's notes so far weren't missed, nobody asked for them.
  if (handsChanged)
    seek(_position);
}

void SongPlayer::seek(double position) {
  _position = std::max(-LEAD_IN, std::min(position, _song.duration));
  for (size_t i = 0; i < _states.size(); i++) {
    if (_song.notes[i].start >= _position)
      _states[i] = PENDING;
    else if (_states[i] == PENDING)
      _states[i] = SKIPPED;
  }
}

bool SongPlayer::finished() const {
  return _position >= _song.duration + LEAD_OUT;
}

bool SongPlayer::isPracticed(const SongNote &note) const {
  switch (_options.hands) {
  case SongOptions::BOTH:
    return true;
  case SongOptions::RIGHT:
    return note.hand == Hand::RIGHT;
  case SongOptions::LEFT:
    return note.hand == Hand::LEFT;
  default:
    return false;
  }
}

std::vector<SongPlayer::Event> SongPlayer::advance(double seconds) {
  const double from = _position;
  const double speed = _options.speed / 100.0;
  double to = std::min(from + seconds * speed, _song.duration + LEAD_OUT);

  for (size_t i = 0; i < _states.size(); i++) {
    const SongNote &note = _song.notes[i];
    if (note.start > to)
      break;
    if (_states[i] != PENDING || !isPracticed(note))
      continue;
    if (_options.wait) {
      to = std::max(from, note.start);
      break;
    }
    if (note.start < to - TOLERANCE * speed)
      _states[i] = MISSED;
  }
  _position = to;

  std::vector<std::pair<double, Event>> events;
  for (const SongNote &note : _song.notes) {
    if (note.start >= to)
      break;
    if (isPracticed(note))
      continue;
    if (note.start >= from)
      events.push_back({note.start, {Event::KEY, note.midiId, note.velocity}});
    if (note.end >= from && note.end < to)
      events.push_back({note.end, {Event::KEY, note.midiId, 0}});
  }
  if (_options.hands != SongOptions::BOTH) {
    for (const PedalChange &change : _song.pedal) {
      if (change.time >= from && change.time < to)
        events.push_back({change.time, {Event::PEDAL, 0, change.value}});
    }
  }
  // At the same time, releases go first so a repeated note isn't cut off by the
  // previous one. The pedal goes before new notes, or lifting it would let them
  // ring with the old ones.
  const auto order = [](const Event &event) {
    return event.type == Event::PEDAL ? 1 : event.value == 0 ? 0 : 2;
  };
  std::stable_sort(events.begin(), events.end(),
                   [&](const std::pair<double, Event> &a,
                       const std::pair<double, Event> &b) {
                     if (a.first != b.first)
                       return a.first < b.first;
                     return order(a.second) < order(b.second);
                   });
  std::vector<Event> ret;
  for (const auto &event : events)
    ret.push_back(event.second);
  return ret;
}

SongPlayer::Result SongPlayer::press(int midiId) {
  if (_options.hands == SongOptions::NONE)
    return IGNORED;
  const double latest = _position + TOLERANCE * _options.speed / 100.0;
  for (size_t i = 0; i < _states.size(); i++) {
    const SongNote &note = _song.notes[i];
    if (note.start > latest)
      break;
    if (note.midiId == midiId && _states[i] == PENDING && isPracticed(note)) {
      _states[i] = HIT;
      return RIGHT;
    }
  }
  _wrongKeys++;
  return WRONG;
}

int SongPlayer::pedal() const {
  int ret = 0;
  if (_options.hands == SongOptions::BOTH)
    return ret;
  for (const PedalChange &change : _song.pedal) {
    if (change.time >= _position) // still to come from advance()
      break;
    ret = change.value;
  }
  return ret;
}

std::vector<size_t> SongPlayer::current() const {
  // The notes of a chord rarely start at exactly the same time.
  const double chord = 0.05;
  std::vector<size_t> ret;
  for (size_t i = 0; i < _states.size(); i++) {
    const SongNote &note = _song.notes[i];
    if (note.start > _position + chord)
      break;
    const bool practiced = isPracticed(note);
    if (practiced ? _states[i] == PENDING
                  : note.start <= _position && note.end > _position)
      ret.push_back(i);
  }
  return ret;
}

int SongPlayer::hits() const {
  return int(std::count(_states.begin(), _states.end(), HIT));
}

int SongPlayer::mistakes() const {
  return _wrongKeys + int(std::count(_states.begin(), _states.end(), MISSED));
}
