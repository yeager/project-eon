# Training unchanged adjustment

The bounded adapter follows the unchanged adjustment's return at $22390.
The byte at $222be selects $223aa or $22398, which calls $20aa6.
The latter uses $19d48 and $19d1a to derive the display cache at
$1be88/$1be8c. The adapter stops at $20ae2 when the cache changes and
at $2239e otherwise. It does not render the pending display or advance time.

The original ADF is read in place. The code windows at $22390 (32 bytes),
$20aa6 (22), $20abc (100) and $20b20 (64) are verified by SHA-256 in
the adapter. The test checks stale generation rejection and the derived
cache values on a private memory copy. No original execution is observed.

The no-change mode adapter then resumes the existing $1f3e0 input wait.
An actual held button remains pending until a later host event. The adapter
does not manufacture a release or advance the VBL clock. Its test checks
cache ownership and rejection of the changed-cache branch.
