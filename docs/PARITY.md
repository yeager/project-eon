# Project Eon parity matrix

This is a preservation status record, not a compatibility claim. “Starts”
means Project Eon can select the identified, user-supplied release from the
card menu or CLI and enter the stated verified session. It does **not** mean
that the original game is playable to completion.

All rows use media read in place. No original archive, disk, asset, save, or
runtime data is unpacked, copied back, changed, or distributed by Project Eon.

The release-exact, machine-checked status fields are in
[`parity-matrix.json`](parity-matrix.json). It covers every recognised archive
or direct-container identity, including releases that share a platform and
language but must never be silently substituted.

| Game | Platform / language | Recognition and data access | Current verified runtime | Original presentation | Hard boundary before parity |
| --- | --- | --- | --- | --- | --- |
| Millennium 2.2 | DOS / English | ZIP, original DOS files and LIB resources are hash-identified | The Eon-owned EGA640 path admits the exact loaded `TITLE.LIB` prefix, decodes P00's 64,000 indices, executes the first planar transform and hash-bounded descriptor loop through all 37 entries. Initialized four-plane pixels with the admitted RGB6 palette now composite in both Original and Modern; unknown pixels remain transparent. The CLI still stops at `$0127` for private INT `$91` function `$0013`; the observer-only BIOS route stops at `$0127` for function `$0019`. Neither path claims original hardware execution | `TITLE.LIB` P00; `GX.LIB` IMG00/IMG01; `2200SAVE.I` positional evidence | Implement a separately labeled retrace/service continuation; then recover title input, game handoff, UI, simulation, mutable state, saves, named controls and native helper ABI |
| Millennium 2.2 | DOS / Spanish | 720 KiB FAT12 image and original files are validated through cluster chains | Preservation scanner and diagnostics only; no native adapter, launcher route, CLI launch, title session, or renderer is admitted | No presentation is admitted | This edition is explicitly out of active runtime/parity scope; static identity, FAT12 structure and hash metadata remain preserved |
| Millennium 2.2 | Amiga / English | Corrected original ADF transfers and the first-stage entry are hash-identified | Materializes the genuine first transfer and stops at its `$41000` entry | No frame is claimed beyond the launcher; no generated substitute is used | Register-save effects, vector-$10 handling, transformed continuation and game loop are unrecovered |
| Millennium 2.2 | Atari ST / English | FAT12 Equinox disk, PRG, config chain and named auxiliary literals are validated | Starts a bounded bootstrap session | No original frame is drawn | GEMDOS/XBIOS results, `MILL22E.INF` loader ABI, codec, palette and planar layout are unrecovered |
| Deuteros | Amiga / English | Clean system/data ADFs, load ranges, bundles, VM records, bitmaps and initial audio descriptors are validated | Starts the recovered opening VM; the boundary-gated native title route applies the exact first `LoadRGB4` palette as Eon-owned state, runs all four local state-init writes using the hash-bound initial word at `$20276`, returns to `$40400` before the next graphics-service call, and connects SDL rawkeys through the exact `$40638/$40662` response-loop caller prefix. Eon applies only its hash-bound `$1bf36` toggle or `$dff180` shadow write. Gate-zero RAWMOUSE motion now advances verified local selection arithmetic at `$20118`, records `MoveSprite` arguments and stops before graphics.library vector `-$1aa`; this remains Eon state, not observed original execution | Opening pixels, RGB4 palette and initial PCM are sourced from original ADF data; native bitplanes and saved-scanline transfers are verified separately but do not prove a displayed frame | `$40574` services and the `$201b6` graphics effect, a visible response-driven frame, original control meaning, broader gameplay and saves remain unverified; typed external returns/port observations are still required |
| Deuteros | Atari ST / English | Protected/raw disk geometry and recovered boot stages are hash-identified | Starts a bounded protected-media boot session | No Amiga artwork or synthesized Atari screen is substituted | XBIOS, callback, state selection and later resource semantics are unrecovered |

## What “all supported platforms” guarantees

Every recognised release is selectable from the launcher and explicit CLI
platform selection never substitutes a different platform, language, or outer
container identity. A
missing data path remains read-only: Project Eon reports it and does not create
the default directory.

When English identifies exactly one hash-recognised outer release for a
selected game/platform, it is the default for both launcher and CLI. An
explicit `--release-language` narrows media but does not identify a container.
If multiple containers remain, the launcher inserts an **Original release**
card page and the CLI requires `--release-sha256`. This does not translate or
mutate original in-game text bytes. Both Original and Modern localize every
player-visible game string through a stable presentation key and the selected
PO catalog.

The portable entry points are:

```sh
./build/project-eon --data /path/to/original-media
./build/project-eon --data /path/to/original-media --game millennium --platform amiga
./build/project-eon --data /path/to/original-media --game deuteros --platform atari-st
./build/project-eon --data /path/to/original-media --inspect
./build/project-eon --data /path/to/original-media --inspect --game millennium --platform dos
```

`--inspect` is a non-SDL, read-only provenance view. The optional game and
platform filters restrict the reports printed after recognition; they do not
change, unpack, or otherwise prepare the supplied media, and they cannot cause
a platform or language fallback.

## Evidence gates for a new playable path

Before expanding any row into a broader runtime path, add all of the following:

1. Hash-identified source media and bounded offsets/ranges.
2. A caller-connected code path or an observed genuine execution trace.
3. Decoded format/ABI bounds, including malformed-media rejection.
4. Native and/or frame golden tests from supplied original data.
5. A preservation record in [PRESERVATION.md](PRESERVATION.md), including
   addresses, hashes, uncertainty and what remains unexecuted.

Until those gates are met, the launcher must retain the explicit boundary
instead of fabricating a screen, save, input action, or game rule.

Reference traces are external, hash-addressed evidence. Their validation-only
admission format is documented in [REFERENCE_TRACE_FORMAT.md](REFERENCE_TRACE_FORMAT.md);
generic trace acceptance is not emulator replay or parity evidence by itself.
