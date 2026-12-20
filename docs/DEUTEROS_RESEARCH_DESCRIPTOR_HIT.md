# Deuteros Amiga Research descriptor

The English title stage at `$13000`, length `$6ca00`, has SHA-256
`48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03`.
The Research action installs `$21684` at `$222b2` at `$255e6`.
Its 14-byte descriptor has SHA-256
`b2021cc233dff6fec659a4b1202268cda320ed1e619baeeaec6ec6fb42fb1bd2`.
It contains one rectangle with X `[548,611)`, Y `[26,154)`, and
table row 3. Row `$2217e` is 12 bytes, SHA-256
`6854e4cda0aa64ed725f4c835f0407e96e1a95bb82e7c43f4d68c65aa2b9f28e`.

The isolated adapter follows the `$225ce` descriptor path and
`$227d6` cell callback. The cell is
`((x - 548) / 32) * 16 + (y - 26) / 8` using integer division.
The callback writes the cell to `$222a0` and returns zero for a zero
progress byte, otherwise `$51 + cell`. The dispatcher index is 55
at `$2229e`, separately from the cell. The adapter stops at the changed
or unchanged selector boundary.

The focused test controls raw coordinates and progress while retaining
original code and descriptor bytes. It covers a changed selector,
unchanged selector and out-of-range rejection. SDL coordinate conversion
and dispatch of index 55 remain unverified. No VBL cadence is assumed.

The optional Eon motion adapter aligns the SDL pointer with the sprite
viewport origin. The original `$2019c..$201ae` computes
`((native_x - 16) >> 1, native_y - 6)` for MoveSprite. The
34-byte range beginning at `$20190` is part of the 48-byte hash
`7533ab66e52ca9b7aa7006b86f2cc52aa8f3401fcd1c311f905a038f960ac7a4`.
MoveSprite uses viewport-relative pixel positions, as described in the
[AmigaOS hardware sprite documentation](https://wiki.amigaos.net/wiki/Hardware_Sprites).
The adapter applies the inverse transform only within the descriptor
rectangle and checks the original pointer bounds. The SDL pointer's
relationship to the original sprite hotspot remains an Eon policy.

The separate action adapter follows dispatch entry 55 at `$2553e`.
The 130-byte caller range has SHA-256
`e0352038b08fd71b25481100913c88d412491ce87809c4bc01895bd5c32c69a3`.
The 86-byte `$2da4c` copy routine has SHA-256
`285e5e8bdb4e7b8aa34fc158465067924960fad52ce3c020b780d50b53ad849c`.
For the owned Research rectangle (6, 24, 28, 124), it copies 28 bytes
per row, 124 rows and four planes from `$256c0` to the display.
The adapter requires the later button and dispatch state, and stops at
`$25564` before the `$253ae` drawing service when progress is nonzero.
The latter calls `$254f8` and further graphics services. Their effects
are unmodeled, so no completed project change is claimed. A zero progress
byte takes the source's `$25562` return boundary.

The isolated detail continuation follows `$25564` into `$253ae` and
the first `$254f8` text call. With the verified `$1c56c` control dispatch,
the stream at `$1cd88` sets text mode 1, the cursor at display base +
`5 * $a0 + 7`, and the foreground/background pointers `$1f954` and
`$1f8ec`. It stops at `$1fa08` before drawing the first glyph at
`$1cd8f`. This models the control prefix only. The test retains original
code and checks the resulting owned words with a controlled graphics
checkpoint. The selected project's text and completion remain unmodeled.

The first printable run at `$1cd8f` is the fixed `ITEM ANALYSIS` label.
Its 13 bytes have an existing game-text key, and the isolated renderer
uses the owned font and the transparent text-mode path at `$1fc9c`.
The enclosing 22-byte stream range at `$1cd88` has SHA-256
`592af7b58b104a99ff339a2d86bae7b99b97e1ae0e7d3830c9029ccc3bafb80f`.
The first renderer stops at the next position control, `$1cd9c`. The
test checks the localized identity, cursor and rejection of a modified
stream.

The admitted continuation covers item identities 5 and 6, an incomplete progress
value below 100, a nonzero technology, and a qualified team. The English
name at `$1cb5b` (ADF offset `$77b5b`) is hash-bound and registered for
localization. The `$254f8` path positions the name, draws its required
level through the bounded `$1fe88` decimal path, then returns through
`$253ae` and the `$25568` state writes. The existing status renderer
handles `$25178`; the selected panel is restored at `$252ba` and
`$252c2` repeats the detail service. The checkpoint stops at `$252c6`.
Item 5 uses the 22-byte name at `$1cb44`, ADF offset `$77b44`.
Item 6 uses `$1cb5b`, ADF offset `$77b5b`. Other item names,
unqualified teams, completed progress and other source languages remain
explicit boundaries.

The isolated status tail resumes at `$252c6`. It admits the unassigned
packed name at `$40cbc` and skill levels 1–3, using the English labels
at `$1ce5e`, `$1ce69` and `$1ce74`. The packed source occupies
three bytes at ADF offset `$9bcbc` and has SHA-256
`72af2710dcc618c4b12e8430d3e06693469892eade087dd8af04b160bb29d975`.
The original `$1fe7a` numeric path emits the three-digit value from
the selected technology record with leading spaces. The unchanged status
comparison reaches the existing `$25374` marker and `$253ac` return.
The grid dispatch at `$2238e` calls `$2553e` through entry 55 and
returns to `$22390`. The return adapter handles the unchanged mode cache
and exposes the changed-cache drawing boundary. It does not claim
original execution or a recovered VBL cadence.

The focused test exercises both project identities and all three skill
levels with hash-verified original code and text. It checks stale receipt
rejection and the unchanged-cache input-wait boundary. Other packed
names and source languages remain unadmitted.

Descriptor motion currently uses an explicit Eon viewport-to-native
coordinate policy. The live callback's existing coordinate guard admits
only 320-wide coordinates, while this descriptor uses native X 548–610.
The button-prefix adapter has an opt-in descriptor coordinate path that
requires the installed `$21684` descriptor and its native bounds. The
focused test uses the real prefix and checks that the default path rejects
these coordinates. The live path retains the motion receipt, re-evaluates
the descriptor at button-down, and commits the bounded action only when
the complete admitted continuation succeeds.

The initialized live title checkpoint has pointer limits
`$1ffca..$1ffd2` of 0, 638, 9 and 198. The motion adapter checks those
owned values without writing them. The original executable's initial
data words differ before title initialization. Focused fixtures use the
live initialized limits and reject a changed bound without modifying memory.
