# Deuteros Amiga Eon title read

After the explicitly observed tail Exec return, the native title loader can
use Eon's read-only Disk 1 Trackdisk service. The pinned loader code describes
four `$1600`-byte requests starting at disk offset `$13400`, targeting
`$26cc0`. The combined `$5800` bytes have SHA-256
`9e8a1946d3c5e9ebb42c66f409669d55fd15cbb2f2c2ed17fd2cff59b89c47d0`.
The original initializer at `$389e2` computes `$e * $1600 = $13400`.
The read loop advances the disk offset by `$1600` per request and writes
the offset to the unit-0 request at `$20926`. The requests begin at
`$13400/$14a00/$16000/$17600`.

At Eon's verified OpenDevice boundary a separate copy of the read-only
service prefetches this exact extent and verifies its hash. The guest service
read count remains zero and guest memory is unchanged by prefetch. When the
loader reaches its independently admitted DoIO boundary, its real Eon read
must match the prefetch before the bytes can be staged. Prefetch does not
establish that the guest reached DoIO or supplied a selector.

The host's admitted startup now also continues the owned ChangeSprite route
through `$200f4` and the first tail wrapper at `$20112`. The wrapper uses
the live pointer cell `$2008e` and the Eon sprite registry. Its return permits
the local copy of four live words at `$1f372..$1f379` to
`$1ffca/$1ffcc/$1ffd0/$1ffd2`, plus the two `$ffff` stores at
`$1ee12/$1ee10`. These are Eon policy transitions and local memory reads,
not captured graphics results. The host then reads the eight live words used
by the hash-bound `$20118` selection routine, commits the two selected words,
and passes the derived word-width coordinates to the owned MoveSprite service.
After the first `$201b6` call the two literal `$0001` stores are applied.
The repeated pass reads the eight current words again, executes the second
MoveSprite and final ChangeSprite through the owned graphics service, then
checks the live `$12ff4/$12ff8` source table. If those boot-owned pointers are
unavailable, the host stops at `$404da`. No keyboard choice is inferred from a
mouse click.

The admitted boot load at ADF `$2c00` hashes to
`c3f7061b5bd1a9a762b8fff509b8406d51133775d6685c9fe1d66415c4507364`.
The Eon cold-boot policy retains the initial four bytes at `$12ff8` and
two bytes at `$12fd8` from that load. Both are zero in this image. The
profile-one bootstrap reads `$12ff8` at `$12a5a` and does not write it
before the first title exit. The other title references to `$12fd8` at
`$2f5ae` and `$37d86` are reads. The loader's first admitted write is
the keyboard-selected word at `$389d0`. These initial bytes are copied as
data, and a zero controller value is never dereferenced.

At `$404da` Eon copies the two owned longwords, registers its virtual
interrupt server, and reads the verified Disk 1 title extent. The zero
selector takes the original retry branch at `$389a6`. The native driver
then resolves the live `$19e` dispatch through `$1fb9a` and executes
the hash-bound `$1e4a1` prompt stream. The three original English rows
use the owned planar font, masks and display cursor. The complete sequence
is committed atomically after the terminator and caller checks. Its
checkpoint records the row destinations and stops at `$389b0`, before
the first `$1f238` keyboard poll. No key or language choice is generated.
The stream's `$10 $0f` selects foreground masks at `$1f964` through
`$1f96c`; `$11 $00` selects background masks at `$1f8ec` through
`$1f970`. The masks are all-one and all-zero words respectively.
Each glyph byte is checked against the font and both masks.
The host retains the pre-prompt state for localized presentation.
Mouse events cannot enter the unrelated title-hit path while this prompt
is active. The native driver alone performs Eon media staging.

The previously used `$14000` extent was incorrect. For selector 3 the
verified copy from `$29540` to `$1c482` hashes to
`b6885b91b1d9b55a7ad3484afc1ab655b9efe49a74a72d55f2edb86be9065626`.
The live first dispatch word at `$1c674` is `$1385`, selecting `$1d807`.
Its 14-byte prefix hashes to
`1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869`.
The first opcode is `$11`, which consumes an operand and calls `$1f9d2`
at `$1fa3c`. The hash-bound helper masks the operand `$00` to four bits,
scales it by eight and writes `$1f8ec` to `$1f970` on the detached branch.
The helper at `$1f9d2` hashes to
`f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3`.
The next opcode is `$16` at `$1d809`. Eon stops before its call
at `$1fa1c` to `$1fb00`. With the owned zero mode at `$1f98e`,
the helper consumes row `$01` and column `$1f`, computes
`$01 * 4 * $28 + $1f = $bf`, and adds it to the low word of
the live display base at `$1f168`. Eon verifies the base against its
generation-owned graphics allocation before writing `$1f974`.
The zero-mode helper at `$1fb00..$1fb39` hashes to
`617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660`.
The next opcode is `$12` at `$1d80c`. Eon stops before its call
at `$1fa52` to `$1fe3c`.

The bounded `$1fe3c` helper repeats glyph `$20` eight times.
With both mode bytes zero, the `$1fbe6 -> $1fc22` route uses the
live mask pointers and destination. Eon verifies the helper, interpreter,
eight zero font bytes and eight zero mask bytes before applying the 256
owned display writes and advancing `$1f974` by eight. The helper hashes to
`59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e`.
The next opcode is `$16` at `$1d80f`. Its operands again select row
`$01`, column `$1f`. Eon verifies the preceding 256 zero writes and
resets `$1f974` to the same position using the live display base.
The next boundary is `$10` at `$1d812`, calling `$1f9b8` at
`$1fa30`. The hash-bound helper at `$1f9b8` selects
`$1f8ec + ($0c & $0f) * 8 = $1f94c` and stores it at `$1f96c`.
Its SHA-256 is
`d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5`.
The next byte at `$1d814` is the zero terminator. Eon stops before
the interpreter's RTS at `$1fa26`. The bounded return verifies the
live selector, dispatch word, mask pointers and caller code. The dispatcher
saves `$f9` before entering `$1fa00`, restores it at `$1fbae`, and returns
at `$1fbb0` to `$20e70`. That continuation reloads the owned zero
selector and adds `$a0`. No CPU register observation or gameplay selection
is asserted.

