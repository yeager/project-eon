# Deuteros Atari ST introduction raster

The Replicants Disk 1 leaf with SHA-256
`aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee`
contains the state-1 range at disk offset `$55800`. Its destination in the
verified load plan is `$b000`. The offsets below are relative to that range.

The 18 records in `[$48006,$48442)` have SHA-256
`033a23650e837dabbd4d55a851b7ce1c7ca7eda22cb78c5ef2e55949cbd736dc`.
The raster routine in `[$48442,$4854c)` has SHA-256
`263c87cccbbd675ae19bc10261684cada055e3fbcad5d7644475f4b616789394`.
The 96 glyphs in `[$48550,$489d0)` have SHA-256
`7084697b2b6ade28845b9c5b12415d91f28dae593de73fdf56a0c0a6f9eeef05`.

The bounded native helper follows the record coordinates, aligned terminators,
glyph column words and four-plane OR operations into a caller-supplied
32000-byte screen. A zeroed screen produces SHA-256
`d9260d69605b96b17c865337f5f34e487fa0d1362f6b6e63a071c7083996ceec`
for these 18 records. The test also checks that pre-existing pixels survive.
This is a reproducible raster calculation and has no captured execution claim.

The caller requests a further record at `$48442`, where the verified record
window ends and code begins. Its destination is unproven, so the helper stops.
The source screen pointer, prior display state and Setscreen return remain
unestablished. The helper is disconnected from the visible runtime. Publishing
text requires stable localized presentation keys in every shipped catalog.

The separate checksum inspection pins the source window `[$489fc,$48a42)`
with SHA-256 `d05b32c80c12c551a9e398a3fdf715b606010a5cd263e57b0709972eb6cfe26f`.
The initial branch enters the counter before the byte loop, which processes
`$43b` bytes starting at `$48006`. The unmodified source yields `$7ae26af7`
and selects `$48a42`. The test also checks a modified input and rejects changed
checksum code. The preceding keyboard service and subsequent display restoration
are outside this inspection.

The isolated virtual-display adapter accepts caller-owned screen addresses,
palette, screen bytes and the stack word at the source's Setscreen setup.
The [TOS.HYP screen function reference](https://freemint.github.io/tos.hyp/en/Screen_functions.html)
specifies Setscreen's logical address, physical address and resolution
arguments, with -1 preserving each corresponding value. Setscreen is void.
The source at relative $489c6 supplies two -1 addresses, while the
resolution word comes from the caller's stack. The adapter admits only
an explicitly supplied low-resolution word, equal aligned screen addresses,
and a complete caller-supplied palette and 32000-byte screen. Its virtual
return is Eon policy. It applies the source-bound changes to colours 0 and 15
and renders the 18-record partial raster. It does not derive original
hardware state, select the boot branch, or establish that the original caller
reaches this service. The test uses explicitly controlled display state.

The checksum match at relative $48a40 branches to $48a42 after
the GEMDOS selector-7 call at $48a18. The eight-byte call setup
has SHA-256 `fec620968d2ec9ad9f0b9574129f065ba2ef159a88bea060fc48e5f3831c1887`.
The 14 bytes at $48a42 have SHA-256
`839cefdcd6a610f7e57efb83f9d636533dbfc3b782b490b48180590b84eb35fa`.
They restore two saved palette words and load the next call pointer
from $47a. The isolated adapter requires an explicit Eon-owned keyboard
return and the previous virtual display state. It stops before the
indirect JSR at $48a52. The pointer and its callee remain unestablished.
The test uses controlled display state and does not claim an original TOS run.

After an explicitly observed return from the target read at $47a, the
JSR and short branch at $48a52 have SHA-256
`e9bcbb35c8f179981cf0d243684b1cc84af9396e873898796be05d656f41c610`.
The preceding $10-byte span at $48a42, including the vector load, hashes to
`b3015f1860be0018e63b65059a3c39f4abb8a72304793042d5dad1a29e285b68`.
The 12 bytes at $48a68 hash to
`83d532428730b46895ab0e28df60e265c666819d32ddf89768ae06377ce4bb8e`.
They initialize D5, D6, D7 and A6 before the first stack push.
The isolated projection requires a matching, even 24-bit target and an
explicit return receipt. It stops at $48a74 and supplies no firmware result
or subsequent disk read.

The $3e-byte span at $48a74 hashes to
`e27720cd141c44b3666c56ac96f415626184cd25f6cf37065b1783970d7fd2dd`.
It pushes a screen address and seven return addresses. The RTS chain
consumes those seven addresses before the argument pushes at $48a9c.
The isolated projection requires an explicitly writable, aligned stack
range and records the ordered writes through the selector-8 setup.
It stops before TRAP $e at $48ab2. The exception frame, service return
and disk contents are outside this projection.

The caller cleanup and signed-word branch at $48ab2 have SHA-256
`96fc2381e0d334fa902bb8253849cd2ab1e0c9d515a3faa03d82f8d6c977b88a`.
The 12-byte success continuation at $48abc hashes to
`5160e369975cb6f29888ad1040909e75b9c28dcd573fc83feb78191d07187c88`.
The isolated projection requires a matching explicit trap-return receipt.
It models argument cleanup and the negative-word branch to $48ade, or
the A6 increment and DBRA fallthrough to $48ac8. It does not read a disk
or establish the original result. Both paths remain disconnected from the
visible runtime.
