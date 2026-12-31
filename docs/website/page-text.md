# Pelimanni: text for the project page

*The home of Pelimanni is eetusalin.fi: anything that says where to find it names the site, and never points to GitHub alone. Where the files themselves are kept does not matter.*

**State:** not released yet. This text is for the page once 0.1.0 is out; until then the page says nothing about downloads.

**One line:** Free accordions, bandoneon, bayan and harmonicas for Windows and Mac, made by synthesis alone.

**Short:** Pelimanni is a freeware instrument with eighteen accordions, harmonicas and their relatives. There are no samples in it: every note is made while you play. Choose a sound, press Play, and a tune that suits it begins in time with your song.

**The name:** a *pelimanni* is a Finnish folk musician who plays for dancers.

## What it does
- **Eighteen instruments**, from French musette and bandoneon to concert bayan, blues harp and melodica, with the register switches of the real ones.
- **Two hands:** bass notes and chords on the left, as on the buttons of an accordion, or free bass.
- **504 presets**, for the dance floor, folk bands, film, blues and club, each with a tune that suits it.
- **The Tunebook:** 608 tunes in twenty-four styles, from humppa, jenkka and Finnish tango to blues, house and film. Melody, chords and bass can be switched off one by one, and go into a song as MIDI.
- **Electronic accordions**, as they were built from the 1960s on.
- **Synth blends:** a synth on the same bellows, sounding out of the same case.
- **Three looks:** a tanssilava, a Finnish dance pavilion by a lake, and a plain Dark and a plain Light one.
- **Every note for itself:** pitch, pan, volume, Mod X and Mod Y per note in FL Studio's native version; pitch, pressure and slide in every MPE host.
- **Slides that suit the instrument:** draw one slide, and a harp bends its reed while an accordion runs over the keys. Or have it exactly as drawn.

## Formats
FL Studio's own plugin format, VST3 and a standalone app on Windows. VST3, Audio Unit and a standalone app on Mac. Windows 10 or macOS 10.15, 64-bit, or later.

## Price
None. No key, no account, no trial, and it never goes online.

## Downloads
None yet. The four files of 0.1.0 will be `Pelimanni-0.1.0-Windows-Installer.exe`, `Pelimanni-0.1.0-Windows.zip`, `Pelimanni-0.1.0-Mac-Installer.pkg` and `Pelimanni-0.1.0-Mac.zip`. A download that is linked to GitHub is linked to the file itself, never to the release page.

The steps for installing, with the warnings Windows and macOS show the first time, are in [the release notes](../RELEASE_NOTES.md), `docs/INSTALL.txt` and `docs/INSTALL-MAC.txt`. The user's guide is `docs/Pelimanni Users Guide.pdf`, the same file that is in the zips.

## Pictures
In `docs/website/pictures`, each 3680 x 1760. The first two are the best ones to begin with.

- `tanssilava-1-play.jpg`: the Play page with a French musette on the dance floor.
- `tanssilava-2-harmonica.jpg`: the same page with a blues harp.
- `tanssilava-3-browser.jpg`: the Browser, with all 504 presets.
- `tanssilava-4-synth.jpg`: the Synth page.
- `tanssilava-5-tunebook.jpg`: the Tunebook.
- `tanssilava-6-fx.jpg`: the seven effects.
- `dark-1-play.jpg`, `dark-2-tunebook.jpg`: the plain dark look.
- `light-1-play.jpg`, `light-2-browser.jpg`: the plain light look.

The icon is `Resources/Brand/icon.png`.

## Colors of the window
Red-painted boards `#a8382a`, petrol `#12292f` and `#0b1c21`, letters `#f7f0e0`, lamps `#ffc748`.

## How it is built, facts only
- C++20, JUCE 8, CMake and the FL Studio SDK. Freeware, also for commercial music.
- Every sound is made by synthesis while you play. It never goes online.
- It grew out of Vaskikas, and its effects come from TapparSAW.
- On every build, automated tests render its sound on Windows and Mac, and play the FL Studio plugin in a small test host on Windows.
- Nobody has tried the Mac version by hand in a music program yet.
