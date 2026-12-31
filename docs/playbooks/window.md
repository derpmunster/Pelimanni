# The window

Read this to change controls, layout, colors or texts. The rules of the look are in [FORGE_LOOK_NOTES](../FORGE_LOOK_NOTES.md), **where the block at the top holds against the rest.**

- **Places** are in units of the 1840 x 880 design, and the window scales as a whole. Controls come from `Source/Plugin/Widgets.h`; an addition looks like its neighbors.
- **Colors and letter sizes** only in `Source/Plugin/PelimanniLookAndFeel.h`. Every word must be readable in Dark and Light: 7 to 1.
- **Three looks.** Scene is a Finnish dance pavilion (a *tanssilava*), Dark and Light are flat. Folk music and Finnish iskelmä, contemporary typefaces, nothing medieval or fantastic (owner, 2026-12-30).
- **Knobs are drawn by the window,** so a knob can move without a new picture, except where the picture has a frame for it. The white frames around the parts of a page are in the picture: move a part, and change `PANELS` in `tools/look/pavilion.py` and render the room again. That needs Blender as a Python module (`bpy`). The commands are in the headers of `pavilion.py` (`ROOM=synth`, `fx`, `runs`, `presets`; nothing for Play), `instruments.py` and `pack.py`. If you cannot render, keep inside the frames, or tell the owner.
- **Texts:** US English, a tool tip of one sentence that says what it does to the sound. Tunebook and tune, never Bowshots or phrase; Browser; Style, not genre.
- **The Browser** follows TapparSAW's words and pictures. What plays by itself is read from a preset's settings by `playsOf` in `Source/Plugin/PresetManager.cpp`, never written by hand.
- The sixteen note colors in `Colours::note` are a likeness of FL Studio's. They are swatches beside a number, never a state.

- **Fonts and pictures** are built in: [build](build.md#cmake). The keyboard, the letters and the app: [input](input.md).

## Another look

Read in the code; nobody has added one. Append to `Look`, `kLookNames` (`Look.txt` keeps the name) and `kPalettes` (27 colors) in `PelimanniLookAndFeel.h`. **The number 3 is written out in three places:** the constructor of `Looks`, the menu of looks in `PluginEditor.cpp` with its texts, and `look` in `tools/bench/window.cpp`. `contrast.py` has the names in a `zip`, so a further row is skipped without a word. `scenic()` asks for the Scene only, so a new look is a plain one.

## Check

```sh
python3 tools/bench/contrast.py          # "contrast is as it should be": Dark and Light only, not the Scene

# Pictures, after a full Linux build in build-all
python3 tools/bench/build_window.py build-all/window build-all
xvfb-run -a -s "-screen 0 2000x1100x24" build-all/window look Dark preset "Blues Harp" on 67 0.8 wait 800 shot play.png 1
```

Rebuild `build-all` first if a header changed since: with old objects in it the tool crashes at the start. Commands for the mouse, keys and menus are at the top of `tools/bench/window.cpp`; `click 1276 36` opens the Synth page (Browser 1184, FX 1343, Tunebook 1428). Look at all three looks and at a small window (`size 1104`). `PELIMANNI_IN_FL=1` before it shows it as in FL Studio.

Then the MIDI test and the FL host test. The host test puts the window on the Synth page itself, since a new one opens on Play.

## A complete answer or change also covers

- Three looks, small and large sizes, FL Studio's frame, the app with its keyboard.
- The host's side: right-click menu, automation that moves the control, double-click back to the default, typed values (through `typedNumber`), a controller link in the app.
- Dimmed when it has no effect; not told by color alone; a tool tip.
- Instruments with one register, with no left hand, with five left registers: Play and Synth lay their buttons out for each.
- Tests that click at a place (`Tests/FLHostTest.cpp`), the pictures in `docs/website/pictures`, the guide's pictures and words.
- The same control in the relatives. The owner sees pictures before it is released.
