# Millennium English DOS in-memory load transaction

The transaction models the successful $c814..$c955 path after the
version check at $c7fe..$c813. The save session validates the exact
$2542-byte format and version. The live version word at CS:$2fb0
must also match. The caller supplies the far pointer, clear direction
flag and the handle of a returned DOS close. The pointer and handle
must match the live CS values. The far range must be separate from
CS and video memory. The caller remains responsible for allocation
lifetime and for establishing that the close returned.

The first stage models the surviving effects of the prefix, direct
and far transfers, the five interleaved words, the 61 words copied by
the five $c875 loops, and the 38 secondary rows at $c8b6. It retains
the prior CS:$da05 byte as $c826 does. Reused scratch has the contents
of the $c8a9 read at the end of this stage. The subsequent $c8ce,
$c8f2 and post-close helpers model their respective effects, including
the conditional row-byte changes. All stages run on a private
copy-on-write memory snapshot. Any failure discards that snapshot.

This model requires all accessed destinations to be owned already.
It does not perform DOS I/O, allocate memory, model failed reads,
execute instructions or continue at $9cdd. It is not a full machine
checkpoint. The fixture checks late failure rollback, invalid external
inputs, agreement with the independently composed projections, and
the additional 23 words in the four smaller $c875 loops.
