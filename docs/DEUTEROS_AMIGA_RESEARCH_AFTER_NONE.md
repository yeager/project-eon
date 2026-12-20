# Deuteros Amiga Research after None

The source at `$2534e..$25373` compares the progress byte at
`(A0)+2` with the last displayed byte at `(A0)+5`. For the admitted
Research path, A0 is the restored pointer from `$19d24`, `$19dfc`.
The 38-byte code span has SHA-256
`461859409fd74b2d8b1a183fa81df9ebac16719176e51a378a2b83ec21b297af`.

A change stores the byte and jumps to `$25298` to redraw status.
An unchanged value of two branches to `$25374` for the marker service.
Other unchanged values clear the text flag and return at `$25372`.
The model stops at these boundaries and does not manufacture input.
The test helper accepts the actual post-None memory and uses private
copies for the other branch conditions.
