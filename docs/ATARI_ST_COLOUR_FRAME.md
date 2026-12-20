# Atari ST colour frame conversion

The bounded presentation converter accepts exactly 32,000 bytes of owned
screen memory and sixteen ST palette words. Low resolution uses four
interleaved big-endian plane words per group of sixteen pixels at 320 × 200.
Medium resolution uses two plane words at 640 × 200. The converter reads the
most significant bit first and expands each three-bit RGB component to
eight bits for SDL presentation. Unused palette bits are ignored.

The layout follows the [Atari ST hardware specification](https://www.cpcwiki.eu/imgs/b/b1/Atari_ST_-_Hardware_Specification.pdf).
The converter does not establish a game screen, palette, display mode or
historical TOS return. A runtime caller must first establish ownership of
those values. Monochrome mode is outside this converter's scope.

The synthetic unit test checks plane significance, word and scanline
boundaries, palette conversion, both colour modes and invalid input.
