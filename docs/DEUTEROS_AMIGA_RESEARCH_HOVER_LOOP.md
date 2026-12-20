# Deuteros Amiga Research hover loop

The English Disk 1 ADF SHA-256 is
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`.
The inspected title addresses map to ADF offsets by adding `0x5b000`.
The following is a static, source-bound projection.

The changed nonzero selector at `$2248c` tail-jumps into `$1fb9a`.
After the text terminator, `$1fbae` restores D0 and `$1fbb0` returns
to the caller at `$4057a`. The `$23e4e` service can take additional
paths. The isolated continuation admits only clear `$20291` and
`$20290`, then follows the timer and display tests in `$40580`.
It stops at the timer service `$405b6` or display service `$405d0`
when required.

With the display flag clear, `$40638` calls the response queue. If
`$1eed6` is zero, the helper returns a zero low byte, the branch at
`$4063e` reaches `$40670`, and execution returns to `$40574`.
Nonempty queues remain at `$40638` for the response service.
The next left press can enter `$222cc` through `$222c0`. The
click adapter requires a later owned host event and matching selected
coordinates. It runs the existing button prefix and, for admitted table
targets, the existing pre-dispatch service. It stops before the action
call at `$2238e`. Targets outside the verified table remain at the
button prefix.

The live runtime admits the empty-queue continuation and routes subsequent
motion and left presses through the source-bound selection and button paths.
Mapping SDL motion to the pointer words is Eon host-input policy. The
adapter requires a later owned event and matching selected coordinates.
The focused tests require genuine selected text and owned memory. The live
click test applies when the empty-queue continuation is available.
Nonempty response handling, display service, timer service, and
action-specific continuation remain explicit boundaries.
