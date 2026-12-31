# Carry a fix to or from a relative

Read this when you mended code that Vaskikas or Jousimies also has, or when they mended something Pelimanni has. Which files are shared: [ARCHITECTURE](../ARCHITECTURE.md#shared-code).

1. Look first whether the other product has the fault: names differ, and some code differs on purpose.
2. Make the patch with this product's names, and try it without changing anything:

   ```sh
   git -C <checkout of Vaskikas> format-patch -1 <commit> --stdout -- Source Tests | sed 's/Vaskikas/Pelimanni/g; s/vaskikas/pelimanni/g; s/VASKIKAS/PELIMANNI/g' > /tmp/fix.patch
   patch -p1 --dry-run < /tmp/fix.patch
   ```

   The other way round, swap the names.
3. Pieces that fail are carried by hand, but look first whether the fix is in already in other words. Vaskikas' `ee450e6` (piano roll volume) is: two of its six pieces fail here. Words that differ in what a user reads: Forgeruns (Vaskikas) is Tunebook here.
4. Leave out release notes, presets, `Tests/FrozenLists.txt` and generated files. **Parameters and lists are never carried as a patch:** each product has an order of its own ([parameters](parameters.md)).
5. Run this product's tests and `hash_presets`.
6. Work in the other repository only if your task includes it. Otherwise name the fix, the commit and the products in your report to the owner.

A fix to the effects belongs in `tools/port_fx.py` of each product, and perhaps into TapparSAW, where they come from.

## A complete answer or change also covers

- Which sounds move in each product, proven by that product's own hashes. Nothing here is released; the relatives are.
- All relatives, not only the one it came from: Vaskikas, Jousimies, and TapparSAW for effects and the Browser.
- What differs on purpose and must stay: reeds have a filter of their own here ([D18](../DECISIONS.md)), so a fix to `OvertoneFilter` changes nothing in Pelimanni.
- The test that guards the fix goes along. Generated files are made again by their script, not patched.
- The list of shared files, if two have parted; a trap, if the mistake cost time.