The call at `$20e7a` dispatches through the live table at `$1e9c2`.
The selector-3 copy supplies word `$0434`, selecting `$1ecb6`.
The 16-byte source prefix hashes to
`0bbe24e4d24946bbd6f801903feff2f98a43ce3b2bb832fb017d9bcd5dd664f0`.
Its first byte `$d1` selects lookup entry `$1fede+$0d`, whose
value `$74` yields glyph code `$54` after subtraction of `$20`.
Eon checks the live cursor against the second position, the mask pointers,
zero modes, helper code and glyph font. It transfers only the selected
table word and source prefix to the detached branch and stops before
`$1ff50 -> $1fbe6`.

The five source bytes at ADF offset `$184b4` hash to
`8090d5d4a5801ab1dcc06e9a009cf4c37d15a85b0d6a2cd82e850464dd960557`.
The interpreter alternates the lookup tables at ADF offsets `$7aede` and
`$7aeee` on nibble `$1`. Nibble `$0` terminates the title.
The bounded decoding yields THE SUN. The source admission rechecks both
lookup tables and the encoded range against their hashes. The stable
key is `deuteros.amiga.title.the-sun`.

The localized render adapter accepts the admitted token and the selected
locale and translator. It checks the source, font, masks and live cursor
before applying planar glyph writes to a detached copy. Unsupported
characters or an overlong title leave the branch unchanged. The English
source remains independently hash-addressed.
The former opcode-$20
planar route came from the incorrect extent and is not admitted on this path.

The local gate accepts only this complete payload and the verified request
address. It records Eon completion separately from original DoIO returns.
No D0, SR, or original io_Error observation is synthesized. The selector
at `$12fd8` is read only when owned native memory contains it. Missing
predecessor observations or an unowned selector remain explicit boundaries.

The title wrapper at `$204c8` also supports a separate Eon virtual
AddIntServer registration after the source-table step. Its 50-byte code
hashes to `76f4163c15e6761168f1d267e3feae94f0430975efa75b1c3576d7b88947e596`.
The source selects interrupt 5 and node `$204aa`, with handler `$202ca`.
The policy checks the owned node and handler code, records a generation-scoped
registration, and permits the Eon read. It does not invent an Exec return
register value or claim that the title interrupt handler has run. The
title handler remains pending and distinct from the main-stage server.

The zero-selector retry enters the prompt at `$389a6` and dispatches command
`$19e`. The bounded prompt resolver uses the live table at `$1f97c`. The
pre-copy table points to `$1e4a1` (opcode `$16`), while the selected
nonzero copy points to `$229e8` (opcode `$e3`). At `$1faca` the low nibble
indexes two literal bytes at `$1c480` and `$1c481`, giving glyphs
`$61` and `$72`. These bytes are not a word displacement. The resolver stops
before the corresponding helper call. It does not assert that a prompt was
drawn or consume a key. The source at `$389ba` accepts ASCII `1` through
`3` and stores the value after subtracting `$30` at `$12fd8`.

The detached component's assumed prompt glyphs follow `$1fadc/$1fae2 -> $1fbe6 -> $1fc22`
when both mode bytes are zero. Their font rows at `$1f676` and `$1f6fe`
hash to `2add34a5fbea87fa2fa1b273f737d7ac5debf65b0c7391e9f046d736c9d4fdab`
and `68a883018d160ab5e3b659523464b7c2350f660b37253592ff43630d39d18403`.
The bounded pair operation writes two glyphs across four planes and advances
the destination by the owned delta. It requires an owned display destination
and leaves the branch unchanged if any guard fails. The component test supplies
that destination explicitly. Its selected-copy path does not establish that the
game reached it.

The pre-copy path establishes a destination from the owned graphics base at
`$1f168`. The `$16` command at `$1e4a1` uses `$1fb00` to add
`$14 * 4 * $28 + $0e = $c8e` to the low word. Commands `$10/$11`
select the two mask pointers and `$07` saves the cursor at `$1f978`.
Eon verifies those source spans, applies their bounded effects, and renders
the following literal glyph at `$1e4a9`. The continuation rechecks the
saved cursor, both mode bytes, mask pointers, font spans and the first
glyph's 32 display writes before advancing the literal punctuation and
space at `$1e4aa/$1e4ab`. The two-glyph continuation is atomic and stops at
`$1e4ac`, before the alphabetic label. The source span `$1e4a1` through
`$1e4ac` hashes to
`36fbb8051caf791daef22272a2589fff8afc77a7dfa10aa66222fec5991dde94`.
The tests reject modified display writes and replay after cursor advancement.
This path does not establish a selected-copy destination or consume input.

