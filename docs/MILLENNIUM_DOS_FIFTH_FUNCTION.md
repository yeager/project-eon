# Millennium DOS fifth-function native continuation

English `2200AD.EXE` SHA-256 `427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`
maps dispatch index 4 to `$7597`. The handler loads AL=2 and calls
`$7599->$be28`, `$759c->$0b9d`, `$759f->$4bf7`, and `$75a2->$0b76`
before returning at `$75a5`. The bounded EGA bulletin path renders the
verified prefix, waits for host input, restores the saved planes and waits
for release. The detailed source and remaining branch boundaries are in
[PRESERVATION.md](PRESERVATION.md).

The shared bulletin routine also serves the busy F9/F10 path. At
`$be3c` it visits eight six-byte records at `$da46`. Each iteration
sets the colour and cursor even for an empty record. The admitted type-two
case reads its name from the bank at `[$0116]`. The style word is then
passed to `$0666` at `$be9d`. Styles `$0150` and `$0151` select
the research and production completion suffixes respectively. The
`$0157` call occurs only on the separate high-byte-`$ff` branch at
`$be90`. Other record kinds and styles remain explicit boundaries.

The English bank SHA-256 is
`1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d`.
The suffixes start at file offsets `$1c0f` and `$1c22`, with SHA-256
`ea631a84c3dc5598089e156f64bcad836213f89551724ac3691ea797764647e4`
and `40a4b87e98f18422571e469184ae28e7b0fa07ab681a76d245b9bd9bf8e3e5cd`
for the unterminated strings. The native source remains unchanged.
