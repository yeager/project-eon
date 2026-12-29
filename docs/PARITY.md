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
| Millennium 2.2 | DOS / English | ZIP, original DOS files and LIB resources are hash-identified | Eon-owned EGA640 and MCGA title paths decode P00, run bounded drawing and palette steps, and admit title input and the `2200AD.EXE` COM handoff. The EGA map accepts real mouse input and follows source-bound selections, the F1 panel, F4 list and hover preview, and the F8 return to the Moon map. Initialized pixels composite in Original and Modern, with unknown pixels left transparent. These are bounded Eon policies without a historical DOS/BIOS execution claim | `TITLE.LIB` P00; `GX.LIB` records; `2200SAVE.I` positional evidence | UI, simulation, mutable state, saves, named controls and native helper ABI remain incomplete |
| Millennium 2.2 | DOS / Spanish | 720 KiB FAT12 image and original files are validated through cluster chains | Preservation scanner and diagnostics only; no native adapter, launcher route, CLI launch, title session, or renderer is admitted | No presentation is admitted | This edition is explicitly out of active runtime/parity scope; static identity, FAT12 structure and hash metadata remain preserved |
| Millennium 2.2 | Amiga / English | Corrected original ADF transfers and the first-stage entry are hash-identified | The bounded relocator models local bootstrap, graphics initialization, interrupt control, viewport setup and an Eon-owned interrupt registration. The caller proceeds from `$419b4` through the verified sixth graphics row | The first-stage planar writes are verified in owned memory. No complete original frame is claimed | Subsequent display behaviour, input and game loop remain unverified |
| Millennium 2.2 | Atari ST / English | FAT12 Equinox disk, PRG, config chain and named auxiliary literals are validated | The bounded bootstrap follows 28 traced branches, the reset-vector copy, LEA and MOVEA through $2accc | The decoded 320×200 frame and seven source-bound palette passes are presented from owned memory. Palette timing uses an Eon host policy | Further self-modifying execution, original VBL execution and interactive gameplay remain unverified |
| Deuteros | Amiga / English | Clean system/data ADFs, load ranges, bundles, VM records, bitmaps and initial audio descriptors are validated | Starts the recovered opening VM. The Eon-owned title route accepts a host language choice and loads from separately identified disks. The bounded Research turn draws its status, scans the 16 project bars and dispatches the selected descriptor. The zero-selection automatic return reaches the button caller on the immediate shared-service path. These are Eon service policies without a captured original execution | Opening pixels, RGB4 palette and initial PCM are sourced from original ADF data. Prompt and Research glyphs use source-bound pixels and localized presentation keys | The complete interactive gameplay loop, audio and saves remain incomplete |
| Deuteros | Atari ST / English | Protected/raw disk geometry and recovered boot stages are hash-identified | The host reads the source-selected physical tracks, follows the right-button release through 7000 animation steps, and admits Training, Production, bay transfer and return through Teams. A live fixture starts a third order | Source-bound palette, sprite, raster, Production and completion sound projections are checked against independent CPU execution. The third completion CPU fixture holds team strength at 19 | Other occupied bays, swaps, unrestricted team simulation and subsequent gameplay remain incomplete |

## What “all supported platforms” guarantees

Millennium DOS defaults to the Eon EGA640 profile, which reaches the
interactive map. The MCGA profile remains explicitly selectable.
Its target preview accepts confirmation and cancellation through the
source-bound callback and owned screen restoration. A live test verifies
both choices. Confirmation reaches the bounded order handoff.
The type-one and type-six name streams have bounded source checks.
The type-one live path reaches $b26e after status, value and date handling.
The source-generated probe prefix has a localization key.
The MCGA original-media test also reaches Moon Base and opens the initial
Research panel. It checks the hidden cursor return, DAC updates and the
source-bound text pixels. The live test also selects the second project
through Moon Base, returns to the global map and advances it with Time.
The separate F10 test reaches 100% for that project, draws the MCGA
completion bulletin, accepts mouse acknowledgement and restores the
saved linear aperture. It then accepts another Time action and returns to
map input with the completed progress retained. The live path also opens
the completed Research view, returns and selects a new project from the
F3 list. A second live test advances that new project to completion,
acknowledges its bulletin and returns to the map. Subsequent campaign play
remains unverified.

