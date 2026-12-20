# Deuteros Research marker progress

After the second text run, the selected `$9c` stream has a final position
control and terminator. The caller at `$2537e` consumes the adjacent
terminator and clears text mode. At `$25384` the restored Research pointer
supplies the progress byte at offset four. The numeric service at `$1fe88`
renders the decimal quotient and remainder, with the leading-digit behavior
controlled by `$1fe54`. Values of ten or greater also set `$202b8` to two.

The bounded model checks the caller, number service, glyph routine, live
cursor, masks and progress. It stops before the next glyph in the adjacent
localized suffix, with text mode set by `$1f9f6`. The source tail beginning
at `$1cfdf` or `$1d0d5` is transferred separately from the selected title
workspace. The suffix requires stable game-text definitions and all PO
translations before presentation.

The source helper and progress tests are isolated. Private fixtures cover
the formatting flag and progress values. Runtime integration and the
input path after the caller returns remain pending.
