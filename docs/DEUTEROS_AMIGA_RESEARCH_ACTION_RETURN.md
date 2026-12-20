# Deuteros Amiga Research action return

The original English Disk 1 ADF has SHA-256
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`.
The inspected title-stage addresses map to ADF offsets by adding `0x5b000`.
This is static disassembly evidence, with no observed original execution.

The Research indirect call at `$2238e` returns to `$22390`. Its target
`$255c0` calls `$25240` at `$255ca`. The status suffix ends at
`$253ac` with RTS, returning to `$255ce`. The action clears `$1f98c`,
sets `$1be86` to 1, writes word 5 to `$22d34` and longword `$21684`
to `$222b2`, then returns at `$255f0`.
The isolated model requires matching entry and suffix receipts and checks
the owned code and cursor before publishing these writes.

The dispatcher tests `$222be` at `$22390`. A set gate branches to
`$223aa`. A clear gate calls `$20aa6`; mode 1 derives its cache values
from `$19d48` and `$19d1a`. An unchanged cache returns to `$2239e`.
A changed cache stops at the drawing call `$20ae2`. No drawing completion
is inferred by the return model.

At `$2239e` the dispatcher calls `$1f3e0`, which waits while either
low button bit is set unless `$1ee16` bypasses the wait. The subsequent
`$2022a` calls `$20238`; an inactive sprite stops the isolated model at
that service boundary. With an active sprite, the routine clears
`$1ffd9` and the dispatcher clears `$222be`. The `LSR.B #2` at
`$223b8` tests original bit 1 in carry, selecting `$223bc` when set
and `$223f0` otherwise. A waiting receipt requires a later host event.
The helper stops before selector handling or alternate dispatch.

The ordinary unchanged None path also returns through `$25372` to `$255ce`.
The live adapter validates the after-None and text receipts, unchanged
progress, cursor and `$2534e..$25373` source before sharing the dispatcher
return. The 0x26-byte span has SHA-256
`461859409fd74b2d8b1a183fa81df9ebac16719176e51a378a2b83ec21b297af`.
The live test requires the initial None path to reach the input wait.
A changed mode cache still stops at `$20ae2` before the drawing service.
Other status branches retain their existing boundaries.