The MCGA production panel also admits the empty-slot path through its
source-bound outline, status and cursor return. The live test opens it after
the second research completion and checks the rendered outline and return.
The completed Research list also accepts a live selection and writes the
selected index to $1302 after restoring the screen. Subsequent campaign
effects remain unverified.

The DOS EGA F4 list supports source-bound hover previews, cancellation and
selection highlighting. Cancellation restores the saved planes. Selecting a
populated entry advances through the bounded detail-text streams. F5 admits
the bulletin-board screen, heading and prompt, then waits for input and
restores the saved screen. A real-media test exercises repeated opening and
return. The bulletin contents and wider simulation remain incomplete.

The DOS EGA Moon Base action reaches the original analysis background and
the bounded short text path through the recovered base hit table. The focused
test drives host input through the initial None branch, checks owned text
preimages and verifies cursor restoration and return to map input. The short
numeric branch and bounded Research diagram rendering have focused real-media
tests. The admitted Research return covers GX record `$57` and the subsequent
Eon sound service. Other diagram selections and the complete interactive
simulation remain unverified.

The DOS status timer also has a bounded first-Research-event continuation,
including the source-checked sound queue and completion bookkeeping.
Research list drawing and project selection have separate source tests.
The longer Research panel accepts the Moon Base selection and advances
through its verified GX return, localized project labels, SIBM playback,
cursor restoration, the bounded EGA outline and text positioning.
The live empty-slot path advances through numeric and status fields,
cursor release and return to the game loop. A live test covers reopening
the panel. Other project paths and the complete simulation remain
unverified.
The live Research list accepts source-bound hover and selection input. The
first timer event can advance with its verified sound service. The second
slot has source-bound selection and completion helpers with controlled tests.
The original-media test opens the completed Research list from the Moon Base
map and verifies the right-button screen restore. The completed-project
selection and return have a separate live test. The kind-one production path
has bounded slot-search, allocation and copy projections. The completed
Waverider selection displays its analysis label and returns to the map in a
live EGA test. A live test follows
calendar input through Research and the occupied Production warning. Live
allocation, full colony establishment and the complete simulation remain
unverified. The SDL host delivers standard-PC timer ticks in both presentation
modes under the documented host policy.

The DOS file panel has bounded screen and input paths. An Eon-owned read-only
virtual handle admits the first header of the identified original save.
Forward string operations at the first header use an explicit Eon policy.
The original direction flag is unknown. The reference-name policy marks the
other three slots unavailable and draws the four localized rows. A focused
original-media test reaches the active list and returns through the cursor
and status-update path. Selecting the supplied English reference slot
now restores its bounded state through the loader and returns to the map
under Eon's allocation and virtual-close policies. A separate original-media
test exercises this selection. New-game save capture still rejects unknown
state. Successful Eon saves override the matching slot and display
their own date and value. A real-media round trip covers loading the reference,
saving to another slot and loading that slot. The desktop host persists valid
writer output in checksummed Eon containers under its application settings
directory. It refuses to overwrite an unrecognized or damaged container.
New-game save capture, editing and complete simulation remain incomplete.

The Millennium Amiga path verifies the complete first graphics unpack,
palette transition and virtual boot-device operations up to its documented
transfer boundary. Deuteros Amiga advances the title callback through
source-bound initialization and mode selection under explicit Eon service
policies. These checkpoints do not establish original service timing or a
complete visible gameplay loop. Neither game has a verified complete
playthrough.

