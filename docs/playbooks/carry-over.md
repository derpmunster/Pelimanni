# Carry a fix to or from a relative

Read this when you mended code that Vaskikas or Jousimies also has, or when they mended something Pelimanni has. Which files are shared: [ARCHITECTURE](../ARCHITECTURE.md#shared-code).

1. Look first whether the other product has the fault: names differ, and some code differs on purpose.
2. Make the patch with this product's names, and try it without changing anything:

   ```sh
   git -C <checkout of Vaskikas> format-patch -1 <commit> --stdout -- Source Tests | sed 's/Vaskikas/Pelimanni/g; s/vaskikas/pelimanni/g; s/VASKIKAS/PELIMANNI/g' > /tmp/fix.patch
   patch -p1 --dry-run < /tmp/fix.patch
   ```

   The other way round, or with Jousimies, swap the names. Expect few failures with Vaskikas and more with Jousimies.
3. Pieces that fail are carried by hand, but look first whether the fix is in already in other words. Vaskikas' `ee450e6` (piano roll volume) is, as `2ceb347`: two of its six pieces fail here now, and all of them fitted before. Words that differ in what a user reads: Forgeruns (Vaskikas) and Bowshots (Jousimies) are the Tunebook here.
4. Leave out release notes, presets, `Tests/FrozenLists.txt` and generated files. **Parameters and lists are never carried as a patch:** each product has an order of its own ([parameters](parameters.md)).
5. Run this product's tests and `hash_presets`.
6. Work in the other repository only if your task includes it. Otherwise name the fix, the commit and the products in your report to the owner.

A fix to the effects belongs in `tools/port_fx.py` of each product, and perhaps into TapparSAW, where they come from.

## Who has what

The same table stands in all three repositories: change it in all of them, or name the change in your report. Compared on 2026-12-31.

| | Jousimies | Vaskikas | Pelimanni |
| --- | --- | --- | --- |
| Notes to the piano roll with their volume | `f12cd19` | `ee450e6` | `2ceb347` |
| Stop of the song stops the phrase | `songStopped` | `stopBowshotsWithSong` | as Vaskikas |
| A phrase's notes at the ends of the piano | clamped to 12 to 120 | folded back by octaves | folded; left hand kept from G2 and G3 (`bowSeat`) |
| Notes in one pass (`kBowMost`) | 512 | 512 | 768 |
| A menu finds its entry | by row, so never in another order | by number; spare places are a line | as Vaskikas |
| Chorus type Smoke, and its hooks in the suite | no | yes | yes |
| Comment on appending in `FxParams.h` | wrong | wrong | mended |
| Factory presets without a stored Cutoff (their home is its default since 2026-12-31) | none | 277 of 401 | 394 of 504 |
| Test that holds order and lists | names only, by place | one place | all (`Tests/FrozenLists.txt`) |
| `draws.py`: two draws of chance in one expression | yes | no; run there, found nothing | no; run there, found nothing |
| MIDI besides the mod wheel | CC 11, by channel | CC 2 | CC 2 |
| Packages without a guide | stop the build | allowed | allowed |

## A complete answer or change also covers

- Which sounds move in each product, proven by that product's own hashes. Nothing here is released; the relatives are.
- All relatives, not only the one it came from: Vaskikas, Jousimies, and TapparSAW for effects and the Browser.
- What differs on purpose and must stay: reeds have a filter of their own here ([D18](../DECISIONS.md)), so a fix to `OvertoneFilter` changes nothing in Pelimanni.
- The test that guards the fix goes along. Generated files are made again by their script, not patched.
- The list of shared files, if two have parted; a trap, if the mistake cost time.