The three language labels in the original Disk 1 ADF are admitted separately
for localization. Their file offsets are `$794ac`, `$794b7` and `$794c3`,
corresponding to runtime addresses `$1e4ac`, `$1e4b7` and `$1e4c3`.
The original spellings remain hash-bound to ADF SHA-256
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`.
The stable keys are `deuteros.amiga.language.english`,
`deuteros.amiga.language.french` and `deuteros.amiga.language.german`.
The first label can extend the verified pre-copy prefix at its live cursor.
Eon checks the original stream and font hashes, saved cursor, mode and mask
cells, and all preceding display writes. The label is resolved through the
admitted game-text key and selected locale. English retains the original
lowercase spelling. Other locales use the catalog translation. The operation
renders only text representable by the owned ASCII font and within the row.
Unsupported glyphs leave the branch unchanged while retaining the localized
text in the result. The source cursor stops at the original `$08` at
`$1e4b3`, regardless of translated length.

The next two rows use the verified `$08` route at `$1fa6a`: with mode zero,
it adds `$140` to the saved cursor and writes both cursor cells. Eon checks
the preceding localized row and its locale, source tokens, both cursor cells,
mask state, original stream and font hashes before rendering the next number,
punctuation and localized label atomically. The complete bounded source span
`$1e4a1..$1e4ca` hashes to
`ea42045c0917f99083ccfe79e02a9df47ee605fb7e975ca9431f8d00c9990cd0`.
The final row stops at the original zero terminator `$1e4ca`. Unicode glyphs
remain an explicit boundary when the owned font cannot represent them.

The zero opcode returns from `$1fa00` to `$1fbae`, which restores D0,
then `$1fbb0` returns to `$389b0`. The next call is the queue helper
`$1f238`, returning to `$389b6`. The bounded return checks the final row,
localized token, cursor, original interpreter, caller and queue helper.
It stops before the first queue poll and does not invent a key or a queue
return. The Eon input adapter then drains the owned queue at `$389b0` and
waits at `$389ba`. SDL physical keys enter the existing rawkey callback
and its original translation table. Only queued ASCII `1` through `3`
can store the corresponding word at `$12fd8`. Other queued bytes are
consumed by the retry loop. This is Eon-owned input provenance.

The selected path resolves command `$145` through the pre-copy table to
`$1daf0`. Its 38-byte stream hashes to
`60f87a10dabfe6b25a76e30172cf97e90285b109557ca52b7ba32a0ff81bdde6`.
The bounded clear writes 10, 11 and 10 spaces at the three saved row
positions before returning to `$389fa`. The loader then uses the selected
word and the already verified disk extent for its bounded copy. No historical
keyboard observation is claimed.

After the copy, the real caller at `$404f6` loads command 1 and calls
`$1fb9a` at `$404f8`. Both selected copies bind table word `$0341`
at `$1c484`, resolving to the odd-addressed byte stream `$1c7c3`.
The 14-byte stream hashes to
`86e5524f861b09c722b4e7e84b942d3a6841674b636b730a75fefc2d66f2afa3`.
It positions row 1, column 0, selects the original masks, writes thirty
spaces and resets the cursor to that position. The Eon adapter checks both
the copied and source extents, the caller, interpreter and helpers before
committing those display writes. It stops at `$404fe`, before the next
call. The separate `$f9` candidate used by the detached mouse tests does
not establish this command-1 path.

The next caller at `$404fe` enters `$38912`. Its initial `$12fdc`
cell is zero in the hash-bound boot load and the routine's first stores
are at `$3892e` and `$3895a`. The 86-byte routine prefix hashes to
`05fd62a35b20ff412eba04fd27a070da1b9552aaed0db6bd038527506e154101`.
Eon reserves a `$2ec00`-byte logical workspace in its bounded virtual
24-bit arena, avoiding initialized memory and the graphics allocation.
The reservation also includes a separate `$1600`-byte Eon guard track.
The source requests AllocMem with flags `$4` and stores its result in
`$12fdc`. Eon records its own successful reservation and leaves the
workspace bytes uninitialized. This takes the branch to `$38964`
without an AvailMem query. Arena exhaustion remains a boundary and
does not manufacture an original OS result.

At `$38964`, `$3880a` calls `$209a2` and compares its result with
`$8b632804`. The source reads the unit-0 request into the scratch buffer
at `$256c0` and takes the prompt/retry path at `$3881a` on mismatch.
The admitted Disk 1 track has signature `$4452f018` at offset `$3fc`.
The separately admitted Disk 2 has `$8b632804` at that offset.
Eon's virtual-media policy mounts Disk 2 in unit 0 on this exact mismatch
and repeats the source-bound read. Unit 1's independent binding is
preserved. Both full `$1600`-byte tracks are hash-checked and the
scratch and signature cell are updated. The successful comparison stops
at the RTS at `$38818`. No original prompt or key is claimed.

The source at `$38968` and `$38980` reads 24 and 11 tracks respectively,
each `$1600` bytes. Their combined `$30200` bytes exceed the original
allocation request by one track. Eon reserves that extra track before
loading, without changing the source request size. The unit-0 Disk 2
reads start at disk offsets `$bb000` and `$29400`. The two payloads
hash to `359dcca2678b74eff176baa37c38276c9a86fe0c2e6207f238770e4d7df183ab`
and `2ea2449fbbb83cb14933e9abc06a0b37f4e9ea75f9d9303899a4fe83e2a4aec4`.
Their concatenation hashes to
`90d6384cb645e2d61a05e4a353e614985e871377ab0efcbba492b045b9824770`.
The final track remains in the source scratch buffer and `$12fe0`
points to the second destination. The Eon load stops before `$389a4`.
The checkpoint describes Eon-owned reads and memory writes and makes no
claim of an observed original DoIO return.

The RTS at `$389a4` returns to `$40504`, whose `JSR $2022a` is bound
to ADF `+$9b504` by SHA-256
`ce9c44a0a83e370fdf54b5ec8ef0ffd72c170b007419176403293d2a54f91188`.
The 76-byte routine at `$2022a` hashes to
`a7f7c0c3efa60284b3d292249b3560da4d832ff0c5dfa34711b72604760b39a9`.
Its first branch tests the live byte at `$1ffd8`. For the owned zero
case it stores `$1ffe6` at `$2008e`, sets the flag to one, and enters
the `$200dc` wrapper. The Eon graphics subset reuses the established
sprite descriptor, viewport, and library token for ChangeSprite and its
MoveSprite continuation. The caller clears `$1ffd9` and stops before
`$4050a`. The branch, sprite effects and clear are committed together.
Other flag values remain outside this bounded transition. No original
graphics return is claimed.

At `$4050a` the caller loads command `$004d` and calls `$41bb4` at
`$4050e`. Eon resolves its live 14-byte descriptor at `$416d0`.
The first word is `$00c1`, with bit 15 clear. The direct branch at
`$41bd2` uses index `$c1` for the offset cell at `$422ae` and the
remaining fields at `$416d2`. The `$4128e` descriptor is not selected.
The 190-byte dispatcher prefix through `$41c70` hashes to
`178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f`.
The resolved compressed source is `$78aa8`. The zero destination pointer
falls back to the live display base at `$1f168`. The destination is
display base + `$1cc6`, wrap address is display base + `$7d00`,
subtraction is `$7cfe` and stride is `$28`.
The source prefix is checked against its recorded hash. Execution stops
before the first header read at `$41c72`. No original register or execution
observation is claimed.

The direct decoder reads header words `$0044/$8010`, selecting the high
route at `$41d44`. The `$41c72..$41e41` code hashes to
`2da98198508e0b825a55dc08377507d59100485f90849a6042b69b04d430952b`.
The 457-byte header and stream at `$78aa8` hash to
`9d94908e3c3025754ef4c789ffee11082b33100f66ee0000fac964a5e4570ea6`.
Eon decodes 130 packets into 2176 bytes, using the live display base,
row stride `$28` and plane stride `$1f40`. The ordered decoded bytes hash
to `500c618cbe15f3b4e15461b77221cde4b924b4184b4ae5a229481286a5901dfe`.
The source cursor ends at `$78c71` and the transition stops before RTS
`$41e40`. This is a bounded Eon display write, with no claimed original
execution observation.
The host planar snapshot reads the live, relocated display planes after this
transition. A host test checks each affected pixel's palette index against
the four native plane bytes. Original and Modern share the same source
surface.

The decoder now also admits the next reached direct descriptor. The RTS
returns to `$40514`, which loads `$004e` and calls `$41bb4` at
`$40518`. The 14-byte `$416de` record hashes to
`32638511c8219c7a132dcc35a59b40c2a1fa028e48c0d4c6891a383d08e79162`;
its `$c2` offset cell at `$422b2` hashes to
`acf20393858e975c2b8e9674523830117781a9c0b12ae6b40469418a95be9cf1`.
The source at `$78c72` has header `$0014/$8010`; its 233 bytes hash to
`ce49354c992b9bfd0ef442d249f9431e125e9c0fa05b653e2352609bd39897a4`.
The 66 packets produce 640 bytes at display base + `$1e`, hashing in
decode order to
`120fdce54035a9966e52a293aa19bb5160cede2dc7665ccf68d879b2ed095c51`.
The source cursor ends at `$78d5b`. Both source profiles share the
bounded decoder and stop before `$41e40`. Unknown sources, geometry
outside the display, and unsupported decoder routes remain boundaries.

After the second decoder returns, `$4051e` stores `$2151a` at
`$222ae` and calls `$20e18` with D0 zero. The 12-byte caller prefix
hashes to `deac06624713fcda2375d3be2e98a25fbbea09824ab5cb183f6bd1ac8fe0cd67`.
The 82-byte initializer prefix hashes to
`6de68afbef20846f036e9a3a886a275306820fa0c4081fdba060f7d1499a8992`.
Eon applies the six source-defined initializer stores, including the
live word at `$19646`, and stops before the `$f9` command call at
`$20e6a`. No original CPU execution is asserted.

The `$f9` table entry at `$1c674` resolves to `$1d7bb` or
`$1d807` in the two selected copies. Both 14-byte streams hash to
`1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869`.
The bounded command performs the mask selection, position, eight space
glyphs, repeated position and second mask selection. The glyph and first
mask are zero, while the previous second mask is all ones. The resulting
display bytes are zero. Eon resets the cursor to the original position,
returns to the initializer and stops before `$20e7a` with D0 `$a0`.
The host test checks the affected display pixels against live memory.

The pre-copy prompt and the former selected-copy glyph continuation are
bounded component routes. Neither establishes the continuation of the
corrected selector-3 stream. The pre-copy prompt must not be joined to
that branch without a verified control-flow path.

The initializer next calls the compressed text routine at `$1ff08` from
`$20e7a`. The selected copy replaces the word at `$1e9c2` with `$0433`
for English or `$0434` for German. The resulting source addresses are
`$1ecb5` and `$1ecb6`, respectively. Both five-byte streams hash to
`8090d5d4a5801ab1dcc06e9a009cf4c37d15a85b0d6a2cd82e850464dd960557`.
The live dictionaries at `$1fede` and `$1feee` decode the stream to seven
glyphs, `THE SUN`. The font at `$1f46e` and the selected foreground and
background masks are validated before writing to the owned display.
The cursor at `$1f974` advances by seven bytes. Eon stops before `$20e80`
and records this as an Eon render, with no original execution observation.
Presentation uses the `deuteros.amiga.title.the-sun` localization key;
the encoded source and native glyph pixels remain intact.

After the text returns, the caller at `$20e80` reads `$13006`, scales
the zero selector by four, and copies the live longword at `$13792` to
`$1378e`. The 28-byte caller span hashes to
`b1414e1c39536f947007fb67341cada29f1fa2a0c1faf998ae2f61592f557cc0`.
The selected value is `$127a3980`, which is retained as an opaque
longword. The ten-byte `$22bca` prefix hashes to
`739769a0e536b753470996a550d647195772a0dd44f3563927c145f3ed1d1a83`.
Its live byte at `$137f6` is zero, so the local routine returns without
entering its other branch.

The subsequent `$20ba8` loop reads the pointer at `$1301a`, the word
at `$13008` and the counter at `$202bc`. For the admitted first iteration
the low byte shifts with carry and the counter's low byte decrements to
`$ff`. The first pair at `$20a14` supplies D0/D1 words `$0008/$0010`;
D7 becomes `$0038` and D6 starts at seven. Eon stops before the
opaque call at `$20be4->$41a68`. The checkpoint records word operands
and Eon provenance, with no claimed original execution or helper return.

The admitted first `$41a68` helper call copies a 3-byte-wide, 16-row
rectangle in four planes. The entry span hashes to
`4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8`
and the copy loop at `$41b24` hashes to
`617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec`.
The live table cell at `$42086` holds offset `$22748`. With D0 word
`$0008`, the source begins at `$64aa6`. The sixteen 12-byte source rows
have stride `$70` and hash in copy order to
`a5d3c8ce976f25a2eb4d4324a28963d6b59c5490959b3f0ceea6dd6f861c364f`.
The destination is the live display base + `$280`, with row stride
`$28` and plane stride `$1f40`. Eon commits 192 display bytes and stops
before the caller's `$20bea` restore. The host regression checks every
copied byte against the live source. No original execution is observed.

The remaining seven iterations use the same planar helper. The 32-byte
table at `$20a14` hashes to
`972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb`.
The bounded loop derives the carry from each shifted low byte, decrements
the counter's low byte, and selects the corresponding D0/D1 words. No
iteration reaches the counter write at `$202bc`. Each 192-byte source
rectangle is independently hash-checked in copy order before the seven
copies commit atomically. The host test checks all 1344 destination bytes
against their strided live sources. After the eighth iteration, the local
return and branch reach `$20bf4` with D0 `$000f`, D5 `$00f8`,
D6 `$ffff` and D7 `$0000`. Eon stops before the next mask-selection call.

The local mask selector at `$1f9b8` writes `$1f964` to `$1f96c`.
The caller follows the live `$222ae->$2151a->$13020` chain and saves
word one at `$20c06`. Its low byte selects descriptor `$b0`, stored at
`$417a2`, before `$20c26->$41bb4`.

The low-height `$41c94` route reads the `$000c/$0010` header at
`$74576`. Width counts words across the four planes. The resulting 384
bytes hash in decode order to
`6bd7ce7df9a32e9d711ae89571937d261a446b30eb97c8b25f0c49fa5bd24c17`.
The 44 packets end inside a literal packet at source cursor `$746d9`.
The destination begins at display base + `$1cc0`, with three words per
plane, row stride `$28` and plane stride `$1f40`. Eon stops at `$20c2c`.
The older detached selected-stream model counts twelve words per plane
and consumes 1,320 payload bytes. That model does not establish the
live low-height route.

The caller peeks the saved word one at `$20c2c`. Its first shift carries
and calls `$41ad2` with D0/D1 `$0000/$0058`. The source at `$621da`
has sixteen 12-byte rows at stride `$40`, hashing in copy order to
`27dc81c8f5c50dd8b0d8c5f97fd14034e4d9d7e9392ad14c2d636b3101c95796`.
The remaining iterations use D0 `$26` and source `$62e3a`, whose
strided bytes hash to
`a26ea09236802c459a5e836c5464fa177be8e4879f3d38f77c7c9ba8f9ce6c7f`.
The loop skips D6 four and five, copies nine more rectangles, and stops
before the saved-word restore at `$20c58`. The saved word is the
pointer-chain value, distinct from descriptor `$b0`. The host test
checks the copied bytes against live source memory.

The zero-pointer return reaches `$40530`, which calls `$20ba8` again.
The eight repeated copies verify the same live operands and source hashes.
At `$40536`, the caller enters `$20cfe`. Its BSR at `$20d00`
re-enters `$20e18` with D0 zero and return address `$20d04`.
The nested invocation uses distinct Eon effect identities, rechecks the
live source and display at each step, and follows both descriptor routes.
It returns to `$20d04`, loads D0's low word with zero and stops before
`$20d08->$41170`. No result is supplied for that call.

At `$20c58` the saved word one is restored. Bit six is clear and the
live byte at `$20a10` is zero, so the caller stores `$bd` at
`$416b4` and calls `$41bb4` with D0 `$004b`. The high-height header
at `$76e24` is `$000c/$8010`. Its four-byte payload hashes to
`8dca78516efa8b24c5a195cd4427fe196b4e15759c00882aa1a229ae99edd173`.
The single extended repeat declares 193 words. The geometry ends after
192 words, leaving A4 at `$76e2a` on the repeated pair. Eon writes 384
zero bytes in the selected display rectangle and stops at `$20c80`.
The owned zero longword at `$19d1e` selects RTS `$20cb8`. The
verified caller `$4052a->$20e18` supplies return address `$40530`,
where Eon stops before the next call. The original execution remains
unobserved.

After the nested initializer returns, `$20d08->$41170` copies six bytes
from `$410dc` to `$1ed2e`, stores zero at `$202b8`, and calls the
graphics library's LoadRGB4 entry with viewport `$12e12`, source `$1ed24`
and eight colors. Eon checks the live caller, routine, source, palette and
owned library token before applying the writes. The resulting 16 palette
bytes hash to `682d1be11870b0731dbab5e117c01a3df46fc9d3f87ffd0982b191616d6c5763`.
For this invocation the copied bytes equal the existing palette entries.
The Eon checkpoint records the eight RGB4 words and stops at `$20d12`
with D0's low word `$001e`. No original library execution is observed.

The next caller selects record `$4143e` with command `$001e`.
Its index `$18` resolves through `$4200a` to source `$572f0`.
The 17,301-byte stream hashes to
`2f268a19381b35c3f7e9b62659ff9c82a193921c8a74063fff9eff220aefa8a5`.
The high-height route has width 68 and 168 rows, with destination
display+`$286`. Its packet-family counts are 769, 724, 3 and 26.
The 22,848 output bytes in plane order hash to
`894e731f77487071a5b3356be112b827aff3d95c7814ba7568c6e948933bf7d5`.
The runtime test checks the live display and the unchanged source against
these hashes. The Eon model stops at the caller's `$20d18` return.

The caller then stores `$20d62` at `$222aa` and byte one at
`$1be86`. Eon verifies the 20-byte caller at `$20d18` and the
initial zero callback slot before applying both writes. The adjacent
`$222ae` holds the distinct pointer `$2151a`. It stops before the
`$20d2c->$3f7a8` call.

The local `$3f7a8` entry clears the word at `$3f77e` and byte
at `$3f752`, then branches to `$3fbf8` with D0 zero and D1's low
byte `$0f`. The positive table entry at `$3f7fa` supplies the
14-byte record for all four selected slots at `$3f7c2`. Eon checks
both routines, the caller, the table record and the initial mask before
applying the copies and the final OR mask `$000f` at `$3f7be`.
The checkpoint returns to `$20d32`. The intermediate OR writes are
combined because no intervening service observes them.

The caller stores three at `$3f77e` and makes two `$3fbf8` calls
with commands `$36/$37` and masks one/two. Positive entries at
`$3faee/$3fafc` replace slots zero and one at `$3f7c2/$3f7d0`.
The other two slots retain their earlier record. The final mask stays
`$000f`; the Eon model stops at `$20d4e`.

At `$20d4e`, D0 is seven. The local `$20cba` branch sees the
clear word at `$202bc`, returns without calling another service, and
stores seven there. The caller then writes zero to `$22d34` and
`$222b2`, reaching `$20d62`. The Eon checkpoint preserves this
boundary without executing the callback.

The fall-through at `$20d62` initializes the local title pointers and
flags through `$20dee`, including `$137f6=1` and restoring
`$222ae=$2151a`. Eon verifies the 146-byte prefix and owns the
sixteen writes. It stops before `$20df4`, which tests byte
`$20a0e` and selects the next branch.

The owned zero byte at `$20a0e` selects `$20dfe->$20bf2`.
The restored callback pointer resolves through `$2151a` to word one
at `$13020`. Eon follows the local mask selector, records `$b0`
at `$417a2`, and stops before the next `$20c26->$41bb4` call.
The source and pointer chain are checked before either write.

The callback repeats the bounded low descriptor, copy loop and final
high descriptor with a separate invocation identity. At `$20c80`,
the pointer at `$19d1e` is now `$19dc6`. The unsigned comparison
reads `$19eb4` and takes the early RTS when the byte is below eight.
The return reaches `$20e02`, where the next tail jump remains pending.

The tail jump reaches the nonzero `$137f6` path at `$22bca`.
The local color selector sets background `$1f8ec` and foreground
`$1f964`. The first position word at `$22bae` is `$0d2f`.
The zero-mode cursor helper clamps its second byte to `$2f` and
sets the display cursor to display+`$1d6d`. Its three source
position words begin at `$22bae/$22bb0/$22bb2`.
The numeric prefix reads the owned longword at `$1378e`, checks
unsigned division bounds, retains both saved longs and writes
`$1fe54=1`. It stops before `$22c24->$1fe7a`; no glyph
rendering is claimed for the numeric prefix alone.

The local formatter renders three decimal digits using the owned font
and zero-mode bitplanes, clears `$1fe54`, and returns to `$22c2a`.
The following `$1f9a4` consumes the inline glyph and terminator at
`$22c30`, renders the original period, and resumes at `$22c32`.
The period has the stable presentation key
`deuteros.amiga.title.numeric-separator`. Its source byte remains
hash-bound at ADF offset `$7dc30`.

The next position word at `$22bb0` is `$112f`. The local cursor
helper sets display+`$1d71`, then the caller restores and swaps the
saved remainder and sets `$1fe54=1`. The Eon checkpoint stops before
`$22c46->$1fe88` with the two-digit value retained.
The verified formatter renders the two original digit glyphs, clears
`$1fe54`, advances the cursor by two, and returns to `$22c4c`.
### Bootstrap counter cell retained by Eon

The verified bootstrap load covers $12800–$13dff (ADF $2c00, length
$1600, SHA-256 `c3f7061b5bd1a9a762b8fff509b8406d51133775d6685c9fe1d66415c4507364`).
The title load starts at $13000. The longword at $12fe4 is therefore
outside the title transfer and corresponds to ADF $33e4. Its initial
four bytes are zero. The title code reads it at $4053e; its only
absolute reference in the verified title image is the operand at $40540.

Eon preserves missing bytes of this bootstrap cell when admitting the
title. Already initialized bytes take precedence, including earlier
modeled writes. This is a bounded resident-memory policy across separate
Eon environments. It does not assert a historical value at the later
read or supply an unobserved OS result. The focused test rejects altered
bootstrap bytes and incorrect mappings and checks preservation of earlier
writes and adjacent memory.

The next position word at $22bb2 is $082f. The bounded formatter uses
the first saved longword's low word, 3100, and the original digit font.
It renders four glyphs and returns at $22c5c. The callback then returns
to $4053e through the verified outer call frame. The three instructions
at $4053e read the owned $12fe4 longword, shift it right by three and
write its low word to $1f42a. Their 14-byte SHA-256 is
`f36e9aa1075648283b8c816f1fc2d95151a5f6086291f7c12dbea6fcad93e243`.
The next call at $4054c to $37180 is a separate unresolved boundary.
These are Eon-native effects, with no claimed original execution.

The call at $4054c enters $37180. The 18-byte guard prefix hashes to
`5585d0b5a7b2441cde60db80c4a57a52b493f28c108df35ceec245d65a393270`.
It tests the owned byte at $3717e. A nonzero byte returns to $40552.
The zero branch writes one and stops before $37192 calls $1f42c.
Both paths are covered with original code and independently owned guard
values. The source's profile-five entry also writes five to the guard.

On the zero path, $37192 calls $1f42c. Its 38-byte code hashes to
`0087503a20d2178e56d9407fe18b999e5cfeb26bab0ab87b48d9ef1a075a5050`.
The helper indexes the owned word table at $20aa6 with
$(1f42a & 3ffe), adds the owned longword at $20284 and updates the
word at $1f42a. The caller masks the result to seven bits, adds one,
and writes the word at $1380e. Eon stops at $371a4 before the next
palette setup. No host clock or random value is substituted.

The next prefix at $371a4 hashes to
`7755a8ba2c167e76db22c3edea38d26e253e059d720ea556e7c8037d3670e753`
over 28 bytes. It converts 42 live words from $1bf38 into bytes at
$1c078 using bits 5 through 8. The bounded result stops at $371c0
before the nested palette generation. The original source word range
has SHA-256 `2fb19a2f6901dccbb4d0acaba1235d3ef7125c230eaf153c492a745617820784`.

The title registers interrupt server $204aa through $204c8. Its
handler wrapper at $202ca calls $202dc, which adds four to the
longword at $20284. The wrapper's first 18 bytes hash to
`924393348337ef05a54474d5756a8dc41b5693995886447d3853f2a80207c9fe`
and the increment's six bytes to
`0e685145d296b2cce951a72f22cea65f37c290922b26d1670317aad3bad5a0ee`.
The Eon host pulse projects this counter increment while the title
server is registered. It stops before $202e2 and does not claim the
remaining handler effects. The main-stage server and its counter at
$2079e have a separate implementation and registration lifecycle.

The local palette generator at $371c0..$3733e hashes to
`48d37cafb6e1c2f580d4c45bc7ea025ec500dc792214d4be7cf2c223de062dd8`.
It processes eight groups containing 118 words in total. The helper
uses the owned table at $20aa6, seed at $1f42a and title counter at
$20284. The bit loop at $3723e returns to $3720e after the initial
base store. The helper at $37162 signals whether the low 14 bits
contain at least eight set bits. The bounded translation publishes
the generated words and their four-bit components together.

With the initial counter, the original instruction path can remain
inside a loop. Eon discards an unsuccessful private attempt and
retries after an owned title VBL pulse. This scheduling policy uses
a fixed counter snapshot per attempt and does not reproduce
interrupts interleaved with individual instructions. A successful
generation stops before $3733e. No later palette effect is implied.

At $3733e the caller invokes $37460. The six word indices at
$37454 are 28, 32, 34, 35, 39 and 8. The local initializer calls
$2fd74 for slots 10 through 15, using records of $f6 bytes at
$13810. The Eon adapter checks the caller, initializer, helper and
index table against their owned bytes, then publishes the records
and associated table updates atomically. A pre-existing $09 marker
requires a separate cleanup path and leaves the whole operation
unapplied. The adapter stops at $37344. This is an Eon projection
of the bounded path, without a claim of historical execution.

The caller $3733e/6, initializer $37460/$5e, helper $2fd74/$120
and index table $37454/12 hash respectively to
`84db5ebdb178136dd3228e8622cc30b91f5fb42c14cef76ad4badfe14812683d`,
`c3e7de0c65f61bcf8952df4f9b7cfb17c7dee8014af6e3a119029883ff57c841`,
`f580ccc41650d9a8e779adbb67c3d29de3e57e35c6580d8f1b32264452cb6a38`
and `0042d4677d988cca58a2da113a98541d320bd6c74bdca4a9022083cb95dcc725`.
An independent bounded 68000 instruction run matched the complete
stage image after the initializer returned. No interrupt timing is
inferred from that comparison.

The next local routine at $37344 processes eight groups and 75
record selections. Its scratch workspace starts at $256c0. The
selection helper at $372c6 can update overlapping record and table
ranges, so Eon evaluates writes in source order in a private image
and publishes the resulting bytes as one batch. A pre-existing $09
record marker rejects the batch before the separate cleanup path.
The projection stops before the RTS at $37386. The last scan can
select the index immediately after its group when no mask matches.

The $37344/$110, $372c6/$60, $37162/$1c, $37326/24 and $1c3b9/8
windows hash respectively to
`e8820ad759cee09ccbd96d069df24904148d3a0171fc4bf96539f0929c1f28ae`,
`74920db2262291ea1f791975acdf7330d4f760bc8c3c31b1dc1eefb67d3b970f`,
`0904188f6f060e57a36783a542eefd62e413dfeeff906c7977187fbe706ff8e4`,
`4434a3489bf13f3111af286c7108de053e3d36386deb97324508ae88caf198b4`
and `ae1ea699e7cccb1ff2fc77f49d2ce6692be4c57bee410155cedc760d8a20b90d`.
An independent M68000 instruction run matched the complete stage
and selection indices for the raw stage and eleven varied input
sets. These varied inputs are analysis checks, not replacement media
or evidence of original gameplay state.

After the local RTS, $40552 copies the live longword at $1378e to
$1c26c. The comparison against $4040e selects $40566→$36a8c for
mode 5 or $4056e→$1fb9a otherwise. The $40552/$28 window hashes to
`9f5a7d833b23635f807271424275a29492d18103279b85157753f02b5ce148eb`.
The first branch stops at the $201cc helper call. The other branch
uses the owned $1f97c table pointer and the signed word at index 5,
stopping before the BSR at $1fbaa. Neither helper return is inferred.

For the two admitted title copies, the selected streams at $1c7f2
and $1c7ec begin with foreground, background and position controls.
The Eon prefix applies those controls and stops before the first
visible glyph. The source credit ranges are ADF $13777/28 and
$15ff1/27, with SHA-256
`ba678a1601ea48d2c56d2d1d249dad673ee5d5d960705c509141296fb74b8cee`
and `47fab72346c8962545edd2d15279bd0fc07eb48528c0ec0d6485f08350a6e08f`.
The checkpoint carries the corresponding stable localization key and
source range. The following bounded renderer uses the owned 8×8 font,
four plane masks and the exact source glyphs through the terminator.
It advances the cursor by 28 or 27 cells and leaves the terminator's
return path unresolved. The $1fbe6/$8, $1fc22/$e8 and $1f46e/$2f8
windows hash to
`bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e`,
`462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548`
and `78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438`.
An independent M68000 run matched the complete planar display and
final cursor for both source streams. Presentation may replace the
credit using the selected catalog on a detached surface.

After the terminator, the local return at $1fbb0 reaches the caller
at $40574. Its $222c0 helper reads the live input word at $1ffd4.
Bit zero selects $222cc. When clear, $223aa clears $222be and bit one
selects $223bc or $223f0. Eon stops before the selected body and
never manufactures input. The $40574/12, $222c0/12 and $223aa/16
windows hash to
`0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49`,
`bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9`
and `a8623ed11212fc61e33ea8c6e28db7849a24258843d428661906978441ce7a24`.

For a real host pointer event on the $223f0 arm, the unchanged hit-map
branches can return at $22466, $22566 or $224fc. The Eon continuation
requires the live coordinates and selector identity to match and the
input gate to remain clear. Changed selections retain their action boundary.
The $223f0/36, $40574/12, $23e4e/14, $22bb4/22 and $40580/80
windows hash to
`8524af81984f1a9eeab6b6f214aca4b93040fed7830586ad6d8e846867d75179`,
`0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49`,
`3a2a425355d3646950f226a7e75ba5be922d3912f0a0503c9ff20bad089af4c1`,
`ba78a4c7a736442cecfdc2d386f78f739f534681ab1dd51fadb4d7bbfffd17c9`
and `30d6e88c20d6d8c2b47a52bec6ecc7b1cfa45fb90b99e7d02648c8c642742a61`.
The three RTS windows each hash to
`1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad`.
The continuation checks the live service and graphics flags, then projects
the pointer-change timer reset and selects the next display boundary.
It stops before unmodeled service, timer and display calls.

The left-button path is separate from hover. The rawmouse qualifier
projection writes bit 0 of $1ffd4, and $222cc copies the last owned
pointer coordinates to $222ba/$222bc. The $222cc/136 and $22344/14
windows hash to
`56df1afc73e35a074c8d18898371f177344cd939ca1ed2690476a706242631bf`
and `1b0178e09866961e2f388cc05ee580fa0993a93e30282a6f745ee03a0685a8c1`.
For x below $61, the source clears $202c8, $222a2 and $20a13 before
reaching $22354. Other branches are selected from owned state and stop
before the corresponding service. Eon requires an actual host button
event and reuses the last matching hover result without changing its
coordinates. The test deliberately supplies different button coordinates
to verify that the owned motion position wins.

For the source action-table index 1, the owned $2238e call selects
$23f60 with return address $22390. The $2238c/4, $212b4/4,
$23f60/24, $2021e/12 and $20258/30 windows hash to
`7a69552dcea15225c5ea0b2f2c0fae5e88979101583599de4633473b733fd9b6`,
`5d025ca146588bda6d666d60cbd60b6e4d9e97bca09ad08fc9f783e7be25bcad`,
`13bbecb5651d1a609b66c125e889c4081d6a30532af2d59b089b1c6c9182c0e8`,
`87fc038aef3f6ba811dfa5517c5e681031db7919d869bc11573092f756e0ef6a`
and `98ec05a7bd2fa7ca0f9d02ac74b3f7cee701915b09c795eef47af2d108328dea`.
With the owned sprite gate zero, $20258 returns and $23f66 copies
the button's y word to $23f5e. The projection stops before $23f72.
Other target entries and the nonzero sprite path remain boundaries.

For the $223bc arm, the $223bc/48 window hashes to
`c262070934927dced361b0923bf0ab4c0f752af735f96af065874cd60f67908b`.
The Eon projection clears the word at $3f77c, reads the owned longword
at $222a2, and clears $20a13 only for the null-pointer fallback.
It stops before the indirect call at $223dc, recording its target
and return address $223de. Neither target execution nor a return is
assumed. The two pointer arms are tested with isolated input values
and the live original code.