Deuteros Amiga also admits repeated Earth City input and a source-bound
News Bulletins selection. The native panel, image and RGB4 palette lead to
the checked $bd descriptor, ten source-bound image copies and panel drawing.
The French and German News report paths also render their source glyphs and
advance through the bounded post-report copy and buffer clear. The English
report has a separate source-bound adapter for the no-copy selector path.
The live title route admits the English initializer. The News copy and
WaitBlit policies return through $3973e to the $22390 dispatcher. The input
gate handles a held-button release and the verified sprite-service subset.
Viewport palette receipts are tracked separately from drawing-buffer data.
The selected View's owned bitplane bytes are presented with its own palette.
Unknown pixels remain transparent. Training and Research hover labels have
bounded source paths. Training reaches its direct display decode, offscreen copy
and initial numeric fields. The live zero-condition path admits button release,
control selection, resource adjustments and their redraws. A focused test
checks held repetition and release across title VBL pulses. Research clicks
decode four bounded views and copy an owned offscreen rectangle. The
status bars and selected-record rectangle have bounded continuations.
The live descriptor path additionally covers projects 5 and 6 with no
assigned team and the English unqualified message for a newly allocated
team. It returns to department navigation and permits another stationary
grid click. Blank map entries clear the previous selection. A bounded
first Training queue service models countdown and team allocation, with
the rest of the turn still pending.
Production accepts a localized hover and decodes three bounded views. Its
status path resolves the indexed records, draws the bounded status glyphs,
and advances through the first verified field controls, spacing and cursor
position return. The verified English unknown-status label and the selected
language's empty-status label have localized presentation keys. The
zero-status branch decodes and copies the verified production graphic to
owned display memory. A subsequent layout descriptor, wide graphic and
status-word branch have bounded continuations. The empty branch renders
source-bound English, French and German labels with localized presentation.
The bounded indexed path also renders the verified one-team status. Other
indexed status labels remain separate boundaries.
The live empty-status Production return reaches Earth City navigation and
reopens Time after host VBL delivery. The live Production order test also
selects project 6 for team 2, checks its indexed status graphic and returns
the team to its bay. A separate live test recruits 64 trainees for that team
and observes the first completed unit through the bounded time and display
return. Further orders and a complete campaign remain unverified.
The live Research test reaches progress 100, updates bounded
resource stocks, and returns to Production navigation.
The Research reentry test also completes Shuttle Chassis and Shuttle
Drive Unit through Time input. Production hover covers both completed
components with source-bound graphics and localized labels. A further
live test trains both teams, orders Shuttle Chassis and advances Time
until its stock count increases. The same live test then orders Shuttle Drive
Unit and advances Time until its stock increases while retaining the Chassis
count. It completes Orbital Factory Section, returns the production team,
and selects New Shuttle in personnel. The owned state consumes one chassis,
initializes the first shuttle slot and unlocks its map control. The bounded
shuttle return redraws the Earth viewport and accepts a subsequent Time hover
in the English live test. The viewport admits English and German; French
shuttle input and SpaceDock assembly remain unverified.

The shuttle path draws Crew, Engine status, Cargo, free-space and ETA
labels through the bounded $3083a checkpoint. The French and German
source streams have separate 68000 checks. The bounded kind-one duration
field follows through $30870. The caller reaches the VBeamPos/BltBitMap/
WaitBlit sequence at $2d4aa and returns to $30586 under an Eon beam and
copy policy. The live test checks the owned display copy. Subsequent
shuttle actions remain unverified.
The live title VBL path admits a source-bound clock prefix and its mode
dispatch when its prerequisites hold. The mode-15 countdown can advance
to the next service boundary. Full time advancement and subsequent
simulation remain unverified.

On the bounded Training path, a wrapped clock can advance three queues,
the turn fractions, and the sixteen turn records when a fraction carries.
The ship scan and its status service can visit eligible records in order.
The following Research gate checks the unpatched vector and interrupt flag.
These transitions require owned source and state. A complete simulation
tick and a playable campaign remain unverified.
Millennium's F5 cold-screen helper has source
tests without a proven live entry.

Every active runtime release is selectable from the launcher and explicit CLI
platform selection never substitutes a different platform, language, or outer
container identity. The Spanish Millennium DOS release remains preservation-only. A
missing data path remains read-only: Project Eon reports it and does not create
the default directory.

The [gameplay verification scenarios](GAMEPLAY_VERIFICATION.md) describe
non-combat milestones from the manuals and their evidence requirements.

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
