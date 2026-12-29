# Apex Dual Tape

![Apex Dual Tape showing the tape reels, illuminated level meters, and controls](assets/ApexDualTape.png)

Apex Dual Tape is a tape machine emulator plugin based on [CHOW Tape Model](https://github.com/jatinchowdhury18/AnalogTapeModel/) by Jatin Chowdhury. His work powers all of this plugin's audio processing. Apex Dual Tape is essentially a new, polished UI built on the exact same codebase as CHOW Tape Model. As such, all presets are 100% compatible.

## Using

Using Apex Dual Tape is much like using the original CHOW Tape Model. See Chowdhury DSP's [user manual](https://chowdsp.com/manuals/ChowTapeManual.pdf).

## Building

```sh
git submodule update --init --recursive
cmake -S Plugin -B Plugin/build -DCMAKE_BUILD_TYPE=Release
cmake --build Plugin/build --config Release
```

Linux builds need the development headers for ALSA, JACK, FreeType, X11, Xcursor, Xext, Xinerama, Xrandr, OpenGL and LV2. For CLAP, use CMake 3.21 or newer, or pass `-DCHOWTAPE_BUILD_CLAP=OFF`.

## License

Apex Dual Tape is licensed under GPLv3, as CHOW Tape Model is.
