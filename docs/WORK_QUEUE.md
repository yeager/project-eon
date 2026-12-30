# Project Eon P0 work queue

## Playable-path verification

The DOS F9/F10 host timer remains eligible at the source-bound $73cc,
$73cf and $73d2 wait checkpoints. The SDL driver previously advertised
only $73cc, suspending delivery while the native loop advanced. The
interrupt planner still checks owned instruction bytes and callback state.
Verify sustained time progression and subsequent Research reentry with
the live host clock. Original interrupt cadence remains unmeasured.
The repeated MCGA Research test also drives the subsequent Time action
with the SDL host-clock policy and simulated frame timestamps.

The live Millennium Research test selects a project, advances time through
F9 and returns through the map to Research. Keep explicit host interrupt
delivery separate from any claim about original timing. Verify the longer
completion and production paths independently.

The DOS Research path now includes the source-bound resource debit and its
screen animation. The opt-in `millennium-dos-ega-research-debit-real-media`
test checks the live selection and completion route through this debit.
Continue from the returned panel state and verify subsequent projects and
save/load independently. This path does not establish full gameplay.

The DOS file-error path now draws the source-bound error message and waits
for release followed by a new input. The missing-slot live tests exercise
the three unavailable load slots. Verify panel reentry and repeated input
before treating this route as complete.

Deuteros Research accepts a host click, selects its source-bound descriptor,
and decodes four views followed by an owned buffer copy. The presentation
regression checks the visible bitplanes. Training reaches its completion,
mode selection, button release, control selection, a resource adjustment
and its redraw. The Research turn path includes bounded ship and team
maintenance scans and timer updates. Continue the remaining source-backed
status and Training paths toward verified play over multiple turns.

The Millennium DOS EGA map tests exercise multiple real mouse selections,
panel returns, and the fixed F1, F8, F9 and F10 map controls. The F4 list
has bounded source-backed drawing, hover preview and cancellation with live
regressions. The cancellation restores the saved EGA planes and follows the
verified video and sound branches. Selecting a populated entry draws the
verified highlight and advances through the bounded detail-text streams.
Continue the source-backed return path from the remaining helper boundary.
Keyboard and mouse input must
reach the same source-bound paths in the SDL application. The positioned GX
records retain their individual alignment and driver effects. The game loop,
simulation and save/load path remain incomplete.

The Deuteros Amiga title route carries owned sprite and controller state
through language selection, disk identity checks, bounded workspace loading,
and source-bound display decoding. News and Training have live entry paths.
Training's zero-condition path reaches the verified offscreen and display
copies. Continue from the $2d5c0 return into the source-bound text and input
path. Keep boot data, service policies and real host input distinct when
extending the loader. Recruit transfers and time advancement remain open.

