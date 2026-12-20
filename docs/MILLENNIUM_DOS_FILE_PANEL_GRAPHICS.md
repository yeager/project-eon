# Millennium English DOS file-panel graphics service

At $741d the file-panel handler clears AX and calls $d0c9.
The $d0c9 path stores AX at CS:$d0c7 when AL is zero. It reads
CS:$0121 and returns immediately when that byte is nonzero.
Otherwise it requests AX=$13 through $0124 and INT $91 at $0129.
After that return it restores the caller's AX, sets DS and ES to CS,
and calls $cfd4 for AX=$0000. That wrapper requests function $10
through INT $95 at $cf98. The wrappers restore the caller's AX,
BX and CX before returning to $7422.

The isolated projection checks the exact English executable and
live code. It models the selector store and reports each pending
interrupt. The caller must establish each interrupt's actual return
before resuming. No video or sound service is executed by the helper.
The focused fixture checks the disabled path, both pending calls,
return ordering and rejection of a mismatched return.

The live map callback at $741f now uses the same projection. On the
admitted EGA640 path the runtime validates function $13 through the
existing virtual retrace service, then validates the separate SIBM
function $10 entry through the existing status sound service. The
SIBM table entry at driver offset `$40` points to `$0b33`, which
returns AX=0 without inspecting a voice slot. The service validates
that entry even when a voice is active. The separate function `$0e`
can require completed sample playback. The caller-specific continuation
is $7422. This integration does not execute
the subsequent $4d2c or $c980 calls, activate the panel, or read or write
save files. An unavailable driver, mismatched live code, or unowned
selector leaves the checkpoint at the pending boundary.

The earlier dispatcher call at `$76e5` is separate from the
`$741f` graphics request. With the owned `$0120=1` policy,
`$d104` calls `$d0c9` with AX=1, which selects `$cfc7` and
function `$0e` at INT $95. The SIBM handler at `$0acf` indexes
its voice slot with the high byte of the request. This path uses
slot 1, whose admitted Eon playback must finish before the
`$76e8` callback return. The active-slot test covers that return
separately from the function-`$10` no-op.

The isolated setup projection covers the next instructions after $7422.
The three-byte MOV loads AX=$22, and $7425 calls $4d2c. Only an explicit
return from that call to $7428 admits the following $c980 call. The AX
reported for $c980 is the supplied return value, since no immediate is
loaded at $7428. The projection checks the live code against the pinned
English executable and performs no screen, mouse or file effects.
The existing EGA screen-save helpers do not yet admit this caller's
AX=$22; completing $4d2c and $c980 remains a separate integration boundary.

The separate file-panel EGA adapter now admits $7425 with AX=$22 and
the exact $4d2c/$0bd7/$4b70 prefix. It requires the same owned mode,
aperture, non-overlapping conventional buffer and live code checks as
the other screen-save paths. It projects four planes of $2f80 bytes from
$0b40 into the buffer at $010c:$010a and stops at $4d33. The caller must
commit the graphics-controller read-map changes and service the remainder
of $4d2c before reporting the return to $7428. No runtime integration or
file access is implied by this projection.

The live EGA640 path now applies the file-panel screen-save projection and
the virtual VGA read-map transitions together. It stops at $4d33 with the
saved buffer owned. The remainder of $4d2c and the $c980 call are still
pending. No save file is accessed by this step.

The isolated $4d33 continuation checks row $22 at $4b1a. Its six words
are $26, $08, $44, $130, $0f and $01. After the jump to $4d3a,
$4d44..$4d50 selects that row and calls $06cf with AX=$0f.
The next boundary is $4d53. The flag in the final word selects $4e4f
after the colour call. Mouse limits and subsequent rectangle rendering
require their own service before the complete $4d2c return to $7428.

The isolated geometry projection after the $06cf colour service checks
the owned colour byte and row. It records the two $4e4f mouse requests,
AX=$08 with CX=$26 and DX=$64, then AX=$07 with CX=$10 and DX=$268.
The host must service both requests in order before resuming at $4d5f
and entering $4e17. No rectangle pixels or complete return are inferred.

The separate $4e17 EGA projection now covers the aligned $0c/$07 passes
after the two mouse limits. Row $22 produces $4d20..$4d26 values
$22, $04, $4c and $138. The final fill covers planar byte columns 1..78
and scanlines 34..109. The adapter reports 473 graphics-controller
writes for the host to commit and returns to $7428 only after the
complete modeled drawing. It does not execute $c980.

The isolated $7428/$c980 initializer now checks the call and establishes
DS=ES=CS before $c989 calls $4d36 with AX=$23. After the complete
$4d36 return, $c98f calls it again with AX=$27. The next return leads
to $c995 → $0666 with AX=$12e. The $c9a4 → $0666 argument is $184
or $185 according to the owned byte at $0121. Each call requires
explicit completion by its service. These are screen initialization
calls, and no file read or save restore is implied.

