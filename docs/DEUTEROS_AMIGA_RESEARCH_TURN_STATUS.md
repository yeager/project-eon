# Deuteros Amiga Research turn status

The English Disk 1 ADF SHA-256 is
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`.
Runtime addresses below map to ADF offsets by adding `0x5b000`.
The static caller at `$23cf6` invokes `$2364a` after the active
`$23ca8` service has passed its service, countdown and cancellation gates.
The caller also invokes other simulation services. Their effects and the
delivery of a game turn are outside this model.

The 12 bytes at `$23cf2` have SHA-256
`822ee0ca3f13e84b54bcdaf80a713564f55854a5c30dd1e239b8dbdcd4da60b8`.
The 0x126 bytes at `$2364a` have SHA-256
`1e691124021b340c7f41d246d82cd922a82e2fa8fc04e15f3d66e5d9b8ee2497`.
The routine reads the active project from `$19dff`, the technology word
from `$19dfc`, and the corresponding project and technology records.
It updates the fractional progress and, on carry, can advance the
project progress by eleven. The bounded model supports IDs through 170,
consistent with the technology table span ending at `$19d12`.

At `$236e6` project completion needs further services. The model stops
before them and retains the preceding fractional update. It does not
select a project, deliver a turn, or simulate completion. The generation
and turn numbers identify Eon effect batches. Their delivery must be
established by a future source-bound caller.

The focused test starts from the genuine title image and uses explicitly
controlled state in private memory copies for carry, completion and idle
cases. No original execution is observed.
