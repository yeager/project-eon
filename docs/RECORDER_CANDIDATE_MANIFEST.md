# Experimental recorder candidate manifest

This manifest records the independently reviewed Millennium DOS v21 observer
candidate. It is provenance for a future pin decision, not an approval to
update a required digest or claim a recovered runtime path.

## Candidate identity

| Field | Value |
| --- | --- |
| State | `OBSERVER_FIX_REQUIRED` |
| Protocol | `v21-int93-installation` |
| DOSBox-X source revision | `234797680781567e18c374c9e62da24de5423db0` |
| Observer patch SHA-256 | `eb9f21bd22b6d7105137b1c0495d87b02a894d4a5a2d8533d1dce81ba6aa793c` |
| Candidate binary SHA-256 | `26acf29a06ef53abb876b04d155540e38370daf5beb85fc8c51ffcd08bb98fce` |
| Candidate binary bytes | `128754232` |
| Required pinned v21 SHA-256 | `18ec0ead7d08deeca694fbbe8155d5f5e6a99562adaea22fe914a691961fe1f1` |

The source tree, patch and binary remain in the scoped external cache. Neither
the candidate nor its source
is distributed, packaged or committed here.

## Rebuild record

The candidate was built on 2026-09-02 from the stated source revision with
`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`. `TMPDIR`, `TEMP` and `TMP` were scoped
under the scoped external cache's recorder-recovery build directory.
The static-SDL link used the configured DOSBox-X libraries plus a trailing
`-lGL`. A no-media `dosbox-x -version` smoke test with the observer output
variable set produced no sidecar.

## Pin decision prerequisites

The candidate remains rejected by the locator. A `PINNED_RECORDER` decision
requires all of the following, separately recorded and reviewed:

1. A reproducible build manifest with command, host toolchain and resulting
   binary identity, retained outside media and the repository checkout.
2. A protocol test that demonstrates the candidate's own bounded output on an
   approved non-media fixture or independently reviewed equivalent; synthetic
   sidecar-parser tests alone are insufficient.
3. An explicit release-identity and pin record that explains why this binary,
   rather than the currently required v21 executable, becomes the reviewed
   recorder for the finite protocol.
4. A final independent review of those records before any required digest,
   locator result or capture helper admission is changed.

## 2026-09-02 functional observer check

At the maintainer's direction, the candidate was run in the explicit
`--experimental-observer` no-input mode against the recognised, read-only
English Millennium DOS archive. This run is intentionally not recovery
admissible. Its external receipt directory is
the scoped external cache.
It retains the exact candidate identity and archive identity, then stops at
the console safety cap: `exit_status=125`,
`termination_reason=console-safety-cap`, and 67,189,702 console bytes with
SHA-256 `043006dbf5b63797b109b808edf9d498ab770778f5408cfba792d309bd9e7f61`.

The candidate produced neither the historical `events.raw`/`results.raw`
streams nor an installer sidecar before that boundary. The retained console
shows the same repeated DOSBox-X unhandled `INT 6` route documented for the
unmodified emulator. This establishes a concrete integration defect: the v3
patch was applied to a vanilla DOSBox-X baseline and does not include the
previous reviewed recorder's normal-core and default-callback observation
hooks. It cannot replace the required v21 recorder, and its state regresses
from static `INDEPENDENT_REVIEW` to `OBSERVER_FIX_REQUIRED` until a complete
base-recorder source/patch provenance is restored and independently reviewed.

## Base-recorder recovery search

The complete base-recorder patch was not present in the reachable Project Eon
Git history, unreachable local Git objects, or the external recorder cache.
On 2026-09-02, the project's retained GitHub Actions artifact inventory was
also searched; it contains application/package and Gitleaks artifacts, but no
DOSBox-X recorder binary, source tree, or patch payload. This is a negative
provenance result, not permission to reconstruct guest behaviour or relax the
pinned-recorder admission rule.

## Experimental TITLES DOS-service return observer

This is a separate Linux-only diagnostic build from the same DOSBox-X source
revision. It does not replace v21 or either candidate above. It records a
bounded, raw pre/post register tuple only for five exact `TITLES.EXE` software
INT 21h call sites and their normal-core returns. Its existing binary is
no-input only. A separately patched and rebuilt successor will observe only
SDL-delivered key events and is still experimental and never
recovery-admissible. Such a receipt does not prove physical origin, guest
delivery, guest acceptance or gameplay semantics.