After the $c9a9 colour return, the bounded scan prefix passes the first
13-byte filename at $c60c to $053a from $c9bb. The source initializes
four iterations and advances the filename by 13 bytes. The open wrapper
stores returned AX at $da00 even on carry. A clear carry reaches $c9c9
→ $0574 with destination $c56c and length $1a. A set carry reaches
$c9d9 with CX zero. The scan helper requests DOS service only and does
not perform I/O, interpret a header, or restore a save.

The live $c989/$c98f path now services the two unflagged EGA rows $23
and $27, with 48 scanlines and 305 graphics-controller writes per row.
It stops at $c995 → $0666. The indexed text calls $12e and $184/$185
still need admitted localized text and the full text renderer before
the live scan can request a DOS open.

The isolated first-slot adapter accepts only the English game SHA-256
`427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`
and the supplied save SHA-256
`a9b3d77534d3d575012f9553bfed9520edf92a83af408c977e7f0fd226a470e7`.
Runtime addresses map to COM file offsets by subtracting `$100`. At
`$c9bb` the `$053a` wrapper requests DOS open with AL=$02 and saves AX
at `$da00`. The adapter supplies a scoped, Eon-owned read-only virtual
handle for the authenticated first filename at `$c60c`, then models the
`$c9c9` read through `$0574` and `$c9cc` close through `$0596`.
Exactly 26 bytes are read into `$c56c`. No OS handle or write occurs.
The next boundary is `$c9d5` with SI=$c582. Its LODSW and the later
STOSW at `$c9e1` require clear DF for the forward projection. The
separate continuation requires explicit clear-DF evidence and stores
the two words at `$c642..$c645`, then requests slot 2 at `$c9bb` with
DX=$c619 and CX=3. The title's CLD does not establish the child game's
live flags. The other three filenames and any writable save service
remain host boundaries. This is a header scan, not a game-state restore.

The live file-panel path applies the authenticated first-slot read and close
and reaches `$c9d5` before the direction-dependent string operations.

The Eon forward-string policy now resumes this specific checkpoint. It
normalizes the two LODSW operations at `$c9d5/$c9d8` and the STOSW at
`$c9e1` to forward order for the contiguous two-word table at `$c642`.
The subsequent `$c9ea` scan begins at that table. The original live DF
is unknown and no general CPU flag state is claimed. Admission checks the
owned code, authenticated header, segment and Eon checkpoint before
updating the table and returning to slot 2 at `$c9bb`. The second filename
remains an unresolved DOS-open boundary. The focused test covers rejection
without mutation and agreement with the separate forward projection.

An isolated reference-release slot policy covers slots 2–4 using the
hash-bound English direct-media manifest `d938cd6a611a83897a745b257a371613b73a7dddffb2d336ec2167a192803783`.
It contains `2200SAVE.I` and no matching `.II`, `.III` or `.IV` members.
Within this Eon-only namespace, `$053a` returns DOS error 2 with carry for
those three requests. The `$c9be/$c9c1` branch sets CX to zero, and the
same forward-string policy stores the error word after it at each four-byte
table entry. `$c9e8` is reached with the four entries populated. This policy
does not search host directories or assert that files are absent on an
original DOS installation. The isolated test checks rejection, atomicity and
the resulting table. The `$c9e8` rendering loop remains unimplemented here.

The English bank `2200AD4.BIN` pointer `$189` targets file offset `$2b3f`.
Its 15-byte stream, including the initial `$10/$00` control and terminator,
has SHA-256 `675efc18d6cd8c33f77f8ce299b22e0aaca3ce0852fb766a8c3b2b923a3a88b0`.
The visible range at `$2b41` has the key `millennium.dos.file-panel.invalid-file`.
Pointer `$1a7` targets `$302b`, whose four-byte terminated stream has SHA-256
`43cfcc1e87612867998eeae0ff9e56d442adabff4a688572462ae71fa448077d`.
Its three-byte visible range uses `millennium.dos.file-panel.may`. The
localization mapping does not alter either source stream.

The heading stream at bank offset `$1594` has 165 bytes before its
terminator at `$1639`. Its source-bound renderer admits up to 192
bytes for index `$12e`; other streams retain their 128-byte bound.
The original-media text test exercises the complete heading.

The isolated `$c9e8` renderer stages four rows through `$ca37` before RET.
`$073c` positions at `$0804` and increments the row byte each iteration.
`$06c3` selects foreground 15. `$ca01` tests the first table word.
The nonzero path calls `$06f6`, `$077e`, `$0666` with the month index
`$1a2` plus the high byte, and `$06e2` with the second word. The zero
path calls `$0666` with `$189`. The adapter uses the admitted EG6 driver,
owned EGA pixels and text state, and captures the preimage for localized
overlays. The `$0666` path selects opaque glyphs with `$05c8=0`; the
source control bytes remain unchanged. The resulting memory, VGA state and
placements are published together only on success. Forward string order
remains an explicit Eon policy. No runtime integration or menu input is
implied by this isolated renderer.

