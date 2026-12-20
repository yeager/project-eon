# Deuteros Amiga Research selector continuation

The English Disk 1 ADF SHA-256 is
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`.
The inspected title addresses map to ADF offsets by adding `0x5b000`.
These transitions follow static disassembly and existing owned state.
Original execution has not been observed.

After the Research action returns, `$22390` calls the mode service and
the input wait. The branch at `$223ba` enters the hit-map selector
`$223f0` when original input bit 1 is clear. The selector reads the
existing pointer coordinates at `$1ffc8` and `$1ffce`. The isolated
adapter runs the existing hash-bound selector with those coordinates
immediately after the admitted release, even if the pointer is stationary.
It preserves the hit service's sequence and commits memory and hit state
together.

An unchanged selection can enter the existing selector-return model.
A changed nonzero selection can enter the existing highlight model, which
stops before the text service at `$2248c`. Further text and input processing
remain separate. A changed zero identity has a distinct source branch and
is not admitted by the nonzero highlight adapter.

When bit 1 is set, `$223bc` clears the mode word, selects the live
`$222a2` pointer or the `$36a8c` fallback and stops before the indirect
JSR at `$223dc`. Its return address is `$223de`. The fallback also clears
`$20a13`. The adapter does not execute the selected target.

The focused tests require genuine owned source and selector state.
The alternate-branch test explicitly supplies input and a null pointer as
test conditions. The adapters are isolated until runtime integration.
