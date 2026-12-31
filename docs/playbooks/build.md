# Building, tests, CI and installers

Read this to add a source file, font or picture, change flags, JUCE or the SDK, add a test, or touch CI or an installer. Commands for every day: [CLAUDE.md](../../CLAUDE.md#build-and-test-linux).

## CMake

- **A new source file** goes into `target_sources` in `CMakeLists.txt`, headers nowhere. A picture or font goes into `PelimanniData` and is reached as `BinaryData::name_ext`; a font also needs its OFL text in `Resources/Fonts/`, in `LICENSE.txt` and a line on the About page (`Source/Plugin/PluginEditor.cpp`).
- **Switches:** `PELIMANNI_BUILD_PLUGIN=OFF` (engine and render tests only), `PELIMANNI_BUILD_FL`, `PELIMANNI_BUILD_TESTS`, `JUCE_DIR`. `PELIMANNI_FAST_BUILD=ON` leaves out link-time optimization: quicker to build, for trying things only.
- **JUCE** is pinned at 8.0.10. A newer one may change the order of the Audio Unit's list, how MIDI is handed over, and what the window looks like: run every test, compare parameter order, look at the three looks and the app, read its license. A step of its own, and the owner decides.
- **The FL SDK** comes from a public archive, pinned by hash in `cmake/FetchFLSDK.cmake`, into `third_party/flsdk/`, which git ignores. Never commit it.
- No network library, browser or usage report is built in (`JUCE_USE_CURL=0` and its neighbors): the product promises that.

## Compiler flags

The plugin is built with JUCE's release flags and link-time optimization, tests and bench with `-O2`. **Never relax floating point** (`-ffast-math`, `-Ofast`, `/fp:fast`) ([D19](../DECISIONS.md)):

- The compiler then takes for granted that no value is ever "not a number", and removes the checks for it. The safety net is gone: render test 6b fails with it (tried).
- Sums are done in another order: six presets of six had another hash (tried), so nothing could be proven unchanged any more.

`-march=native` or AVX also changes sums and stops older computers. **The `g++` lines of bench and hashes do not read `CMakeLists.txt`:** a flag set there is neither measured nor hashed.

## Add a test

| Test | For | How |
| --- | --- | --- |
| `Tests/RenderTests.cpp` | The engine, without JUCE | `if (section ("20", "Title")) { ... check (ok, "what is promised"); }`. It must run alone, so it takes nothing from another section |
| `Tests/MidiTest.cpp` | Processor, state, MIDI, presets | A numbered block with `check` |
| `Tests/FLHostTest.cpp` | The FL plugin as a file, in a stand-in host | The same. It reaches the inside only through the exported functions at the end of `Source/FL/Pelimanni_FL.cpp` |

Do not measure on a factory preset unless the test is about it: use `Tests/TestPresets.jbank`. Let a new test fail once, with the fault put back.

## CI

`.github/workflows/build.yml` runs at every push, tags too, on Windows and Mac: build, tests, packages, installers and their tests. A newer push to the same branch cancels the older run. On the Mac there is no FL plugin and no FL host test. `cmake/`, tests and workflow count as "other files" for `tools/release.sh`, so a change there asks for a new build before a release. Changes to CI need the owner's yes.

## Installers

| | Windows | Mac |
| --- | --- | --- |
| Files | `installer/Pelimanni.iss` (Inno Setup) | `installer/mac/`: `build.sh`, `Pelimanni.xml` (pages, choices), two HTML pages |
| Test | `installer/test.ps1` | `installer/mac/test.sh`, with Apple's `auval` |
| Rights | Administrator | One user, or everybody |
| Signed | No | Ad hoc, not notarized |

- They take the folder `Pelimanni-<version>-<system>` that the workflow puts together. **A new file has to go into that step, both installers and both tests.**
- Identity stays: `AppId=Pelimanni`, `fi.pelimanni.synth.*`, target folders. A new one would leave the old version installed beside it.
- The Windows installer never closes a program, and finds up to 8 FL Studios.
- Both tests refuse to run outside GitHub, since they change the machine.
- Signing would need a paid certificate or account: the owner's decision.

**Icon and installer pictures:** `tools/look/sign.py` (Blender) makes `icon.png` and `side-250.png`; `tools/make_brand.py` makes every other size and writes over `Resources/Brand/` and `installer/pictures/`.

## A complete answer or change also covers

- Windows, Mac (both processors) and Linux, on which agents work.
- What the packages, `INSTALL` texts and guide say; `LICENSE.txt` for anything new inside.
- The frozen lists, if JUCE changed; hashes before and after, if anything about the compiler changed.
- Whether `[skip ci]` is right: only for documentation.
- The same file in Vaskikas, whose workflow is the same, and in Jousimies.
