# Pianow

Pianow helps you learn to read sheet music. It shows a note on the staff, you
play it on your MIDI piano, and it tells you whether you got it right. It can
also quiz you on chords, and name the ones you play.

![Practice screen: a target note on the staff, with wrong keys marked in red](docs/practice.png)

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

1. Connect your piano, then start Pianow. The home screen shows which device it
   is listening to, and its keyboard lights up as you play.
2. If it's the wrong device, choose another one in **Settings**. Pianow
   remembers your choice.
3. Select **Practice notes** and play the note shown. The next one appears when
   you release the correct key.
4. Select **Practice chords** to do the same with major and minor chords. Hold
   all the notes shown at once, then release them to get the next chord.

The home screen also names the chord you are holding, such as `Am7` or `C/E`. It
knows major, minor, diminished, augmented, suspended and seventh chords.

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