The [Millennium instructions](https://m.emuparadise.me/GameBase%20Amiga/Extras/Instructions/M/Millennium%202.2.txt)
and [Deuteros manual](https://github-wiki-see.page/m/DeuterosX/DeuterosX/wiki/Deuteros%3AManual)
help prioritize non-combat interface and resource-management paths.
Manual descriptions are contextual guidance. Native behavior still requires
hash-bound original code or observed execution evidence.

The strict canonical launch-corpus test requires the pinned Millennium
Amiga and Atari ST archives. Alternate recognised media can run through the
direct-media tests, but cannot satisfy that exact-corpus check.

## Native execution boundary

The admitted Atari BSS copy, Millennium GEMDOS return suffixes, and Deuteros
CIA input prefixes now use bounded C++ translations. The application does
not link the 68000 interpreter. Offline tests retain it to compare flags,
register effects, branch decisions, and instruction counts against the
hash-bound source paths. These translations cover only the verified spans.

## Native title handoff

The SDL session controller now drives Millennium's title-to-game handoff
through the same coordinator that owns the DOS process continuation.
A genuine-media regression reaches the handoff through the controller and
checks the parent EXEC return. The game still stops at the post-GX call
boundary described below.

SDL gamepads are now opened on startup and on connection. Disconnecting a
held controller releases its Deuteros opening input, while another held
controller keeps that input active. A virtual SDL gamepad test checks device
ownership and button events.

Menu-launched Millennium titles now create SDL textures even when the
presentation snapshot was preloaded. A failed sound-driver admission restores
the chooser so another available driver can be selected. Deuteros outer input
polls respect the same settings-modal suppression as other host input.
The resource-load retry also observes this suppression. SDL refreshes the
pending Deuteros checkpoint after a successful resource continuation before
sampling another input boundary.
Title hit selection now stops when the Deuteros main-stage bootstrap owns
control, while the registered input device remains active. Millennium's EGA
title clock delivers bounded 50 Hz catch-up ticks independently of rendering.
Suspending the wait preserves tick numbering within the same generation.
The SDL overlay converts the admitted six-bit EGA attribute palette to RGB6.

Deuteros' detached title drawing continuation now applies the verified
zero-mode opcode `$08` pointer update only when its input cells are owned.
It remains a title rendering step and does not establish a gameplay action.

## Archive parser verification

ZIP DEFLATE extraction now grows its output from decoded chunks and rejects
size mismatches without allocating the advertised output first. Stored
entries are size-checked before allocation. The deterministic parser stress
test covers synthetic stored and DEFLATE entries, signed data descriptors,
STX sectors, empty and multi-chunk output, and inconsistent size fields.
Use `eon-parser-mutation-stress-test [iterations] [nonzero-seed]` for longer
runs. Keep sanitizer builds and their temporary files in the external cache.

## Native presentation and input lifecycle

Deuteros now presents the owned native title surface during title-stage
execution and prioritizes the published main-stage frame when available.
Unwritten title pixels remain transparent. The reference trace path retains
its artifact admission checks. Surface decoding and runtime checksums are
cached until their inputs change.

Millennium's SDL input path releases accepted held keys on focus loss and
when opening settings. Deuteros stops its opening scheduler at handoff even
when the handoff occurs on the catch-up limit.
The native EGA presentation state and game keyboard handler remain bound to
owned memory and the installed vector. These changes do not establish full
gameplay parity.

The English Millennium DOS Eon path now continues through the post-GX
mode check, video setup, virtual palette loop, bounded record read, type-2
decode and mode-4 planar conversion. The first record reaches the caller
at `$5b3a` and prepares AX=`6` for the private video call at `$5b82`.
The video-driver return and visible output remain unverified. Mode 1 and
other unhandled modes retain their own boundaries.
An offline PCrecomp lift of the already modeled `$5b1f..$5b37` prefix
was compiled on trv2 against the hash-admitted English image in memory.
For the admitted zero index and count 180, the lifted prefix left a zero
word on the stack and SP at `$fffc` from `$fffe`. This comparison covers
the prefix only and supplies no result for the following private service.
Ghidra is available on trv2. Static analysis cannot establish the missing
live interrupt or stack state by itself.
SDL host input is suppressed consistently while settings are open.
The available-release CLI test checks each discovered active release's exact
hash, platform, language and Original presentation at launch admission. The
separate canonical corpus test still requires its complete pinned archive set.

## Completed native Deuteros VBL callback and `$22bea` service

The installed VBL wrapper and `$207fe` callback are now hash-bound in
`PRESERVATION.md`. The callback advances `$2079e`, conditionally updates two
palette structures through `$207ea`, and calls the already modeled audio
consumer `$22bea` through `$207eb`. The native title-stage path now verifies
both the 44-byte AddIntServer caller prefix and its six-byte JSR/RTS, checks
the original interrupt node, registers within the active runtime generation,
and clocks the callback at 50 Hz independently of rendering. Stale generation
ticks are rejected. The main-stage loader maps ADF `+$5800` to RAM `$20000`,
making runtime `$22bea` ADF `+$83ea`; the owned 1080-byte routine span is
hash-checked before the bounded native consumer runs. Callback and consumer
RAM effects publish atomically, while custom-chip writes remain ordered result
intents only. Failed or unowned service inputs stop before `$20860` and
generation-block later scheduler work. Native tests cover counter progress,
descriptors, DMA intents, and that MMIO addresses are not materialized in
runtime RAM. Keep the opening's independent tick phase and native main-stage
phase separate; do not equate renderer frames with VBLs or infer hardware audio
behavior.

## Current DOS descriptor continuation

The English EGA title exit now connects to the typed title-to-game session
only after the active source-checked runner reaches `$1a18/AX=$4c00` with its
Eon vector, mouse, and stack policies complete. An Eon-owned DOS 2+ compatibility
service then applies the documented title termination, parent EXEC return,
child status, and exact `$024c` game EXEC request as separate typed steps. It
then allocates a separate hash-bound Eon COM process for `2200AD.EXE`, validates
the arena-owned segment, and reaches its first private startup return at
`$0129`. The child PSP now receives the exact hash-bound `MILL.COM` tail prefix;
its selector digit comes from Eon's selected video-driver policy, not an
observed DOS/private-driver return. This is an Eon process contract, not
historical DOS allocation or a playable game. Deuteros remains gated on a
recorded title action and ordered native-service returns that select its
production-wired main stage.

### Eon no-cassette startup policy

The deterministic Millennium DOS path now admits the exact English
`TITLES.EXE` caller/return spans and advances from INT `$15` AH=`$01` requests
at `$1ab9/$1ac1` under an explicitly Eon-owned absent-cassette choice
(AH=`$86`, CF=1). AL and other BIOS result bits stay unknown; Eon preserves
BX under its own stated caller policy. The hash-bound local RET reaches
`$1bf2`; the runtime then executes the exact `$11a7` setup callee and `$114e`
prefix. An Eon-only timer-vector policy now advances the exact `$115d` read
using an explicitly null prior handler, keeps that value out of original
observation records, installs the hash-locked title timer entry, and reaches
the keyboard-vector read at `$12ad`. A separate Eon null-prior-handler policy
then installs the exact title INT 9 handler without recording the null pointer
as an observation or invoking that handler. The selected video-mode call now
reaches private INT `$91` at `$0127`. For the English EGA640 profile, the Eon
host-clock retrace path and hash-bound function-six drawing continuation carry
the title through all 15 draw records. A separate SDL scan-code service writes
the title handler's local key-state bytes under Eon provenance. These paths do
not claim DOS observed empty vectors, original BIOS equivalence, or execution
of the old INT 9 chain. The remaining playability blocker is the
evidence-backed transition from Eon's key state to a title action and native
game state; `$0127` itself is the video-driver boundary, not a gameplay action.

Millennium's exact DOS `Set Vector` result boundaries now commit the
hash-bound caller's `CS:$1124` handler pointer into owned IVT memory for
vectors 0 and 4. Existing get-vector observations remain separately preserved
at their caller cells. This does not prove captured DOS execution or handler
dispatch; the typed result is the explicit service input. Continue the
non-mode-1 initialization at `$114e` and trace the opaque setup/handler work
from owned media and observed service returns before claiming title playability.

Mode one's palette source is now corrected to TITLE.LIB `[$25f9,$28f9)`.
The original LDS restores library-base:$0006; the former `$4865` overread
was a relocated-pointer error. The complete 768-byte copy now reaches its
real BIOS request at `$0fd8`, AX=$1012/CX=$00ff. A separate typed BIOS result
permits return to the shared setup. Hardware-dependent graphics selection
still needs captured evidence. The active runtime now owns a hash-locked
EGA640/MCGA loader session behind typed selector and DOS-result observations,
and unit tests cover the explicit open/seek/allocate/rewind/read/close path
through the `$020c` SetVect result. Those tests use synthetic observations;
they do not prove the original selector, IVT contents, or INT $91 dispatch.
An optional typed INT $91 IVT tuple may now follow that raw DOS result. It
preserves the observed interrupt, offset, and segment verbatim, including a
mismatch with the loaded image address. That comparison is correlation only;
it does not establish successful installation, handler dispatch, or service
execution, and it does not select a private service. No private service can
yet be selected from the driver profiles. Title mode alone does not establish
which driver is installed.
The hash-bound English function-$00 profiles validate exact instruction spans
through their match-continuation opcodes. The standalone session accepts the
conditional cache query result, set-mode result, and verify-query result as
typed external inputs; it stops at the successful continuation or mismatch
RET opcode after applying the proven local zero-AX operation. Focused real-
media tests cover both original leaves and rejected/reordered results. No BIOS
behavior, caller return, IVT contents, or private-handler dispatch is
established. The bounded successful postlude below records only hash-bound
local instruction effects and typed stop points.
The separate success-postlude step models EGA's local `$0192` write and
register clamp. Its next prefix records an explicit pending `PUSH SI` stack
write, then stops before one-count `POP AX` `$022e` or VGA `OUT` `$0207`. The
one-count path advances through its paired POP and, with explicit DS input,
records the pending `$008a` store and stops at RET `$0234`; continue only with
an exact caller/return observation. The multi-count EGA path now accepts
explicit DS and records each bounded descriptor write and `$1f40`-byte plane
clear through the balancing POP at `$022e`. The shared local-pop/store path
then restores SP and records the `$008a` write through RET `$0234`; its RET
destination is accepted only as a typed stack word at that exact `SS:SP`.
The session records the near-RET IP/SP effect but does not execute the target.
The loop outcome retains the preceding VGA `OUT` as a port-write intent,
without modeling device effects.
The zero-count input decrements to `$ffff` in the original and is rejected by
this bounded step rather than expanding into an unbounded clear loop.
MCGA's branch step stops at the `$023d` single-count target or before INT
`$92` at `$021f`. No graphics or private-service behavior is inferred.
The standalone English function `$1f` session now requires the explicit
runtime DS-local byte and stops at its hash-bound RET instruction for EGA640
and MCGA. It does not use either file's initialized zero or establish caller
reachability.
Function `$13` also has a standalone poll-loop session; continue it only with
ordered raw reads from VGA status port `$03da`. A completed poll does not prove
an MCGA interrupt postlude or select an installed driver.
The standalone INT `$91` function-`$13` session now hash-binds the EGA/MCGA
dispatcher prefix and table route, carries the typed `$0129` interrupt frame,
and models MCGA's `$01e4` clear plus explicit `$01e5` conditional byte. It
continues the nonzero `$01e5` path through the hash-bound local callback
prefix at `$0d22`. Its typed byte and word reads select only the proven branch
destinations `$0c94`, `$0d10`, or fallthrough `$0d35`. From `$0c94`, a typed
nonzero `$0c92` counter is decremented and the local `$01e4/$01e5` flags are
cleared before stopping at RET `$0d10`; a zero counter now records the exact
eight register pushes from `$0ca2` through `$0ca9`, accepts a typed
`CS:$0c8c` far pointer at `$0caa`, pushes its offset, and stops before the
descriptor-word read at `$0cb0`. The `$0d35` branch records `$01e4=1`, accepts
explicit register values and `SS:SP`, and records the nine ordered stack
pushes. It accepts a fresh CS:`$0d18` word at `$0d44`, a far pointer from
CS:`$0d1a` at `$0d49`, then DS:`SI+8` at `$0d4e`, stopping at `$0d54` or
`$0dad`. From `$0d54`, it reads the video pointer at CS:`$0d1e` and the byte at
DS:SI, selecting `$0dcd` for 1, `$0dcb` for 2/3, or `$0dad` for 0/4..255.
The bounded `$0dad` model applies one authenticated decrement/`SI += $0c`/`LOOP`
iteration and accepts a fresh typed word at `$0d4e`; it stops at `$0db5` when
CX reaches zero. The `$0dcb` route records its jump to `$0e46`. Its
hash-bound local setup now accepts typed descriptor bytes/word at `$0e49`,
`$0e55`, and `$0e62`, computes the row count and 16-bit source/destination
registers. The hash-bound pixel loop accepts its ordered source/destination
reads, conditionally applies the threshold reduction, records memory writes,
and returns to `$0e71` between pixels or reaches the final-pixel epilogue at
`$0e8f`. Explicit ordered SS:SP reads
restore SI/DS, then the descriptor count is decremented; its zero branch clears
the descriptor byte, and both branches reach the jump boundary `$0d6a`. These
stack and memory values are scenario inputs, not captured runtime observations.
The palette-descriptor prefix from `$0d6a` now updates the index/count fields
and records the first VGA `OUT DX,AL` effect at `$0d82`. Explicit status reads
from `$03da` are accepted at `$0d94` until bit 0 is set. The palette pointer at
CS:`$0d1e` is then observed, and all three byte/write pairs to `$03c9` are
modeled per bounded step. The `$0da1` LOOP updates CX and either begins another
triple or reaches `$0da3`; the hash-bound descriptor epilogue is modeled
through `$0db5` with explicit SI/DS/CX stack words and a branch to `$0d4e` or
`$0db5`. Nine final register pops and both CS flag clears are modeled through
the RET at `$0dca` to the hash-bound `$0021` CALL return at `$0024`, then reaches
the callback-path IRET boundary. This proves only the static route; runtime
reachability remains unobserved. Other VGA port I/O remains outside the model.
The `$0d10` RET also returns to the hash-bound `$0024` CALL continuation;
the zero-counter branch stops before its `$0cb0` descriptor read. The zero `$01e5` path still
stops at IRET. These scenario
inputs do not authenticate the installed vector or prove title execution
selected this handler.
Successful original MCGA/EGA640 initialization returns title mode 1/4,
respectively. The existing global-mode-2 descriptor regression uses explicit
arithmetic observations; it is not evidence that either supplied driver
reaches that path. Mode one's repeated palette now uses the current library
bytes, selects `$1c07->$1ac6`, and enters its own bounded descriptor
postprocessing. All 37 records translate 368 decoded bytes in place before
the shared `$1967` return. This execution accepts the actual library allocation
instead of requiring the test fixture's `$3000` segment. Earlier BIOS/private
results remain explicit inputs; graphics-loader ownership and EGA mode-four
postprocessing remain priorities before claiming a complete driver path.

The owned mode-two path now addresses the complete 37-record loop using the
actual relocated directory at TITLE.LIB+$4813. The first record is
$3294:$0001; the former $5050 mapping and lookup alias are rejected.
All header, payload and lookup reads remain within the verified leaf.
Each finite quantum preserves exact segmented addresses and commits session
plus memory together. After the loop count reaches zero, the owned caller
continues through RET $1967 to $1c20, reads runtime word CS:$1896, shifts it
right once, and enters $1931. The child executable image already supplies
this word; the continuation reads current native memory rather than assuming
its initial value. It stops at private INT $91 at $0127, requested by
$1937 with AX=$0013. Recover this service and its caller-specific return
before advancing into the $1917 patch helper or title input.

The EGA640 mode-four descriptor continuation reads the exact `$14f0`, `$14fc`,
and `$1500` header operands, then emulates the hash-bound `$15c5..$163a`
planar loop using initialized decoded bytes and the exact record table. A
real-media regression now drives the body for all 37 records, checks stride,
clear, planar writes and resulting emulated memory, and uses only the admitted
child image to seed native memory. Its startup INT 91h, DOS and BIOS returns
are synthetic fixture inputs, not captured observations; captured runtime and
decoded-pixel parity remain unverified. Keep mode four separate from MCGA
mode-one translation and the synthetic mode-two regression; keep mode three
distinct and leave private function `$0013` unexecuted until its result is
evidenced.

The title's hash-bound AX=`$0006` caller now has standalone EGA640/MCGA
entry-side clipping models. They accept only ordered descriptor-word reads,
preserve each driver's distinct signed/unsigned 16-bit branch behavior, and
stop before source pointers, helper calls, VGA I/O, or pixel writes. This does
not select the installed driver or establish a captured `$0006` dispatch; real
call reachability, descriptor provenance, rendering, and frame comparison
remain open.

MCGA static follow-on spans now have a standalone observation model for
`$071d..$072d`: read the descriptor byte at `ES:BX+$12`, derive `DI=$b0+byte`,
read `DS:[DI]`, and record its store at `DS:$07b9`. DS and CS remain distinct
types because later code reads `CS:$07b9`. This model is independent of the
clip-prefix model and proves no runtime reachability. A second standalone
model now covers `$072d..$073a`, including the recorded DS stack write, ordered
descriptor/source far-pointer reads, source header word, DS changes and stack
pop. It stops before `$073a`. Neither model is chained to the clip prefix.
`$073a..$076f` now has a standalone typed register/stack observation model,
starting from an explicit 16-bit register snapshot and ordered descriptor
reads, with no assumed reachability from either earlier span. It stops before
opaque helper `$0666` and assigns no helper/blit meaning. Its real-media native
test checks signed multiply, 16-bit register arithmetic, all five `SS:SP`
writes, and the no-wrap bound BX <= `$ffee`. The MCGA loops
`[$078b,$079d)` and `[$07a1,$07b5)` now have a hash-bound register/address
observation session. It records the word/byte REP phases, DF-directed SI/DI
stepping, per-row BX/DX strides, and BP/JNZ iteration. DF, segments, and
registers remain explicit inputs. A separate bounded executor now reads only
initialized bytes from `NativeRuntimeMemory`, takes the real-mode A20 mapping
explicitly, preserves ordered MOVSW/MOVSB reads for overlapping copies, and
commits unique final destination bytes in one atomic batch. Its real-media
test covers both DF directions, overlap, an A20 alias, and rejection without
partial mutation when source bytes are absent. It accepts the completed
hash-bound caller result directly, validates the returned loop against the
driver bytes, and refuses outcomes without the `$88` branch and matching RET.
This is still not wired into release runtime: the DOS guest does not feed it
live registers or memory, and neither runtime reachability nor pixels are
established. A new complete linear candidate scan of the exact English game
image locates three AX=6 near calls to the private wrapper at `$0124` (`$5d7c`,
`$6b0c`, and `$ad15`); the third call uses 16-bit IP wrap. See the caller
facts and report hash in `PRESERVATION.md`. This is static caller evidence, not observed
reachability or an installed-driver proof. Next, capture the caller registers,
descriptor bytes, private INT `$91` return and loaded driver identity at one
of those sites; then connect only that call path to guest-owned state, resolve
A20 mapping from the running DOS environment, and compare visible output
against a capture.

An integrated MCGA caller observation now connects the setup and helper
outcomes across `CALL $076f`, explicit caller stack reads, `CS:$07b9` and the
two `$88` copy branches. It feeds the selected state into the corresponding
hash-bound copy-loop address model and records the outer RET word at `$079c`
or `$07b4`; a helper carry path instead models `$079d` cleanup and `$07a0`
RET. A non-`$88` CS byte now exports the recovered `$07b5` register snapshot
to a bounded byte-effect model for `[$07b5,$07c7)`: ordered `DS:SI` reads,
`ES:DI` reads/OR writes, DF-aware SI, forward DI, row strides and SS:SP
push/pop observations. The snapshot and branch remain caller-supplied facts;
no game reachability or pixel interpretation is established.

The following paragraphs retain earlier recovery history. Their intermediate
stops and historical source assumptions are superseded by the current
[title initialization contract](MILLENNIUM_DOS_TITLE_INITIALIZATION.md).

The Millennium DOS non-mode-1 title path now observes both external vector
pairs and atomically installs the exact timer and video hooks. Its verified
caller continuation enters the repeated mode call `$1c02->$1ada`. Mode one
has a distinct BIOS boundary at `$0fd8` after its corrected palette copy.
The repeated `$1ada` call now consumes a fresh typed
INT `$91` result and sixteen fresh typed BIOS palette results, returns through
the caller setup, and stops before `$1c0e->$135e`. The next DOS evidence job
is recovering that callee without inventing setup or driver behaviour.
The `$135e` callee is now native and atomically binds its selected allocation
pointer into title state. The `$1c11->$0ff3` request now reaches typed private
INT `$91` function `$0019` at `$0127`. Continue only with its raw result;
its setup ABI remains unproven. The raw result is now retained separately and
the caller stops before `$1c17->$1725`; recover that callee next.
The `$1725->$1390` route is now native through its exact pointer setup and
stops at the typed two-word far read `$13aa`. Supply only the genuine words
from the reported relocated source before continuing.
The genuine `$0006/$0000` words are now provenance-checked and the normalized
pointer is committed. Continue with the typed record word at `$13cd`, source
`$3000:$001e`; do not infer loaded record contents.
An attempted automatic continuation from the admitted `TITLE.LIB` allocation
was rejected during focused native testing: later record-byte values cannot yet
be established solely from that allocation in this caller route. They remain
typed external observations until a hash-bound provenance mapping proves their
source; do not use generic DOS physical aliasing as a substitute.
The first record word `$0140` is now admitted through the dedicated
single-word facade. Continue at `$13d0` with genuine word `$00c8` from
`TITLE.LIB+$001c`.
That `$00c8` word and its exact multiplication effects are now native. Continue
at `$13e2` with the external `$3000:$001a` word.
That genuine zero word and adjusted-product write are native. Continue at the
typed byte boundary `$13e9`, source `$3000:$0007`.
The genuine `$23` byte is now admitted through all production facades and its
incremented `$24` is committed. Continue at `$13f2`, source `$3000:$000a`.
The genuine zero byte and complete local return/request build are now native.
The raw function-`$0006` result resumes into function `$001a`; its raw AX,
FLAGS, and ten-byte `CS:$0fdf` record are now admitted atomically. The first
`$1941` title-loop iteration advances both output pointers and stops at the
typed two-word `$13aa` read from relocated `TITLE.LIB+$000f`. The genuine
`$0503/$1f02` pair is now provenance-checked and normalized to
`$5050:$0003`. The raw runtime words at `$5050:$001b` and `$5050:$0019`
are now admitted through all single-word facades. Their exact unsigned
product/store sequence is native.
The third typed runtime word from `$5050:$0017`, the byte from `$5050:$0004`,
and their exact arithmetic/store sequences are native. The typed byte at
`$13f2`, source `$5050:$0007`, and both deterministic branch continuations
are also native. The one/two branch owns its first payload byte and exact
prefix through `$1427`; the complete hash-bound `$1437..$1487` escape, run,
lookup, high/low-half, and extended mode-two output loop is now native with
atomic writes. The `$1488` post-record mode dispatch is native and stops at
typed first-header bytes `$14a9`, `$14f0`, or `$1647`; continue from those
genuine ordered runtime observations. Mode two now owns its genuine `$1647`,
`$1653`, and `$1657` inputs and exact setup through typed source byte `$16b3`;
continue there without assigning lookup or pixel semantics.
The full typed `$16b3..$16e8` nested byte-pair loop is native, including
lookup boundaries, atomic destination writes, repeated row/column edges, and
return. It can now consume bytes directly from owned native memory, including
physical-equivalent DOS segment aliases, under a finite transactional cap.
Its `$16e8` return is caller-connected through exact `$1740..$1763`, genuine
embedded `$170c/$170e` table words, raw callee-word copies, and the complete
private function-six boundary at `$1764->$0122`. Continue from that typed
private result; do not infer pixel or palette meaning. The later function-six
return is now state-distinct, advances the title loop's output pointers to
`$02e0`, and stops at the next descriptor pair `$13aa`, source `$3481:$001b`.
That one pair is now automatically sourced from hash-admitted
`TITLE.LIB+$482b` after an exact segment-to-physical proof and normalizes to
`$32a1:$0006`. Continue only with the typed runtime word at `$32a1:$001e`;
do not generalize this one proven alias into generic DOS memory semantics.
The same leaf-relative proof now admits that record's complete fixed header
atomically. It additionally admits the exact first payload byte at
`TITLE.LIB+$2a32` and executes `$1419..$1427`, including the write to
`$4000:$02e0` and the non-zero loop edge. The exact next stream byte `$10`
and its two admitted lookup bytes now execute both decoder nibbles, producing
`$00/$01` at `$4000:$02e1..$02e2`. A bounded transactional stream driver then
admits only the canonical relocated second-descriptor byte at `$32a1:$0024`
(`TITLE.LIB+$2a34 == $1e`); it rejects physical-equivalent aliases and
commits no partial transition on a contradictory leaf. That byte and its
canonical little-endian word `$201e` now execute `$144a..$146b`, writing the
three repeated bytes at `$4000:$02e3..$02e5` and returning to `$1428`, source
`$32a1:$0025`. Its exact high-nibble continuation and lookup then return to
the ordinary stream boundary `$32a1:$0026`. The same 16-observation bounded,
transactional native continuation now validates the exact 6-byte
`TITLE.LIB+$2a34..+$2a39` prefix (SHA-256
`f5e49eddff72cad076c01cc7d4b884404224ea78a24ebe659e320951bca14b29`),
executes its two low/high lookup pairs and the selected mode-two run, and
returns to `$1428`, source `$32a1:$002b`. Do not infer codec semantics or
generalize this relocation into DOS-memory aliasing.
The other-value branch owns the second descriptor and first two raw words plus
their product and subtraction; continue at `$13e9`, source `$3c80:$0001`. Do not assign
graphics or codec semantics to these fields.

The Millennium Atari config loop now has all three D0-indexed iterations, D7
termination, and its deterministic epilogue native through RTS. The saved-
register `MOVEM.L (A7)+` at
`$2b562`; its external frame must be typed before caller execution continues.
The typed frame now restores all 15 registers and returns through `$2aac8`.
The caller-connected `$2aa68` prefix is native through XBIOS selector `$26`;
the next exact boundary is `TRAP #14` at `$2aa72`.
Selector `$26` now has a typed return; cleanup, RTS, and caller D7 setup are
native. The absolute `$2aa0c->$2a5aa` call and its argument pushes are native.
The next exact boundary is GEMDOS selector `$3d` `TRAP #1` at `$2a5b4`;
continue only with a generation-owned typed Fopen result.
The typed raw result is now admitted and stored exactly. Nonnegative results
load the exact literal arguments and stop before `JSR $2a5c2` at `$2aa28`.
Negative results reach the verified self-loop at `$2a632`. The positive callee
is the next executable evidence job.
The positive callee's argument setup is now native through GEMDOS selector
`$3f`; the next boundary is `TRAP #1` at `$2a5d0`. Its return and any bytes
written to `$7d42` require an explicit typed observation.
The raw Fread result is now typed; because original code does not branch on
it, no buffer observation is needed to reach Fclose. Execution now stops at
selector `$3e` `TRAP #1` `$2a5e6`; its return is the next boundary.
The Fclose return and the only four Fread bytes consumed before the next call
are now typed and native. The next exact boundary is `JSR $2b2be` at `$2aaec`.
The correctly mapped `$2b2be` setup is now native through its atomic D6/D7
stores. The next boundary is `MOVE.B (A4)+,D0` at `$2b2de`, source `$2c250`.
That first source byte and all four exact dispatch outcomes are now native.
The production facade now binds the prefix and token observations to the
resident hash-admitted `MILL22A.INF` bytes; synthetic token streams remain
confined to focused state-machine tests and cannot enter runtime memory.
The normal path now owns the typed pair at `$2c251..$2c252` and executes the
hash-bound D6/D7/D5 run, row and plane continuation at `$2b2f2..$2b321`.
It stops only when the next pair/token needs source bytes or at the routine
RTS. The repeated-byte, swapped-pair, and extended 14-bit run paths at
`$2b338`, `$2b376`, and `$2b3b8` are now native with typed payload bytes and
atomic destination effects. The next large Atari job begins with the caller
continuation after `$2b2be` returns. That caller and the `$2b448` clear/copy
prefix are now native through `$2b486`, with the 96-byte original source and
all 32 longword writes hash-bound and atomic. The 16-by-3 palette arithmetic
loop is now native with typed existing destination words and atomic byte/word
effects through `TRAP #14` `$2b4ac`. Continue with a typed XBIOS selector-6
return and the largest deterministic portion of the following timing loop.
That raw return, stack cleanup, 20,000-iteration D0 delay and first D7 `DBF`
edge are now native through the corrected recurrence boundary at `$2b46e`.
All six recurrent palette passes, their typed selector-6 returns, delay loops,
D7 transitions, terminal selector-6 return, and local RTS `$2b4c6` are now
native. Continue with a typed RTS destination and the largest deterministic
caller continuation. The exact `$2ab04` return is now typed; its caller loads
the corrected D7 pointer `$2a634`, enters the reused `$2aa0c` helper, and stops
at the second configuration file's GEMDOS selector-`$3d` boundary. Continue
with that typed Fopen result and its bounded success/failure caller path. Both
are now native: negative returns reach `$2a632`, while nonnegative returns
atomically retain the handle and reach the existing `$2a5c2` Fread boundary.
Continue with the second-config Fread/Fclose results and prove its caller
return separately from the first configuration path. Typed Fread and Fclose
results now reach helper RTS `$2a5ec`; a typed `$2ab10` return owns the exact
caller through XBIOS selector `$26` at `$2ab24`. Continue with that typed
firmware result and the deterministic cleanup/RTS continuation. The raw result,
cleanup, RTS `$2ab28`, typed return `$77042`, and staged-PRG caller are now
native through GEMDOS selector `$3d` at `$77056`. Continue with that typed
service result and its exact success/failure branches. Both branches are now
native: failure stops at `$77060`, while success reaches GEMDOS selector `$3f`
at `$77074` with count `$20000` and buffer `$11e00`. Continue from the typed
Fread result. Typed Fread and Fclose results now reach the two atomic constant
writes and local RTS `$770b6`. Its typed even 24-bit stack destination is now
the terminal preservation boundary: the staged target was entered by `JMP`,
so there is no statically encoded caller continuation to recover. Do not infer
filesystem, firmware, or wall-clock effects from static bytes.

This is the ordered execution queue for the completion plan. It is a
preservation tracker, not a list of compatibility claims. A task moves only
when its acceptance evidence is committed; a missing capture is a boundary,
not permission to synthesize a result.

The queue is deliberately organized by its contribution to the first genuine,
playable vertical slice. Presentation, packaging, and broad platform work stay
behind the first proven input-to-frame-to-state loop.

## 2026-09-04 native execution checkpoint

### Later native batch

The English Millennium DOS title path now continues past its BIOS palette
loops through the exact DOS memory allocation sequence and the complete
`title.lib` loader helper. It opens the hash-verified original leaf, admits
nine bounded reads into observed allocated segments, closes it, applies the
recovered header relocation fields, and stops at `$0f6b` for mode 1 or
`$0f6a` for other modes. Raw DOS returns and failure paths remain explicit.

The clean Deuteros Amiga title path now executes both caller-connected
`$41bb4` paired dispatches from genuine ADF bytes. The second `$004e` route
uses the proven fixed `$4128e` descriptor, consumes its complete 229-byte
payload, observes only the 64 genuinely preexisting final row/plane words,
and atomically completes all 320 merge writes through `$4051e`. Decoded sparse
memory is not yet a renderer or parity claim.

The Millennium Atari Equinox path now crosses XBIOS selectors 2, 3, 4, Line-A,
selector `$15`, and selector 6 through typed observations and deterministic
local continuations. The path now continues through the `$2b55a` call,
configuration decoding, palette setup, and staged `MILL22B.INF` code to the
GEMDOS `Crawcin` service. It requires the observed current byte at `$1fa0f`
and the matching branch PC before taking either successor. The zero-byte path
continues to a separate `Fopen("MILL22E.INF")` boundary at pointer `$23400`;
the nonzero path
reaches the still-unclassified Line-A instruction `$a00c`. The previously
considered byte sequence maps to `$2b57c` under the exact admitted `$2a500`
load, so Eon rejects that 22-byte-shifted candidate instead of executing it.

Player-visible game-text presentation now has a declarative, source-parity
tested map with complete leaf SHA-256, offset, and length. It covers ten
English DOS launcher strings plus all 41 celestial labels from both the exact
English and Spanish static-data leaves: 92 source-bound definitions and 51
catalog messages. Every message is present in all shipped PO catalogs for both
presentation modes. This is infrastructure and current-string coverage, not a
claim that unrecovered game text has already been extracted.

The mechanical disassembly inventory is complete for all eight declared
releases: 19 code images, 21 admitted ranges, and 764,867 source bytes are
accounted for. This is byte coverage, not semantic recovery or parity.

The active English Millennium DOS path owns the selected sound-driver load
in a bounded native paragraph arena and reaches the literal `TITLES.EXE`
`EXEC` request. It now stops there pending an observed DOS child process and
admitted child image/context. The separately tested title-initialization
model does not prove that the launcher reaches its private `INT 91h`
boundaries. No DOS PSP, parent `EXEC` return, display result, or game-state
transition is inferred.

### 2026-12-05 supplied Millennium Atari STX inventory

The user-supplied `millennium_2_2_ed.zip` is present in both Downloads and
`~/.projecteon` with the same outer SHA-256
`7933ac74a69f14564c318143a22172147286f201f3f3c297045c0d90ac8e4c17`.
Its two nested PASTI/STX disks were read in memory and checked as version-3
images with 80 bounded track records, complete standard 512-byte sectors,
and valid FAT12 boot geometry. The first disk's root contains `EXEC.TOS`
(221 bytes) and `MILL22A.INF` through `MILL22D.INF`; the second contains
`MILL22E.INF` and `MILL22F.INF`. Neither disk has a `2200AD.PRG` root file.
The separate supplied Equinox `.st` disk likewise has no `2200AD.PRG` in its
FAT12 root. This is a media inventory result, not a runtime inference or a
substitution of DOS assets. A later caller trace corrected the next Atari
Fopen identity: `$23422` sets D7 to `$23400`, the `MILL22E.INF` string, then
enters `$11fce` and skips the adjacent `$1204a` `2200AD.PRG` literal setup.
The typed boundary now checks the actual `$23400` filename and the caller's
real return address `$23434`. `MILL22E.INF` exists in the active Equinox
FAT12 image as well as STX Disk 2, with the same 302,892-byte hash. A
hash-verified direct-sector reader now covers STX Disk 2 too. The next runtime
work is the native mode-2 file handle and private Eon write overlay for the
following Fwrite calls; original media remains read-only. This correction
does not establish a playable Atari state.

The normal SDL and CLI startup route no longer depends on a test-only injected
child code segment after the original sound selection. Choices `0`, `1`, and
`2` now bind the exact supplied `SIBM.DRV`, `SSBL.DRV`, and `SCVX.DRV` leaves
by hash and enter their shared bounded file-loader prefix. Choice `0` was
previously a dead end despite being a literal original option. Each choice
creates a labelled Eon compatibility process at `$e000`, then lets the
existing deterministic loader consume only the selected hash-admitted leaf.
That segment is engine-owned state, never an original allocation claim. For
the exact English MILL.COM, entry sets SP to `$0100` and the active near call
at `$0240` leaves `$00fe` at the `$032f` store. This source-derived value is
labelled as Eon compatibility state and is distinct from external DOS
observation. Startup now reaches the literal DOS EXEC request for
`TITLES.EXE` and stops. The hash-bound title child, first private INT `$91`
result, SIBM initialization, and audio playback remain unverified.

The clean Deuteros Amiga path now accumulates the zero/zero route and all three
remaining deterministic non-negative `$1fbe6` planar routes into a sparse
320x200 four-plane Original surface. SDL presents only pixels whose four source
plane bytes are admitted; every other pixel remains invalid and transparent.
This is not a complete title frame and supplies no title-input semantics.

The Millennium Atari Equinox path now materializes the complete exact
`MILENIUM.TOS` TEXT+DATA+BSS image at an Eon-owned address, applies all 227
relocations, reads the exact `MILL22A.inf` payload through a narrow read-only
GEMDOS compatibility service, and follows its native JSR/JMP chain to
`$2aa88`. It stops before `MOVE SR,D0`; the original status/privilege value and
the resulting branch remain explicit observations.

The corrected Millennium Amiga first stage is native from `$41000` through
its register-save/vector setup, two typed frame-complete ILLEGAL exception
entries. Vector-9 tracing decrypts and executes the exact ADDX plus ten
unconditional branch steps through `$411d8`, then the deterministic LEA,
MOVEQ, table-word and ADD register prefix. A typed group-0 frame admits the
24-bit bus-error route, and a typed custom-chip/ExecBase observation advances
the deterministic setup. The typed graphics.library returns at `$41780`,
`$417b4`, `$417c6`, and `$417d2` now commit the bounded bitmap/pointer setup;
the exact custom-chip effects at `$42546` and `$4254c` are retained as typed
records. Execution stops before `$42552 -> $41d4a`, whose device-call result
and visible display remain unproven.

The English DOS native-process adapter now connects only after a typed
`2200AD.EXE` child-entry observation at the title-to-game boundary. Its
first and second `$0129` returns require explicit, strictly ordered AX
observations and are visible through copy-only checkpoints. The API does not
provide those values or establish original-process reachability; rank 1 still
requires a genuine title/EXEC capture.

| Rank | Work package | Exact current evidence | Required acceptance evidence | Status / boundary |
| --- | --- | --- | --- | --- |
| 1 | Millennium DOS: capture the launcher/title/`2200AD.EXE` handoff and private DOS ABI | English DOS release `e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123`; CLI-validated diagnostics-only title-init v2 profile binds the `MILL.COM:0x02cf` driver-load, setup-site `0x0209`/actual-`INT` `0x020c`, `TITLES.EXE:0x0127` request, and two raw returns at `$0129`; v6 additionally binds `svga_s3`/`ega` machine-profile selection to its exact config, while the genuine EGA diagnostic still requested `mcga.bin` and hit the console-capped `INT 6` boundary; v7 records IVT `INT 91h` endpoint `087e:0000`, v8 records a normal-core transfer to it, v9 binds the first raw caller re-entry (`AX=$0101`, `FLAGS=$7202`), v11 terminates the host recorder only after the complete twice-observed `INT 6` diagnostic receipt matches byte-for-byte, and v12 independently repeats an immediate predecessor at `f000:ca60` outside the recognised original-image map. The verified v13 no-input preflight ends at the same eight-record `INT 6` receipt (SHA-256 `8d01223e76a7f5b8497c7a2d8c727452a6d25928002eff06df8265c460e851e7`) with no host-key receipt or title poll; [read-only physical capture runner](MILLENNIUM_DOS_CAPTURE.md#safe-capture-procedure); [external recorder status](MILLENNIUM_DOS_DOSBOX_X_RECORDER.md#prototype-status) | Hash-bound genuine trace of each interrupt, EXEC/far-return and driver result through one navigable state | The title-init prefix and physical capture route have strict contracts. The v12 predecessor is an emulator callback boundary, and the v13 preflight has no physical receipt; neither is guest-code input, rendering, audio, EXEC, or game-state evidence. |
| 2 | Millennium DOS: admit the GX startup bridge | Same release; `2200GX.EXE` SHA-256 `093f8416de6d23837d2faf82360ef79777c2c2bf146619aafad87626c61ab6fb`; caller and record bounds in `PRESERVATION.md#millennium-dos-gx-startup-record-boundary`; strict ten-record admission builds a call-free overlay state after independently pinned trace validation; an engine-owned successor now requires the exact active English release to have independently reached title handoff and publishes only a terminal value checkpoint | A genuine hash-bound ten-record capture plus the rank-1 driver/title handoff; active admission must end at the second private-INT boundary and reject any missing/reordered/altered record without changing the prior session | Runtime ownership, byte lifetime, state, rejection, reset and revocation contracts are implemented. The current English path still stops before title handoff, so the successor remains unavailable; no genuine GX trace, frame, input or gameplay is implied |
| 3 | Deuteros Amiga: capture title initialization and display ABI | English Amiga release `f4dc8dd1c27c5d389837783becd9b95ab09b78baf40e94e39e2b7e590e470e04`; clean disk 1 `6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`; hash-bound `$389e2` caller establishes start disk offset `$14000`, buffer `$26cc0`, and `$5800` total; the `$208c0` loop plus `$20902` vector helper gate four ordered `-$1c8` calls, each followed by `io_Error` at IORequest+$1f; both selector copy spans are checked inside that completed read buffer; [capture status and latest receipt](DEUTEROS_AMIGA_TITLE_CAPTURE_STATUS.md) | Capture bitplane/palette/audio checkpoints and compare them with native Original output; verify a subsequent guest action changes state | Focused direct-media CTest passes against the supplied archive. The gate admits request order/status and copy-address containment only; active disk identity and returned payload remain unobserved. No captured bitplanes, frame hash, audio, selector meaning, or validated actionable state exists. |
| 4 | Deuteros Amiga: define and admit title-display capture evidence | Title-stage/main-stage recovery-map entries; strict v4 24-record contract and v5 artifact contract; an engine-owned checkpoint now reopens, rehashes and revalidates all evidence at consumption time; separately, the native runtime publishes bounded Original frames from recovered title/main-stage code | A genuine, write-protected v5 capture satisfying every event and artifact checkpoint; then compare captured display and ABI results against the native runtime | The v16 capture validates a bounded register-write receipt only; it does not contain the complete v5 display artifact. Immutable v4/v5 checkpoint ownership, state transition, rejection, reset and revocation are implemented. Full capture-backed display validation and parity remain open. |
| 5 | Millennium DOS: recover first actionable state and controls | Hash-identified `TITLE.LIB`, `GX.LIB`, video-driver and title-flow profiles; the typed post-overlay continuation covers `$d39d..$d412`, fifteen exact call returns, explicit AL/runtime-byte branches, poll cycle and terminal dispatch-call boundaries; explicit `$d40a → $76f1` observations can create owned typed index `5` → `$7415`, index `6` → `$7521`, and index `9` → `$7384` sessions | Replay of a real input → canonical state → frame/audio checkpoint | F6/F7/F10 runtime ownership, typed forwarding, copy-only checkpoints and revocation are coded and real-media tested at independent recovery boundaries. Positive active dispatch remains unavailable until genuine predecessor evidence exists. No dispatch resolution, call return, input, handler meaning or frame is invented |
| 6 | Deuteros Amiga: recover first actionable state and controls | Clean ADF loader, bundle, VM, opening-frame and title-stage profiles; bounded native main-stage execution publishes recurring Original frames at the recovered visibility boundary; the installed `$224cc` vector target has a hash-bound 30-byte prologue at ADF `+$7ccc`, and its statically reached `$22816..$229e7` span is hash-bound at ADF `+$8016`; active-runtime worker entry validates generation, PC, owned nested-BSR stack return, vector, and resident code before applying translated writes to owned software memory; v19 visible capture records held-Fire poll outcome at `$21866` (Z=1, BNE falls through), the title-stage `$218cc` path, display setup, and two `$1fbe6` selector reads with `$1f98c/$1f98e=$00`; a host-delivered `KEY_1` is followed by a selector-code sample at A0=`$1eed5`; a hash-bound native continuation now executes `$21870..$21892` with typed lazy reads of `$2171e/$21720/$21696`, recording exact branch PCs and SR | Replay of a real input → canonical state → bitplane/palette/audio checkpoint | The capture links held Fire to the poll condition and delivers `KEY_1`; static fallthrough predicts the `$21720` latch store but no guest-memory write is recorded. The selector was visible and title display writes were recorded, but the screen became black after the key. A0=`$1eed5` lies in a zero-filled source span selected by the hash-bound main-stage load profile, so it does not identify a prompt string; no visible disk prompt, main-stage handoff, accepted game control, or canonical state change is proven. The added static continuation does not prove it is reached by the runtime. Custom-register outputs remain intents and do not establish device/audio effects or cadence. Capture-backed state equivalence, interrupt cadence and audio timing remain open. |
| 7 | Millennium DOS: establish video/audio device contracts for that slice | `EGA640.BIN`, `MCGA.BIN`, `SSBL.DRV`, `SCVX.DRV`, and VOC source-byte profiles | Captured calls plus pixel/sample hash comparison; no guessed hardware behavior | Depends on rank 1 |
| 8 | Canonical game-core subsystems for the two proven slices | Only rule paths that have a caller-connected code proof or trace | Deterministic long-run replays, including state transitions and edge cases | Cannot begin from strings, assets, or inferred genre mechanics |
| 9 | Remaining Amiga/Atari ST execution adapters | Millennium Amiga `2e27d7aeb8b8b7f2a75eda45b456ab42775a706aa85516c85e61ce94ec9eb400`, Millennium Atari `ba1174123a0531abeab5788f4ac87a3c2500696bf1c87a7efd209441b3ebdf01`, Deuteros Atari `c6856d0a7ccda925289c60f0675e7aaed616f8a0289c74698e87e1ee11e6c653`; the latter has a hash-gated static bootstrap checkpoint and a non-admitted Hatari `Floprd` shape cross-check | Per-release recorder-backed bootstrap/device traces and explicit shared/divergent replay checks | Deferred until a playable vertical slice establishes the right core boundary; ordinary emulator output remains diagnostics-only |
| 10 | Final UX, localization, packages, and release audit | Existing card route, i18n catalogues, CI package recipes, and preservation contracts | Real-session menu/CLI equivalence, 20-language checks, clean-package scans and end-to-end replay | Continuous maintenance only; never substitutes runtime recovery or authorizes a release |

### 2026-10-08 Millennium DOS title-entry scenario follow-up

The context-sensitive analyzer now follows the two recorded `TITLES.EXE`
`INT 91h` AX values (`$0101`, `$0000`) as an explicit static scenario. It
reaches the candidate BIOS `INT 10h` at `$046d` after the `$044c` initializer;
the call sets AH/AL to `$10`, while the other request registers and BIOS
effects remain unmodeled. `$0134`/`$125c` are not reached under this scenario.
The report is external at
`/home/trv2/.cache/project-eon-tools/millennium-title-context-reachability-20261008-v10.tsv`
(SHA-256 `6e9afca1fead092f539def88698f9d2a9d47f2e1695cb74c4d0dd45bf0cad252`).
This narrows the next capture to BIOS input/output at `$046d`; it does not
establish that this caller route ran or that the title/game is playable.

A separate hypothetical BIOS-return scenario now follows only `$046d` to
`$046f`, clearing tracked register/flag facts and leaving BIOS effects opaque.
It reaches `$1ad6` after the candidate `$044c` return, then stops because the
DS-relative write at `$0107` cannot be proven disjoint from the live return
word at `$1bb0`. The updated external report is
`/home/trv2/.cache/project-eon-tools/millennium-title-context-reachability-20261008-v13.tsv`
(SHA-256 `c9ecba7a83791125ad7237ef3d7ec639af5d1ff776366dbc29db696a240710f9`).
The scenario does not establish a BIOS return or runtime execution. The next
useful DOS observation is the exact DS/stack relation at `$1ad6`, along with
the BIOS return at `$046d`; no memory write is modeled from this analysis.

The analyzer now distinguishes a source `PUSH` from a register write and can
optionally preserve the known DS value across the exact wrapper pop at
`$012d`, subject to an explicit saved-stack assumption. Its DS-absolute alias
proof now uses that fact only after proving the access disjoint from active
return words. With additional explicit BIOS-return/DS and DOS-return scenarios,
the path passes `$1ad6` without applying its store and reaches the next DOS
`INT 21h` at `$1b2d`, with AH=`$48` and BX=`$fa00`. The allocator call remains
opaque; no return value, memory-manager effect, runtime route or playable state
is established. The report is
`/home/trv2/.cache/project-eon-tools/millennium-title-context-reachability-20261008-v16.tsv`
(SHA-256 `1f4750d18d5df57e8bc9161808345ebad139fd0462f55ae88fa76f286626c95a`).
The next DOS observation should bind the `$1b2d` return and the resulting
allocation segment before following any memory writes.

The English DOS startup continuation now records a typed BIOS return at the
hash-checked palette `INT 10h` site `$0476` only when the raw return CS:IP is the
expected child segment:`$0478`. Its receipt preserves observed AX/FLAGS and
sequence ordering without applying BIOS/palette effects or continuing the
loop. Focused direct-media coverage exercises the accepted boundary and rejects
wrong INT site, interrupt number, return PC/segment, stale order, and duplicates;
this does not replace rank 1's genuine capture requirement.

The same direct-media `TITLES.EXE` inspection has narrowed the next DOS capture
after `$1b2d` to the caller's ordered allocation sequence: `$fa00` paragraphs,
free that returned segment, `$1000` paragraphs, open/seek-end/close of the
CS-relative NUL-terminated `title.lib` at `$0e4e` to compute its rounded size,
allocate that size, then one paragraph. The exact ten-byte name at file offset
`$0d4e` hashes to
`62bfc3e4275f23097edf305a3e1144d3eac79b4a4c75cc35cfbb3eb0b9255aed`. The
file-size helper `$1af6..$1b1e` hashes to
`4fd3a9694c9ea36d7baf33607ed0b70ac764bb1f27bb6b686c3401bce5ef6b3d`; the
caller span `$1b28..$1b7f` hashes to
`b014a155ccc31c33a5f74e530634a09abfb00f5ec2de3686307dbf4d50ffc406`.
This is a capture target, not a runtime result: no allocator/file return,
title-library result, driver installation, or playable state is admitted yet. Preserve
the precise DOS return order and carry outcomes before extending native runtime
execution.

### 2026-09-03 native media-admission update

The English Millennium DOS native session now admits a read-only catalogue of
the fourteen executable-named original VOC leaves after exact media
verification and decoding. It retains filename/hash/sample-rate/sample-count
facts only and discards PCM bytes. This closes a resource-admission task, not
an audio-playback task: event-to-index mapping, driver ABI and timing remain
outside the recovered engine boundary.

### 2026-09-03 split-container Deuteros admission

A read-only scan of the user-supplied `~/.projecteon` collection found real
single-disk ZIP containers whose inner disk hashes match existing Deuteros
parser leaves but whose outer ZIP hashes are not the one combined-release
archive currently represented by `ReleaseArchive`. In particular, the Atari
ST pair contains the existing first-stage leaf
`aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee`
(Replicants disk 1) and the existing killer-boot leaf
`5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193`
(clean disk 2). The clean Amiga disk 1 likewise contains the existing
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`
leaf.

The scanner now admits two declarative, ordered split-container sets. Each
required ZIP occurs exactly once; its outer hash/size and its specific inner
disk hash/size are independently verified before an ordered-set digest binds
the logical release identity. The pair is rejected when incomplete,
ambiguous, altered, or mixed, and runtime admission reopens every selected
container instead of trusting scan-time state. No disk is copied, unpacked,
or substituted.

The admitted Atari ST set is a bootstrap-only native session: it proves static
loader facts but not XBIOS/raw-read results, title, input, frame, audio or
gameplay. The admitted clean Amiga pair supplies both hash-addressed ADFs to
the existing native recovered-opening session, which now reaches `READY` from
the user collection. That is not parity: title-display ABI, player controls,
and game state remain governed by ranks 3–6.

### 2026-08-31 capture-route update

The rank-1 v13 Millennium DOS operator-visible no-input capture is independently
receipt-verified. It ends at the same eight-record `INT 6` diagnostic receipt
(SHA-256 `8d01223e76a7f5b8497c7a2d8c727452a6d25928002eff06df8265c460e851e7`)
with no host-key receipt and no title-input poll. The rank-3 Deuteros Amiga v9
15-second realtime no-input preflight is likewise receipt-verified: its 256
raw-PC records have SHA-256
`fd52c57cb44a402fc7b9ddbeea0e8d1867dd09e8851f586ef515d6aba8698c39` and
zero host-delivery links. These are capture-route/no-input facts only. They
do not establish guest input, title execution, display, audio, ABI results,
or gameplay, and the next operator-led capture remains the required P0
evidence.

### 2026-09-01 Millennium execution-history update

Two independently verified `v14-normal-core-history` captures of the same
write-protected English DOS archive retain an identical 16-entry normal-core
sidecar (SHA-256
`248969bc16cfd773f64140ff3e314f6cd465ad7514de0868d24803b399bf4dbb`). It
records zero-byte fetches at `0e70:18e4` through `0e70:1900`, followed by the
already known DOSBox-X default-callback opcode at `f000:ca60`. This isolates
the current P0 boundary to the unproven transfer into the `0e70` context. Two
later V20 transfer-observer receipts independently retain the same one-step
normal-core adjacency, `0000:0001 ca00f00e` to `0e70:fffe 00000000` (sidecar
SHA-256 `b4434953ad218801db9b3966d9d2be226b0261c7d4a87316c58feb8599472236`).
The first independently verified V21 capture reached the existing eight-record
`INT 6` boundary in 0.61 seconds and retained `int93_installation=absent`.
Thus neither reviewed original installer site executes on that route before the
known stop. The observer remains prepared to retain one verified original
`INT 21h/AH=25h` vector-$93 transaction at either site if a later capture
reaches it. Absence is explicit rather than synthesized and demonstrates no
installation, handler, or dispatch.
On 2026-09-01, the tightened V22 `diagnostic-no-input` runner independently
reproduced that same stop: its eight raw results retain SHA-256
`8d01223e76a7f5b8497c7a2d8c727452a6d25928002eff06df8265c460e851e7`, with
`host_input_receipt=absent`, `host_input_observed_during_capture=false`, and
`int93_installation=absent`. The V22 receipt is a procedure check as well: it
proves the runner rejected host input for the declared no-input diagnostic. It
does not prove guest polling, key acceptance, a private ABI result, rendering,
audio, title execution, or gameplay.
It does not authorize a callback bypass, guest-memory repair, inferred mapping,
or a gameplay claim: the exact original vector installation/dispatch path and
a navigable trace remain the rank-1 missing evidence.

On 2026-09-01, a second independently receipt-verified Deuteros Amiga v9
realtime run lasted 120 seconds. Its 384 raw-PC records (SHA-256
`d8732ec5aab06123147688b19b8bc750b0ee6ca1f9a03cdc68a5787271a1e5b9`)
remain capped at three known bootstrap sites and retain zero host-delivery
links. It is additional no-input reachability evidence only, not a guest
input, title, display, audio, ABI, or gameplay claim.

### 2026-09-02 recorder restoration state

The external Millennium DOS v21 observer reconstruction is now
`OBSERVER_FIX_REQUIRED`. Its v3 delta was independently reviewed for
post-`RealSetVec` observation, bounded host output and absence of
guest/input/scheduler changes, but an explicit read-only experimental run
proved the build contains only that delta on vanilla DOSBox-X. It lacks the
older normal-core/default-callback recorder hooks and reaches the known
unhandled-`INT 6` console loop before it produces the legacy receipt streams
or a v21 installer record. The next work item is therefore to recover and
review the complete base-recorder patch provenance, then integrate v3 on top
of it; pinning, locator admission, capture recovery and hash substitution are
all forbidden until then. See
[`CAPTURE_RECORDER_RESTORATION.md`](CAPTURE_RECORDER_RESTORATION.md) for exact
candidate provenance and the retained negative observation.

## Operating rule

The Deuteros title chain now advances from its dedicated fail-closed
OpenLibrary return boundary through the proven nonzero local call chain and
stops at `$1eda6`. A typed genuine observation can now supply the external
display-base value read from `$12ff4`; the engine advances the local
palette/clear plan and stops at `$40498`. The next increment must preserve the
custom-chip write boundary—do not substitute host hardware or claim display
output from the bounded plan. The observation-only path can record four exact
custom-chip writes and the later input-handler `SendIO` return at `$1f04e`.
The Eon-native startup path applies the zero-priority `AddPort` at `$1ef90`
and initializes the reply-port message list at `$1eed8`; it stops before
`OpenDevice` at `$1efb0`. The main-stage `AddIntServer` at `$208b4` remains a
separate call.
The observation-only `$206d4` path still requires an explicit `-$126` return
and retains its D0/SR; it is unchanged. The separate Eon-owned route now uses
an opaque Eon task address, applies the hash-bound caller stores through
`$20708`, and stops before the next `-$162` call. This is not an observed
AmigaOS `FindTask` result. The separate Eon route now initializes the
hash-verified, task-backed MsgPort's null message list, records it in Eon's
private registry, applies the exact local tail to `$2072e`, and stops before
OpenDevice. It does not claim an Exec public-port list or an observed AddPort
return. The separate read-only trackdisk contract now opens only the exact
English Disk 1 ADF at `$20732`, applies the hash-bound zero-result caller body,
and stops before the second AddPort at `$2077a`. The observer path remains at
its typed `$20732` return boundary. No DoIO media data has been committed to
guest memory yet. Continue the observation route only with exact Exec-return
observations; keep the Eon path separate.
The Eon route now admits unit-1 `trackdisk.device` OpenDevice only for the
exact English `DEU\0` Disk 2 leaf, under an explicitly Eon-owned success
policy. It applies the hash-bound zero-result caller branch through `$207ca`,
the `$206be` controller-pointer transfer, and `$403e6` pointer seed, then
stops before `$403f4` at `$404ce`. This does not claim an original unit-1
return or read Disk 2 data. The separate observation path still requires the
typed `$207a0` return. The four bounded Disk 1 reads still need a
transactional runtime commit before this title can enter the main stage.
The `-$1bc` return is now an explicit branch boundary: nonzero stops at the
original loop, while zero reaches `$20776` with the earlier observed D0 value.
Continue only through an exact second `-$162` return at `$2077a`.
That return and its local second-pointer setup now reach `$2079c`; the next
required boundary is the exact `-$1bc` return from `$207a0`.
That final typed return completes the hash-proven `$206d4` routine and reaches
`$404bc` in the observation path. The Eon route uses its explicit unit-1
success policy and separately applies the proven `$206be` controller transfer
and `$403e6` literal pointer seed through `$404ce`. The next boundary is the `$403f4` service batch; each
opaque callee must return through explicit evidence before later setup runs.
The Eon native route now applies the exact first batch `LoadRGB4` palette as
Eon-owned state, sources the initial `$20276` word from the exact hash-bound
title load image (ADF `$7b276`, `$0000`), completes the four `$20510` stores
and returns to `$40400`. It stops before the next graphics-service call; the
separate observation path still requires typed returns and reads.
The explicit `$20276` word now completes `$20510` and reaches `$1f37a`.
Recover or explicitly bridge nested target `$20094` before advancing the
remaining `$403f4` batch; do not infer its graphics/service behavior.
The first `$20094` graphics return now advances to `$200b0`. Continue only
with the exact `-$198` return using the same observed library base; do not
invent its D0 byte or descriptor effect.
The formerly listed `$200f4` graphics boundary is crossed through its exact
same-library `-$1a4` return, and the caller-connected chain now includes the
tail, command path, and both `$41bb4` merges. The first tail chain now commits
only hash-proven local effects to private native memory: the `$20276->$2027c`
word, `$20094`'s status/pointer/descriptor stores, the four observed tail
words and `$ffff` literals, both bounded selection results, and `$404da`'s
two observed table longwords plus `$204c8`'s descriptor stores. Graphics and
Exec vectors remain typed external boundaries; none are emulated. From authoritative boundary
`$4051e`, the next deterministic service prefix commits seven exact effects.
Its typed `$20e6a -> $1fb9a` return now reloads the owned selector, adds
`$00a0`; its typed `$20e7a -> $1ff08` return then selects immutable table
longword `$127a3980` and commits it to `$1378e`. Its typed
`$20e96 -> $22bca` return now enters `$20ba8`; ordered observations of
`$13008/$202bc` resolve the first loop branch. The clear-carry route stops
before `$20bd6 -> $41a68` (D0 `$0048`, D1 `$0010`); carry/zero skips at
`$20bea`. Exact typed `$41a68` returns and local skip routes now complete all
eight bounded iterations and return through `$20bf0`. The typed
`$20bf4 -> $1f9b8` return and exact three-read pointer chain now select and
atomically write `$00b0/$00bd` to `$417a2`. Selector `$005c` follows the
direct `$41c32` route, and both distinct `$74576/$76e24` streams are now
hash-bound, fully decoded, and atomically written through the typed `$1f168`
destination. Exact typed `$20c4c->$41ad2` returns now complete the bounded
12-entry descriptor-bit loop and atomically store `$00bd` at `$416b4`.
The mutable `$20a10` byte now has an exact typed observation; its low-byte
addition atomically adjusts `$416b4`, and D0 becomes `$004b`. Continue at
`$20c7a->$41bb4` by proving the adjusted descriptor route selected by that
observed byte; do not reuse the unadjusted `$00bd` stream implicitly.
The genuine `$03` observation now selects a separately hash-bound `$00c0`
descriptor and completes its 68-by-168 decode as 22,848 atomic byte writes
after one typed destination-pointer read. Caller `$20c80` now owns the typed
`$19d1e` pointer and exact zero branch. The qualifying nonzero object gate
now owns typed `$ee`/`$f0` bytes and immutable table loads through the first
`$20ca8->$41ad2` call. Both helper returns and the second table pair are now
owned through local RTS `$20cb8` without assigning helper effects. The typed
stack frame selects only caller `$40530`; its repeated `$20ba8` local-service
call now consumes two ordered runtime words, all eight typed `$41a68`
returns, exact counter effects and DBF iterations, then returns through
`$20bf0` to known caller address `$40536`. The caller now loads literal A0
`$20cfe`, admits its typed return, reads typed long `$12fe4`, shifts it right
three bits, and atomically stores the low word at `$1f42a`. A typed return from
`$4054c->$37180` now admits the exact longword copy `$1378e->$1c26c` and a
typed `$4040e` mode selects `$40566->$36a8c` or `$4056e->$1fb9a`. Continue
from that selected external call; do not
treat the sparse decoded memory as a renderer surface.
Both selected returns and their join at `$40574` are exposed through every
runtime facade with replay and revocation checks. The following `$222c0` and
`$23e4e` calls now require typed returns, after which the exact word-change and
60,000-count gate is recovered atomically. The optional `$405b6->$4069a`
return is typed, clears `$40410` atomically, and joins the not-due route at
`$405c6`. A nonzero typed `$1bf36` byte now admits `$405d0->$1f9a4` returning
after its exact inline byte stream at `$405de`, followed by typed word `$22a0`
and `$405e4->$1fe88` return. Three more typed service returns and their exact
conditional word reads recover the caller through `$4062c`: rejected
conditions join at `$40638`, while the selected tail stops at external jump
`$37f56`. At `$40638`, the first `$1f238` return is typed. A non-`$43` low
byte loops to `$40574`; `$43` atomically XORs word `$1bf36` with `$0101`,
selects exact colour word `$00f0` or `$0f00`. The repeated `$40662->$1f238`
returns are now observation-driven: each iteration atomically writes the
selected word to `$dff180`, non-`$43` repeats at `$40656`, and `$43` exits
through `$40670` to the recovered `$40574` loop.
The alternate selected gate now types returns from `$3880a` and `$204fa`,
then atomically copies exactly `$9392` hash-bound original-stage bytes from
`$13006` to `$66000`, overlaying any earlier admitted source mutations from
the sparse runtime ledger. No caller-supplied replacement bytes are accepted.
Local `$37f7a->$37f9a` is now caller-connected through its initial service,
the five-call equal or seven-call unequal Exec route, typed comparison and
the exact profile-two bootstrap writes. Its `$12800` jump now follows the
opcode-validated `$12a4e` dispatcher, `$12b44->$12b1c` profile route and
atomically reloads all `$4200` genuine main-stage bytes at `$20000`, stopping
at `$21734`. Continue with a re-entry session that owns the exact incoming A1
controller and typed D0 stores before the first main-stage service boundary;
do not assign a gameplay meaning to profile two. That entry prefix is now
atomic; typed Exec `-$96` and `-$9c` returns now advance through literal
`$7fff0`, followed by ordered typed returns from `$20068` and `$2013a`. The
recovered pointer copies reach `$20510/$20c20`. Ordered `$22a5a/$22bea/$22bea`
returns, four literal custom-register writes, and both typed pointer chains now
reach `$2197a/$2197e`. The `$217d8->$20994` edge now follows its exact
hash-bound local prefix, clears A1, reloads the Exec base from `$0004`, and
types the `$2099e` vector `-$126` return, atomically applies its five exact
big-endian writes, and stops at the `$209ca` vector `-$162` boundary (return
`$209ce`). Its return is now typed; two exact longword writes commit atomically
before the next boundary at `$209f0`, vector `-$1bc`, return `$209f4`.
That return now preserves both exact branches: nonzero terminates in the
`$209fa` spin, while zero atomically writes `$2094c/$2093a`, returns to
`$217de`, loads D1 with `$20000`, and reaches a typed `$217e4` stateful-bit
observation on `$bfe001`. That observation now atomically sets raw bit 1,
validates the resident `$21704` source word, mirrors it through local `$21926`
at `$21704/$21706`, then accepts the typed return from `$22a5a`. That return
atomically clears words `$21720` and `$2171e` and sets `$210f2` to one. The
hash-bound `$21276` native-body candidate requires an owned `$32a24` record;
the caller's typed re-entry D0 supplies that selector through `$21704` and
`$21926`. The initial resource transfer and recurring selector-zero path now
have a separate Eon-owned route: it requires the admitted initial selector or
the live loop D0, verifies the owned `$21708` table entry against the original
ADF offset, and writes the bounded probe/body bytes into runtime-owned
`$2ad24/$32a24` memory. SDL right-button release supplies the active-high
`$dff016` retry bit. This host route is not an emulator observation and does
not create or alter any media file. The initial `$22a5a` path now runs the
recovered native sound-descriptor reset helper and advances to the existing
`$21276` loop-prepare path without fabricating a call-return observation.
Playable launch has not been verified. The earlier
typed OpenLibrary return now owns `$12fec`
only through its exact post-return store, so `$21276` can consume both owned
sources. Both `$21310` and `$2132a` now execute as native `LoadRGB4` palette
effects from owned RGB4 tables; the void result is not fabricated and D0's
undefined high word after the first call is marked unknown until overwritten.
The driver reaches the local `$2132e->$20888` call and its four
native stores, then stops at the typed `$208b0` ExecBase read. Continue from
that exact result and `-$a8` return, then the owned `$2126a`
conditional: `$2133c->$22330` when nonzero or local `$21342` when zero. The
nonzero branch now executes the complete native optional-resource initializer,
bounded maximum scan and 15-record relocation transaction before joining the
same `$21342` record loop.
The zero branch now executes the complete native record construction and
first processing pass, typed buffer selection, full buffer clear, and initial
no-draw record walk and owned view selection through `$216ee/-$de`. Continue
with the now-typed view return and resumable hardware wait into the next
processing pass. Its owned `$214aa` local interpreter now executes sound
descriptor staging and the original random routine; the real initial pass
reaches the second record's palette boundary `$214ee`. The native prefix,
ordered library-return admission and saved-position scheduler resumption now
continue through the second buffer/view pass to the outer `$21822` gate.
The ordered outer port samples and native latch/control logic now re-enter
the scheduler and select the first sprite. Native opaque rendering now writes
its exact bitplanes and covers all 142 original resource bitmaps in tests.
The masked `$20cc6/$20fb2` cache/merge path now renders the following real
buffer and is cross-checked on all 142 original bitmaps. Native saved-scanline
save/restore now covers those same bitmaps, including bottom-clipped restores
with the original source-plane stride. Alternate-resource selector `$fe` now
executes the bounded `$20580` command classes directly against owned native
memory inside the atomic frame transaction, including its original global
video cursors, selector tables, embedded glyph rows, and four bitplane writes.
The distinct `$218cc`, `$21892` and `$21982` cleanup/transition
prefixes now execute native selector decisions and software sound reset;
the nonzero-resource fade now performs its 16-color RGB4 steps, ordered
dual palette calls and owned 32-step counter. Its two final native buffer
clears, exact fade return, `$224a2` cleanup writes and software sound reset
are implemented. Ordered asynchronous counter observations now continue both
wait routes to `$208ba`, retaining the original snapshot at `$12fe4` where
required. The `$208ba` service now continues through its typed Exec return,
then either the raw restart wait to `$217f6` or the `$20a74` request writes,
typed return and native selector increment. The reached `$21926` resource
loader and `$21a4c` special transition are implemented. The complete
`$219f8` boot-disk check is hash-gated and has a bounded native
success/mismatch/message/input state machine. It is now connected through the
production launcher, revocation-aware host, native-session state gate, and
coordinator with explicit system/data selection and atomic memory/session
publication. Direct coordinator/facade tests reject unknown media, wrong
boundaries, out-of-order palette/input callbacks, and source revocation
without changing the native-memory checksum. Recurring resource
0/1 loads now verify the owned table, transfer original bytes in native
memory and follow the retained primary return into fresh loop preparation;
branch-entered unknown returns remain at `$21978`.
The state-two `$21a4c` transition now conditionally clears its fixed buffer,
admits both ordered Exec returns and publishes handoff metadata before
reaching `$12800`. The `$12800` re-entry now passes five typed Exec
returns and native request setup, reaching the original error spin or the
`$13000`/`$12932` caller boundary. Continue those routines and profile dispatch.
The configured bootstrap route now executes `$12932` request initialization,
its ordered Exec return and the caller's `$12a92` return, then dispatches via
the owned profile table at `$12a36`. Profiles 0–4 now execute their fixed
native load bodies and prepare the `$12ad2` read request;
profile 5 selects its distinct `$12b46` body.
The exact profile-five source block is now independently parser-gated across
all 204 bytes at `$12b46..$12c11`, with its four service sites, two literal
read ranges, mutable `$66000->$13006` copy, and common `$12ada` tail recorded
as preservation metadata. The native runtime now executes its helper and
four private phases, performs both hash-locked media transfers and the
owned-memory copy, then joins the three-return common cleanup and reaches the
real `$13000` program entry with profile 5 retained. Failed or reordered
returns roll back their pending effects.
The restored `$13000` JMP is now a distinct typed program-entry boundary for
both the initial profile-one title load and the later profile-five reload, not
the bootstrap graphics routine that previously occupied that address. Its
explicit local advance validates owned runtime bytes/checksum, applies only
the selected profile's controller/mode stores, resets stale title receipts,
and rejoins shared title startup at `$40456`. The initial handoff installs the
exact admitted title span into native memory atomically before publishing the
boundary. The SDL runtime advances either deterministic profile before its
next presentation query so production cannot remain stranded at the JMP.
The successful `$12ad2` path now transfers the exact parsed main/title range
into private native memory, clears the request length and issues command 9,
then admits the separate `$12aee`, `$12afc` and `$12b0a` returns. Final RTS
uses the retained loaded destination rather than the final service's D0.
The `$20000` entry now reaches native setup at `$21734` below, and the `$13000`
title reload rejoins shared title startup. Failed or partial device effects
and profile-five execution remain distinct unfinished paths.
The loaded `$20000` jump now enters `$21734` natively, stores its actual
controller/profile, establishes stack metadata and crosses the two ordered
Exec services. Native `$20068` now handles the graphics-library return and
its zero-result spin; success continues through `$2013a/$2008e` to the
typed graphics return and both pointer stores at `$21768/$21772`. The reached
`$2177c -> $22a5a` call and two `$22bea` audio calls are implemented. The loaded
title at `$13000` remains a separate program-entry boundary.
Native re-entry now performs that sound reset and both `$22bea` consumers,
retaining the four ordered DMA write intents and reaching `$2178e`.
Both full four-channel register receipts now cross the coordinator atomically
as metadata with owned-range hashes and a generation. The only recovered
production pair is sound zero with zero volume, so its fail-closed host render
is empty; sound-table entries 1/2 are not autoplayed.
The consumer implements all four descriptor channels, delayed silence,
countdown, period changes, tail selection and ROM-dependent random modes.
The `$2178e` custom-register writes and owned graphics pointer chains are
implemented below. Recover an explicit later audible consumer edge before
extending playback; raw register writes do not prove playback, and `$224cc`
cadence remains unknown.
Random audio modes require their original owned ROM byte at `$ff0000+index`.
The `$2178e` native prefix now writes the four raw custom-register values,
follows both owned graphics pointer chains and enters `$20994`. Three ordered
Exec returns build the task/port/device request, then reach either the original
error spin or the typed `$217e4` CIA observation. The CIA operation and
`$217f2 -> $21926` return to `$217f6` are implemented below. Graphics roots
must be produced by the earlier graphics setup; controlled unit fixtures are
not a runtime fallback.
The typed `$217e4` CIA sample now drives native byte BSET and the owned
`$21704` selector read; the bounded interpreter path also checks the resulting
MOVE.W condition codes and X/upper-SR preservation before its call boundary.
Its retained `$217f6` return is recognized by the existing resource-0/1
transfer transaction, which resets loop-local receipts and reaches fresh
`$21276` preparation. Unproven selectors and unknown return addresses remain
separate boundaries; no alternate media is substituted.
The SDL launch loop now maps its fire-held state to the active-low CIAA bit 6
at this same boundary, while metadata bit 1 continues to identify the native
BSET destination. This is Eon's interactive host-input policy, not a captured
hardware sample; the returned selector and caller route remain source-bound.
The unconfigured bootstrap `$12a76 -> $13000` route now crosses library
opening, both memory-query branches and the two initial graphics calls,
reaching `$1306c`. The first query requires the returned Z flag explicitly;
it is not inferred from D0. Continue native view/viewport structure setup
from `$1306c`, followed by the remaining graphics allocation/assembly calls.
Do not confuse this bootstrap routine with the separately loaded title whose
destination is also `$13000`.
Both native view/viewport layout paths now continue through their ordered
bitmap, raster-port, viewport-build and merge returns. The first view alone
has the original load call; the second returns to `$12a7a -> $1330e`.
The caller's structures, shared 20-word palette and four plane pointers are
owned writes. The `$1330e` routine now performs both request-service calls
and transactionally transfers the hash-locked `$b000/$1800` original-media
span to `$1fe00`. Its ByteKiller routine is now translated natively with exact
input/output/checksum bounds; the resulting palette and 320x200x4 image are
written to owned memory, deinterleaved into the four original planes, and
continued through the typed `LoadRGB4` return to `$12a7e`. Continue the now
reached configured bootstrap/profile dispatch. The accepted palette return
now atomically publishes the hash-locked 320x200 Original frame through the
coordinator, host and SDL renderer, superseding the stale opening preview.
Library-generated list pointers are still
not inferred from return values, and the final `$6e0` decoded bytes remain
unlabelled until a consumer proves their role.
The unconfigured `$13000` graphics initialization remains separate. Opening
acquisition now retains the genuine 24-byte bootstrap profile table in owned
memory from its boot-track source. Tests consume that production checkpoint,
without privately injecting table bytes. Remaining mutable bootstrap memory
must still be produced by its reached native paths, not reseeded from disk.
The restart route
at `$217f6` now executes sound/flag reset and re-enters `$21276` using fresh
per-loop continuation state and effect identifiers. Continue verifying its
new ordered service returns without reusing previous observations.
The owned recurring main-stage framebuffer and accepted RGB4 palette now pass
through the coordinator, revocation-aware host and SDL renderer. A completed
buffer remains pending until the original LoadView/bit-5 visibility boundary;
tests cover four successive publications and genuine planar hashes. The
reached outer control/input routes now have typed port, counter, and service
boundaries; do not create those observations in the host. The initial
`$21782/$21788` `$22bea` calls are already connected to the native descriptor
consumer. Opcode `$0b` still stages records outside that initialization path,
but the asynchronous `$224cc` caller cadence and channel state at each
consumer invocation remain unproven. Continue only with a caller-connected
trace of `$224cc`, its ordered invocation timing, the relevant `$22a20`,
`$22a16`, `$22a30` and AUDx state, and the DMA/register observations that
select the consumer branches. Do not run the consumer once per command or
frame, or assign playback-loop timing from descriptor writes.
The caller-connected ordinary, masked, saved-scanline, restored and `$fe`
sprite routes are implemented; do not invent another renderer for the
remaining asynchronous `$224cc` audio/control interrupt path. Do not reuse
unrelated observed bases or assign graphics, audio, scheduler, input, or
resource semantics.

The runtime now has a bounded main-stage deterministic driver. Each SDL pass
runs already-proven local transactions until the next typed external
observation, then stops idempotently. It never creates an Exec, graphics,
custom-register, counter, input, or media observation. A nonzero step cap
guards accidental local cycles, and every constituent transition retains its
copy/validate/commit rollback contract.
The SDL path now uses the encompassing deterministic session driver rather
than special-casing `$13000` and invoking the main-stage pump separately. It
reports an exact typed stop reason and boundary address across title load,
profile reload/re-entry, title-stage local work, and main-stage local work.

For every row, commit only source code, metadata, hashes, bounded offsets,
tests, and documentation. Keep raw captures, ROMs, original media, generated
pixels, and user saves outside the repository. When an item remains blocked,
record the exact missing observation in `PRESERVATION.md` and continue with the
next unblocked item.

### 2026-10-03 Millennium Atari Fcreate boundary

The typed `MILL22B.INF` Fopen return checks the dynamic RTS destination. Only
if that observed address is `$11fe6` does it follow the hash-identified local
prefix through GEMDOS selector `$3c` at `$11ff6`; otherwise it stops after the
typed Fopen result. The 18-byte continuation hash is
`352b6ca9a375e016e129667085dbd6fcd89d1e2eece201d75d97972c60b94cd4`; the
prepared `2200AD.PRG` argument frame is not a disk write, and no Fcreate
result is synthesized. A typed raw result can now cross the hash-bound
`$11ff8..$12003` suffix and store its D0.W value before returning to the
stack-derived caller address. A recorder-backed trace has not established
that `$11fe6` is the runtime destination. The supplied Equinox roots also
lack `2200AD.PRG`, so its Fcreate result, program bytes, and later gameplay
remain unresolved. Next, obtain the real returned PC/service result from an
admitted trace or locate hash-identified supplied media, then continue on
that path.

Correction, 2026-12-05: the typed `$23422` caller enters Fopen at `$11fce`
with D7=`$23400`, so its next file is `MILL22E.INF` and its return address is
`$23434`. This caller does not enter the `$11fe6` Fcreate continuation. The
`2200AD.PRG` literal and separate Fcreate span remain in the module, but no
current caller trace binds them to this path.

### 2026-10-05 Deuteros v16 no-input boundary

The bounded v16 observer adds only `$218cc` to the v15 raw-PC site set.
Its visible, realtime, 180-second no-input capture passes schema-24 receipt
verification, contains 896 raw-PC records, no host-input receipt, no title-
display receipt, and no `$218cc` sample. The PC observer and receipt grammar
are ready, but this run does not advance the title or gameplay state. Next,
obtain a visible physical-input capture linking the relevant guest route to
`$218cc` and display/state checkpoints before advancing native execution.

### 2026-10-05 Deuteros v17 physical-input attempt

The pinned v17 recorder was launched visibly on trv2 with a 30-second focus
settle and a 300-second realtime physical-input window. FS-UAE produced raw-PC
output, but no non-empty host-input receipt. The runner therefore rejected the
capture with `physical-input capture requires an observed non-empty host-input
receipt` before writing `run-status.txt`; this attempt is not admitted evidence
and establishes no game response or selector-cell value. Repeat only with
visible manual input in the VNC window, then require a complete receipt before
using any resulting observation.

The follow-up codex09 run used the same pinned v17 binary with a 120-second
focus settle and a 600-second realtime physical-input window. It reached the
active window and ran FS-UAE visibly, but again ended without a host-input
receipt and was rejected before `run-status.txt` was written. The only changed
condition was the longer visible window; no new game-state evidence was
produced.

### 2026-10-05 Millennium Atari media recheck

A metadata-only search across local Downloads, local `~/.projecteon`, trv2
Downloads and trv2 `~/.projecteon`, including archive member listings, found
no `2200AD.PRG`. The supplied alternate Equinox root contains `TDS.TOS` with
the exact active Equinox `MILENIUM.TOS` SHA-256
`4584ddc459e3bf03e642f3156fbedb74aa33a847db4937beb5635eb492e93686`; neither
root supplies `2200AD.PRG`. Do not substitute or synthesize the missing child
program; its Fcreate result, bytes and later gameplay remain unresolved.

### 2026-10-05 Millennium Atari bytecode boundary correction

Exact-media execution now follows only the first selector-3 macro command at
`$1decf`: bytes `16 01 06` store `$00081e01` at `$1ff66`, and execution stops
at the next token `$10` at `$1ded2` (dispatcher return `$20026`). The native
runtime now follows the full hash-bound 44-byte macro through its NUL, runs
the `$10`/`$11` handlers and positive-mode text raster from the actual
selector-4 word and typed `$5f00` screen source, then stops at selector-7
trap `$11ebc`. Next, obtain the external Crawcin return/branch observation and
continue the already hash-identified caller path. The test's patterned buffer
proves only mechanics. The Equinox disk-member test passes
when the original image is streamed directly from its user-supplied ZIP; no
media is extracted. The missing `2200AD.PRG` boundary still prevents claims of
Atari gameplay.


### 2026-10-05 Millennium DOS child image availability

A metadata-only Downloads/archive recheck confirms the English DOS package
contains `millennium-return-to-earth-2-2/2200AD.EXE`, 54,391 bytes, SHA-256
`427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`. The
member streamed from the user-supplied archive matches the existing
`~/.projecteon` file byte for byte; no extraction or copy was performed. This
removes child-image absence as a static DOS blocker. Continue only from the
existing typed parent EXEC/process-entry path: dynamic private-driver returns
remain unobserved, so the executable's presence is not evidence of gameplay.
This DOS `.EXE` is not the missing Atari ST `2200AD.PRG`.

### 2026-10-05 Linux real-media CTest coverage

A Debug/Ninja build on trv2 compiled the current source snapshot. In direct-
media mode, with `EON_REAL_DATA_DIR` unset and `EON_DIRECT_DATA_DIR` pointing
to the existing `~/.projecteon`, CTest passed 21/21 tests, including split-container admission,
Deuteros Amiga worker scenarios, Millennium DOS video-driver profiles, DOS
title/runtime and MCGA function-six paths, and the DOS title EXEC entry. The
separate full-corpus mode cannot pass its scanner count because the available
recognized archive set is incomplete; its real platform-start test also reports the canonical
Millennium Amiga release (`2e27d7aeb8b8b7f2a75eda45b456ab42775a706aa85516c85e61ce94ec9eb400`)
and Atari ST release (`ba1174123a0531abeab5788f4ac87a3c2500696bf1c87a7efd209441b3ebdf01`)
missing or substituted. The direct Millennium DOS directory and its title
EXEC path pass; no English archive or observed runtime from another platform
was substituted for the absent releases.

### Deuteros Amiga title selector dispatch

The title-stage session now consumes the captured selector passage followed
by exact ordered raw reads of `$1f98c` and `$1f98e`, validates the original
branch PCs, and reports the next local PC for each of the five static routes.
Native direct-media coverage tests all five mechanics and rejects missing or
misplaced secondary reads. Fixture values are synthetic test inputs, not
captured game state. The runtime facade now checks these bytes against any
already-owned memory and atomically admits them into guest memory, returning the
computed next PC. A verified physical-input capture now contains 31 input-linked
reads at `$1fbe6`, but it lacks the ordered `$1fe84 → $1fea8 → $1fe88` and
`$1fe92 → $1fea8 → $1fe96` helper-return passage required before those reads
can be admitted. A later visible physical-input run on 2026-10-06 passed the
language selector and Disk 2 prompt and displayed the main game interface.
Its verified schema-30 receipt linked three selector samples at `$1fbe6` to
input ordinals 22, 24 and 28; both selector cells remained zero. The late
post-input sidecar recorded three executions at `$1fc22` and none at `$1fc9c`.
This establishes zero-route reachability after physical input, not the
pattern/mask reads, destination writes, displayed playfield contents or
gameplay behavior. The first bounded capture was removed after receipt
verification to reclaim cache space; its full sidecars are no longer
available. A repeated 2026-10-06 run is now preserved under
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261006-v20-selector-preserved01/`;
its schema-30 receipt verifies and its sidecars retain the input chronology.
The repeated run again captured only three `$1fc22` hits, at input ordinals
18, 20 and 24, with no `$1fc9c` hit. Next, extend the bounded external
observer to record the zero-route's ordered chip-RAM operands and bitplane
writes, then capture the required helper returns and selector passage. Do not
enable native route writes until those exact ordered effects are observed.
Continue only along admitted paths while retaining the external service stop
at `$3fbf8`.
Millennium DOS still lacks an admitted private-INT driver return and live
function-six caller. Neither game's playability target is complete.

### 2026-10-07 Millennium DOS LOADNGO identity diagnostic

A fresh external no-input diagnostic on trv2 compiled the experimental
DOSBox-X observer and recorded complete `LOADNGO` identity for the first two
COM members. `MILL.COM` entered at `0812:0100`, and `TITLES.EXE` entered at
`0a8d:0100`; both full COM hashes match the separately hash-identified direct
media. Twelve ordered private-INT driver returns use the observed MILL.COM
segment `CS=0812`. Captures 08–10 subsequently showed that the saved `IP` was
truncated: the actual core fetch at the INT-6 stop is `CS=0e70:EIP=0x000a1900`,
linear `$b0000`, not a `0e70:1900` flat-file offset. Capture 10 traced the
first high EIP from `$fffe` to `$10000` in a 16-bit real-mode code segment,
then execution advanced beyond the recorded `$ffff` CS limit into the VGA
aperture. Capture 13 also records the preceding path: `TITLES.EXE+0x34`
executes `INT 93h` with a zero IVT target; bytes in the DOSBox-X INT-0 callback
at physical zero execute as `PUSHA; RETF $f000`, using preexisting `DI:SI` to
resume at `0e70:fffe`. This establishes the current emulator route and missing
INT-93 target, not the original handler or intended behavior. Do not synthesize
the vector or treat DOSBox's callback bytes as game logic. Raw sidecars, build,
and helper remain external under the trv2 cache; hashes, sizes, and bounded
metadata are in `PRESERVATION.md`. A hash-gated full linear disassembly of
`MILL.COM`, `TITLES.EXE`, `2200AD.EXE`, and `2200GX.EXE` now finds the GX
`INT 93h` wrapper at member offset `$51` in addition to the title and game
wrappers. Both supplied text drivers have a hash-verified, identical
31-byte INT-93 dispatcher and ten-entry AH table at `$27`; the dispatcher
uses absolute near offsets in the active CS and has no AH bounds check.
Their AH0/AH6 shared-RET routes and AH3/4/5/7/8/9 handler effects now have a
separate hash-bound typed profile/session and real-media test. The session requires explicit driver-load
and vector observations and is not connected to runtime, because the captured
TITLES route has not established those observations. The bounded cursor and
color-state effects are modeled. AH1/AH2 draw into VGA memory or EGA planes,
whose visible results are not established here. Exact member, dispatcher,
table, and handler hashes are in
`PRESERVATION.md`. The linear listing also
contains a candidate title-loader fragment:
it reads a mode value from INT 91h, selects a text-handler file, and reads it
through the far pointer at `CS:$011c`. An independent worklist from the
declared title entry does not reach the fragment's `$125c` Set-Vector site, so
this listing does not establish that the loader runs or installs a handler.
The supplied `VGATXT.BIN` (1,024 bytes; SHA-256
`c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318`) has an
interrupt-shaped dispatch prefix and IRET, but no runtime handler contract is
proven. The diagnostic capture does not show whether the candidate loader ran.
A bounded
candidate graph from the title entry decoded 1,346 instructions but reported
the `$125c` Set-Vector site as unreached; its code/data and indirect-transfer
limitations are recorded in `PRESERVATION.md`. Next correlate the INT 91h
mode result, chosen file, read completion, Set-Vector result, and first INT
93h call in a reviewed interactive trace before implementing behavior. This
remains diagnostics-only and cannot satisfy either game's playability target.

### 2026-10-06 Deuteros v21 zero-route capture

The v21 visible capture now verifies one complete 147-record zero/zero planar
invocation from `$1fc22` through `$1fc9a`. Its receipt is retained at
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261006-v21-physical04/`;
the zero-route sidecar SHA-256 is
`1290bcb23017c86d4f115b281a4cb0a8315efb42c9757803a09635e3379891ff` (54,723
bytes). The parser binds all rows to delivered host input and validates the
32 `$1fc74` intended byte writes against the `$1fc76` readbacks. The VNC view
reached the interface labelled “THE SUN”. Independent source and build review
against pinned FS-UAE v3.2.35 is complete: a rebuild from the exact observer
patch matches all 26 loaded ELF sections of the pinned binary byte-for-byte.
The normal Deuteros receipt verifier accepts this receipt without an
experimental-observer flag; that flag is not a Deuteros admission gate. The
recorder identity is now reviewed and pinned, while the capture remains
diagnostic and does not prove an accepted game action or playable state.

The physical04 run fixes two omissions found during live validation: the
runner now passes `PROJECT_EON_FS_UAE_ZERO_ROUTE_RECORD` to v21, and the
schema-31 grammar accepts selector-cell samples at `$1fc28` as well as the
start/entry sites. Focused parser and receipt tests pass. Review confirms the
existing owned runtime API already has a bounded, atomic zero/zero planar
write path via `observe_command_planar_write`; it derives only the 32
hash-bound route effects and the pointer update, and publishes a surface only
after memory admission. The separate generic variant API remains gated from
zero/zero without its own typed evidence. Reinspection of physical04 shows
input ordinal 26/frame 5031 traversing `$1fe7a`, both ordered `$1fea8` calls,
their `$00310000`/`$00300000` returns, `$1fbe6`, and `$1fc22`; this satisfies
the existing captured-selector-passage checkpoint but does not explain the
opaque input action or establish a screen/state change. The title-display
recorder had exhausted its 2,048-write budget by input ordinal 20. Next,
reserve an additional bounded display-register sidecar for later input-linked
writes, then use a visible capture to bind action and display/state change.
Keep selector and planar runtime checkpoints tied to their existing owned,
hash-bound APIs; do not claim general playability from these local passages.

Historical note: the Deuteros v21 external FS-UAE observer was initially
unexercised. It was subsequently run with visible manual input; see the
2026-10-06 capture section above for the verified diagnostic result and its
gameplay evidence boundary.

### 2026-10-06 local validation and remaining playability evidence

The current shared source snapshot configures and builds with CMake/Ninja on
macOS when the installed Xcode 26.5 SDK is selected explicitly. CTest passes
22/22 in direct-media mode against the existing `~/.projecteon` collection;
the full Python preservation suite passes 455 tests (6 skipped), and the
repository artifact verifier, Gitleaks, and `git diff --check` pass. Both the
Millennium DOS and Deuteros Amiga CLI launch checks report `READY`; these are
media/configuration checks, not playability evidence. No runtime fix is
justified by the current traces: Millennium still needs the first real INT
`$93` vector change and subsequent call/return context, while Deuteros needs
captured post-selector display state and ordered helper returns. Continue with
visible, physical-input captures and do not synthesize missing guest state.

On 2026-10-06 an external experimental DOSBox-X observer was built against
the pinned upstream commit. A clean x86-64 Linux build of the same patch was
completed on trv2 on 2026-10-07; its exact binary identity is recorded in
`MILLENNIUM_DOS_DOSBOX_X_RECORDER.md`, and the local runner/verifier now bind
the macOS and Linux binaries to separate hash/size identities under the same
experimental protocol. Its bounded sidecar can record the six exact
`MILL.COM` post-INT `$21` return sites and a digest of the read buffer at
`$0315`. The prototype has no reviewed v21 event/result/input hooks, and no
game run or capture has been performed. Next, use its explicitly experimental
runner mode for a visible, operator-closed diagnostic to distinguish
file-service returns from the later `INT 6` path. Compare any observed read
digest with the hash-identified original driver without retaining guest
bytes. This does not replace either game's capture-backed playable-state
requirement.

The later origin-observer candidate was rebuilt on trv2 with the exact
experimental identity recorded in `MILLENNIUM_DOS_DOSBOX_X_RECORDER.md` and
run visibly against the unchanged English archive
`e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123`. The
window remained black with DOSBox-X title `TITLES`. Closing it spawned a
`zenity` confirmation helper that inherited the recorder console pipe; the
180-second runner timeout killed DOSBox-X but then waited indefinitely for
that helper to close the pipe. The retained external run
`/home/trv2/.cache/project-eon-tools/dos-origin-experiment-runs/origin-20261007-rebuilt02/`
has `failure_reason=timeout`, no success marker, and no raw receipt. The
runner now starts DOSBox-X in its own process group and kills the complete
group at timeout or console safety cap, so inherited UI helpers cannot strand
cleanup again. This corrects the failure mode, not the emulator's black
screen; no runtime or playability claim follows from the attempt.

Direct, non-materializing inspection of the hash-matched member found its
first word is `$1f0e`, not either DOS MZ signature. DOSBox-X's pinned loader
source classifies an unrecognised header as a COM image and chooses PSP:`$0100`
as its initial CS:IP. This is a source-path prediction, not an observation of
this run's EXEC parameters or a guest-image mapping. The observer's first
recorded fetch for CS `$0e70` was `$fffe`, not `$0100`; the origin observer
also does not retain the time or full instruction history between the DOS
loader handoff and that fetch. The next recorder increment should capture the
hash-validated DOS `TITLES.EXE` identity and exact `LOADNGO` CS:IP together
with the first `CS=$0e70` normal-core fetch, keeping their chronology explicit.

Source inspection identified DOSBox-X's default `[dosbox] quit warning=auto`
as the cause of the hidden zenity prompt. The experimental-only origin runner
now sets `quit warning=false` in its hash-bound generated configuration; the
general Millennium capture profile is unchanged. The manually closed retry
completed and its metadata/raw-record digest passed the updated verifier. It
records a last fetch at `0000:0001` (opcode `$ca`) before the first observed
fetch at `0e70:fffe` (opcode `$00`). Both addresses are outside the declared
flat candidate interval for the 7,022-byte `TITLES.EXE`, so those bytes are
not attributed to original code. This remains only last-fetch context: it does
not identify a DOS EXEC image, prove a causal transfer, or explain the black
screen. The next DOS boundary is an exact observation of the DOS EXEC load
image and entry context before that out-of-range fetch; no model may consume
the `$00` as an original instruction.

The 2026-10-06 guided v18 run again stayed on the animated Deuteros logo.
Its verified v28 receipt has 18 delivered host-input events but only 1,024
raw-PC samples, capped at eight sites; no selector-dispatch or title-display
artifact exists. The new operator prompt did not close the title-to-selector
evidence gap. Continue from a visibly reached language selector and capture
the ordered helper returns, dispatch read, and selector-cell values together;
do not add guessed runtime behavior.

### 2026-10-06 Deuteros v19 late-input recorder

The v19 FS-UAE executable is hash-pinned at 62,020,024 bytes. Its source patch
and archive-member comparison are documented in
`DEUTEROS_AMIGA_FS_UAE_RECORDER.md`. Receipt schema 29 and focused parser tests
cover distinct late-input samples and the joined selector-cell sidecar. The
visible v19 captures pass receipt verification. Early runs delivered Space,
Return, and short Fire clicks but remained on the animated logo. A held Fire
drag then produced Z=1 at `$21866` while action 33 was held; static bytes fall
through to a store of 1 at `$21720`, after which the language selector became
visible. The selector sample read cells `$1f98c=$00` and `$1f98e=$00`.

A follow-up run visibly reached the selector and delivered key `1` at input
ordinals 29/30. The following selector-dispatch sample (ordinal 30) has D0 low
byte `$20` and A0 `$1eed5`. Both selector cells were still `$00`. A source-span
check maps A0 to a zero-filled region, so the earlier prompt label is
withdrawn. The display later appeared black;
the capture does not prove that the prompt was drawn, that English was accepted,
or that the game reached a playable state. Its raw-PC, late-PC, dispatch and
display data remain external under
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261006-vnc-v19-language-confirm01/`.

The next Amiga step is to identify the bounded code and display writes between
that second dispatch and a visible disk prompt, then capture the ordered helper
returns and selector reads needed by native route admission. Do not synthesize
the prompt or advance a disk swap without visible, input-linked evidence.

Hash-locked disassembly of Disk 1 ADF offset `$7ac22` / runtime `$1fc22`
(256 bytes, SHA-256
`9f1ecf6524f3e88e4124cde39fed5a01fb9008a44871ea7907aa78c029f0ecd3`)
confirms that the zero/zero route subtracts `$20` from D0's low byte, indexes
an eight-byte pattern at `$1f99c`, and performs original four-plane merges
through `$1f974`. The v19 ordinal-30 dispatch sample has D0 low `$20`, A0
`$1eed5`, and both cells zero. This predicts the route only if the sampled
cells persist to the later tests; no `$1fc22` execution or plane write is
captured. Next recorder build should probe `$1fc22/$1fc9c` and retain the
ordered selector-helper/dispatch passage. Do not treat `$1eed5` as proof that
the prompt was displayed.

FS-UAE v23 and receipt schema 33 now add a bounded observer for the exact
main-stage store at `$21868` to `$21720`; the receipt verifies the fixed
instruction, 0→1 byte transition, and matching input frame. A visible
operator-driven attempt on trv2 ended with no host-input receipt and was
rejected, so it yields no new game evidence. The next Amiga step still needs a
human-driven capture beyond the selector. The v23 build and incomplete output
remain outside the repository and supplied media.

Millennium DOS still lacks an admitted private-INT driver return and live
function-six caller. Neither game's playability target is complete.

### 2026-10-07 Millennium DOS zero-context disassembly

The `TITLES.EXE` context around the V14 zero-byte history was re-disassembled
from the exact direct-media member, without extraction. Under the existing
flat COM-style `IP - 0x100` candidate mapping, the captured `$18e4..$1900`
range maps to file `+$17e4..+$1800`. Those title bytes are nonzero; `$18e4`
lands inside the instruction linearly decoded from `$18e3`, and `$1900` lands
on the final displacement byte of the instruction beginning at `$18fd`. The
same 30-byte file span in `2200AD.EXE` is zero-filled. Captures 08–10 later
proved that the exception stack's 16-bit IP did not identify the effective
fetch address, so this apparent match is retracted and does not support
mapping the observed fetch to `2200AD.EXE`.
The complete linear report and exact span hashes are recorded in
`PRESERVATION.md`; raw disassembly remains outside the repository. Captures
08–13 supersede the flat-offset candidate mapping: the effective fetch comes
from the null-INT-93 route described there, and no `2200AD.EXE` identity is
established for it. Next DOS work must locate the original INT-93 handler or
installer using a reviewed read-only observer. Under the retracted
`2200AD.EXE` candidate, the 15 zero-opcode pairs would decode as
`ADD byte ptr [BX+SI],AL`; this must not be treated as evidence that this image
was executing. Any further observer must retain bounded register,
effective-address, and pre/post-write evidence alongside full EXEC
image identity; PC samples alone cannot explain the path. The exact source
zero run is `2200AD.EXE+$124b..+$26c3` (5,241 bytes), with nonzero bytes
resuming at `+$26c4`; this is file structure, not runtime mapping evidence.
The reproducible direct-transfer scan tool finds no instruction-aligned
relative CALL/JMP target among the observed IPs; tests reject byte matches
that begin inside another instruction. This still leaves indirect transfers
and computed returns open.
The tool and focused unit tests are now in `tools/scan_dos_transfer_targets.py`
and `tests/test_dos_transfer_scan.py`; they revalidate the direct-media set
and selected file hashes and write mode-0600 metadata only under the external
cache. The reproduced empty result is hash-recorded in `PRESERVATION.md`. The
full Python suite passes 463 tests (6 skipped), repository artifact policy
passes, Gitleaks reports no leaks, and `git diff --check` passes. These static
checks refine the DOS fault hypothesis but do not advance either game's
verified playable state.
Do not infer executable identity or runtime behavior from zero-byte
compatibility, stack contents, or a candidate offset mapping.
Deuteros Amiga still needs the ordered selector/helper passage and a captured
state-changing control leading beyond the observed “THE SUN” interface. Both
games remain short of verified playability.

The follow-up `tools/analyze_dos_reachability.py` starts at `$0100` and `$d2b0`;
all six English DOS candidate addresses are reachable only in an
over-approximation with 24–34 assumed near-call returns and two assumed
`INT $91` returns. Neither entry has a direct-control-only route to those
sites. Hashes, route classes, and decoder limits are recorded in
`PRESERVATION.md`; the caller models remain unconnected to runtime.

The external CMake/Ninja build completed and CTest passed 22/22. The full
Python preservation suite passed 470 tests (6 skipped), repository artifact
policy and Gitleaks passed, and `git diff --check` is clean. Neither title has
yet produced verified gameplay evidence.

### 2026-10-07 Deuteros later-input display observation

Rechecking the v21 schema-31 capture found that input ordinal 26 reaches the
hash-profiled selector passage and `$1fc22`, with selector cells still zero.
The established title-display sidecar ended at ordinal 20 after using its
2,048-write budget, so it could not determine whether that later passage
changed display registers. FS-UAE v22 is now compiled and hash-pinned in the
external cache, adding an independently bounded display sidecar for writes
after ordinal 20. Schema 32 verifies its exact binary identity, register
allowlist, per-register and total caps, frame/ordinal links, and file hash.
Focused tests cover these constraints and a full synthetic schema-32 receipt;
the full Python suite passes 472 tests (6 skipped). The prior v21 physical
capture still verifies normally. A visible v22 no-input diagnostic at
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261007-v22-physical02/`
produced 1,024 raw-PC samples, all with input ordinal zero, then failed
preflight because no physical-input receipt or completed sidecars existed.
It supplies no new evidence of a game action or visible state change. Next,
run a visible physical-input capture with v22 and inspect later-input display
writes together with the selector route; do not infer gameplay from
display-register writes alone.

A new v22 no-input diagnostic now passes receipt verification after using
`LIBGL_ALWAYS_SOFTWARE=1` on trv2. It loads the recognised media and records
only the bounded no-input polling loops; it supplies no title or gameplay
evidence. The earlier locator miss came from trv2's stale helper copy; the
current pinned-hash locator finds the exact v22 binary. A 1,024-byte
hash-bound continuation disassembly also confirms the character-blit caller
and the zero-route helper. Source mapping retracts the earlier interpretation
of A0 `$1eed5` as static prompt text. The command parser reads its stream via
A4 at `$1fa0a`; static code sets table pointer `$1f97c=$1c482` and later
dispatches entry `1`, but no capture establishes that initialization or call.
The next visible trace should bind A4 and its bytes to glyph calls and display
writes. Continue with visible manual input only; never replace it with
scripted guest input.

### 2026-10-07 Deuteros Exec interrupt-server boundary

The main-stage `$208b4` LVO `-$a8` caller now has hash-bound operands D0=5
and A1=`$2086a`; its owned interrupt node fields match type `$02`, priority
`$c4`, data `$20880`, and code `$207ec`. The typed service boundary rejects
missing or changed node fields before continuing. Its D0 return is discarded
by the next caller instructions, which reload the optional pointer from
`$2126a`. A native interrupt-list registration and interrupt cadence are
still not modeled as full Exec behavior. Continue by connecting the already
modeled native callback effects to a precisely bounded scheduler event, and
keep the Exec registration distinction explicit.

### 2026-10-08 Deuteros VNC follow-up

The v23 physical-input capture initially ran on Xvnc `:6` without its required
`XAUTHORITY`; the emulator window was therefore not visible and the runner
rejected the no-input result. The capture helper now probes an available
`xdpyinfo` before mounting media, with focused tests for authenticated,
inaccessible, and headless displays. A retry with the correct auth file shows
the FS-UAE window in VNC, but the guest image remains black and no physical
input is delivered. The recorder reaches its sampled `$21866` poll with
input ordinal zero. FS-UAE's retained log confirms a Mesa llvmpipe OpenGL 4.5
context and a started emulation thread, so missing X11 authentication and a
failed GL context are no longer the leading display hypotheses. Preserve the
current evidence boundary: the 1,024-record raw-PC budget is full with 128
samples at each of eight sites, all in the input-zero phase; none are at the
allowlisted title-display or selector sites. Trace the startup/entry and
guest-side display setup before the repeating poll, then capture manual input
and a subsequent state/frame change. This finite sample set is not a global
reachability proof. No game-control meaning or playability is inferred from
reaching the poll.

The hash-bound secondary-input continuation now commits the sampled CIAA
`$bfe001` byte and `$21720` latch only after its bounded branch succeeds, so
failed paths cannot leak partial input state. Native assertions cover the
committed port value and the real-media selector routes; the focused real-media
CTest passes. The 23 tests independent of the two missing-platform corpora
also pass on trv2. This validates the bounded continuation only; a visible
input-driven state change and a playable Deuteros session remain unverified.

A separate normal FS-UAE visual troubleshooting session is now running on
trv2 VNC `:6` from `/home/trv2/.cache/project-eon-tools/vnc-troubleshoot-20261008-01/`.
The original disk archives and Kickstart are mounted read-only and hash-match
the recognised English release; the visible guest reaches the Deuteros intro
logo. No operator input was sent, and this normal-emulator display is not
capture evidence. Leave the session available for visible manual input; do
not infer a title menu or playable state from the logo.

The normal FS-UAE log's `Illegal instruction: 4e7b at 00FC0564 -> 00FC0582`
message was checked against the exact mounted Kickstart 1.3 bytes. It is
consistent with the ROM's 68000 CPU-detection probe, which temporarily installs
an exception continuation, tries a 68010-only opcode, then restores the old
vectors and registers. This log line alone is not evidence of a crash: the
separate normal-session VNC snapshot shows the intro logo. The black image was
observed in separate v23 capture attempts and remains unexplained. Keep tracing
the guest startup before its repeating input poll, and continue to require a
visible input-linked state change before claiming Deuteros playability.

### 2026-10-08 Millennium DOS loader and INT 93h cross-reference

The exact English `TITLES.EXE` now has an external full linear candidate
listing and bounded instruction-start transfer scans. A file-selection/read
fragment at `$104a..$1082` reads a far pointer from `CS:$011c`; the candidate
installer at `$1247..$1265` uses DOS `GetVect`/`SetVect` for INT `$93` around
that pointer. The source bytes at `+$001c..+$001f` are zero. The listing records
`$1061 -> $1066` and `$1082 -> $1247`, but no edge proves entry into `$104a`
from the modeled `$1b80` startup. No handler identity or runtime pointer write
is established. See the matching hash-addressed evidence in
`PRESERVATION.md#2026-10-08-millennium-dos-int-93h-installer-disassembly-cross-check`.

The call-context scenario that assumes the recorded INT `$91` returns plus
named BIOS/DOS returns reaches the DOS memory request at `$1b2d` with
`AH=$48`, `BX=$fa00`; its carry, returned registers and memory effects are
unknown. Next DOS work must capture the exact EXEC child and the actual
allocation result, then trace who writes `CS:$011c` and which indirect/far
transfer reaches the candidate loader. Do not synthesize the DOS return,
handler vector, or child state.

The exact `MILL.COM` linear candidate also identifies DOS EXEC function
`$4b00` at `$0336`, called from `$0240` and `$024c` with distinct runtime
filename pointers. The next recorder should bind each site to the actual
`DS:DX`, parameter block and hash-identified child image. This links the
existing `LOADNGO` identity work to a specific runtime boundary only when
those values are observed; see the parent EXEC record in `PRESERVATION.md`.

The v23 Deuteros capture helper also had a schema-33 bookkeeping defect: it
activated the zero-route observer but omitted its status fields from the final
receipt. A pinned-recorder hash allowlist now drives both activation and
serialization. The runner/verifier suites pass 86 tests, and a visible
software-OpenGL no-input diagnostic passes receipt verification on VNC `:6`.
Its raw-PC trace is byte-identical to prior runs and contains only pre-input
poll sites; it does not demonstrate display/game-state progress. Keep requiring
visible manual input and a later verified state/frame change before claiming
Deuteros playability.

### 2026-11-27 Millennium DOS allocator continuation

The context-sensitive analyzer now has an exact-site scenario for a hypothetical
return from TITLES `$1b2d` (`INT 21h/AH=48h`). With the existing explicitly
named predecessor assumptions, it follows the candidate instructions through
`$1b36` and stops at the next opaque DOS call, `$1b38` (`AH=$49`). No allocation
result, flags, memory effects, or free-call result are modeled, and the source
does not test carry before `$1b38`. This narrows the next capture boundary but
does not unlock native execution; capture the actual AH=$48h and AH=$49h DOS
results before extending the path. The hash and uncertainty record is in
`PRESERVATION.md#2026-11-27-millennium-dos-ah48h-return-boundary`.

### 2026-11-27 Deuteros Kickstart Exec-vector boundary

The exact supplied Kickstart 1.3 ROM was read in place and its Exec vector
entries and bodies for `SuperState` (`-$96`) and `UserState` (`-$9c`) were
hash-verified. They route through `Supervisor` and alter privilege/stack state;
they are not scalar returns that can be filled with a compatibility constant.
The game overwrites the first call's D0 with `$7fff0` before its UserState call,
but the title-stage runtime still has no observed ExecBase, return registers,
or USP/ISP tuple. Both retained verified physical-input captures show SR
`$0010` at `$40450`, selecting the user-mode SuperState callback. The exact ROM
callback sets supervisor mode and moves USP into A7 before returning, so the
first accepted return must have active A7 equal to USP; the previous ISP check
was incorrect. Native admission now checks USP for both returns while
continuing to require the actual ordered return tuple. ROM offsets and exact
hashes are recorded in `PRESERVATION.md` at the Deuteros title Exec boundary.

### 2026-11-27 Millennium DOS function-$1f native primitive

The exact English EGA640 and MCGA driver dispatch entries for request AX
`$001f` now route to the hash-bound function-$31 bodies at `$0235` and `$024c`.
A bounded native evaluator returns AH `$04` (EGA) or `$01` (MCGA) plus an
explicit live driver-state byte. It rejects other requests and does not take
the zero byte from either source file as runtime state. This is a native leaf
primitive only: the release coordinator now exposes it after successful
SetVect, a matching INT `$91` IVT segment, and retrieval of the state byte
from owned segmented runtime memory. This proves the loaded driver image is
installed in the admitted model and allows the exact six-byte `$1f` prefix
to be evaluated. It does not prove an original caller invoked `$1f`.
Function-$00 mutations are not yet carried through the shared driver image
into the later `2200AD.EXE` startup, so the initial loaded byte is not the
later gameplay value and the original startup still cannot advance
automatically.

### 2026-11-27 Deuteros custom-chip read remains hardware state

The frame-buffer and view-wait admission paths no longer write the typed
`$2143a/$dff01f` or `$216f2/$dff01f` bit-5 samples into linear RAM. They retain
the read in their typed observations, and the view wait uses the observed bit
to publish an already prepared frame. The frame-buffer path still commits the
real RAM pointer, counter and buffer-clear effects. A native regression checks
that `$dff01f` remains unowned after each accepted path. The 24-test CTest suite
and 514 Python tests pass with the supplied real-media directory; `gitleaks`,
the repository artifact verifier and `git diff --check` pass. This repairs the
native hardware/RAM distinction; the active Deuteros title still stops at
unresolved Exec or display-library state, and the Millennium DOS title still
needs actual DOS/BIOS returns before its startup can advance.

## Native playability boundary audit, 2026-11-27

The current SDL launch path has not completed an interactive native game for
either target. Deuteros Amiga displays its recovered opening and forwards the
held Space/Enter signal through the original channel VM; that exact handoff
changes the session to title stage, where execution stops at the unresolved
Exec vectors `$4045a/-$96` and `$40468/-$9c`. Historical visible-input captures
reach `$4046c` and the entry `$1ed80` of `OpenLibrary`, but lack the first
`$4045e` return and any `$1ed8c` OpenLibrary return record. Those call-entry
registers cannot stand in for returns. The installed VBL callback and `$22bea`
audio consumer are native once the main stage has installed its AddIntServer
node; the title path still needs the OpenDevice result, graphics state, and
input.device handler lifecycle. The fresh reviewed v24
capture only observes one `$dff01f` read at
`$2143a`; it does not supply those startup values or prove the native main-stage
loop is interactive.

Millennium's public DOS launch is also incomplete. It selects/loads the chosen
driver through a labelled Eon compatibility service, then stops at the genuine
English title's private INT `$91` and DOS/BIOS result boundaries unless those
results have separate observations. Existing F1-F10 native function code is
not reached by the launcher and does not provide an SDL capability for the
post-overlay state. The old DOSBox-X driver-return report is explicitly
experimental and has no `events_raw`/DOS return sidecar, so it cannot authorize
those inputs.

Next work must advance both paths from real, correctly ordered service-return
records: for Deuteros capture the two exact Exec returns (including actual
stack/SR state required by Kickstart), then OpenLibrary return, and continue to
the first actionable selector; for Millennium capture the private-handler
and BIOS/DOS returns through title handoff and into the first game process.
Only then map physical SDL inputs and frame/audio checkpoints. Current evidence
does not establish playability for either game.

Validation of the current working tree on 2026-11-27: CMake/Ninja already
up-to-date, CTest 24/24, Python preservation suite 515 passed / 6 skipped,
gitleaks no findings, repository artifact policy PASS, and `git diff --check`
PASS. These tests validate bounded components and invariants, not end-to-end
playability.

## Next capture boundary for both native runtimes

The trv2 FS-UAE v25 recorder is independently reviewed and pinned in
`tools/run_deuteros_amiga_capture.py`; schema 35 validates a separate bounded
snapshot at five exact Exec/OpenLibrary PCs alongside the VBL observer. The
new snapshots include registers and active/user/interrupt stack pointers, but
remain pre-instruction raw observations and do not substitute for call-return
proof. The first isolated 30-second visible no-input run passed schema 35 and
showed the original credits, but produced no raw-PC or Exec-boundary records.
The next useful Deuteros capture must continue via ordinary visible human input
to reach `$40450/$4045e`, `$4046c`, and `$1ed80/$1ed8c`; do not infer missing
SuperState/UserState effects. Keep custom-chip VBL read evidence separate from
execution and playability evidence.

Millennium remains stopped at opaque DOS and BIOS result boundaries in the
English DOS title. Extend or locate a reviewed recorder that captures the
actual DOS calls and their return registers/flags at `$1b26`, `$1b2d` and
`$1b38`; feed only those observed results into the native session. The local
`.projecteon` direct-media corpus passes all 24 CTest cases, but neither game's
interactive playability has been established.

The title's first `INT $91` is function zero of the selected EGA640/MCGA video
driver, installed from `MILL.COM`'s `$020c` vector request. Its function-zero
path calls BIOS `INT $10` to query/change video mode. A standalone bounded
function-zero model stops at those external BIOS returns, but it is not wired
into the active launcher, which currently stops at the title's `INT $91`
result. Extend the reviewed DOSBox-X recorder to capture the vector target,
ordered BIOS entry/return values, then connect only receipt-verified
observations to the session. The selected sound driver is
installed separately at `INT $95` from `$0239`; its function-zero routines
include device I/O and DOS vector calls, but no runtime `INT $95` invocation
or audio playback is established yet. Do not conflate the two vectors or use
sound-driver observations as the video-mode result.

### 2026-11-27 Millennium DOS EXEC preservation boundary

The native compatibility runner previously advanced beyond the exact
`MILL.COM` `$0336` DOS `EXEC` request by allocating an Eon arena segment,
copying `TITLES.EXE`, synthesizing a child-entry record, and executing its
`$0100..$0106` prefix. That did not model a DOS PSP, environment, inherited
process state, or an observed EXEC return. Automatic child creation and prefix
execution were removed from the observation-only request path. Its tick stops
at the exact `$4B00` request; it publishes no child memory/session until a
separate process-entry observation is available. The coordinator also rejects
observation-prefix advancement until the child entry includes observed `CS:IP`
and `SS:SP`. After that observation, the runner loads the exact hash-verified
`TITLES.EXE` at the observed segment, applies the entry prefix's stack write,
and advances through `$1b80` to its first private `INT $91` result boundary.
This records an actual observed child process and does not infer DOS's EXEC
return, PSP/environment layout, or the private handler result. The next
Millennium work remains the private interrupt and DOS memory-service returns.
Deuteros remains stopped at its observed-state boundary until the
`SuperState` and `UserState` call returns are captured.

The statements above describe the observation-only request/entry API. The
separate Eon-owned runtime route added below may create its explicitly
labelled compatibility process after `$0336`; it does not relax or fabricate
the observed-entry record.

### 2026-12-06 Millennium Eon-owned COM compatibility entry

`drive_millennium_dos_session()` now has a second, explicitly Eon-owned route
after the hash-bound `MILL.COM` `$0336` / `AX=$4b00` request. The compatibility
service allocates a 64-KiB process segment at Eon arena segment `$3000` and a
two-paragraph empty environment at `$4000`, initializes only its documented
minimal PSP fields, maps the exact 7,022-byte hash-verified `TITLES.EXE` at
`CS:$0100`, and uses the selected COM convention `CS=DS=ES=SS`, `IP=$0100`,
`SP=$fffe` with a zero return word. It executes only the exact seven-byte
entry prefix, then the bounded local `$1b80` startup to private `INT $91` at
`$0127` and stops before its result.

This process checkpoint has `eon_owned_com_process_contract` provenance and
is exposed separately from `MillenniumDosTitleExecEntryCheckpoint`, which
continues to require an external observed `CS:IP` and `SS:SP`. The compatibility
route does not claim DOS allocation/EXEC success, historical PSP or
environment bytes, inherited handles/vectors, parent return state, private
`INT $91` behavior, or a playable title. Remaining Millennium work includes
establishing the private service results and subsequent DOS/BIOS/file behavior
from evidence or separately specified native compatibility contracts.

### 2026-11-27 Deuteros retained title-route checkpoint

The verified v23 visible-input receipt contains adjacent raw-PC records at
`$4046c` and `$1ed80` (records 1165–1166, input ordinal 12, frame 2148).
At `$4046c` it records D0=`$0007fff0`, A0=`$00021128`, A6=`$00c00276`,
SR=`$0000`; the next record is the OpenLibrary entry opcode `$43f9`. This
confirms that this capture reached OpenLibrary after the two Exec calls, but
it has no snapshots at `$4045e` or `$40468`, no A7/USP/ISP, and no
`$1ed8c` return. Keep these records as reachability evidence only. The v25
no-input capture adds none of them; the next useful evidence is a visible
manual-input v25 trace with both exact return snapshots and stack tuples.

The capture runner now corrects the `$4045e` pre-instruction opcode to
`$203c` and exposes an ordered, typed extraction of the `$4045e/-$96` and
`$4046c/-$9c` return snapshots. It preserves the recorded register and stack
values but has no memory or execution effects. The next step after a genuine,
receipt-verified visible-input capture is to pass these records through the
native Exec-boundary admission API. The API now retains USP/ISP/A7 and checks
that the first return is in supervisor mode on USP and the second is in user
mode on USP; malformed tuples do not advance its checkpoint. The two retained
v23 captures lack those return snapshots, so admission still requires a genuine
receipt before Deuteros can advance past this boundary.
Millennium still lacks its genuine `TITLES.EXE` child-process context and
DOS/BIOS return trace.

### 2026-12-05 Millennium INT 91h video function-zero runtime input

The active runtime owns the bounded EGA640/MCGA video function-zero session
and exposes ordered BIOS-result input plus a copy-only checkpoint through
RuntimeHost. Admission still requires a selected driver, a completed DOS
driver load, a matching INT `$91` vector, exact driver bytes, and its
initialized cache byte in owned memory. The Eon-owned COM route now reaches
`TITLES.EXE:$0127` without claiming those missing predecessor results; its
initial private-interrupt result remains rejected until function-zero results
are present. The Eon-native driver-residency step is now implemented. A launch
may select `--dos-video-profile ega640|mcga`. The current Eon default is
EGA640, which reaches the interactive map. Both exact English driver leaves are loaded into
Eon-owned runtime memory and a separate Eon IVT pointer is installed before
`$0127`. This does not set the MILL.COM selector-observed or DOS SetVect-
observed flags, and it does not make the observation-only driver-loader
checkpoint appear. The first `INT $91` still waits for ordered BIOS results.
Next: implement SDL-backed `INT $10` query/set behavior for the selected Eon
profile and return its bounded function-zero result through the title caller,
without crossing the MCGA `INT $92` or EGA VGA-port boundaries. Deuteros
remains stopped before `OpenLibrary` at `$4046c`; neither title is yet proven
playable.

The Deuteros Modern reconstruction key now includes the main-stage frame's
runtime-memory revision as well as its generation. This prevents a cached
reconstruction from surviving a changed native memory snapshot; the source
frame and Original presentation remain unchanged. The SDL target builds, all
9 CTest cases and all 530 Python tests pass, and the repository artifact
verifier passes. This is a presentation correctness fix only; no new game
input, state transition, capture evidence, or playability claim follows.

### 2026-12-05 Deuteros native Exec compatibility route

The active Deuteros session drive now has a separately provenance-tagged
Eon-native Kickstart 1.3 subset for only the exact title `SuperState` and
`UserState` calls. Starting from the admitted title local prefix, it reaches
`$4046c` and returns a generation-bound compatibility checkpoint. The
observation-only Exec boundary is unchanged at `$40456`; its return records
remain empty, and source revocation/reset clears or hides the compatibility
state. The route stops before OpenLibrary, custom-chip, graphics, and gameplay
work. The focused real-media runtime CTest passes. This is an explicit native
compatibility transition, not captured Amiga state and not proof of
playability. Next: define and review any additional service contracts before
advancing beyond `$4046c`.

### 2026-12-06 Native startup recheck

Rebuilt the current worktree and reran diagnostics against `/Users/bosse/.projecteon`.
The Eon deterministic Millennium runtime test now advances from the `$115d`
timer-vector boundary through the `$12ad` keyboard-vector boundary using
separate Eon null-prior-handler policies, without recording either value as an
original-media observation. It stops before the private INT `$91` result at
`$0127`; this does not establish a rendered frame.
English Deuteros Amiga with
`--opening-ticks 300 --opening-input-held 1 --opening-continue` hands off after
82 ticks and accepts three title-continuation steps to `$40400`, then reports
the native input-device checkpoint stopped before callback `$1f056`. The run
does not supply the original Exec/OpenLibrary returns, execute the callback,
or establish an interactive title frame. These direct-media results replace
the stale stop addresses in the earlier recheck; neither game is playable yet.

Read-only disassembly of the exact English DOS `TITLES.EXE` locates a bounded
timer handler at `$11d8..$1241` (SHA-256
`4823038dbdaa1fa5db9792968882757807766e982dcccb2757c5c58290e7211e`). It
updates owned counters and returns through its own IRET; its rollover callback
is the hash-bound one-byte `$1178: RET`, and it does not chain the saved old
timer vector. The hash-bound timer service translates its local writes under
owned-state checks and leaves host cadence to a future SDL integration. The
keyboard handler `$126a..$129d` (SHA-256
`ddffb23923176ab10e635128aa0f8e876c71df299689c77d9d28e0a5807e563d`) writes
the hash-bound scan-state table and then jumps through the previous INT 9
vector. A direct SDL input adapter would bypass that old IRQ chain, so it
requires an explicit Eon scan-code contract and must not be reported as an
original DOS interrupt. The bounded timer service and explicit timer-vector
policy now exist; the tick service is not yet attached to SDL cadence. The
keyboard-vector policy is implemented, but a scan-code adapter remains before
interactive title input can use this route.

Static review of the next Deuteros graphics setup confirms a possible native
compatibility slice, but not a historical observation: `$1ed8c` invokes
Exec `OpenLibrary` with vector `-$228`; the nonzero library base is stored at
`$12fec`. The following local helper reads the unresolved display pointer at
`$12ff4`, copies 20 original RGB4 words, and clears `0x7d00` bytes through
that pointer. A separate Eon-owned graphics capability would need a
generation-scoped, non-overlapping 24-bit library token and display allocation
and must remain distinct from the observation-only OpenLibrary/display-base
APIs. Although the clear length matches 32,000 bytes, that alone does not
prove the title buffer's plane layout, so the existing 320x200 four-plane
decoder must not consume it until additional format evidence is established.
The next original boundary after display setup is four custom-chip writes,
followed at `$1f04e` by Exec `SendIO` (vector `-$1ce`) for `input.device`.
The title request has command 9 (`IND_ADDHANDLER`) and points at the handler
structure at `$1ef48`; its code/data pointers are `$1f056`/`$1ef40`, with
priority 127. The Eon startup subset prepares these hash-locked request fields
but stops before submitting the request. This is separate from the main-stage
`AddIntServer` call at `$208b4` / vector `-$a8`.

Verification on 2026-12-06: CMake/Ninja up-to-date, CTest 26/26, Python
preservation suite 530 passed / 6 skipped, repository artifact policy PASS,
Gitleaks no findings, and `git diff --check` PASS. These checks cover bounded
components, native startup boundaries, and direct-media loading; they do not
establish interactive playability for either game. Next work must supply
working native video/input for Millennium beyond `$0127`, and the missing
Deuteros library/display services and gameplay input path, each with a
separate Eon-native contract or genuine call-return evidence.
The Eon-native graphics startup subset is now integrated after that Exec
subset: it allocates a generation-scoped 24-bit library/display region,
applies the hash-locked local counter, pointers, palette and clear, then stops
before the first title custom-chip write at `$40498`. The observer-only
OpenLibrary/display-base paths remain unchanged. No buffer decoding/rendering
or playable state is established. The later `$1f04e` title call is `SendIO`
for `input.device`, not AddIntServer; keep it separate from main-stage
AddIntServer at `$208b4`.
The Eon title-startup slice carries the four writes as shadow intents, applies
the two exact local zero stores before `AddPort`, initializes the zero-priority
MsgPort at `$1eed8`, and writes it into IORequest.replyPort. A separately
labelled, generation-scoped Eon input-device service now models the verified
`OpenDevice("input.device")` call at `$1efb0` and `IND_ADDHANDLER` request
submitted by `SendIO` at `$1f04e` (request `$1eefa`, command 9, descriptor
`$1ef48`, callback data/code `$1ef40`/`$1f056`, priority 127). The service
leaves both original-return-observed fields false and stops before the first
callback event at `$1f056`; it does not install an SDL event mapping or execute
the callback. This is Eon-owned startup semantics, not an observed AmigaOS
device lifecycle. Keep it separate from main-stage `AddIntServer` at `$208b4`.
Next: recover the complete callback/InputEvent ABI and real host-control
mapping before forwarding SDL input or claiming interactive title behavior.

Verification on 2026-12-06: CMake/Ninja succeeded, CTest 26/26 passed, Python
preservation tests 530 passed / 6 skipped, repository artifact policy passed,
Gitleaks found no leaks, and `git diff --check` passed. Direct real-media
diagnostics stop at Millennium `$0127` and Deuteros `$1efb0`.

### 2026-12-06 Millennium Eon title startup audit

The Eon virtual VGA service now enforces the exact title request byte at file
`+$19c4` (`$01`), preserves `CX=1` across virtual `INT $10`, and executes only
the hash-bound count-one tails. The separate Eon result records MCGA
`AX=$0101` or EGA640 `AX=$0401`, plus the explicit Eon startup FLAGS choice
`$0202` restored by the driver `IRET`. It applies the hash-bound driver and
title caller writes, selects the next `$0004` callee, and stops before its
private interrupt at `$0127`. Non-one requests are rejected. The selected
function-four setup and exact title caller path are also modeled under
Eon-owned policy. These results remain distinct from the observer-only BIOS
route, whose current diagnostic stop is `$0127`. Virtual results do not
establish original BIOS behavior, a runtime video frame, or playability.

Next: recover and validate the first display-producing path and its input
transition from admitted evidence, then connect it to the native SDL
renderer. Do not treat the static P00 presentation as a runtime frame or the
Eon virtual BIOS choices as historical results.

### 2026-12-06 Deuteros response-queue runtime service

The Eon-owned, generation-scoped response-queue service now forwards through
the active title-stage runtime, controller, and host. It accepts only explicit
call evidence for the hash-bound `$1f238` helper at `$40638->$4063e`,
`$40662->$40668`, or `$407b4->$407ba`. An empty count returns zero without a
memory write; a queued response returns the first byte, shifts 20 bytes in
owned runtime memory, and decrements `$1eed6` atomically. Rejected calls do not
modify memory. The exact-title helper profile and its previously stale
single-byte-transfer description were corrected to match the verified
34-byte body. The follow-on Eon caller step below now consumes a queued byte
through the local response-loop prefix; this remains Eon policy and does not
imply original callback execution or gameplay semantics.

The full native build succeeded; CTest passed 28/28, Python preservation tests
passed 530 with 6 skipped, the repository artifact verifier passed, Gitleaks
found no leaks, and `git diff --check` passed. Direct real-media diagnostics
still stop Millennium at `$0127` and Deuteros at `$1f056`; neither game's
end-to-end playability is established. Next work must connect verified caller
execution to the title loop, recover the subsequent display/state path, and
cross Millennium's private interrupt/video result boundary without assigning
unobserved returns.

### 2026-12-06 Deuteros input-to-response-loop step

The SDL rawkey event path now connects one response byte to the exact local
title callers `$40638->$4063e` and `$40662->$40668`. The step accepts only the
full hash-locked title stage, gate, loop, and initial `$1bf36` bytes; it
combines queue removal and caller effects in one native-memory transaction.
At `$40638`, a non-`$43` byte returns to `$40574` without a write, while `$43`
applies the exact `$0101` XOR and advances to `$40662`. At `$40662`, non-`$43`
records the original `$0f00` write intent to `$dff180` and stays at that
caller; `$43` returns to `$40574`. Eon keeps that COLOR00 word outside runtime
RAM and, when a native main-stage palette is active, updates palette entry zero
and recolors the current SDL frame. This implements the recovered RGB4 display
effect without claiming an original chipset write. The loop still stops at
`$40574`; the host key mapping does not establish original control semantics
or gameplay.

The CMake/Ninja build succeeded and focused tests passed for the input-device
adapter, response queue, and direct-media Deuteros runtime (3/3). The existing
data-level response-loop tests use the supplied original ADF to exercise the
matching and nonmatching paths. Neither a visible title frame nor gameplay
parity is established.

SDL3 physical cursor scancodes now map to the standard Amiga rawkeys (`Up`,
`Down`, `Left`, `Right` → `$4c`, `$4d`, `$4f`, `$4e`) in the Eon host adapter.
The encoding is checked against SDL3's scancode header and the reviewed
FS-UAE Amiga keycode definitions; the source hashes and uncertainty boundary
are recorded in `PRESERVATION.md`. This only extends rawkey delivery. It does
not identify game-control meaning or move the response loop beyond `$40574`.

### 2026-12-06 recorder locator recheck

Ran the pinned-recorder locator read-only on trv2 against the scoped
`/home/trv2/.cache/project-eon-tools` root for both `millennium-dos` and
`deuteros-amiga`. The current locator checked 729 executable candidates.
Millennium DOS had no reviewed match; Deuteros Amiga matched the reviewed v24
candidate (`a46be472e13a59fdbc583c6061ed8d2ce6dbf561d4f77a4df2a5be25f679f3c5`)
and v25 source executable (`c6fe574f8b7b508770bac46602f6664a7b7fecf549fac1b31061146d0369ea09`).
The v25 no-input capture is already recorded above; no new visible-input
capture was started in this run. Recorder matches do not establish ABI or
gameplay by themselves. Continue Millennium through Eon-native work only
where the private BIOS result is bounded; Deuteros still needs the visible
MoveSprite effect and active game state.

### 2026-12-06 Deuteros mouse-selection Eon step

The registered title input callback's gate-zero RAWMOUSE motion route now
continues into the exact 168-byte local selection routine at `$20118`. The
generation-scoped Eon service validates the full title stage and routine
hashes, reads the eight owned words used by the routine, applies the original
wrapping add/signed/bounds arithmetic and atomically updates `$1ffc8/$1ffce`.
It records the derived D0/D1 and A0/A1 values for graphics.library
`MoveSprite` (`-$1aa`) at `$201b6`, then stops before that call. No graphics
return, original chipset result, visible selection or game action is inferred.

Next: resolve the hash-bound `MoveSprite` effect into a native SDL presentation
that consumes identified original sprite/ViewPort state; then connect the
other title transitions and active game state. Millennium still stops at the
unobserved DOS BIOS result boundary `$0127`, and Deuteros gameplay and saves
remain incomplete.

### 2026-12-06 Deuteros Modern cursor pixels

After the registered mouse callback reaches `$20118`, Eon now decodes the
twelve 16-pixel rows from the exact 64-byte original image window at `$1ffe6`,
checking SHA-256
`c09fe3ecd5dfb52b5806fd1960a47e920a025d10195e705c8d2703daf8c2bd39`. Modern
presentation draws the resulting two-plane transparency mask at the recorded
`MoveSprite` coordinates and retains each opaque pixel's two-bit code using
separate Eon palette colors. Original mode is unchanged. This improves the
sprite-shaped cursor while leaving the original palette and graphics.library
result unclaimed. The live ViewPort and library sprite tables remain
unresolved; selection meaning, a playable menu and gameplay are still open.

### 2026-12-06 Millennium title scan-state input step

SDL physical key positions now map to the recovered non-extended PC Set-1
scan bytes after the English DOS title handoff. The generation-scoped Eon
service validates the exact loaded INT 9 handler and installed IVT vector,
then writes the handler's local key-state byte (`CS:$1a1c+scan`) and last
scan byte (`CS:$10d9`) atomically. The old IRQ vector, PIC acknowledgement,
game-action meaning, and consumption by native gameplay code remain
unresolved; this is not yet a playable input path.

### 2026-12-06 Millennium Eon private video return continuation

The Eon virtual-VGA count-one result now advances the separate native title
session through its selected function-four call and bounded MCGA palette
service. The Eon DOS memory checkpoint's two title-buffer segment writes are
also retained in the session ledger, so post-video setup can use those
Eon-owned allocations without reapplying them. The real-media native-step
diagnostic accepts nine steps and stops at `TITLES.EXE:$0127` for private INT
`$91` function `$0019`; it does not claim an original return. The observer-only
path remains separate. For an explicitly selected, exact EGA640 driver, the
native title path now validates the function table and one-byte `RET`, then
advances through the balanced dispatcher IRET as an Eon-owned no-op. Its
checkpoint is not an original observation. The MCGA path still stops at
`$0127`, because function `$19` performs DAC port reads and writes and polls
`$3da`. A real-media EGA640 CLI diagnostic (exact English DOS release, explicit
EGA profile, recovered startup input `0`) now accepts 17 native steps and stops
at `$1406`. The Eon path verifies the normalized descriptor and its following
words against initialized memory mapped to the exact `TITLE.LIB` SHA, and
records these as Eon-owned reads rather than external observations. The exact
P00 record's codec selector is `$02`. The hash-bound codec continuation now
checks the exact `$1406` decoder span, P00 source pointer, count, selector, and
the Eon paragraph-arena output pointer. It writes and re-reads all 64,000 P00
indices, verifying SHA-256
`85ec11c9f943672df2ba2a4e2837ce1f3158d61648ec07bcdc84b381bd24f4ee`, then
validates the 23-byte `$1488..$149e` mode dispatch and exact-reads the bounded
EGA640 header from loaded `TITLE.LIB`. It then waits at `$13aa` for two bytes
at `$6546:0003`; that source is not proved to be the admitted library or
another owned region. The latest exact-media diagnostic accepts 11 steps.
The P00 decoder's source position and descriptor-loop state are not connected
to this next descriptor, so its values remain an external boundary. The
Eon-owned write is not evidence that the original decoder returned or that the
buffer is displayed. No EGA runtime frame or gameplay is established. DOS
rendering and playability remain open.

### 2026-12-06 Deuteros held-opening diagnostic

The read-only native-step diagnostic was repeated against the exact English
Amiga release with the recovered opening held signal asserted. At tick 82 it
reports the original channel VM's title handoff, one alternate-resource event,
and then a three-step Eon title continuation stopping at `$40400`. The
generation-scoped Eon input-device compatibility handler is registered, but
the snapshot still records no original OpenDevice or SendIO return, no SDL
event mapping, and no queued input. This confirms that the native opening can
reach the title-program boundary when the held signal is supplied; it does not
show an original title screen or a playable game state. The exact supplied
Kickstart 1.3 ROM now maps the next `$20094` calls to `FreeSprite`, `GetSprite`,
and `ChangeSprite`; their ROM implementations require initialized
graphics.library sprite tables. The `-$1aa MoveSprite` body is now hash-bound
to Kickstart 1.3 file offset `$0ed90`; it updates a library sprite-pointer
table, may recurse through linked sprites, adjusts coordinates using ViewPort
fields, and composes sprite position/control words. A separate bootstrap
profile plans ViewPort stores at `$12e12`, but there is no evidence yet that
those values reach the active title-stage memory, nor are the active
`SimpleSprite` and image links owned. Reconcile the hash-bound paths and
materialize only caller-owned stores proven to belong to the title session;
then add a bounded graphics.library service from verified live structures.
Keep library-generated writes and real OS returns distinct from Eon-owned
policy.

### 2026-12-06 Deuteros Modern selection guide

Modern presentation now draws an Eon-owned 16-by-12 outline at the D0/D1
coordinates recorded before `MoveSprite`, after a hash-validated mouse-motion
selection update. The SDL path caches the event's typed selection checkpoint
and resets it with the active media generation. The guide does not decode or
replace original sprite bytes, call the unknown graphics.library state, or
alter Original pixels. It confirms visible Eon input feedback only; the
sprite's ViewPort adjustment, button action, playable menu and game state
remain unresolved.

The macOS CMake/Ninja build succeeded (482 build steps), and
`git diff --check` passes. No tests were run.

### 2026-12-06 Deuteros title action dispatch profile

The exact 16-entry `$212b0` title action table and the `$22354` indirect-call
sequence are now checked by `parse_deuteros_amiga_title_action_dispatch_profile`.
It verifies the full title-stage identity, table SHA-256
`f71930214971967fe53fa011505e94150ff1f6a733fa73c751cbb366e25fd98e`, caller
SHA-256 `ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c`,
all 16 target addresses, and the selector reads from `$22292/$2229e`. The
profile is also required by the normal title-stage parser. It does not read
runtime selector values or enter a callback. Next, decode a caller-connected
nonzero target and prove its entry state before wiring a menu action; the
table alone does not identify a game-start target.

The action-dispatch profile also checks both title coordinate hit maps at
`$214d8` and `$214fe`, including their exact lengths, hashes, identities, and
indices. Index 14 reaches `$35d86->$35df8->$35aae->$35d62->$359e6`; the
retained JSR return can then reach the caller's `$22d34=9` setup if the route
returns. `$35aae` busy-polls custom register `$dff01f`, and its dynamic object
pointer and `$1be90` table are zero-filled in the title image. Treat this as
a gated title render/status transition, not proven game start or gameplay.
The active runtime still stops before it, and implementing an Eon action
requires evidence for the hardware wait and active object state.

### 2026-12-06 Deuteros `$22bb4` target contradiction

The external read-only audit
`/Volumes/Extern-disk/cache-relocation-20261025/project-eon-tools/deuteros-22bb4-contradiction-20261206.md`
found literal calls at `$23e40` and `$23e4e`; the latter is reached from the
title-stage loop at `$4057a`. Under the hash-bound clean-stage load map,
`$22bb4` lands two bytes into the MOVE instruction starting at `$22bb2`, so
decoding it as an entry gives an invalid 68000 instruction. No admitted
startup or sparse-memory mutation writes that span, and the known reload
restores the original bytes. Keep the calls unresolved; do not execute or stub
the target. To resolve the contradiction, obtain an admissible observation of
PC/exception vector, bytes `$22bb2..$22bb9` immediately before either call, and
the writes to that span since main-stage load. The raw listing stays outside
Git; preservation metadata and uncertainty are recorded in
`docs/PRESERVATION.md`.

### 2026-12-07 Millennium DOS EGA640 startup progress

The English DOS EGA640 native path now records the admitted nine-read
`TITLE.LIB` load in its title-session ledger. It resolves the initial `$13aa`
read to `TITLE.LIB+$4813`, decodes P00 into the owned first buffer, performs
its mode-four planar transform using the table at `TITLE.LIB+$291d`, and
continues the exact descriptor loop through all 37 entries. The diagnostic
accepts 130 steps and stops at `$0127` for private INT `$91` function `$0013`.

The runtime drive result now exposes that exact stop as a typed
`private_interrupt_result` requirement in diagnostics, and its regression test
drives the same 256-step bound and asserts descriptor-loop ownership at entry
37. This improves the observable continuation boundary; it does not supply an
INT `$91` return or advance the title.

Hash-only layout diagnostics now retain one unique mode-four output per
descriptor: P00 produces 64,000 bytes for a 200-by-320 transform with a
16,000-byte plane stride, followed by 37 23-by-16 transforms. The P00 size is
consistent with an EGA image allocation, but the descriptor destinations
overlap that range and the original function `$0013` result is still absent;
this evidence does not establish a final screen composition. Do not present
the raw buffer as a frame until the overlapping writes and display handoff are
resolved.

The `$1937` retrace call is inside the title's 15-iteration animation loop,
not a standalone title-to-input handoff. The immediately following `$193a`
call enters `$1917`, which loops over 15 selectors and the four-byte records
at `CS:$1768`; each selector comes from `$18f9`, then calls `$1712` with the
current record pointer in SI. That helper
copies the table's two words into `CS:$134f/$1351`, copies dimensions from
`CS:$1357/$1359` to `CS:$133d/$133f`, then dispatches private function `$0006`
with `ES:BX=CS:$1349` at `$1764`. The loaded far pointer at `CS:$1349` resolves
to the title structure at `CS:$133d`; its segment is set to CS by `$135e`.
The outer `$1931` loop repeats this wait-plus-15-draw sequence
`AX` times, where the
count came from `CS:$1896 >> 1`.

Therefore a retrace return by itself would skip the title's per-frame graphics
work. The table, request builder, and EGA function-`$0006` entry are already
hash-bound. The source descriptor is now understood: `$133d/$133f` hold height
and width, `$1341/$1343` hold source offset and segment, and EGA function `$0006`
reads those fields. `$1712` selects source offset `index * $0170`. Eon resolves
the first table record and applies the admitted full-byte/all-plane transfer
to owned planar memory. The second row's exact X=`$002e` reaches unaligned
entry `$0a5d`; Eon follows its bounded row and four-plane loops, restores the
hash-bound EGA registers, and returns at `$09fd`. The admitted title test
checks 92 plane-rows, 455 repeated XCHGs, and all 15 draw records. The Eon
session now retains the exact English title input adapter through the
five-pass outer loop, ignores an early availability signal, and prepares the
title-to-game bridge at `$1c28`. The next guest call is `$1c54->$1968`, a
second five-pass draw path; its private-call returns and visible effects are
not supplied by this input observation, so Eon stops at that boundary. The
bridge also lacks a completed DOS child EXEC result and `2200AD.EXE` process
entry; gameplay is not established. Other branches, reference-frame
comparison, and original VGA equivalence remain open.
For the admitted English `TITLES.EXE` SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`, the
table is file offset `$1668`, 60 bytes, SHA-256
`9c40c1fa63248237383703aa0aaf6659630e8d4fb48bc6ddd1c633ed4d26846f`; the
`$1712..$1767` request builder is file offset `$1612`, 86 bytes, SHA-256
`073684a388877e8cb3ffa5184e1dbd7d4a8e1d965487ea0e074106fd71fe61e1`. The
wait loop `$1931..$1940` is file offset `$1831`, 16 bytes, SHA-256
`5eebd21fcd4da98b08e7b29a27c3ee7b88405949ff3c1838b31aecc3ebf596fb`; the
15-draw loop `$1917..$1930` is file offset `$1817`, 26 bytes, SHA-256
`d006afa900700e8775106dc025fb4efc8051ec789ad2ea74b62e98e3f29d7925`.
Continue recovering the clipped and alternate-mask branches and connect the
outer wait/draw cadence before claiming a complete SDL frame. Keep host
retrace timing and any Eon return policy labeled separately from original
port/interrupt observations.
The Eon runtime follows the first dynamic caller iteration through
`$193a->$1917->$18f9->$1712->$174a` from owned memory. For the active English
COM contract, `$1181=0`, `$18f7=0`, and `CS:$0000=$cd` from the Eon PSP,
producing selector `$0e` and buffer displacement `$1420`. Each current SI row
is hash-bound to the table at `TITLES.EXE+$1668` / `CS:$1768`; `$1712` preserves
SI and jumps to `$174a`, bypassing `$1745` and its separate `$170c+AX` lookup.
The caller copies the first reached row and exact owned dimensions, dispatches
private function `$0006` at `$1764`, and executes the aligned `$099a` transfer.
For row two, hash-bound X=`$002e` takes the unaligned `$0a5d` route. Eon
executes its edge and interior latch operations across the bounded rows and
enabled planes, restores EGA registers, and returns at `$09fd`. The real-media
test checks the first row's 92 bytes per plane, 92 plane-rows, 455 repeated
XCHGs, and the exact return address. Reference-frame comparison, full-frame
cadence, and gameplay remain open. The
uninitialized `$2b2c` address is not read on this path.

The EGA640 address helper at `$027a` is now modeled as a separate
hash-validated 16-bit register step and covered by the real-media video-driver
profile test. The next prefix `$08be..$08cf` now validates the descriptor byte,
the `PUSHF` stack write after `OR AH,AH`, and emits the ordered `OUT $03ce,AX`
intent. The hash-bounded `$08cf..$0908` prepare step validates nine ordered
descriptor/source reads, records its stack/CS writes and computes the AX/DI
inputs before CALL `$027a`. A follow-on step now records the near-call push,
the helper arithmetic and its matching RET read. The Eon-owned caller now
reaches the first function-six boundary at `$1764` through the source-backed
`$1712->$174a` row path. Exact COM startup and the verified `$1c25..$1764`
push/pop path derive `$3000:$d9f8` before CALL `$0122` and `$3000:$d9e6` at
INT `$91` entry. The active boundary now verifies the exact 19-byte EGA INT
dispatcher prefix and its function-six table word `$002c->$08a6`. Stack
contents remain unmodeled. The active title path now reads the owned width/X,
applies the verified clipping write to cloned memory, reads `$135b`, and
executes the Eon virtual graphics-controller register-3 write at `$08ce`.
It then reads the owned source descriptor, applies the prepare stack and
byte-count writes, calls `$027a`, follows the hash-bound `$090b..$091a` caller
span into `$0678`, and evaluates the owned driver-local lookup table. The
`$091a..$0959` alignment prefix now reads owned descriptor bytes and applies
its `$01c5/$01c6` mask bytes in Eon memory. The preceding vblank handler
establishes DX=`$03da`; the indexed helper replaces it with the second table
word. No original hardware state is asserted. The active runtime executes the
first aligned row and bounded row-two EGA operations, but does not complete
the remaining rows/planes or present a complete title frame.

### 2026-12-07 Millennium EGA640 lookup helper

The EGA640 `$0678..$0696` helper now has both a standalone typed profile and a
runtime-connected path from the `$0917` call. Runtime reads the driver threshold
and signed XLAT/table words from its hash-admitted loaded image, applies and
checks the exact helper stack writes, and tracks DX from the vblank return
through the optional table replacement. The `$091a..$0959` alignment prefix
now uses the owned descriptor and applies its mask-byte writes to Eon memory.
The aligned branch continues through the actual stack reads, setup arithmetic,
and POPF branch to its selected target. The hash-bound `$193a` caller and
`$1764` dispatch entry render the first title row into Eon-owned EGA planes.
For row two, Eon now executes the hash-bound edge and interior latch
operations across the bounded rows and enabled planes, restores EGA registers,
and returns at `$09fd`. It also advances the 15 title draw records. This is
bounded Eon title rendering, not a reference-captured complete frame or
gameplay claim. Deuteros remains short
of an evidenced title action because selector index 14 reaches a
custom-chip-polled routine with uninitialized action objects in the clean
title image. Static hardware documentation identifies its `$DFF01F` byte
read's bit 5 as the `INTREQR` vertical-blank request. That resolves the
register name only; event timing, the live title objects, and action-to-gameplay
flow remain open.

### 2026-12-07 EGA retrace and function-six alignment progress

The EGA640 planar overlay is now rendered in Original as well as Modern mode.
It composites only pixels initialized across all four runtime-owned planes
and uses the admitted RGB6 palette; unknown pixels remain transparent. This
exposes the recovered EGA pixels without presenting guessed pixels as original
output. The draw reaches the private INT `$91/$0006` handler through an
Eon-owned dispatcher path and renders the first hash-bound title-table row.
For the next row, the runtime applies the edge and full-byte latch writes,
then models the hash-bound row and plane epilogue through `$0b2e` and register
restoration at `$09ec..$09fc`. The real-media test checks 23 rows across four
planes, 455 repeated XCHGs, all 15 title draw records, initialized plane
bytes, and continuation at `$09fd`. The Eon title path still lacks a reference
capture and does not establish a playable gameplay state.

The hash-bound EGA640 `$1937` function-$0013 wait is now connected to the
native title runtime through an Eon-owned 50 Hz SDL host tick. The Eon tick
path validates the loaded English EGA640 driver and active runtime generation,
executes typed `$03da` clear/set reads and IRET, then enters the first
`$193a->$1917->$18f9->$1712` caller iterations using owned COM memory.
The runtime does not expose that result as an original hardware observation.
The wrapper's saved registers and balanced stack delta are byte-verified;
original stack bytes remain unmodeled. After the first function-six copy, a
separate Eon shadow-stack step walks the exact handler RET, dispatcher IRET,
wrapper/helper returns and `$1929..$192e` loop tail. It derives row two SI
`$176c`, CX 14, and next PC `$191f`; the next descriptor resolves X=`$002e`
and the unaligned `$0a5d` route. The checkpoint does not claim guest stack
memory observations. MCGA keeps its distinct callback boundary.

The EGA640 function-six session covers `$091a..$0959`, including carry cleanup
and the aligned-versus-clipped branch after the `$0678` lookup. Its aligned
continuation reads the three owned stack words and computes row advances
through `$0990`, with the exact optional driver-local mask cleanup. The
hash-bound setup applies POPF and selects `$099a` for the English EGA640 media.
The exact admitted `EGA640.BIN` has now been disassembled to an external,
hash-addressed listing. `$099a..$09df` programs the sequencer and graphics
controller and copies bytes with mask-dependent `MOVSB` paths; `$09e0..$09eb`
advances the source plane and loops. The native model now executes the exact
active full-byte case and applies 368 plane writes (4 bytes by 23 rows across
four planes), with runtime-memory regression coverage. The SDL Original view
now composites initialized four-plane pixels with the admitted RGB6 palette
and leaves unknown pixels transparent. Next, recover and model the other
mask/branch cases and full plane initialization before claiming a complete
title image.

The unaligned row-two continuation is now independently disassembled from the
exact English `EGA640.BIN`: file `+$0a5d..+$0b2d`, 209 bytes, SHA-256
`eebda597796fd3b5528fe6f1700589ca28f7cfb91c3d06ae7690c82df6fa5e7e`. It
programs the sequencer map mask and graphics-controller bit mask around VRAM
read/write cycles that use VGA latches. The runtime derives transfer inputs
from the owned descriptor and exact driver prefix, verifies register writes,
applies edge and full-byte XCHGs to initialized planes, and follows bounded
row/plane transitions through `$0b2e`. It restores the hash-bound EGA registers
and reaches `$09fd` for the admitted title caller. Do not treat this Eon model
or disassembly as original VGA equivalence or a reference-captured image.
The Eon INT `$10` mode-$0e path now owns the documented mode-set clear as
64,000 zero bytes across four 16,000-byte EGA planes. This provides explicit
destination preimages without claiming an original BIOS observation; it does
not supply the complete row inputs or run the title display loop.

The first active-runtime title caller reaches the private INT `$91/$0006`
boundary at `$1764` using the executable's hash-bound `$1768` row and owned
descriptor dimensions. Eon's explicit compatibility stack contract establishes
the call frame for its own policy path; this is not evidence of an original DOS
stack observation. The Eon path now models one function-six draw and its return
to the next loop iteration. It has not yet executed that row or established a
complete title frame or gameplay.

Deuteros title code does contain an initializer: action-table index 7 points
to `$20cfe`, and the local body at `$20d62` writes `$19dc6` to `$19d1e` and
sets `$1be86=1`. The clean image leaves these cells zero, and the current
runtime only has a typed-return plan at `$40536->$20cfe`; it has not executed
the initializer. This does not prove index 7 is selected by a user click or
that it means “start game”. A complete-linear ADF-backed disassembly now
records its call order: `$20e18`, `$41170`, `$41bb4`, `$3f7a8`, `$3fbf8`
twice, and `$20cba`, followed by local `$20d62`; the zero `$20a0e` route calls
`$20bf2` then jumps to `$22bca`. Report and exact range hash are recorded in
PRESERVATION.md. Next, connect those exact callees to active runtime-owned
preimages and service results one boundary at a time; static control flow
does not supply their return values. Keep the click/action mapping separate
until demonstrated. Resolve the `$22bb4` in-instruction target against a
trustworthy execution/write timeline before advancing that action path. Keep
both game-playability objectives open.

### 2026-12-07 Deuteros v28 reaches the visible game scene

The pinned v28 physical-input capture at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v28-20261207-05/`
passes schema-38 receipt verification. Visible input reached the language
selector, loaded the data disk at the visible prompt, and continued to the
Deuteros game scene. Its exact `$1eda6` observation reads `$12ff4=$0000ab00`,
which supplies the real display-base value accepted by the existing native
title display setup path. No accepted gameplay control action or complete
native frame is established. Next, connect this admitted observation to the
existing native path and capture the ordered custom-chip writes beginning at
`$40498`; retain both game-playability goals as open.

The v29 recorder change is preserved outside the repository at
`/home/trv2/.cache/project-eon-tools/current-turn-20261207/v29-work/` with
patch SHA-256
`efb3c2213ac5f78e97385a053464b447c09a0d2e9982cff43c3de92d247fcf74`. Its
observer-enabled `custom.o` compiled, but the full FS-UAE rebuild was stopped
with SIGTERM before linking when trv2's only persistent filesystem fell to
261 MiB free. No trv2 v29 executable or capture exists. A separate local
candidate build is now available, but its source tree is incomplete and its
objects mix GCC and Clang; it remains unadmitted as described below. The v28
source and pinned binary were restored and rechecked unchanged. Resume the
recorder build only after a larger suitable build volume is available; do not
delete other projects' caches to force it through.

### 2026-12-07 repeated Deuteros control attempt

A second v28/schema-38 capture at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v28-20261207-06/`
passes the current receipt verifier. Its 28-row visible physical-input
receipt confirms delivery to the Amiga core. The visible game scene stayed
unchanged through several manual mouse clicks; the score field increments
over time and is not evidence that a click was accepted. Disk 1, Disk 2 and
Kickstart post-run SHA-256 values match the exact pre-run identities. This
does not advance either playability claim. Next work remains a usable v29
custom-write capture or an evidence-backed UI action/frame path; do not infer
an action from host delivery alone or free trv2 space by deleting other
projects' caches.

### 2026-12-07 Deuteros v28 manual-control probe

A third schema-38 run at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v28-20261207-08/`
passes `verify_capture_receipt.py --kind deuteros-amiga`. It used the pinned
v28 recorder and the exact read-only English disk pair and Kickstart archives.
The visible session reached the English selector, disk-change prompt, and
`THE SUN` main scene. Four manual mouse clicks on visible control/panel/scene
areas produced no clearly attributable visible state change. The receipt
contains 24 delivered host-input records (SHA-256
`941a0f438eb4fc5ca2ffce928b665d36451659397461fd112044ccc7573ce5cf`); the
seven-record Exec sidecar again reaches `$1eda6` and the `$12ff4` display-base
read. No raw-PC or title-display sidecar was produced. Delivery and the stable
view do not prove an accepted action. Keep the main-stage input boundary open;
do not map the title-stage hit table onto these controls.

### FS-UAE v29 clean recorder admitted for startup diagnostics

A clean x86_64 build now exists on trv2 from pinned upstream commit
`4ae7ddaec50b567ed80d71ffbff067cb58e945a3` and observer patch SHA-256
`b2e1290ea092d7578b60e0615b0dc97281ea1964a959f2b22df0397d33163bba`.
The binary is 61,999,744 bytes, SHA-256
`723f7d3073675023f35f6404d2cc298061817dde9994627e01175f6aec46748e`.
Its build manifest and binary remain in the scoped trv2 cache. The build's
regenerable object and archive files were removed after hash verification.
Independent review of the clean source and schema-39 parser is complete. The
runner and verifier now bind this digest and protocol to schema 39. The
capture may record only bounded CPU-side startup writes and cannot establish a
hardware effect, accepted action, or gameplay. A visible diagnostic capture
is still required to determine whether those startup writes are reached on the
current Deuteros path.

### 2026-12-08 Deuteros v29 startup boundary

The receipt-verified v29 capture now shows nonzero OpenLibrary `D0=$00c01e1e`
at `$1ed90`, display base `$12ff4=$0000ab00` at `$1eda6`, then the four
ordered CPU-side custom-chip writes at `$40498..$404aa`. Their exact hashes
and values are recorded in PRESERVATION.md; full sidecars remain in trv2's
external cache. This moves the evidence boundary through graphics setup but
does not establish the hardware effect or any accepted control action. The
single `$2143a/$dff01f` read is `$80`, with bit 5 clear, so it only confirms
the main-stage wait boundary. The runtime path still needs its earlier Exec
results linked to owned state, the callback Exec return, and input.device
lifecycle before SDL input can represent accepted guest input.

### 2026-12-07 Millennium title scan-state readers

The exact English `TITLES.EXE` contains a bounded pointer-navigation routine
at `$096e..$09f9` that reads key state `$1a1c+0x36` and 13 following scan-state
bytes, combines a local `$07d6` flag table, and updates pointer coordinates
`$07c6/$07c8`. Two adjacent wait routines at `$0a93..$0ae1` poll
`$1a1c+0x4c` or mouse-button state. Their source spans and hashes are recorded
in `PRESERVATION.md`; no original caller edge or game-start action is yet
owned by the runtime. Recover that call/dispatch path before modeling the
state changes as gameplay.

### 2026-12-07 Millennium EGA640 aligned mask-copy continuation

The hash-bound `$099a..$09fd` transfer model now accepts the routine's first
and last byte masks and honors each of the four plane bits tested by `$0993`.
Masked writes blend with an already initialized Eon plane byte; if no
preimage exists, the output records the unknown masked write and leaves the
pixel data absent. Source and destination row spans and the optional trailing
masked byte are checked against the exact runtime inputs. Regression coverage
uses the original hash-admitted EGA640 driver and checks masked edges, disabled
planes, and unknown destinations. The real-media EGA driver-profile and DOS
title-runtime tests pass. Subsequent runtime integration completed the
unaligned `$0a5d` row/plane route, restored the EGA registers at `$09ec..$09fc`,
and returned at `$09fd`; the direct-media test checks 92 plane-rows, 455
repeated XCHGs, and all 15 title draw records. The remaining EGA rendering
work is the clipped/alternate-mask cases and reference-frame comparison. The
active playability boundary is the missing title-action/game transition: SDL
scan codes reach Eon's hash-bound local key-state cells, but there is no
evidence that the original IRQ chain consumed them or that a title action was
accepted. The video INT `$91` boundary at `$0127` is a distinct setup path.

### 2026-12-07 Deuteros initializer `$1fb9a` data ownership

The initializer's `$20e6a` call reaches the already profiled `$1fb9a`
dispatcher with D0=`$f9`, then enters `$1fa00`. The initial stage image has a
candidate `$1c674` word `$1235`, but the earlier `$389e2` path can overwrite
that cell from a four-chunk Disk 1 read. Selector 2 yields candidate word
`$6c65` and stream `$230e7`; other nonzero selectors yield `$0800` and stream
`$1cc82`. Hashes and exact source offsets are recorded in `PRESERVATION.md`.
Static media analysis does not establish a selector value. At the selector boundary following four
typed DoIO return/status pairs and the typed `$208c0` local return, the
separately named Eon Trackdisk policy now reads the exact four Disk 1 extents
and stages their contiguous `$5800` bytes into private runtime memory at
`$26cc0`. It revalidates the caller, loader, read-loop, vector-helper and command
interpreter hashes, plus the Eon-seeded IORequest and dispatch-table pointers.
Its checkpoint records the Disk 1 and
payload hashes, request count and byte count while leaving
`original_doio_payload_observed` false. Focused media tests check source-byte
equality and exact media identity. After the actual `$389fa` selector passes
its boundary gate, a nonzero branch copies its selected `$2880` bytes to
`$1c482` under a separate Eon policy. The checkpoint records the actual
selector, selected source and copy hash while leaving original copy payload
unobserved, then resolves the active `$1c674` word and signed-relative target
from the owned destination bytes after checking the active base pointer. For
selectors other than 2, the target `$1cc82` lies inside the copy and its command
bytes come from ADF `+$17080`. When an index-7 click candidate also exists,
the detached Eon branch may copy the stream only after its generation-bound
Trackdisk checkpoint confirms selector >2, the selected source/destination,
active `$1f97c` base, `$0800` word, `$1cc82` target, and 11-byte stream hash.
It admits only first opcode `$20`, maps it through the hash-verified
`$1fa00` interpreter to the unresolved `$1fac2->$1fbe6` call, and stops before
executing that call. The candidate records Eon ownership and leaves
`original_command_bytes_observed` false; it is not an original payload
observation or playable action. Selector 2 targets `$230e7`, outside this copy;
its candidate bytes at ADF `+$1ac65` are beyond the `$14000..$19800` read span
and do not establish that runtime stream. Zero and one selectors retain their
separately modeled retry/exit routes. For the `$20` candidate, the next boundary
requires a typed `$1fbe6` result and evidence-backed effects before any later
command can be admitted. Neither title completion nor a playable action is
established.

### 2026-12-07 Deuteros SDL pointer hit-map integration

SDL mouse motion and button-down now pass the absolute, viewport-mapped
320x200 coordinates through an explicit Eon host-policy write at
`$1ffc8/$1ffce`, then through the hash-locked title hit-map service. This does
not claim those stores came from the original callback. The real-media native
runtime test moves to upper-map slot 0 at `(32,24)`, yielding selector index 1
and identity `$1a`, then clicks upper slot 6 at `(32,64)`, yielding index 7,
identity `$04`, and target `$20cfe`. The click preserves the input callback's
rawmouse state update. The hash-locked zero-`$222be` pre-dispatch prefix applies
under Eon ownership, then a separate Eon memory fork applies only the selected
target's local `$20e18..$20e69` initializer prefix. It stops before
`$20e6a->$1fb9a`; the original `$2238e` indirect JSR is not executed, and the
fork is not merged into canonical runtime memory. This provides a concrete
candidate continuation without proving original click acceptance or game
start. `$1fb9a` still lacks its selector-dependent active table and command
bytes; recover that state before claiming a playable action.

### 2026-12-07 Millennium EGA outer wait/draw loop

The EGA640 runtime now preserves the `$1c20` current-memory-derived outer
CX in an Eon shadow state, completes the hash-bound `$193d..$1940`
`POP CX; LOOP` after each 15-row draw pass, and accepts a fresh increasing Eon
host tick for each remaining function-$0013 wait and draw. It is bounded to
counts 1..32 and stops at `$1c28` before the unresolved `$0d0a` call. Regression
coverage uses the active loaded-memory count (5), verifies five ticks and 75
row checkpoints, and rejects a repeated final tick. This advances the title
display loop only; no input action or gameplay is established.

### 2026-12-07 Millennium Eon game-entry function-$1f return

When `2200AD.EXE` enters through the explicit Eon DOS child-process contract,
the first `$d2c5 -> $0124` request now advances through the exact loaded video
driver's six-byte function-$31 leaf. The path requires the exact English game
startup image, admitted Eon driver residency/vector, and the live driver-local
state byte in runtime memory; it applies the handler's `$0235` EGA640 or
`$024c` MCGA return through the first native-process interrupt boundary. No
original INT `$91` result is claimed. The entry still requires an Eon child
process to be supplied by the title-to-game path, which is not yet wired to
interactive input. The following private call, BIOS palette result, and
gameplay remain unresolved.

### 2026-12-08 Millennium EGA post-input loading draw

The EGA availability poll at `$1c28` now continues through the exact
`$1c54->$1968` call: the hash-bound seven-byte entry loads `AX=5`, calls
`$1931`, and returns to `$196e`. Eon reuses its existing function-$0013
host-tick and 15-row EGA draw services for five additional passes, with a
separate pass identity so runtime memory batches cannot collide with the first
five title passes. Real-media coverage checks 150 total row checkpoints and
the `$196e` boundary. The original code after `$196e`, DOS cleanup, process
handoff, `2200AD.EXE` entry, and gameplay input remain unresolved; this is not
a playable game path.

### 2026-12-08 Deuteros v28 prompt-continuation capture

The fresh, receipt-verified v28 run at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v28-20261208-02/`
reached the visible English and Disk 2 prompts. After “Press Any Key When
Ready,” the view stayed black through the remaining capture window. Its 34
host-input rows and seven Exec-boundary records confirm delivery and the
repeated `$1eda6` read of `$12ff4=$0000ab00`; raw-PC, selector, title-display,
and custom-chip-write sidecars are absent. The run does not show Disk 2
acceptance, a game scene, or an accepted action. Next work remains a native
continuation from the already owned display setup boundary and a separate
main-stage input/action path. Do not infer guest acceptance from host delivery.

### 2026-12-08 Millennium next local title continuation

The EGA loading draw now returns at runtime `$196e` after the exact
`$1968->$1931` five-pass path. The next four instructions are local to the same
hash-admitted English `TITLES.EXE`: file `+$186e`, runtime `$196e..$1975`,
bytes `0e 1f be 84 18 e9 41 ff`, SHA-256
`07622f2d714f7dada4dfeef5e27f3d195c771edd7298b7ae08fb0cf586a51932`.
They set `DS=CS`, load `SI=$1884`, and jump to `$18b7`. The helper at runtime
`$18b7..$18f6` (file `+$17b7`, 64 bytes) is hash-bound to
`5dd6c91b71a610f979519a1e500f906aff34cdc707fabef9688ebb1526e83927` and
draws exactly the 15 source bytes `    LOADING    ` (including spaces)
through the existing `$1712` title glyph path, then reads the 16th byte `'2'`,
stores `$0032` at `CS:$1896`, and returns to `$1c57`.
Its source string is file `+$1784`, 16 bytes, SHA-256
`1db412f70481caefc39f1fd0d330b05cef0638ce34735f44d6ec56e7b2318594`.
The Eon session validates this exact prefix and source-string identity on the
fifth live host retrace tick, records `DS=CS`, `SI=$1884`, and branch target
`$18b7`, then executes the hash-bound glyph helper from that committed boundary.
It draws exactly the 15 source bytes `    LOADING    ` (including spaces)
through the existing `$1712` path, reads the 16th byte `'2'`, stores `$0032`
at `CS:$1896`, and returns to `$1c57`. The real-media test reaches this result
from retrace ticks alone. It stops before INT 9 restore, mouse/DOS cleanup,
EXEC, and gameplay.

The next local caller at `$1c57` invokes `$12c0`, whose exact bytes are file
`+$11c0` and restore the saved INT 9 vector. Its source hash is
`1490ba4264b70dfa31df5941a3fc1e6c832a753160da9fdf5ff2f6870b3a2ff1`.
After this restore, execution reaches `$0916` and INT `$33`; Millennium's DOS
mouse service and the subsequent full cleanup/EXEC path remain unimplemented.
Do not treat the known local bytes as proof that the title input reaches this
continuation in an original run.

Deuteros remains at a different evidence boundary. The detached Eon click
candidate stops before `$1fac2->$1fbe6`; the latest admitted physical-input
capture does not contain selector, raw-PC, late-input/display-write or
custom-chip-write sidecars that link an actual click to an accepted action.
Do not synthesize the missing `$1fbe6` result. The next progress requires a
capture whose ordered input, selector, indirect target, typed call result and
canonical state/display change all agree.

#### Millennium EGA title cleanup continuation (2026-12-08)

The Eon title runner now executes TITLES.EXE's exact `$12c0` INT 9 restore
helper after `$1c57`, under the previously admitted null-prior-vector policy.
It also executes the exact local prefix through `$1c64`, clearing the saved exit
byte and reading the live stack word (`$da00`) directly from loaded memory. The
direct real-media test confirms the IVT restore, cleanup prefix, and continuation
through the Eon mouse policy, jump to `$1a0f`, and timer-vector restore to
`$1a12`, then the six-byte source prefix to the DOS `INT 21h` at `$1a18`. DOS
return and parent EXEC remain open. This does not establish
original IRQ behavior, guest input acceptance, or gameplay.

#### Millennium Eon mouse reset policy (2026-12-08)

The Eon runner now validates the exact loaded `$0916` `AX=0; INT $33; RET`
helper and `$1c54..$1c69` caller, then advances the native title checkpoint to
`$1c67`. It records the Eon two-button logical-mouse reset result
(`AX=$ffff`, `BX=2`). The result is explicitly Eon-owned policy, not an
observed original DOS return or proof of attached hardware/input acceptance.
DOS termination, launcher child status, game EXEC and gameplay remain open.

#### Millennium exit-stub control transfer (2026-12-08)

After the Eon mouse policy returns to `$1c67`, the runner validates the loaded
caller and resolves its signed near-jump displacement to `$1a0f`. It then
executes the hash-bound `$112e` helper under the existing Eon null-prior timer
vector policy, atomically restoring IVT `$70` and returning to `$1a12`. It then
executes the hash-bound register setup through `$1a18` with `AX=$4c00`, stopping
before DOS INT `$21`. DOS termination, parent status, and `2200AD.EXE` launch
remain unimplemented.

### 2026-12-08 Eon hash-bound game COM process

The Eon DOS process manager now takes the exact English `$024c` EXEC request,
allocates a separate 64-KiB segment and two-paragraph environment from the
generation-owned title arena, and loads only the hash-admitted 54,391-byte
`2200AD.EXE` leaf. Its explicit process contract initializes a minimal PSP,
COM entry at `$0100`, and stack `SS:SP=CS:$fffe`. The entry is accepted only
when both arena allocations, the exact executable hash, and the loaded entry
bytes match that Eon contract. The existing native process then validates the
COM prefix and startup bytes and reaches the first private startup return at
`$0129` through the admitted video-driver state.

The real-media EGA test covers the title cleanup, Eon parent process service,
game image load, process-entry contract, function-$0004 startup call, the
Eon-owned 16-request palette adapter, and the hash-bound caller `$d1c3..$d1d0`
through `RET` `$d1d0`. The selector and palette requests are explicit Eon
compatibility effects; no BIOS result is fabricated. This is not historical
DOS allocation evidence and does not establish a playable frame or accepted
gameplay input. Millennium remains open after `$d1d0`; Deuteros remains open
at its title-action boundary.

### 2026-12-08 Millennium game startup palette loop

After the function-$0004 return, the next runtime drive now applies one
bounded Eon adapter pass over the exact `$0466..$047c` loop and `$0456..$0465`
table in the admitted English `2200AD.EXE`. It exposes all 16 ordered
`AX=$1000` palette requests as Eon-owned `(BL,BH)` intents, then runs the exact
caller `$d1c3..$d1d0` against the Eon-owned `CS:$da05=$04` value (the `$02`
branch is not taken) and stops at `RET` `$d1d0`. It does not invent an original BIOS return or claim device/SDL
palette effects. The real-media EGA test checks both boundaries and that
subsequent drives do not replay them. Next recover the caller after `$d1d0`
and connect native game state, rendering and input; neither game is yet
verified playable.

#### 2026-12-08 Millennium post-palette DOS branch boundary

Direct disassembly of the exact admitted English `2200AD.EXE` shows the
post-`$d1d0` callee requesting DOS memory resize (`AH=$4a`, `BX=$1000`), an
oversized allocation (`AH=$48`, `BX=$fa00`), a free (`AH=$49`), and a `$00a6`
paragraph allocation before calling the generic open helper `$d1d1` at
`$d22d`. That helper reaches `INT $21/AH=$3d` at `$d1d4` with `DS=CS` and
`DX=$100d`, pointing to the in-image literal `2200AD4.BIN`. The separate
`SECURITY.HID` literal is at `$2f6a` and belongs to another route. Neither
pointer establishes current-directory resolution.

From the Eon palette-caller return `$d1d0`, the runtime validates the exact
caller/callee hashes and exposes the typed `$d201` request (`AH=$4a`,
`BX=$1000`, `ES=child CS`, AL unknown). A separate Eon-owned arena contract
then models its resize/allocation sequence through the `$d1d4`
`2200AD4.BIN` open request. A follow-on Eon-only operation uses that exact
English leaf to run the hash-locked source size probe, allocates a rounded
`$030d`-paragraph Eon buffer at the source's `CS:$0116` store, and stops at the
next `AH=$48,BX=$00c0` request at `$d23e`. It does not copy the file payload
into guest memory or claim historical DOS results. The Eon route records its
own deterministic AX/DX and zero-branch decision. The separate `SECURITY.HID`
route and nonzero-DX mouse path remain unimplemented. Do not generate
`SECURITY.HID` or select a branch from COM-entry `DX=CS`. Neither Millennium
nor Deuteros is verified playable.

#### Millennium Eon continuation after `$d23e` (2026-12-08)

The Eon-owned continuation probes the exact `2200GX.EXE` leaf size and
allocates the encoded finite-arena blocks in source order. It reaches the
zero-DX selector only with the already-owned `$da05` value, currently `$04`,
and stops at the typed `$054d` open request for `EG6TXT.BIN` (`AX=$3d02`,
`DS=CS`, `DX=$1149`). A bounded Eon step then admits the exact hash-matched
2,040-byte English file and copies it into the allocated 3,072-byte guest
buffer. It stops before the source close-helper call `$1194->$0596`; Eon does
not claim DOS open/read results or modify the source. The next Eon-only
continuation assigns an owned virtual handle in `CS:$da00`, closes it under
Eon's success policy, and follows the source's clear-carry path to `$4259`.
This does not claim an observed DOS close result or DOS equivalence. The
runtime now follows the source-bound INT `$93` vector setup at `$4259..$4277`.
It installs offset zero of the admitted `EG6TXT.BIN` allocation in INT `$93`
IVT cells `0000:$024c/$024e`, then stops at caller return `$11a3`. The previous DOS
vector remains unknown and is not written into the game's saved-vector cells.
This is Eon-owned policy, not an observed DOS result or evidence that INT `$93`
ran. From the `$11a3` return, the runtime reads the initialized PSP byte at
`$82`, applies the exact `$d2f8..$d305` subtraction/store prefix, and advances
the selector-`$04` path to the first INT `$95` at `$cf98`. The new request
profile hash-binds `$d07a..$d09b`, the `$cf8f` wrapper, and the `$cf9f`
argument builder. It exposes `AX=0`, `BX=1`, `CX=7`, and the four typed stack
words without interpreting them. INT `$95`'s vector target and return are
unknown; no handler is invoked. The following `$d30d/AH=$48/BX=$fa00` remains
conditional; `AL` is unknown and the DOS call is unexecuted. No GX or AD4
payload is copied; subsequent game entry and gameplay remain unresolved.
`$2f6a` SECURITY.HID belongs to a distinct alternate loader entry. The later
DOS boundary remains `$d30d` and is not reached.

#### Deuteros v30 SendIO return recorder prepared (2026-12-08)

A clean FS-UAE v30 observer is hash-pinned for schema 40. It keeps the v29
four-write sequence and adds only pre-instruction snapshots at the exact
`SendIO` call `$1f04e` and its return address `$1f052`, recording D0/SR without
interpreting them. Focused runner/verifier tests cover the ordered pair,
required display-base read and complete chip-write sequence; old v29 receipts
remain valid. A valid v30 capture is still missing. After a successful visible
manual run, use the exact returned D0/SR only as observations at the existing
native boundary. Both games remain unverified for playability.

A visible v30 attempt was made at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v30-20261208-03/`.
Final validation rejected it for missing the required `$1eda6` display-base
read. It has no schema-40 receipt, Exec-boundary sidecar, or complete
custom-chip-write sidecar; host delivery and one VBL wait are not gameplay
evidence. The next Deuteros step still needs a finished, valid receipt and an
input-linked accepted title action before the native main-stage route can be
advanced.

#### Millennium startup sound handler still required (2026-12-08)

Direct-media build and CTest were run with both `EON_REAL_DATA_DIR` and
`EON_DIRECT_DATA_DIR` pointing at `~/.projecteon`. Seven focused real-media
startup tests passed, including the Millennium title runtime, direct COM
entry, and CLI direct-directory start. The full 36-test suite passed 34
tests; `native-data-detection` still aborts on its
`verified_occurrences >= 6` assertion, and `cli-real-platform-starts` cannot
run because the canonical English Millennium Amiga and Atari ST corpora are
not present locally. The direct DOS tests pass and still stop before game
play.

Static inspection of the exact English SIBM leaf is now recorded in
`docs/PRESERVATION.md`. It confirms `$cf98`'s `AX=0` dispatches to function
zero `$04a8`, whose first-call path returns zero after clearing PC-speaker
port `$61` and requesting DOS INT `$08` get/set-vector calls. This does not
prove DOS success, IRQ delivery, audio, or the original caller frame. The
next Millennium step is a typed, evidence-bound native timer/audio service
and caller continuation; do not make a generic INT `$95` success return.

For Deuteros, do not advance the detached title-command candidate beyond
`$1fac2->$1fbe6` until its typed result/effects are evidenced, and do not
call the title playable based on hit-test or host-input delivery. The schema-40
SendIO call/return observation has now been captured and verified; the
accepted, input-linked title action and a frame/state change remain
outstanding.

A second 300-second realtime, visible manual-input attempt at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v30-20261208-04/`
also failed the required `$1eda6` read. It recorded 22 host-delivery rows,
one VBL read of `$dff01f=$80` at `$2143a`, and an FS-UAE illegal-instruction
log at `$fc0564`; it produced no admitted receipt, Exec return, or complete
custom-chip sequence. Do not treat this as new title-action or SendIO evidence.
The earlier v28/v29 captures and the new valid v30 receipt establish the path
through `$1eda6`, all four startup custom-chip writes, and the ordered
`$1f04e/$1f052` SendIO call/return. D0/SR snapshots remain uninterpreted. The
native custom-chip boundary exposes caller continuation `$404b6` and next
call `$404b6->$206d4`; use it only after supplying the observed callback Exec
return. The next capture must link a delivered input ordinal to callback
entry `$1f056`, resulting callback/selector writes, and the action target.
Then capture display buffer/latch/palette state and a VBL sample with bit 5
set before claiming a rendered frame. Both games remain unverified playable.

The current native callback-boundary regression now uses the captured schema-40
values `D0=0`, `SR=$0018` and preserves them as uninterpreted registers. The
focused `deuteros-amiga-native-exec-compatibility` CTest passes. Python
preservation tests pass 551 tests (6 skipped), repository artifact verification
passes, `gitleaks detect` reports no leaks, and `git diff --check` passes. The
broad `native-data-detection` CTest still aborts earlier at
`verified_occurrences >= 6` (native_tests.cpp:4279), before the monolithic
native test reaches this callback regression.

The earlier v30 attempt regressed before `$1eda6`. Preserve it as negative
evidence; the later valid v30 capture above restores the display path and
records SendIO. Use that receipt only for its instruction and write
observations, not for input acceptance.

#### Millennium SIBM timer path (2026-12-08)

Read-only inspection of the exact user-supplied `SIBM.DRV` resolved the
215-byte INT `$08` handler installed by its function-zero setup. The timer
path consumes state at `$00b0..$00d7`, follows stream pointer `$00bb`, and
dispatches eight event kinds through the hash-bound table at `$00a0`; it also
maintains a countdown and chains or acknowledges the prior timer interrupt.
Offsets and hashes are preserved in `docs/PRESERVATION.md`; no disassembly or
driver bytes are tracked.

This changes the Millennium next step: do not add a bare “function zero
succeeded” return at `$cf98`. The new static caller trace binds the first
request and the subsequent function-C/function-B argument sequence; implement
those hash-bound Eon services against the exact loaded SIBM image, existing
paragraph arena, and admitted VOC leaves. The runtime allocation results and
stream state must come from those services. The original INT `$08` prior
vector and timer cadence remain unknown and require an explicit Eon-owned
policy before advancing the handler. Keep source facts, Eon host policy, and
unobserved DOS results distinct. Deuteros independently still needs the v30
callback trace connecting a visible input row to `$1f056`, a resulting
selector/state write, and a captured frame before either title can be called
playable.

#### Deuteros display trace artifact gate (2026-12-08)

The v4 title-display fixture is grammar-only and contains no captured
bitplane, palette, or RGBA artifacts. The coordinator previously exposed
runtime planar patch/surface snapshots after admitting this fixture, while
stamping the reference capture hashes onto those runtime pixels. Those
presentation accessors now require the artifact-bearing v5 adapter and its
seven validated artifacts. The native regression keeps the v4 control-flow
checkpoint but asserts that it cannot produce pixel output. A rebuilt
`eon-native-tests` target passes; the broad `native-data-detection` test
reaches a later `Unsupported Millennium DOS video-driver dispatch targets`
exception after this regression, so the complete native test remains
unverified. Neither game is thereby playable.

#### Millennium PC speaker synthesis foundation (2026-12-08)

An isolated native PIT channel-2 speaker model now accepts the SIBM-used
channel-2 lobyte/hibyte mode-3 command (`$43=$b6`), divisor writes to `$42`, and
the speaker gate at `$61`. It renders deterministic 48 kHz mono samples and
rejects unrelated PIT commands/channels. Its dedicated CTest covers mute,
tone generation, command rejection, and invalid sample rates. Runtime exposes
generation-bound SIBM port writes only at the hash-verified reset/PIT/speaker
OUT addresses and SDL now queues its stereo sample output. The native process
still stops at INT `$95`; no SIBM return, DOS vector result, IRQ delivery, or
playable state is claimed. A new exact caller trace now proves the sequence
after the first request: SIBM function `$0c` allocates its four buffers, then
function `$0b` loads all 14 hash-admitted `SFX1.VOC`–`SFXE.VOC` leaves through
the driver's DOS open/read/close helper. See the new preservation entry for
the bounded caller and driver hashes. The next runtime step is to implement
the hash-bound function-zero policy, function-C allocations, and function-B
VOC transfers with explicit Eon provenance; then decode the recovered event
stream and drive only its supported timer/audio semantics. Original DOS
allocation/vector outcomes and playback cadence remain unknown.

#### Millennium SIBM startup and voice loading

The English DOS PC Speaker path now applies the source-bound first-call
initialization and four function-C allocations using the Eon paragraph arena.
It then loads the fourteen admitted VOC leaves into the driver's header,
block and sample tables, using the driver's allocation formula. The native
process stops at the caller's return at `$d0c6`. The direct-media runtime
regression exercises this path and checks the loaded table and sample bytes.
The caller now advances through its oversized memory request under an explicit
Eon allocation policy and the local video setup at `$6bf2`. It reloads the
admitted static data and GX leaves at `$d332` and `$d335` into their owned
destinations. The direct-media regression compares the complete loaded bytes
against the respective source hashes. The local wrapper call at `$d340`
then stops at INT `$91` at `$0129`, with no private-service return supplied.
Original DOS allocation results, private-service behavior, timer delivery and
playback remain unknown. Other sound driver paths still need their own
continuations.

The next Eon-only dispatch resolves the post-GX `AX=$22` request through
the selected, installed video driver and checks the loaded dispatcher, table
slot, handler and caller record. EGA reaches the helper call at driver
`$119c` and MCGA at `$10bc`. The helper now reads the owned driver limit
and address table, stopping at the caller's carry branch. The direct-media
test covers both driver profiles and both helper outcomes. The successful
lookup now clears the bounded display before the caller selector and GX record
writes. The tested EGA startup selects `$0e` from game mode `$00`. Eon then
initializes the game vectors and owned buffer. The explicit absent-cassette
policy advances the two BIOS requests. The local calls at `$d379` and
`$d37c` now initialize the bounded state and copy its selected record. The
call at `$d37f` installs the Eon-owned timer vector. The keyboard hook at
`$d382` and the read-only GX directory load at `$d385` now follow. The
startup selector is synchronized with segmented memory. Continue at the
mode check at `$10d3`. No original interrupt result or timer delivery is claimed.

The English DOS EGA path now reaches the first GX record's aligned planar
copy and publishes its 7,920 owned writes. Continue from driver `$09fd` through
the caller return and subsequent game logic. The first copied record alone
does not establish a playable game. Unaligned and other driver paths need
separate evidence.

The bounded EGA return now compares the caller's owned state and reaches
`$d52c` on the first tested record. An unowned comparison word is initialized
from the admitted image under Eon policy. Continue with the changed-state
dispatch. Deuteros SDL outer input now takes its next sequence from the native
session checkpoint, which prevents startup transitions from making subsequent
host input appear stale.

Deuteros native frame presentation now proceeds independently of the opening
texture. SDL retries opening texture creation and upload when needed, and
selects the main-stage frame ahead of the earlier title and bootstrap frames.
This fixes presentation availability without supplying missing game state.
The fade loop now consumes fresh Eon VBL pulses and drives its two RGB4
calls through the native palette service. Verify the complete interactive
route with original media as further game transitions become available.
The Millennium EGA path now prepares the call at `$6184` to `$613c` after the
two bounded video returns. Both games still lack verified
end-to-end playable paths.

The Millennium table helper now advances its first record to the drawing
call at `$6167`. Continue with the drawing routine and remaining table
iterations. Deuteros SDL now samples its primary input instruction and
the native outer counter waits on the owned VBL value.

The first Millennium drawing prefix now stages its descriptor and computes
the coordinate displacement through `$3fc0`. The nine-entry loop and
wrapper return now reach the caller at `$d3ab`. Continue the next local call.

The first sequence command now loads and decodes GX entry 2 and prepares
the video call at `$5b82`. The EGA bridge and copy now support its dimensions
and position. The unchanged return resumes at `$7985`. Continue the next
stream stage and its service calls. The next stream now reaches `$05f7`
through the owned `$0666` helper prefix. Continue the bounded helper
against its selected table data.

The Millennium status panel reaches its input poll through the four geometry
calls. SDL supplies logical mouse coordinates and buttons to the native poll.
The cursor can move through the owned EGA save-and-restore path, and the map
input accepts the primary mouse button. The first-function caller now reaches
its second input poll. The nonzero selector now draws the verified aligned
EGA decoration and resumes the panel command stream. The hidden-cursor
status action waits for keyboard or mouse release, then returns through
`$76ef` to the verified update at `$d3d8`. Continue other selector geometries.
Both games still need verified interactive gameplay.

The Millennium map scan now also follows the two supplementary rectangle
tables in original priority order. Deuteros reuses its owned graphics-library
capability on main-image reentry after verifying the library name and token.
The reentry driver also continues the validated FindTask, AddPort and
trackdisk calls and the initial CIA input prefix. This remains an Eon
service policy and has no original operating-system return provenance.

The first Millennium status-panel index call now admits its verified
single-call state. The previous guard required both an empty and nonempty
remaining count, preventing the panel from reaching its drawing index.
The regression checks the accepted index and rejects detached variants.

The Millennium map route now handles the second mouse button when
`$da3a` and `$da30` are clear. The branch at `$7625` stores zero at
`$da1f`, stores `$12cc` at `$da20` and selects `$7f75`. The latter
span `[$7f75,$7f98)` has SHA-256
`ba3ef66e680eba71187d295a9a43a6922f38b0eb314995917453c0be50b1ba87`.
The native prefix clears the two state bytes and stops at the sound
call. Controlled tests cover simultaneous mouse buttons and the writes.
The right-button continuation now follows the sound request, cursor hide,
mouse bounds and the `$75f3` stream back to `$7728`. Both selector
branches and the clear-selector geometry calls at `$7e29` and `$7e3e`
now have native continuations.

The map tests the left button before the right button. An already hidden
cursor now returns from the hide call without writing EGA memory or ports.
Deuteros accepts both verified title profiles on disk reentry.

Unmapped Millennium keyboard events still reach the game IRQ and no longer
insert a blocking sentinel into the DOS console queue. Extended console
keys are enqueued atomically within the queue limit. Modified console
commands remain unmodeled.

The host drains up to the requested number of Millennium drawing steps
within a short frame budget. It yields at input, device and process
boundaries, and stops when the drawing position no longer advances.

The EGA overlay now ignores valid off-screen plane bytes when composing
the visible page. Invalid plane addresses still reject the checkpoint.

The MCGA status path validates the owned mode-1 branch at `$540f` and
computes the linear destination as Y times 320 plus X. The `$549f`
branch draws seven pixels per row from the owned glyph bytes. It leaves
the EGA pixel-shift byte untouched. Sound-enabled setup uses the MCGA
function-$13 retrace path with an owned zero callback flag and a virtual
clear/set retrace pair. Nonzero callback state remains a boundary.

The MCGA sprite calls at `$6b0f` and `$5d7f` use the owned
`$6a62` descriptor and the MCGA function-$06 setup. Their distinct
return addresses are retained through the copy before the sprite loop
resumes. Unsupported clipping and callback routes remain boundaries.

The MCGA startup caller can enter the first table setup after the owned
interrupt return. At `$6178` the helper sets DS, SI, BX and CX, and
`$613d` overwrites AX with LODSW before use. The incoming AX remains
unknown in this path. The table prefix derives its drawing value from
owned memory. This does not establish a playable map.
