# Release, and what goes with it

Read this to prepare a version, or to update the guide, the website or the reel. **Nothing is released without the owner's yes,** given for that version. **Pushing a tag that starts with `v` publishes at once:** there is no draft. Pelimanni has never been released; the workflow and `tools/release.sh` are the same as Vaskikas', which was released with them.

## Steps

1. **Settle what is in it:** [STATUS](../STATUS.md), "Before 0.1.0", and `git log`.
2. **Freeze what was added:** `PelimanniMidiTest write-lists`, commit `Tests/FrozenLists.txt`.
3. **The version number,** in all of these. `tools/check_docs.py` checks that they agree, but for the guide:
   - `CMakeLists.txt` (names the packages) and `kVersionString` in `Source/Plugin/PluginProcessor.h`;
   - `README.md`, `docs/INSTALL.txt`, `docs/INSTALL-MAC.txt`, `docs/RELEASE_NOTES.md`, `docs/website/page-text.md`, the guide.

   `git grep -n -F "0.1.0" -- CMakeLists.txt Source README.md docs`, with the old number, finds them.
4. **Texts users get:** release notes, the INSTALL files, counts of presets and tunes, the guide.
5. **The reel,** approved by the owner (below).
6. **Push without `[skip ci]`** and wait until Windows and Mac are green: 10 to 20 minutes. No free Apple Silicon machine: start the workflow by hand with `mac` = `macos-26-intel`; the packages are for both kinds either way.
7. **Ask the owner,** with that build's packages. Every build the owner gets has Windows, Mac and the app, with an installer for both. Test builds share a version number: the About page shows the commit.
8. **After the yes:** tag that commit `v<version>` and push the tag. A tag with a hyphen (`v0.1.0-test`) becomes a pre-release. The tagged commit must not have `[skip ci]` in its message, or no workflow starts (inferred from GitHub's rule).
9. **Check:** the release has two installers and two zips, and with a reel its MP3, timings and MP4.
10. **The website:** `docs/website/page-text.md` gets names, exact sizes and pictures; its "State" line changes. The owner's site reads it from `main` once a day.
11. STATUS, and in [parameters](parameters.md) the version hint for new parameters.

`tools/release.sh` looks through the last 20 successful builds for one with all four packages, of the tagged commit or of one that differs only in `Reel/`, `tools/` and `*.md`, and puts those on the release. If there is none, everything is built again. A changed `.txt`, preset or PDF counts as a change. Its `--try` uploads nothing. GitHub keeps packages for 90 days.

## The user's guide

`docs/Pelimanni Users Guide.pdf` ships in every package. It is exported from an online document that the owner has: ask the owner for access when the guide has to change, and never write its address here ([D17](../DECISIONS.md)). Do not rebuild the PDF by other means; it would lose its source. Without access, write what the guide needs into your report. Every new feature belongs in it, for Windows and Mac.

## The reel

Agents make the reel by script, and the owner approves it before it is used or released ([D16](../DECISIONS.md)). **Pelimanni has none yet, and its scripts still hold Vaskikas' reel:** `tools/make_reel.py` stops because none of its presets exist here, `SHOTS` in `tools/make_reel_video.py` speaks of horns and organ stops, and the end card in `tools/bench/film.cpp` says "Brass, woodwinds and pipe organ". Write new music, shots and card first; the machinery can stay. Commands are in the headers.

The approved files go into `Reel/` as `Pelimanni-demo-reel.mp3`, `Pelimanni-demo-reel-timings.txt` and `Pelimanni-demo-reel.mp4`. `release.sh` takes them if they are there and says nothing if they are not. The only address in a reel is the site's. The MP4 stays on GitHub's releases, linked directly, since it is too large for the site.

## Installers

`installer/Pelimanni.iss` (Windows) and `installer/mac/`, each with a test that runs only on GitHub's machines. A missing file is noticed only if the test asks for it: add new files to `installer/test.ps1` and `installer/mac/test.sh`.
