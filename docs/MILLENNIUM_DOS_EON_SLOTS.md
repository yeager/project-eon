# Millennium English DOS Eon slots

The file panel's $7511 and $7519 callbacks enter $c958. The owned
continuation selects one of the four $c60c-based filenames, reaches the
create/open wrapper at $0557/$053a, and records the returned AX at
CS:$da00. The runtime checks the original executable hash, live code,
selected record, slot, mode and filename before admitting the transition.

Eon uses four process-local slots. The store never opens a DOS filename,
original archive or host path. Slots are lost when the application exits.
An empty slot returns the Eon virtual file-not-found result (AX=2, CF=1).
The reference scan of original data is independent of these slots.

Save capture requires the complete owned $c6ea writer projection. Missing
bytes reject the request without changing the slot. The writer projection
represents the serialized stream, including its non-inverse scratch
contents. The successful writer continuation applies the surviving
$db47 and $c56c scratch writes, then models the $c7e4 return after
the virtual close. The final scratch consists of 76 bytes from
$c6c3 and the remaining 76 bytes from $c6a9.

Load uses only an Eon-captured stream. The synchronous virtual handle is
1. The live $112/$114 far pointer must identify a separate, fully owned
destination. Eon explicitly selects forward string operations and
models the virtual close. The original direction flag is unobserved.
The existing atomic transaction verifies ownership and code, including
the post-close effects. The $c955 continuation rebuilds the $9cdd
indexes, and both paths use the verified $c958 dispatcher return
frame. The hidden-cursor call at $c979 returns immediately.
$c97c consumes the logical $76e9 return and jumps to $7455.
The $7455 prefix restores the saved hit-list fields and $0b0c
sets the virtual mouse bounds. The next boundary is the $746e
graphics call to $7b47. Missing allocation or destination ownership
rejects the load without publishing partial memory effects.
The $746e call selects the single $7b43 entry and redraws through
$7948. The $7471 continuation preserves the hidden cursor state,
copies the $5fe6 background to $6092 and runs $6a85. The $7480
and $748a calls process 9 and 29 entries through the existing
$613c/$3f6a helpers, followed by the second $6a85 pass.
$749e rebuilds the hit list through $5bf5. The $74a1/$74a4
tail enables the cursor and waits for input release, and $74a7
uses the owned cursor renderer. $74aa returns through the
$7617 tail jump to the $d3d8 status update. The runtime requires
owned code and state throughout. Screen and cursor services retain
their existing display and input boundaries.

Empty-slot error handling stops at $c657. Slot contents remain
process-local and capture requires the complete writer projection.
An interactive end-to-end save/load on a fully initialized game
remains to be verified.

The focused slot-store fixture uses the admitted executable as code and
synthetic owned memory to check complete capture, rejection, rollback and
restoration. It does not supply or replace original game assets.
