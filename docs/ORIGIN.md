# Where this code comes from

Pelimanni began as a copy of Vaskikas (github.com/derpmunster/Vaskikas), commit a543392 (version 0.2.0, built green on Windows
and Mac), on 30 December 2026. Vaskikas in turn began as a copy of Jousimies, commit 8f5d480, on 28 December 2026. The name was
changed everywhere, also in comments that tell of older versions: a version number in a comment is one of Jousimies or Vaskikas.

Taken out: brass, woodwinds, the pipe organ, the orchestra behind the hits, the XY pad and all presets.
Put in: `Source/DSP/ReedInstruments.h`, `ReedVoice.h`, `ReedBand.h`.

The three are separate from there on. A mend to code they share is carried over by hand.
Its own identity: manufacturer code Peli, plugin code Plm1, FL state magic PLMI.
