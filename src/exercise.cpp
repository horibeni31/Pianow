#include "src/exercise.h"
#include <algorithm>
#include <cstdlib>

namespace {
const int MELODY_LENGTH = 8;
const int MAX_LEAP = 4; // steps between two notes of a melody

// Lowest positions for chords and scales. They stay on or close to the staff
// from any of the seven steps above.
const int TREBLE_LOWEST = 28; // C4
const int BASS_LOWEST = 16;   // E2

std::vector<int> lowestSteps(const PracticeOptions &options) {
  switch (options.staff) {
  case PracticeOptions::TREBLE:
    return {TREBLE_LOWEST};
  case PracticeOptions::BASS:
    return {BASS_LOWEST};
  default:
    return {BASS_LOWEST, TREBLE_LOWEST};
  }
}

size_t pick(const std::vector<double> &weights) {
  double total = 0;
  for (double weight : weights)
    total += weight;
  double left = total * rand() / (RAND_MAX + 1.0);
  for (size_t i = 0; i < weights.size(); i++) {
    left -= weights[i];
    if (left < 0)
      return i;
  }
  return weights.size() - 1;
}

Step noteStep(const Note &note) {
  return Step{{note}, note.getStr(), note.getStr()};
}

Step chordStep(const Chord &chord) {
  const std::vector<Note> notes = chord.notes();
  // The same chord is a different thing to read elsewhere on the staff.
  return Step{notes, chord.getStr(),
              chord.getStr() + " from " + notes.front().getStr()};
}

Exercise pickOne(const std::vector<Step> &pool, const PracticeStats &stats) {
  std::vector<QString> ids;
  for (const Step &step : pool)
    ids.push_back(step.id);
  return {pool[pick(stats.weights(ids))]};
}

Exercise makeMelody(const std::vector<Step> &pool, const PracticeStats &stats) {
  std::vector<QString> ids;
  for (const Step &step : pool)
    ids.push_back(step.id);
  const std::vector<double> weights = stats.weights(ids);

  Exercise ret = {pool[pick(weights)]};
  while (ret.size() < size_t(MELODY_LENGTH)) {
    const Note last = ret.back().notes.front();
    std::vector<double> near = weights;
    for (size_t i = 0; i < pool.size(); i++) {
      const Note &note = pool[i].notes.front();
      const int leap = std::abs(note.step() - last.step());
      if (leap > MAX_LEAP || note.midiId() == last.midiId())
        near[i] = 0;
      else
        near[i] /= std::max(1, leap); // small steps sound more like a tune
    }
    ret.push_back(pool[pick(near)]);
  }
  return ret;
}

Exercise makeScale(const PracticeOptions &options) {
  const std::vector<int> lowest = lowestSteps(options);
  const Key key(options.fifths);
  int first = lowest[rand() % lowest.size()];
  while (first % 7 != key.tonic())
    first++;
  Exercise ret;
  for (int step = first; step <= first + 7; step++)
    ret.push_back(noteStep(key.noteAt(step)));
  if (rand() % 2)
    std::reverse(ret.begin(), ret.end());
  return ret;
}

Exercise makeAny(PracticeMode mode, const PracticeOptions &options,
                 const PracticeStats &stats) {
  if (mode == PracticeMode::SCALES)
    return makeScale(options);

  std::vector<Step> pool;
  if (mode == PracticeMode::CHORDS) {
    for (int lowest : lowestSteps(options)) {
      for (const Chord &chord :
           Chord::all(options.chordLevel, Key(options.fifths),
                      options.chromatic, lowest))
        pool.push_back(chordStep(chord));
    }
    return pickOne(pool, stats);
  }

  for (const Note &note : notePool(options))
    pool.push_back(noteStep(note));
  return mode == PracticeMode::NOTES ? pickOne(pool, stats)
                                     : makeMelody(pool, stats);
}

bool isSame(const Exercise &a, const Exercise &b) {
  return a.size() == b.size() &&
         std::equal(a.begin(), a.end(), b.begin(),
                    [](const Step &x, const Step &y) { return x.id == y.id; });
}
} // namespace

std::set<int> Step::midiIds() const {
  std::set<int> ret;
  for (const Note &note : notes)
    ret.insert(note.midiId());
  return ret;
}

std::vector<Note> notePool(const PracticeOptions &options) {
  // Each staff with middle C, which sits between them.
  int low = options.staff == PracticeOptions::TREBLE ? 28 : 18;  // C4, G2
  int high = options.staff == PracticeOptions::BASS ? 28 : 38;   // C4, F5
  if (options.wideRange) {
    if (options.staff != PracticeOptions::TREBLE)
      low = 14; // C2
    if (options.staff != PracticeOptions::BASS)
      high = 42; // C6
  }

  const Key key(options.fifths);
  std::vector<Note> ret;
  for (int step = low; step <= high; step++) {
    const Note inKey = key.noteAt(step);
    ret.push_back(inKey);
    if (!options.chromatic)
      continue;
    for (Accidental accidental : {FLAT, NORMAL, SHARP}) {
      const Note note(inKey.pitch, inKey.octave, accidental);
      // Leaves out Cb, E# and the like: white keys with an accidental.
      const bool whiteKey = Note::getNote(note.midiId()).accidental == NORMAL;
      if (!(note == inKey) && whiteKey == (accidental == NORMAL))
        ret.push_back(note);
    }
  }
  return ret;
}

Exercise makeExercise(PracticeMode mode, const PracticeOptions &options,
                      const PracticeStats &stats, const Exercise &previous) {
  Exercise ret = makeAny(mode, options, stats);
  while (isSame(ret, previous))
    ret = makeAny(mode, options, stats);
  return ret;
}
