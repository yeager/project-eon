# Gameplay verification

These are observable, non-combat milestones for the native implementations.
The manuals describe player-facing behavior. They do not establish binary
layouts, timing, numeric rules, or equivalence between releases. Each milestone
still needs a release-specific source path and tests under the preservation
gates in [PARITY.md](PARITY.md).

## Millennium 2.2

The [English instructions](https://m.emuparadise.me/GameBase%20Amiga/Extras/Instructions/M/Millennium%202.2.txt)
describe mouse navigation from the base view to departments, with navigation
back to the base and separate controls for advancing time.

1. Start the selected release and reach its base view.
2. Hover a department and enter it with the left mouse button.
3. Return to the base with the documented right-button action.
4. Open resources and inspect the displayed stock and output.
5. Select an available research project, then inspect production availability
   after a source-verified time advance.
6. Exercise the file-access screen with Eon-owned saves in a separate location
   only once the serialization and loading contract is recovered.

The DOS map and selected panels have partial native coverage. The real-media
tests exercise the energy, planet, resource and Research panels through their
return to the map. The Research progress scenario selects a project and
delivers explicit host interrupts at the hour wait. This does not establish
original interrupt cadence, a complete production cycle, or save/load.

The DOS file panel also has a bounded missing-slot error and reentry path.
The live tests exercise unavailable slots and a fresh input after the error.
The EGA slot roundtrip checks saving and loading Eon-owned slot files.
Loaded-state tests also advance Research through an hour and through
completion, including its bulletin and return to the map. Complete
simulation and compatibility with every original save remain unverified.

The English DOS F7 control log has a live open-and-return test. F2 returns
after release when the initial state contains only one colony. The separate
F2 list tests cover populated owned records, but a normal new-game route to
that state still needs verification.

The live F3 test opens an empty command queue and returns to the map after
button release. Separate owned-state tests check the nonempty panel,
compaction of active pool entries and the bounded list renderer. The native
input path admits hover, selection and screen restoration. The bounded
preview supports localized tokens already admitted by the game text catalog.
Selection sound admits the direct return and the EGA retrace with an
inactive SIBM slot. Active sound, other video modes and a populated
campaign queue test remain pending.

The separate MCGA file-panel test uses host hover and click input to
reach the retrace and sound services, save the screen, draw the
outer and inner rectangles and render the four slot rows through $ca37.
File-panel selection and screen restoration remain unverified in MCGA.

The DOS command-list hit and colony record initialization now have
source-bound tests against the English archive. The record test supplies an
owned command, so reaching that command from a new game remains a separate
verification step.

The live kind-zero test verifies suspension and an unchanged object count.
It does not create a colony ship. Reaching a populated command queue from
a new game still requires verification through the completion path.

The live DOS F10 test now follows the calendar and resource-status return
back to map input, then clicks a source-selected map context. This verifies
continued input after the clock update. It does not establish a complete
campaign or persistent resource simulation.
The extended live test continues from that context through Moon Base,
Research selection, F9 completion and the occupied Production warning.
Live allocation and full colony establishment remain unverified.

## Deuteros

The Atari ST SDL host maps mouse and primary touch input through the same
960×720 presentation rectangle. It preserves short button transitions
across drive frames and releases held buttons on focus loss. The viewport
test checks the first, middle and last game coordinates and rejects points
outside the screen. Source-bound runtime admission still determines which
positions can be acted on.

The Atari language menu also accepts a click or touch on its source label
rows. The host maps each row to the corresponding source number key.
Clicking the disk prompt explicitly selects the verified second disk and
delivers the source confirmation key. The viewport test covers row and
prompt boundaries.

The Atari foreground console accepts up to 32 queued host key bytes and
delivers them in order at the source polling boundary. This preserves rapid
pause/resume input between host frames. The original-media runtime test
checks ordering and rejection at the queue limit.

The SDL host supplies the current pointer position once when the Amiga
title-stage input handler becomes available. This covers a pointer already
inside the game viewport before the handler starts. The host retries until
the handler accepts the observation and resets synchronization on focus
loss. Ordered button events remain independent. The focused host input
test covers retry, reset and duplicate suppression.

The [manual transcription](https://github.com/DeuterosX/DeuterosX/wiki/Deuteros:Manual)
describes transferring recruits into training, advancing time, assigning
trained teams, selecting research and producing resource equipment.

1. Start the selected release and reach the Earth City control view.
2. Open training, transfer recruits and advance time.
3. Confirm the resulting team assignment and open research.
4. Select an available project and observe its progress after a verified
   time advance.
5. Open production, select an available item and observe its completion.
6. Open resources and verify the resulting stock or installation change.

The Amiga title route and Earth City initialization have partial native
coverage. The Earth City test checks the selected action, planar copy,
palette and descriptor transitions against owned state. News Bulletins and
Training have source-bound entry paths. Training admits a real button release,
subsequent selector motion, and source-bound resource adjustments with
redraws. A focused test holds the host button across title VBL pulses and
checks that release stops repetition. Research accepts a live click, decodes four
bounded image streams and copies an owned offscreen rectangle. Its status
bars and selected-record rectangle have bounded continuations. Production
accepts a source-bound hover and entry, renders its bounded views and advances
the verified zero-status layout and empty-label path. The live empty-status
route returns to Earth City and reopens Time after 64 host VBL pulses.
Training also admits
the sixth control through its palette and return path.
The live interrupted Production test also reopens the Earth City bay panel
and reselects the paused second team. It verifies the vacant-bay redraw,
returns through Time and Production, and observes completion of the saved
order. The extended live test starts another order, checks all 16 resource
deductions and observes its completion. Other planet and team states remain
unverified.
The continuous live test also checks that completing Hydrogen raises the fuel
count from 14 to 15 and advances the resource-production phase on the next
Time turn. An active extraction site is not established by this test.
The post-status timer now has bounded owned-state paths for ordinary expiry,
non-type-eight mapped ships and two-stream display. Live coverage of these
particular timer branches remains outstanding.
The second Training control pair has a separate live test. Its input
changes the second queue, and Time/VBL allocates the selected team
without changing the Research team.
The host test now transfers that team to an available Production bay,
checks the redraw and release, and returns to Time. The first team's
name and skill label are localized. Other team and full-bay paths
remain unverified.

The continuous English Amiga test starts from Earth City, enters Training,
advances Time with host VBL ticks, then enters Research and selects two grid
cells. It checks the resulting descriptor services and clock-status delivery.
It does not establish a completed research project or production cycle.
An additional live session reaches completed Research, visits Production,
and reopens Research with the retained team status and a fresh grid input.
The separate Production-to-Time session checks the next host VBL.
The recruitment route advances separate Time selections until the first team
is assigned. The bounded Research path handles the observed Jackson team,
zero progress and the verified completed project. Other team states remain
unverified.
Research now follows the zero-selection return through the bounded None
label renderer. For a selected record it prepares the source-bound status
marker controls. Other input and marker glyph paths remain boundaries.
The selected View presents only owned bitplane pixels with its corresponding palette.
The Atari bootstrap has partial native coverage. Recruit transfers, time
advancement, research selection, production and resource changes still require
verified state, input and rendering.

The Atari original-media host test also follows the reloaded map generator
through its first text and foreground services. Stationary foreground
passes and the uppercase C console wait are bounded and checked against
68000 source execution. SDL keyboard input reaches this path. The
host also accepts bounded map-area mouse movement and publishes the
source-derived cursor and prelude pixels. The bounded left-button state
and inactive sidebar paths have source checks. Active sidebar actions,
right-button handling, the animated continuation and complete foreground
image remain unverified.

The Atari right-button path reaches a 7000-step source-clock animation.
Its slot, raster and palette-event sequence is checked against an independent
68000 trace. Both buttons reach the exit dispatch. The live runtime advances
the source sound control and fade, restores the virtual input vector and
reloads the intro and reaches the source-bound language menu. PSG audio
synthesis remains unverified. The host delivers one virtual VBL per frame,
with four 200 Hz clock units per VBL.
The selection-zero left path separately restores the virtual input vector and
uses loader selector 5. The live path stops at the copy from `$57a00` to
`$b006` until the runtime owns that RAM. The bounded reload is tested
separately with distinct workspace bytes. The source's last drawing call
writes only stack and memory overwritten by that reload.
The right path now reaches the reloaded language menu. A host test
selects a language, explicitly selects Disk 2 and presses Return after
release. Under the Eon 1 MiB RAM policy it stops at `$171a2`.
The original machine's RAM configuration and subsequent execution remain
unverified.

Millennium's live resource toggle can return from OFF to the map.
The initial ON choice can display the source-bound energy warning and
return to the resource panel after input. This test does not establish
resource production over a complete campaign.

Millennium DOS has bounded target selection, EGA screen save and restore,
and command-home order transitions. The tests exercise these with
original media and owned state fixtures. A complete live colonization
and return to the map remain unverified.
The colony allocation test now carries its actual bulletin queue into
the F5 record plan and EGA glyph renderer. It checks 26 drawing steps
and visible pixels with a controlled video fixture. SDL F5 input and
the full panel layout remain unverified on this route.

The completed Research list admits the first kind-zero project.
An original-media fixture follows its second completion event through
the type-one template, available-slot allocation and object copy to
$89f0. The bounded return follows the sound queue and status dispatch
to $b2b4. The complete live input route and subsequent simulation
remain unverified.
The inventory fixture follows a second completed-project selection
and a map click on the first newly produced probe. The click selects
the probe for inspection. The base-view prefix and recycle confirmation
also have source-bound tests, including cancellation and resource
refunds. The icon and slot drawing services use explicit test receipts.
The live SDL map test reaches the first slot's $068a text service
through the base icon, sound and changed EGA return. The complete
inventory view and live recycle route remain unverified.

On Amiga, the owned clock and time-button paths have separate evidence.
The first button call can process an already pending turn. A held button
can process subsequent pending turns through the verified Training and
Research maintenance paths. Idle clock progression alone does not establish
simulation progress. Full production and persistent saves remain unverified.
The live button test holds input until the next status scan advances and
checks the release. Separate source-bound tests cover ship-status dispatch
and the active title VBL drawing paths. The original turn's full return
remains unverified.
The post-status queue also follows the bounded group-counter update
after an ordinary nonempty mapping. The $36078 continuation clears the
group-word bit on the unmarked path and stops at $3609c. The separate
service at $35c5c remains unverified.
The following bounded record-status update ends before $360d0.
The subsequent record dispatch follows the local flag and mode
branches to their next service boundaries or to $36130.
The zero-mode continuation can clear the mapping and prepare command
seven. Active word checks remain separate service boundaries.
The command-seven path now includes the shared display preparation
and stops before $36186. The Research and third Training paths use
the same corrected display-buffer layout.
The queue resumes after the cleared record without revisiting earlier
entries. Other service paths and the remainder of the turn remain open.
The bounded Production status display includes progress values 1–3 and a
source-bound first status word. Countdown expiry clears the verified turn
buffer and reaches a separate graphics service. These checkpoints do not
establish a complete campaign.

## Evidence and testing

The Atari sidebar modal preserves ordered host button edges between its
release and next-press polls. The live host test supplies both edges before
one tick and verifies the two separate source boundaries. The bounded queue
is an Eon input policy and does not change original media.

The Millennium MCGA Colony return checks the mutable dispatch entry against
the selected branch. A dedicated original-media test covers the empty return
and rejects a detached entry. The dispatch table is excluded from immutable
code comparisons.

For each transition, record the release hash, source offsets, caller path,
known state before and after, and any unknown values. Test rejected input and
re-entry as well as the successful path. Keep original media read-only and
exclude original-derived listings and report bodies from Git.
