# Millennium English DOS file-access dispatch

The eight records at CS:$321f..$325e have stride 8. The first
four carry slot contexts 1–4 and callback $7519. The next four
carry the same contexts and callback $7511. The source hit test at
$75c8 and selection update at $7677..$7689 populate $75a9,
$da13 and $75aa. At $76cf the selected callback is invoked after
the preceding display calls. These records describe the mouse
rectangles and do not by themselves establish that a click occurred.

The isolated callback helper requires the caller to establish entry,
checks the selected record against the active hit-test lists and
verifies live code and data. $7511 writes zero to $6e92 for save;
$7519 writes one for load. Both jump to $c958.

After the $bd7 call at $c958 returns, $c95b decrements the one-based
slot at $da13. The $6e92 branch selects $c6d5 for save or $c7e5
for load. Both use a 13-byte filename stride from $c60c and write
the pointer to $c640. The save path calls $0557, which requests DOS
create with truncation. The load path calls $053a, which requests
DOS open with access mode 2. The helper stops before either DOS call.
Its caller must establish the display return. No file is opened,
created or modified.

The focused fixture covers all eight records, both operations,
filename pointer selection and rejection without mutation. Live
mouse polling, callback entry, DOS return handling and resumption
remain separate integration requirements.