| Field | Value |
| --- | --- |
| State | `EXPERIMENTAL_DIAGNOSTIC_ONLY` |
| Protocol | `millennium-dos-en-driver-load-return-v1` plus `titles-dos-result/v1` sidecar; SDL successor uses `millennium-titles-dos-service-returns-v1` |
| DOSBox-X source revision | `234797680781567e18c374c9e62da24de5423db0` |
| Applied source diff SHA-256 | `2de7f2d25e67243fa6730adf222eebfed6a4c5c4ea7b96e46a7933ae71dab718` |
| Binary SHA-256 | `65da00a037f7127a8b8830c7e233a8b9b9fd02c5f4e4c3de63b2f320871cdc97` |
| Binary bytes | `120686664` |
| Required v21 SHA-256 | `18ec0ead7d08deeca694fbbe8155d5f5e6a99562adaea22fe914a691961fe1f1` |

The source, the applied patch (`applied-source.patch`), build logs and binary
stay under trv2's external cache. A neighbouring file named
`dosbox-titles-dos-result-v1.patch` has a different hash and does not match
the built source diff; it is not build provenance. The candidate is available
to the recorder locator only when `--experimental-observer` is explicit. Its
receipt schema reuses v22 and binds the extra sidecar by hash, size, site
grammar, event count and terminal flush state. Ordinary receipt verification rejects all experimental runs;
the explicit experimental verifier switch checks integrity only.

### Opt-in SDL host-input successor

| Field | Value |
| --- | --- |
| State | `EXPERIMENTAL_DIAGNOSTIC_ONLY` |
| Protocol | `millennium-titles-dos-service-returns-v1` |
| DOSBox-X source revision | `234797680781567e18c374c9e62da24de5423db0` |
| Applied source diff SHA-256 | `7f2b52802dfcc808b961196026dee0bc74d6c59ec2f503493f75c06e2c6d5861` |
| Candidate binary SHA-256 | `a64c3b7046e989a5b3f54b6fccc658a9068de56ce244de87c26246f65ca73fc5` |
| Candidate binary bytes | `120707872` |
| Exact external candidate path | `/home/trv2/.cache/project-eon-tools/millennium-titles-dos-result-v1-20261127/candidate/dosbox-x-input` |
| Matching build output | `source/src/dosbox-x` (same digest and size) |
| Non-matching sibling | `candidate/dosbox-x` is the no-input predecessor, SHA-256 `65da00a037f7127a8b8830c7e233a8b9b9fd02c5f4e4c3de63b2f320871cdc97` |

The SDL event-loop observer buffers key-down/up fields only after SDL delivers
an event, then flushes the bounded receipt once at shutdown. It has a
256-record cap and a terminal count/overflow footer; it
does not claim that an event came from a physical keyboard, reached DOS or
was accepted by the game. The existing no-input protocol and its binary pin
remain unchanged. The successor is listed only in the explicit experimental
locator path and cannot produce recovery-admissible receipts. No capture has
been run with original media or game execution.

## Experimental Millennium video INT 91h / BIOS INT 10h observer

This separate Linux-only DOSBox-X observer is registered for explicit
experimental receipt validation only. It is not in `RECORDER_PROTOCOLS`, and
the normal capture verifier rejects its receipt for recovery.

| Field | Value |
| --- | --- |
| State | `EXPERIMENTAL_DIAGNOSTIC_ONLY` |
| Protocol | `millennium-dos-video-function-zero-v1` |
| DOSBox-X source revision | `234797680781567e18c374c9e62da24de5423db0` |
| Complete source diff SHA-256 | `5e264fd9edd41e28d903581a392c0308feb39cc53f4cf565366334cc5245b61c` |
| Candidate binary SHA-256 | `4fbabdb3739365ec5b3d386a053fd68cf38ba11e2b11ff764e4b5667a293174a` |
| Candidate binary bytes | `120750136` |
| Build host/toolchain | trv2 x86_64 Linux; g++ 15.3.0; DOSBox-X 2026.08.02 SDL2 |
| Build action | `make -C src -j2`; successful link recorded in external `build-review.log` |
| External source tree | `/home/trv2/.cache/project-eon-tools/millennium-video-int10-observer-v1-20261127/source` |

The host-only observer checks the exact English title image, its first
`INT 91h` call, the IVT target, and the complete EGA640/MCGA driver hash. It
records only the function-zero BIOS `INT 10h` entry/return sequence and title
return with a finite event cap. `begin_load` resets the observer state between
DOS launches, and a terminal footer marks overflow or protocol errors as
incomplete. The external source diff passed Git whitespace checks and the
binary linked successfully. An independent static re-review checked the final
source diff and binary identities, confirmed the reset/error-footer fixes,
and found no additional correctness defect. No media capture has been run. A capture requires the experimental
locator result, an explicit experimental runner invocation, and visible
manual input. Even a valid receipt remains diagnostics-only and cannot
authorize native BIOS results by itself.
