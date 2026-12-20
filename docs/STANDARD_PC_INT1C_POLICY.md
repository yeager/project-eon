# Standard PC INT 1Ch delivery policy

The optional Eon host clock uses the standard PC PIT channel 0 frequency
of 1,193,180 Hz and divisor 65,536. IBM's
[PS/2 and PC BIOS Technical Reference](https://bitsavers.trailing-edge.com/pdf/ibm/pc/ps2/PS2_and_PC_BIOS_Interface_Technical_Reference_Apr87.pdf#page=22)
describes INT 08h calling the INT 1Ch user routine each timer tick.
This is a standard-PC compatibility policy. The Millennium executable
establishes its installed vector and per-delivery counter behavior, not
the historical machine's PIT programming or observed delivery cadence.

The clock accepts monotonic nanoseconds and a nonzero active generation.
It preserves fractional phase with integer arithmetic, delivers at most
eight interrupts per advance, and discards excess whole ticks. Sequence
IDs increase only after acceptance. A rejected delivery suspends the
clock without queuing a replay. Suspension discards elapsed time and
fractional phase while retaining IDs for the same generation. Reset or
a generation change starts a fresh sequence. Backward timestamps do not
move the baseline.

While the active map is between safe delivery boundaries, the host may
retain up to eight pending ticks. They are delivered when the next
supported boundary becomes ready. Pausing discards the pending ticks.

The SDL host opts into this policy in Modern mode for the supported
Millennium DOS map boundaries. It suspends delivery when the window loses
keyboard focus, the settings dialog is open, or the runtime is outside
those boundaries. SDL modifier and lock states supply the BIOS shift flags.
The host does not schedule this policy in Original mode.

The caller must validate the live installed vector, owned BIOS and game
state, interrupt frame, and supported callback before accepting a
delivery. The clock does not implement BIOS, invoke a previous handler,
or schedule itself. A host should suspend it when the session is inactive
or paused.
