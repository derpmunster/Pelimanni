# Pelimanni

**Freeware accordions, bandoneon, bayan and harmonicas**, played by synthesis alone, with a synth
side for blends and pads. No samples, no DRM, no activation, no telemetry. It works offline forever.

> A *pelimanni* is a Finnish folk musician who plays for dancers.

Home: **[eetusalin.fi](https://eetusalin.fi)**

Version 0.1.0. What is in it, and how to install it: [docs/RELEASE_NOTES.md](docs/RELEASE_NOTES.md).

- Eighteen instruments with their registers and a left hand, 504 presets, and a Tunebook of 608 tunes in twenty-four styles.
- Per-note pitch, pressure, slide, pan and volume in FL Studio and in every MPE host.
- FL Studio's own plugin format, VST3, Audio Unit and a standalone app, for Windows and macOS.

Pelimanni grew out of Vaskikas, which plays brass and woodwinds ([docs/ORIGIN.md](docs/ORIGIN.md)). They can be installed side by side.

## Building

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

JUCE 8.0.10 is fetched by CMake, or taken from `-DJUCE_DIR=...`. The FL Studio SDK headers are fetched too and
are not part of this repository. [CLAUDE.md](CLAUDE.md) says where everything is.

## License

Freeware. See [LICENSE.txt](LICENSE.txt), which lists the third-party code.
