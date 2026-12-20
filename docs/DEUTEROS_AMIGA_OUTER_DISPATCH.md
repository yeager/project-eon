# Deuteros Amiga outer dispatch

The selector-3 title-load copy maps ADF offset `$15dd8` to
`$1c5da`. The two-byte word is `$0d22`, SHA-256
`a0e97c769a9280a892bf809b69765cfa76a5d8f1527f450861a0337987df0ceb`.
The dispatcher doubles index `$ac` and adds the signed word to
`$1c482`, giving `$1d1a4`. Odd byte-stream addresses are valid.

The previously recorded `$7a75` word and `$23ef7` target came from
the incorrect `$14000` disk extent. They do not establish the
selector-3 outer path. The current native title path stops at the first
opcode `$11` call before reaching this outer dispatch. The prefix-only
host test has no title-load selector or copy and retains its separate
pre-copy target `$1d0b5`.
