# Deuteros Research marker text

The `$9c` stream has two bounded printable runs separated by position and
foreground controls. The English runs begin at `$1cfbf` and `$1cfd1`;
the German runs begin at `$1d0b3` and `$1d0c6`. The Disk 1 offsets,
lengths and proposed stable keys are in
`deuteros_amiga_research_marker_text_definitions.hpp`.

The isolated renderer verifies the full selected stream, font and glyph
routine, then applies each run using the owned four-plane display and
foreground mask. It stops before the next position control. The original
glyphs remain the preservation image. The returned localization result
uses the shared game-text selection API.

The definitions are registered in the central game-text table and all
shipped PO catalogs. The renderer fails without changing memory if
localization cannot admit a source. Runtime integration and the remaining
controls after the second run are pending.

The test helper verifies all source ranges against the pinned disk and
checks the central definitions and both runs.
