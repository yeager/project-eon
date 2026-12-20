# Millennium DOS explicit INT 1Ch delivery

The coordinator exposes an opt-in initialization and delivery boundary.
It requires the active runtime generation, an installed Eon timer hook,
explicit host BIOS shift flags, and contiguous delivery IDs starting at 1.
No clock is started by either call. The virtual keyboard ring is initialized
only when its bytes are unowned. Reset revokes the policy and delivery IDs.
An optional host shift-flags value is applied atomically with delivery.

The English executable has SHA-256
`427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`.
The default timer pair at $40d9 is $0444, $4f45. The $4f45 span of 127 bytes
has SHA-256 `65b60f42a40f17d6dd966b6c38c00592b0642b6fd8285daf81f8aa77c4d4c063`.
The handler at $41ac increments $40ed once per delivery and dispatches
the selected callback when $40ef reaches $40f1 and the busy and pending
flags permit it. The default callback advances $da15, carrying into
$da14 and the date fields using the month table at $4ef3. The source
clears the status selector and marks a pending change. The F9 and F10
callbacks are temporary schedules; $4111 restores the saved counter and
default callback pair when the button is released.

The bounded service accepts the idle map return at $76e9 and the active
F9/F10 call at $73cc. It rejects unsupported callbacks and missing owned
state. The host owns delivery and interrupt-frame policy. BIOS flags and
timer cadence are Eon compatibility inputs, not observations of the
original machine. See [the standard PC policy](STANDARD_PC_INT1C_POLICY.md).
