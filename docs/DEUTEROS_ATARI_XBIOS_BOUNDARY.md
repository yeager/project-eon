# Deuteros Atari ST display boundary

The Replicants Disk 1 state-1 source branches from +`$48000` to
+`$489c6`. The 18-byte setup has SHA-256
`a07c7766104d5bf581862d24de4e594b60414625824e8360b1677cf92e88c6f3`.
It pushes a longword of `$ffffffff`, duplicates it with `MOVE.L (SP),-(SP)`,
and pushes selector 5 before the trap. These instructions push 10 bytes.
The following stack adjustment is 12 bytes. The additional word is outside
the verified setup.

The bootstrap checkpoint exposes these source arguments and an
`awaiting_state1_xbios` boundary. This is a static source checkpoint.
It supplies no XBIOS result, emulated stack, or display state. The caller
stack and service return remain unverified.

The conditional post-trap source prefix at +`$489d8` has 36 bytes and
SHA-256 `be50ad712693b0a3b85a5ed09200bf118302fb26113c41d2b2bb551faa1c9879`.
It writes byte 2 to `$484`, saves the words at `$8240` and `$825e`,
then writes `$777` and zero respectively. The static continuation parser
validates this prefix and stops at +`$489fc`. It performs no hardware
writes and does not establish a successful XBIOS return.

The bootstrap session exposes the continuation only after a caller supplies
an explicit returned selector-5 observation. Other selectors, pending
observations and repeated returns are rejected. The coordinator forwards
observations only for an active Deuteros Atari session. This records the
caller's observation and exposes source metadata, without invoking XBIOS
or changing hardware state.