The EGA live path now applies the reference-only slot scan and the staged
list renderer, retaining the file-panel heading and localized row placements.
Other host saves and selection remain separate boundaries.

The `$ca37` RET resumes the `$7428` caller at `$742b`. The latter
saves the active count and list pointer at `$7412` and `$740f`, then
installs the twelve-entry list at `$3207` with no secondary entries.
At `$744d`, `$09fa` supplies the mouse button bits. `$7450` shifts
BL right and repeats while its original bit zero is set. Otherwise
`$7454` returns to `$76e9`, which calls `$0b76` for cursor release.
The native continuation models the nested return using its Eon-owned
checkpoint, without claiming an observed original SS:SP. The no-device
branch of `$09fa` clears BX. The hardware branch uses an explicit Eon
mouse sample for INT 33h function 3 and stores its coordinates in
`$07de/$07e0`. Keyboard mouse emulation is unadmitted. The live path
stops before the cursor-release service at `$76e9`; it does not yet
dispatch file selections. The focused test covers rejected input without
mutation, held/released buttons and the dispatcher return. The opt-in
`EON_TEST_EGA_FILE_PANEL_INPUT` test requires the live map to reach
`$ca37`, activate the list and reach that return.

An isolated continuation now covers the file panel's dispatcher return.
`$76e9` calls `$0b76`, which waits for the two low mouse button bits
or the two keyboard fire keys to clear. The next call at `$76ec` is
`$0bdf`, which can use the existing EGA cursor service. After that
service has made the cursor visible, `$76ef` returns to `$d3d8`,
the instruction following the dispatcher call at `$d3d5`.
The isolated adapter verifies the owned caller, the `$7601` dispatch
table entry, the active file-panel list and the cursor code before
admitting this continuation. It leaves file selection and restoration of
the previous hit list unimplemented. Its focused test covers held and
released buttons, rejection before the cursor is visible, and the return
address. The test supplies the visible-cursor result as an explicit
fixture; it does not execute VGA drawing. The live EGA path now uses
the cursor wait adapter, the existing cursor-show service at `$76ec`,
and the dispatcher-return adapter at `$76ef`. The latter resumes
`$d3d8` with the map-navigation flag cleared. This does not implement
file selection or the restoration of the previous hit list.

The isolated status-return adapter checks the active file-panel list
and delegates the `$d3d8` call to the existing
`$7bcb` status updater. A pending selector can dispatch additional
work. The idle path returns at `$d3db` with the console poll pending
at `$0f05`. The focused fixture checks that idle continuation and the
no-key transition to `$d3d2` through the existing console service.
The fixture supplies an already-visible cursor and a synthetic idle
status state. Later map iterations can reach `$d3d8` with a different
hover pointer, CX and cursor visibility while the list remains active.
Those values are not inputs to the status call. The fixture also
checks that later state. The live EGA path uses this adapter at the
file-panel's `$d3d8` continuation. The opt-in file-panel test requires
the cursor to become visible and the status updater to reach either
the console poll or a pending selector dispatch.

The first active hit record at `$3207` has action `$8d`, context
zero and callback `$74ab`. The callback toggles bit zero of
`$0121` and tail-jumps at `$74be` to `$0666` with index `$184` or
`$185`. The isolated adapter checks the record and owned code, stages
the policy byte and exposes the text call. Its return adapter requires
the matching completed text index before returning to `$76e9`.
The focused fixture exercises both toggle directions and rejects a
mismatched text result. It supplies the completed text index explicitly
and does not execute text rendering. Other records lead to separate
save, load and slot-selection paths and remain outside this adapter.

The EGA live path now handles the first record through the owned toggle
adapter and the existing indexed text renderer. The dispatcher
`$76e5` sound call uses SIBM slot 1 when active, before the toggle
callback. The separate function-`$10` graphics request is unaffected.
The opt-in file-panel test clicks the actual first record and requires
the text call, dispatcher return and changed policy byte.

The eight slot records at `$321f` through `$3257` call `$7519`
for load and `$7511` for save. Those callbacks set `$6e92` and
tail-jump to `$c958`. The latter calls cursor hide at `$0bd7`;
the already-hidden branch returns immediately. The isolated slot adapter
then uses the existing dispatch projection to select the filename and
expose DOS open `$053a` or create `$0557`. It performs no host file
access. The focused test covers all eight records and rejects mismatched
callback and slot state without modifying memory. Actual DOS results,
save contents and keyboard input remain separate boundaries.
