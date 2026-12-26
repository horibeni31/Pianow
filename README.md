# Pianow

Pianow helps you learn to read sheet music. It shows notes on the staff, you
play them on your MIDI piano, and it tells you whether you got them right. It
has exercises for single notes, chords, melodies and scales, and asks what you
find hard more often. You can also practice songs from MIDI files.

![Practice screen: a target note on the staff, with wrong keys marked in red](docs/practice.png)

## Download

Get the latest version from the
[releases page](https://github.com/horibeni31/Pianow/releases):

- **Windows:** unpack the `.zip` file and run `Pianow.exe`.
- **Linux:** make the `.AppImage` file executable and run it. On Debian and
  Ubuntu, you can install the `.deb` file instead:
  `sudo apt install ./pianow_*.deb`.

To build it yourself, read on.

## Requirements

- A MIDI piano or keyboard, or a program that sends MIDI, such as
  [Synthesia](#using-pianow-with-synthesia)
- CMake 3.10 or newer and a C++11 compiler
- Qt 5 (Widgets)
- Linux only: the ALSA development files

[RtMidi](https://github.com/thestk/rtmidi) is included as a git submodule.

## Building

Clone the repository together with its submodule:

```sh
git clone --recurse-submodules https://github.com/horibeni31/Pianow.git
cd Pianow
```

If you already cloned it without the submodule, run
`git submodule update --init`.

### Linux

Install the dependencies:

```sh
# Debian, Ubuntu
sudo apt install build-essential cmake qtbase5-dev libasound2-dev

# Arch
sudo pacman -S base-devel cmake qt5-base alsa-lib
```

Then build and run:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/Pianow
```

### Windows

Open `CMakeLists.txt` in Qt Creator, then build and run the project.

## Usage

1. Connect your piano and start Pianow, in any order. The home screen shows
   which device it is listening to, and its keyboard lights up as you play.
2. If it's the wrong device, choose another one in **Settings**. Pianow
   remembers your choice, and reconnects when you plug the piano in again.
3. Choose an exercise:
   - **Practice notes:** play the note shown. The next one appears when you
     release the correct key.
   - **Chords:** hold all the notes shown at once, then release them.
   - **Melodies** and **Scales:** play the notes from left to right. The one to
     play now is marked. There is no rhythm to follow.
   - **Songs:** open a MIDI file and play along, see below.

The home screen also names the chord you are holding, such as `Am7` or `C/E`. It
knows major, minor, diminished, augmented, suspended and seventh chords.

### Playing songs

Open any piano MIDI file (`.mid`) with **Songs**. Choose how to see it:

- **Falling notes:** the notes fall towards the keyboard. Press a key when its bar
  reaches it. The right hand is blue and the left hand is orange.
- **Sheet music:** written from the MIDI file, it scrolls along with the song.
  Click on a note to jump there.
- **Falling notes and sheet music:** both, with one line of music at a time.

Notes turn green when you play them. The other controls:

- **Hands:** practice both hands or one of them, or just listen.
- **Speed:** from 25% to 150%.
- **Wait for me:** the song stops until you play the right keys. Turn it off to
  keep going at a steady pace. Notes you don't play in time then count as missed.
- **Play the rest:** the hand you aren't practicing is played on your piano, with
  the sustain pedal if the file has it. When you practice both hands, the pedal
  is yours too. This needs a piano that can receive MIDI. Pianow itself makes no sound.
- The purple strip next to the falling notes, and the purple line below the sheet
  music, show when the sustain pedal is down. It isn't checked.
- Drag the slider to jump to another place. The space bar plays and pauses.

If a file doesn't name its tracks "left" and "right", Pianow tells the hands
apart by how high they play.

A MIDI file says when keys go down, not how to write that. Pianow works out the
rhythm, rests and key, and writes each hand as one voice. This works best when the
file follows a beat. A recording that was played freely, without a metronome,
gives sheet music that is hard to read. The falling notes are always exact.

### Practice settings

| Setting | What it does |
| --- | --- |
| Staff | Practice the treble staff, the bass staff or both |
| Key | The major key to practice in, with its key signature |
| Chords | Triads only, or also inversions and seventh chords |
| Notes beyond the staff | Adds ledger lines, from C2 to C6. For notes and melodies |
| Notes and chords outside the key | Adds sharps, flats and naturals the key doesn't have |
| Show the name before playing | Turn it off to rely on the staff alone. The name appears after a mistake |

### Progress

**Progress** shows your recent days, and the notes and chords you miss or are
slow to find. Those are asked more often.

## Running the tests

```sh
ctest --test-dir build --output-on-failure
```

This needs CMake 3.20 or newer. With older versions, run `ctest` in the `build`
folder.

## Releasing

Push a version tag. GitHub then builds, tests and publishes the packages:

```sh
git tag v1.0.0
git push origin v1.0.0
```

A tag with a suffix, such as `v1.0.0-beta1`, becomes a pre-release. Every pull
request and push to `master` builds the same packages. They are attached to the
workflow run, without a release.

## Using Pianow with Synthesia

Synthesia can send its notes to Pianow through a virtual MIDI port.

1. Get a virtual port:
   - **Linux:** most systems already have one, called "Midi Through".
   - **Windows:** create one with
     [loopMIDI](https://www.tobias-erichsen.de/software/loopmidi.html).
2. In Synthesia, set that port as the output.
3. In Pianow, choose the same port in **Settings**.

## License

[MIT](LICENSE)
