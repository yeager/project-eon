# Training rectangle six

The Training rectangle table at $215b6 contains seven records. Record six
at $21600 selects identity 2 and index 21 within x=[232,246), y=[128,133).
The table entry at $21304 points to $241ea. The table and caller are
hash-bound by the isolated adapter.

The callback calls $3f780, then selects the viewport at $12e12 and toggles
$241e8 with XOR 1. The resulting zero branch selects $1ed24, and the
nonzero branch selects $1ed4c. It passes count 5 to the graphics.library
vector -$c0 at $24214, with return address $24218. The adapter stops
before that service and does not claim an observed palette change.

The caller must separately establish the selected record, dispatch
descriptor effects and actual host press. The adapter admits only the
owned graphics token, source bytes, and the two bounded toggle values.
The test helper checks the resulting toggle and arguments on a private
copy and rejects an incorrect dispatch. Runtime integration and the
graphics service receipt remain separate work.
