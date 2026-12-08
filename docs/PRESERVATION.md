# Project Eon preservation record

This is Project Eon's durable evidence ledger. It makes compatibility claims
reproducible from legally obtained source media without committing or
redistributing commercial game data. Filenames are descriptive; SHA-256
content identities are authoritative.

## Principles

1. Original bytes are read-only evidence; importers never alter source media.
2. Real data always takes precedence. Synthetic assets, invented tables, and
   guessed mechanics must not replace original data that is present.
3. Unknowns remain unknown until supported by data, executable code, or a
   recorded observation of the original game.
4. Every decoded format becomes a bounds-checked parser tested against genuine
   media.
5. Original mode cannot change recovered simulation rules or saved state.
   Modern changes are allowed only when explicitly enabled and documented
   under the mode contract below.
6. This repository contains code, documentation, hashes, and newly created
   menu artwork—not commercial game assets.

### Millennium DOS eighth-function runtime boundary

The English eighth-table handler has an independently admitted continuation
for `$7306..$7319`. It can only be created from the authenticated post-overlay
`$d40a -> $76f1` boundary with scaled index 7 and exact handler `$7306`. Its
`$731a` preflight and `$09fa` helper remain explicit call/return boundaries;
the runtime does not turn separately recovered static preflight evaluators
into invented call results. See `MILLENNIUM_DOS_EIGHTH_FUNCTION.md`.

### Millennium DOS ninth-function runtime boundary

The hash-bound `$7339..$7381` continuation is admitted only from the active
`$d40a -> $76f1` dispatch at scaled index 8. It publishes exact runtime reads,
writes, calls, loop count, and the terminal `$73cc` jump as typed checkpoints.
It does not execute or infer `$73cc`; see `MILLENNIUM_DOS_NINTH_FUNCTION.md`.

The F9 jump target `$73cc..$740e` is now a separate exact-identity native
continuation. Active ownership requires the existing F9 session to expose its
`$7381 -> $73cc` handoff and a separate matching entry observation. The session
then observes calls `$7bcb`/`$a2a0`, byte `$da41`, the `$09fa` ZF/BL loop, and
either the short `$4111`/RET `$73e6` path or the guarded long path through
`$4111`, `$be28`, `$0b9d`, word `$07da`, `$0ae3`, and `$4bf7`. Only the literal
terminal writes `$da41=0` and `$da42=$80` are reconstructed. Call returns,
runtime values, flags, loop exits, and gameplay meaning are never invented.

### Millennium DOS fourth-function runtime boundary

The `$72f9 -> $ba5e` continuation requires authenticated dispatch index 3.
Its three literal writes are emitted only after their preceding exact call
returns; see `MILLENNIUM_DOS_FOURTH_FUNCTION.md`.

### Millennium DOS fifth-function boundary

The complete `$7597..$75a5` four-call chain is hash-bound and admits only
dispatch index 4. Each callee remains opaque; see
`MILLENNIUM_DOS_FIFTH_FUNCTION.md`.

### Millennium DOS third-function boundary

The hash-bound `$6faa..$6fee` continuation is admitted only for dispatch index
2. It stops before dereferencing original far pointer cell `$0112`; see
`MILLENNIUM_DOS_THIRD_FUNCTION.md`.

### Millennium DOS first-function boundary

The authenticated `$6f9a` handler and local `$771d..$7789` setup are admitted
only for scaled dispatch index 0. Original calls remain explicit return
boundaries; see `MILLENNIUM_DOS_FIRST_FUNCTION.md`.

### External replay checkpoints

Canonical frame, audio, state, and physical-input checkpoint bytes remain
outside the repository even after a capture becomes useful for recovery. The
`tools/verify_replay_fixture.py` admission tool binds one opaque external
payload to a recognised outer-release identity, an independently retained
capture receipt admitted by the corresponding capture verifier, canonical
checkpoint ordering fields, and the payload's own size/SHA-256. The receipt's
raw-byte hash and release identity must match the fixture. It does not open
original media or decode/execute the payload.
The format, safety limits, and explicit non-equivalence boundary are specified
in [`REFERENCE_TRACE_FORMAT.md`](REFERENCE_TRACE_FORMAT.md#opaque-replay-checkpoint-fixtures).

### Runtime release-identity boundary

The SDL-free `ReleaseRuntimeCoordinator` is the sole retained identity for a
live CLI or card-menu launch. It accepts a `ResolvedLaunchRequest` only when
game, platform, language, and outer SHA-256 all exactly match the attached
`ReleaseArchive`, then reopens and hashes that archive through the manifest
before retaining the value. It clears any prior identity before each acquire
attempt and on source replacement. A malformed, stale, or replaced archive
therefore leaves no active identity for a loader to consume.

### Direct-media evidence boundary

The scanner also recognises a loose physical-media leaf only when its exact
size and SHA-256 occur in the parser-profile manifest. Such an observation is
reported as **unbound direct media**, separately from recognised releases. It
does not create a `ReleaseArchive`, light a platform card, or permit a launch:
the same ADF, ST image, or DOS disk can occur in more than one container, and
one verified leaf does not prove that the complete original media set is
available. A future direct-media launch path must add a separately documented
complete-set identity (ordered members, hashes, platform, language, and
evidence) before it can reach `ReleaseRuntimeCoordinator`. No archive is
constructed, unpacked, copied, or substituted in the meantime.

### Split-container media-set boundary

Some legally supplied releases preserve each original disk in a separate ZIP
container.  A split-container release is admitted only when every declared
container occurs exactly once, its outer SHA-256 and size match, and that
specific container supplies its declared hash-addressed disk leaf at the
declared size.  The canonical ordered disk records are hashed as
`outer-sha256<TAB>outer-size<TAB>leaf-sha256<TAB>leaf-size<LF>` and bind to a
known logical release identity.  Discovery does not use filenames, does not
unpack disks, and rejects a partial, duplicated, repacked, or mixed set.

The first documented set is the English Deuteros Atari ST pair: the
Replicants disk 1 outer container
`a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93`
contributes `aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee`,
and the clean disk 2 outer container
`7842adb599dbc4cf79827e31e912740f259af45718c124d5806e1c8860f2253d`
contributes `5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193`.
The set digest is
`0a87871cdfc6e0f11c598b86be0726c842c2cdcb1cb7d0dba651f1d43b835ffa`.
Runtime admission reopens and verifies every container again, retaining only
transient in-memory decoded leaves; it never materialises original disks.
Discovery accepts arbitrary filesystem enumeration order and records the
manifest order. Runtime admission rejects a subsequent reordering of those
bound paths, rather than silently repairing the selected release descriptor.

The clean English Deuteros Amiga pair is bound the same way: disk 1 outer
`7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533`
contributes `6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`,
and disk 2 outer
`b98ee3c36141773485c5e03dd8bb4aa59784eaf08a1363fa6a2951a5eb5fdc0a`
contributes `99909db1e190be02e049084743af44f00e331be6bf2d97b4831ada5fe4c30b4a`.
Its ordered set digest is
`3d5dc5cf605f5b19a1ba42038321d79f9e4d35d3e56f7e4de90d8f732d8a8c45`.

### Millennium DOS installed-directory evidence

The user-supplied `millennium-return-to-earth-2-2` directory under the default
data root was measured read-only on 2026-09-02. It contains the 31 regular
files from the recognised English DOS archive, with every filename, byte count
and SHA-256 ordered lexically and serialized as `name<TAB>size<TAB>sha256<LF>`.
The resulting complete-set SHA-256 is
`d938cd6a611a83897a745b257a371613b73a7dddffb2d336ec2167a192803783`.
Its `MILL.COM`, `TITLES.EXE`, `2200AD.EXE`, `TITLE.LIB`, `GX.LIB`, video
drivers, VOC bank, and initial save hashes match the existing English DOS
parser-profile leaves. It is now a runtime admission source: the scanner only
recognises it after every declared direct child is a non-symlink regular file
with its exact byte count and SHA-256, and rechecks that complete set before
each runtime admission. The set digest is deliberately separate from the
logical English DOS release/profile identity
`e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123`; a
directory is never misrepresented as an outer archive. No ZIP is reconstructed,
and no source member is unpacked, copied, cached beyond the bounded lifetime of
the in-memory admission view, or mutated. Unrelated sibling files are not media.

The ADF reader follows the same rule: inspection code borrows bounded views of
a verified source image, while a long-lived native session takes ownership by
moving the already extracted image exactly once. It never creates a duplicate
whole-disk buffer merely to parse sectors or raw offsets.

The FAT12 reader applies the same ownership boundary to Millennium's DOS/ST
media: directory inspection and provenance parsing borrow a verified disk
image, while a session may take that image by move. A FAT cluster chain is
materialized only when a consumer explicitly requests its logically contiguous
file bytes; parsing the disk itself never duplicates the complete image.

`tools/extract_static_control_flow.py --dos-directory` applies this same
complete-set model to offline disassembly metadata. It reads the committed
direct-media-set ledger, rejects a relative or symlinked root, verifies every
declared direct child as an unchanged non-symlink regular file with its exact
size and SHA-256, verifies the lexical set digest, and only then decodes the
explicitly requested executable leaves in memory. Its sidecar labels this
provenance `verified-direct-media-member`, binds it to the logical release hash
and mandatory complete-set SHA-256, and never serializes a filesystem path,
source bytes, reconstructed archive, or
capture evidence. A partial installation, altered leaf, unknown release, or
requested non-member remains a preservation boundary.

The five current native bootstrap/opening adapters—English Millennium DOS/Amiga/Atari
ST and Deuteros Amiga/Atari ST—are SDL-free engine factories behind that
boundary. They select only their named hash-verified leaf and return no
substitute if the selected release, language, or leaf is absent. The English DOS
factory also retains the original `2200AD4.BIN` celestial-label table and
pointer-table topology as immutable source data; it neither translates those
bytes nor presents them as a recovered game UI. The Spanish image is
inspection-only and has no runtime factory. The English factory otherwise
returns parser-only title and startup evidence;
it neither executes
an unproven handoff nor changes source bytes. Their resulting objects remain
bounded bootstrap/opening evidence; moving them out of the SDL layer does not
execute an unknown ABI or claim game parity.

Admission is transactional. After either the outer archive rehash or complete
direct-set revalidation succeeds, the coordinator constructs one bounded
read-only `VerifiedReleaseMedia` view and uses that exact verified snapshot for
every leaf requested by the selected platform adapter. It is destroyed when
admission fails, or retained as the active generation's immutable media owner
after a successful admission. Runtime callbacks reuse that owner rather than
reopening the release path; it is revoked after dependent span-based sessions
and before the active launch identity is cleared. ZIP inventory likewise walks
only the admitted in-memory archive bytes. No archive is unpacked, written,
cached, or retained as a replacement data source. The
coordinator then publishes exactly one platform-appropriate engine adapter and
its launch identity together. A failed parser/leaf admission leaves no active
identity or prior adapter. SDL owns only renderer, audio-device, and host-input
resources; it borrows the admitted adapter and never reloads a release
independently.

`NativeSessionController` reaches the coordinator only through the typed
`LauncherRuntimeController` facade. That facade returns copied snapshots or
transient audio/event buffers and offers no coordinator reference, so the
launcher cannot independently acquire an adapter, reopen source media, retain
a mutable input session, or bypass the return-to-menu revocation order.

The controller also derives one SDL-free `RuntimePresentationSnapshot` for
each live, internally consistent session. It contains only the declared
native state, presentation boundary, capabilities, input-contract identifier,
and stable labels. Menu, rejection, teardown, stale-state, and invalid
declaration combinations produce no snapshot. This gives every platform a
single UI-facing boundary contract without handing SDL original pixels, audio
samples, paths, archive handles, adapter references, or a way to create an
engine state.

The F10 developer readout reports the result as **ready**, **not selected**,
or one of three deliberately non-sensitive rejection classes: **identity**,
**archive hash**, or **adapter**. It identifies the preservation boundary that
declined a launch without exposing a local path, archive member, original
bytes, or parser exception.

The profile-card page mirrors a failed final admission using that same limited
vocabulary. This gives the user actionable startup feedback before opening F10
while preserving the same no-path/no-member/no-exception disclosure boundary.

CLI and card-menu candidates both cross `admit_runtime_launch`: it resolves
the candidate through the scanner's exact identities, rehashes the selected
outer archive through `ReleaseRuntimeCoordinator`, and constructs one typed
adapter. A missing/stale candidate resets the coordinator; no prior runtime
can survive a failed later route. Renderer pack preflight reads that one
already admitted identity rather than resolving menu fields independently.

`--launch-check` exposes this same final gate as a bounded CLI diagnostic. It
requires an explicit game/platform, emits only game/platform/language and the
safe admission result, and exits before SDL initialization. It is not an
emulator, replay, renderer, input path, audio path, or save operation.
`--launch-check-json` writes this same minimal result as
`project-eon.launch-check/v1`; it includes the exact release SHA-256 and
explicit presentation and renderer-geometry choices plus the stable,
media-safe `runtime_rejection` code. It never exposes a local path, member
name, original bytes, or parser exception.

`--runtime-diagnostics-json` is the fuller active-native-session report,
`project-eon.runtime-diagnostics/v1`. It crosses that same explicit
game/platform/hash admission gate and exits before SDL initialization. It
adds the admitted adapter/boundary/capabilities and the selected release's
declarative startup, recovery, and function-map facts. It does not expose a
path, archive member, original byte, guest state, trace contents, emulator
state, or a route for executing original code. `runtime_rejection` is `NONE`
after a successful admission; otherwise it identifies only the native gate
class (launch identity, original media, capability, adapter construction,
input contract, child session, or lifecycle transition). It is not an emulator result or gameplay

`--native-step-diagnostics-json` is deliberately distinct from that static
report. It opts into exactly one bounded, already-proven native-driver pass,
then emits only driver identity, step count, stop address and whether the
result requires an external observation. It exits immediately and cannot feed
an observation back into the runtime. No SDL, emulator, input, audio, timing,
or save path is initialized.
state.

Before it exposes those provenance records, the diagnostics composition
validates the compiled startup-boundary, recovery-map, and function-map
declarations as one no-I/O contract. Recovery records are one-to-one with
parser profiles; startup records are one-to-one with recognised releases; and
function records must have unique IDs plus an exact release/profile binding.
An inconsistent declaration fails closed for diagnostics rather than becoming
a cross-release fact. These maps remain read-only preservation metadata: this
diagnostic validation does not execute media and does not change native
runtime admission.

For a corpus containing more than one release for a game/platform, automation
must pass both `--release-language` and `--release-sha256`.  They are one
four-field identity with game and platform, not independent display filters:
a language/hash mismatch is rejected before SDL initialization and produces no
launch-check JSON.  The genuine-media launch test exercises this contract for
each active-runtime archive. The co-installed Spanish Millennium DOS release
may be selected only for inspection; a default English selection is never
evidence that an explicit Spanish container was admitted.

The launcher carries the same provenance boundary before admission. Its
source identity is exactly game, platform, original-release language, and
outer SHA-256; Original/Modern/Custom presentation selection is not a source
change. Any change to one of those four source fields clears the separately
installed Modern-pack admission and invokes the full runtime reset before a
new card route can launch. Keyboard, gamepad, pointer, and touch all use that
same route. Its native data-source picker has separate explicit choices for a
directory and for one archive because the host API exposes those shapes through
different dialogs. The callback transfers only the selected path plus that
declared shape; the shared original-data-source classifier used by both GUI and
CLI accepts only a non-symlink directory or regular file and passes the
unchanged path to `ReleaseScanner`. It does not inspect, open, extract, cache,
or infer a release from the picker result. The scanner remains the sole
bounded, hash-addressed recogniser, so a selected regular file is only a
candidate until normal archive-size and SHA-256 verification succeeds.
Directory traversal applies the same non-symlink rule to every encountered
entry. Rejected links are counted only in the aggregate scan diagnostics; a
link target, its name, and any bytes outside the selected collection are never
opened or reported. `ReleaseScanSnapshot` is the one SDL-free diagnostic
projection shared by the card-menu `D` panel and `--inspect-json`: source
shape, scan phase/progress, aggregate rejection counters, and verified-release
count may be shown; media paths, filenames, archive members, and bytes may not.
If an incremental scan changes a previously unique platform into a
multi-release platform, Project Eon revokes its automatic release selection
and returns to the generated Original-release cards. Only a release identity
the user explicitly chose may remain selected across that discovery event; no
new container, language, or platform is substituted.

The generated macOS app bundle is smoke-tested before archiving with an empty,
isolated home directory. Its `--inspect` result must report the absent
`~/.projecteon` path without creating it; this tests the finished bundled
executable and dylib closure without requiring, copying, or packaging game
media.

Runtime diagnostics are also manifest-bound before composing recovery or
function-map rows. This identity check reads no path or media bytes; it rejects
a forged game/platform/language/hash DTO rather than letting it borrow another
release's diagnostic map.

When the recovered Deuteros Amiga opening reaches its exact `$0f` title-stage
handoff, the live runtime snapshot changes from **Deuteros Amiga Opening** to
**Deuteros Amiga Title Stage**. The latter is a no-input bootstrap boundary:
it retains only the already validated title-stage provenance and refuses later
opening ticks or host input, rather than presenting a fabricated title screen
or crossing the unresolved Exec ABI.

Millennium DOS likewise publishes a terminal runtime snapshot when its two
recovered startup observations reach an opaque original boundary. Selecting an
admitted English sound driver becomes **Millennium DOS Sound Driver Boundary**;
a nonzero `TITLES.EXE` console-poll result becomes **Millennium DOS Title
Handoff Boundary**. Both snapshots reject further host input and expose no
successor screen, audio, simulation, or save state until the original ABI and
return chain are evidenced.

Every runtime snapshot also carries an immutable input-contract identifier.
`millennium-dos-startup-observation` means only the recovered literal startup
observations may be forwarded (the English chooser byte or the verified DOS
console-poll result); it does not name a game action. `deuteros-amiga-opening-
held-signal` means only the recovered physical held signal exists during the
finite opening. All bootstrap and terminal snapshots use `none`. Admission
rejects a release capability record whose `admitted_input` flag disagrees with
that contract, and the native coordinator applies it as a typed fail-closed
gate before it reaches a release-specific input session. This makes the CLI
and F10 diagnostics useful for future Modern remapping work without inventing
original controls.

## Original and Modern mode contract

### Localized game-text presentation

Original preserves game behavior, media identity, and source bytes; it does
not require presenting English source bytes when the player selected another
UI language. Every recovered player-visible string in either mode is resolved
by `src/game_text_localization.*` from its exact game, platform, and source
text to a stable key and canonical catalog message. Menus, item names,
messages, help, and labels share this rule. Original and Modern call the same
resolver, so Modern cannot acquire a different translation or fallback path.
The Deuteros Amiga opening and title-stage snapshots preserve the admitted
prompt tokens across their lifecycle transition without retaining ADF bytes.
Presentation resolves those tokens by stable ID; merely admitting a prompt
does not prove that the current recovered state should display it.

Each registry row additionally records the original leaf name, complete leaf
SHA-256, byte offset, and byte length. `verify_game_text_source` rehashes the
whole supplied leaf and compares that exact range before a row can be treated
as preservation evidence. The first admitted set is the English DOS
`MILL.COM` sound-selection text at offsets 775, 799, 832, 868, 885, 904 and
933, plus the three displayed driver-table names at 1322, 1349 and 1358. Its
complete leaf SHA-256 is
`4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e`.
The genuine-media test reopens that installed leaf, verifies every range, and
proves that a one-byte alteration revokes admission.

The registry also covers all 41 bounded celestial labels already parsed from
both DOS static-data editions. English `2200AD4.BIN` SHA-256
`1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d`
uses offsets 978 through 1299; Spanish `2200AD4.BIN` SHA-256
`8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31`
uses offsets 987 through 1306. Each edition retains its exact spelling and
padding (for example `Earth ` versus `Tierra `) while both resolve to the same
stable semantic key and selected presentation catalog. Thus the Spanish
release is not translated by substituting English source data. Together with
the ten launcher rows, the map has 92 source-bound definitions and 51 unique
catalog messages.

The source byte sequence remains owned by the hash-admitted parser or runtime
snapshot and is returned in localization diagnostics unchanged. English uses
the canonical English presentation. Every other selected language must contain
a nonempty PO entry; an unknown source string or missing entry is rejected
rather than silently displaying English or text from another release. The PO
catalogs therefore alter presentation only: they never write game media,
runtime state, original saves, or reconstructed pixel assets.

Newly recovered player-visible tables use the source-range localization API.
It rehashes the complete immutable leaf and requires the declared leaf name,
game, platform, exact offset, and size before returning text. Its batch form
resolves all declared ranges in source order and fails atomically on a wrong
leaf, invalid or overlapping range, or missing catalog entry. This is the
shared contract for future object names, messages, status text, and game
vocabulary in Original and Modern; a plausible string alone is not evidence.
Runtime acquisition now converts the complete English or Spanish Millennium
celestial table into 41 copy-only provenance tokens while the verified
`2200AD4.BIN` leaf is available. Each token is revalidated against the compiled
source map when localized, so a stale or forged snapshot cannot change an ID,
range, source language, or canonical message. The runtime retains no complete
commercial source leaf for this purpose.
The English DOS runtime likewise converts all ten declared `MILL.COM` prompt
and driver-name ranges into copy-only tokens at admission time. SDL resolves
the multiline sound prompt and the selected driver name from those tokens;
it no longer accepts a bare hash/string pair from the presentation snapshot.
Original and Modern share this exact path. A missing or forged token aborts
presentation instead of leaking untranslated original text or guessing a
semantic identity. Other platforms receive the same treatment as their
player-visible tables are recovered; an empty token set grants no fallback.

Project Eon deliberately distinguishes a preservation result from an
enhancement. **Original** is the preservation contract: a hash-admitted,
recovered baseline is rendered and played without host-side feature
substitutions. Its compatibility claims must remain reproducible through the
corpus identities, bounded parsers, recorded observations, and reference
captures in this ledger.

**Modern** is an explicit opt-in improvement mode. It may add graphics,
resolution and aspect handling, scalable UI, contemporary input,
accessibility, runtime diagnostics, and evidence-documented gameplay or
quality-of-life changes. Every non-renderer improvement must declare its
enablement, affected state, save compatibility, evidence basis (if it claims
to reproduce an original behaviour), and test coverage. A Modern feature must
never silently become active in Original.

Modern graphics may go beyond post-processing filters. They may perform
asset-aware upscaling, regenerate sprite or scene presentation, or select a
separately installed, lawful high-resolution art layer. The active rendering
path and its inputs must be visible in the UI and diagnosable. Any
media-derived output is transient renderer state unless a separately
versioned, user-controlled cache contract is added; it must never be written
into, beside, or in place of supplied game media. Project Eon does not commit,
package, or redistribute original pixels or unlicensed derivatives.

Delivery verification rejects both recognised release containers and common
physical-media/archive variants (`.hfe`, `.ipf`, `.scp`, `.ctr`, `.lha`,
`.lzh`, `.lzx`) from desktop packages and iPadOS IPAs. This is a packaging
firewall, not a scanner admission rule: it prevents a future platform importer
or archival convenience file from causing redistribution before it has any
runtime meaning.

### External Modern asset-pack admission

`modern_asset_pack` implements a read-only, opt-in admission boundary for a
future separately installed high-resolution art layer. It discovers only
direct children of a user-selected root and validates `pack.eonmodern` without
creating a directory, following a symlink, traversing recursively, unpacking
an archive, or selecting any asset for rendering. The manifest binds one
declared game/platform to one exact compiled release SHA-256 and binds every
external asset to a safe relative path, byte count, and SHA-256. Thus an
unrelated file, a path traversal, a changed file, or an asset for another
edition cannot become a Modern substitute merely by name.

The two permitted provenance declarations are `independently-created` and
`licensed-derivative`; they record the provider's legal claim, not a legal
finding by Eon. No packs are shipped or accepted as proof of original
behaviour. V1 has two deliberately narrow renderer mappings: an explicitly
selected pack may provide `millennium.dos.title.png-640x400` or the preferred
4× `millennium.dos.title.png-1280x800` for the English Millennium DOS P00
title, or all 82 PNGs of the English Deuteros Amiga held-input opening route
at one complete 2×/4× tier. Each is a bounded (at most 8 MiB), exact 8-bit
RGBA PNG and remains Modern-only. The Deuteros sequence advances only from
the existing original VM tick and admits tick 82 only after the verified
original handoff; it does not add an opening clock, input mapping, audio
track, or title-stage simulation. Eon revalidates the manifest, release
binding and file hash immediately before decoding; it validates PNG chunks and
inflates the fixed-size RGBA IDAT scanlines before SDL_image receives the
bytes, then uploads only a transient texture. No pack can affect saves, input,
simulation, Original rendering, or original media. The precise syntax and
integration requirements are recorded in
[`MODERN_ASSET_PACK_FORMAT.md`](MODERN_ASSET_PACK_FORMAT.md).

Custom's native chooser applies the same validation as a pre-launch
admission gate against the currently selected release card. Its session-local
state is **unselected**, **ready**, or **rejected**; only **ready** retains a
manifest path for a future Modern loader. Selecting another game, platform,
release identity, or original-data source clears that state rather than
carrying an art candidate across preservation identities. The loader still
performs its final revalidation immediately before decode, so the UI result is
never a time-of-check substitute. Original mode clears an optional CLI pack
before any pack access. Modern's F10 developer readout may show only the
preflight admission state, compact pack ID/provenance, and declared renderer
targets. It never shows the local manifest path or validation error, opens no
pack, and labels targets as declared rather than uploaded or active; final
hash verification remains exclusively at decode.
path before it is read and never opens an external pack.

The explicit `--inspect --modern-packs <root>` diagnostic performs that
admission report only after the filtered original-release reports have been
rehashed. A valid pack is reported **eligible** only when its complete release
identity also occurs among those reverified reports; otherwise it is reported
as rejected for this invocation. The root must already be a non-symlink
directory and is never defaulted, created, scanned recursively, or selected
as a renderer input. `--modern-packs` without `--inspect` is a command-line
error, which prevents a pack scan from masquerading as a game launch. The
separate `--modern-pack <pack.eonmodern>` launch option requires explicit
`--game`, `--platform`, and `--presentation modern`; it never has a default
path. It can render only the documented release-bound Millennium DOS title or
Deuteros Amiga held-input sequence, and falls back to Eon's normal Modern
Scale2x surface if its selected external mapping is rejected or cannot be
decoded.

The pre-launch Custom dialog is a second explicit candidate route, not a pack
discovery mechanism. It requests a single manifest without a default location,
does not retain the directory or selection across sessions, and ignores a
cancelled dialog. Its asynchronous native callback only transfers a UTF-8 path
to the launcher; all filesystem access and the same manifest/release/hash/PNG
validation remain on Eon's main launch path. It cannot change a running
session, supply Original presentation, or make a filename or dialog filter a
trust decision.

### Transient Scale2x pixel reconstruction (Modern)

The current Modern path provides a deterministic, edge-aware RGBA **Scale2x**
reconstruction for Eon's already decoded, verified Millennium DOS title and
Deuteros Amiga opening surfaces. This differs from SDL nearest or linear
sampling: every output pixel is selected from the original pixel and its four
direct neighbours, so hard pixel-art edges can be continued without inventing
an interpolated colour. It is an explicit Modern graphics-popup setting;
Original always presents the original decoded texture path.

`reconstruct_rgba_scale2x` accepts a bounded, tightly packed RGBA span and
returns a separate in-memory buffer. It has no archive, file, cache, encoder,
or save API. The source span is const, the renderer discards the derived SDL
texture on exit, and native tests cover input immutability and malformed
surface rejection. This is a reversible presentation enhancement—not a new
game asset, a change to supplied media, or evidence about original rendering.

Both modes read supplied media in place. Neither mode may modify, replace,
unpack, redistribute, or use an original asset as a writable runtime cache.
Modern must not alter an original save file; any future Eon-native save or
extension data must be separate, versioned, and documented. Modern behaviour
is not evidence for Original compatibility, and Original-mode evidence never
authorises unlabelled Modern changes.

## Corpus identity

The initial supplied catalogue corpus has six outer ZIP archives and 67 leaf
assets. Native recognition uses complete archive SHA-256 and size, never
filenames.

### Direct-container recognition

The supplied catalogue archives also contain two exact single-disk ZIP
containers that are meaningful user-facing inputs in their own right. Eon
recognises the 425,912-byte Millennium Amiga Defjam container
`ec0424445d494809d2661492e289af71b056a429dde13b053a472ccc8347d4dd` and
the 299,516-byte Millennium Atari ST Equinox container
`0056e9fe1bae35ba61660a4b563772e4037e8a6390d1f579ec160044e80a1d69`.
They respectively contain the same hash-addressed 901,120-byte ADF and
819,200-byte ST image already recovered from the catalogue wrappers, so the
existing bounded Amiga loader and Atari FAT12/STX readers apply without a
byte-level substitution. They are accepted only by their complete container
hashes; sibling crack, alternate, save-disk, multi-disk and filename-similar
containers remain distinct, unrecognised preservation evidence until their
own complete media set and runtime path are recovered.

### Scanner admission and duplicate accounting

The direct-media scanner discovers one filesystem entry at a time, then sorts
the complete regular-file candidate set lexically before hashing only files
whose byte length occurs in either the outer-release manifest or the
hash-addressed parser-leaf manifest. Discovery and hashing
share the launcher work budget, so a large data directory cannot delay its
first SDL frame. It never opens a ZIP, extracts a leaf, or selects a game by
name during recognition. A digest match is one *verified occurrence*. Equal
digest matches at multiple locations (including a user-created link) are
deduplicated to one release card and one CLI launch target; the first lexical
path is retained as the deterministic in-place source and later occurrences
are counted, not silently treated as separate editions.

`--inspect` prints aggregate `SCAN SUMMARY` counters: candidates, files rejected
by a size absent from both manifests (which are not hashed), outer
manifest-size matches, direct-media leaf-size matches, hashed
candidates, manifest-sized hash rejections, verified and duplicate occurrences,
unique releases, verified complete direct-directory sets, unique unbound
direct-media leaves, and unreadable candidates. A direct-set occurrence is
reported separately from an archive occurrence so the scanner never labels a
directory as a ZIP container.
The matching `--inspect-json` scan object carries the same aggregate totals
without paths, filenames, member names, or media bytes. The report deliberately
does not print unrecognised filenames or infer their platform: it makes admission and
scanner failures auditable while preserving the strict content-addressed boundary.
The launcher's `D` scanner panel consumes the same immutable aggregate snapshot,
including unique verified-release and duplicate-occurrence counts. It is a
presentation of the existing admission result, not a second scanner or a path
to launch an unrecognised candidate.

### Runtime session envelope

`ReleaseRuntimeCoordinator` publishes a `RuntimeSessionSnapshot` only after the
selected outer release is rehashed and exactly one typed platform adapter is
constructed. Before adapter construction, admission also reopens every unique
leaf named by that release's compiled parser profiles and checks its exact hash,
declared size and every profile interval bound. This is a fail-closed media
provenance check; it neither executes original bytes nor promotes a profile to
a playable path. The snapshot holds release identity, the adapter kind, narrowly
declared presentation/audio observation capabilities, and the next hard
boundary. It contains no filesystem path, archive member, original bytes, SDL
object, inferred input mapping, save state, or generic game model. The
Millennium DOS title snapshot alone declares `admitted_input = true`, and its
coordinator accepts only a literal ASCII sound-choice byte or the separately
observed nonzero DOS console-availability result. The Deuteros Amiga opening
snapshot likewise permits only its recovered held input signal and advances
one 20 ms opening tick through the coordinator; it does not name a generic
keybinding or authorize title/gameplay input. Every other input requires its
own caller-connected evidence. Resetting or rejecting a launch clears the
snapshot atomically with the adapter. This is shared runtime plumbing, not a
claim that a session is playable or frame-parity complete.
The F10 developer diagnostics page reads this same snapshot; its adapter and
boundary values are provenance codes, while the visible row labels remain
translated launcher chrome.

When a currently admitted native driver stops, Modern F10 may additionally
show a generation-scoped `WAIT=` code. Millennium names only the declared
kind and instruction/source boundary (never a DOS/BIOS/far-memory value);
Deuteros names only its exact stop-before address. The copied result is cleared
on every source revocation or generation change. This readout has no callback
for submitting an observation and cannot advance a native session.

`NativeSessionController` is the SDL-free lifecycle state machine around that
coordinator. Its complete vocabulary is `MENU`, `ADMISSION REJECTED`, each
published Millennium/Deuteros session kind, the explicit DOS and Deuteros
title-stage boundaries, and `RETURNING TO MENU`. Launch, admitted input,
Deuteros opening ticks, rejection, and revocation synchronize through this
one vocabulary. SDL may render a menu, F10 modal, texture, audio queue or
diagnostic panel, but none of those can advance native session state. Opening
pixels and title-stage facts cross this boundary only as immutable snapshots;
Paula event submission and mixing remain coordinator-owned, and SDL receives
only transient float buffers. Before an SDL caller clears coordinator-owned
state it enters `RETURNING TO MENU`,
where launch, input and opening ticks fail closed; it then finishes the reset
at `MENU`. Stale source-derived resources therefore cannot be presented as a
new or active original release.

For an unfiltered inspection, `PLATFORM ADMISSION` additionally reports each
rehashed game/platform card state. `READY` has exactly one verified original
language, or has English among its verified languages and therefore uses the
documented English default. `RELEASE SELECTION REQUIRED` has several languages
but no English and cannot launch until a specific identity is selected.
Filtered reports omit this aggregate deliberately: their scope cannot
establish whether an unprinted sibling language is present.
The report is derived from scanner identities only and does not execute Atari
ST GEMDOS/XBIOS services, callbacks, or guest code.

The adjacent coverage field is independent of admission and comes from one
explicit game/platform table: `RECOVERED STARTUP` for Millennium DOS,
`RECOVERED OPENING` for Deuteros Amiga, and `BOOTSTRAP ONLY` for Millennium
Amiga and both Atari ST releases. The exact Spanish Millennium DOS identity is
instead `PRESERVATION ONLY`: it remains visible to inspection but cannot be
selected as a runtime target. The other labels make a successful card visible but do
not claim full native runtime parity. Each label identifies only the current
bounded startup/opening evidence; it does not mean a full game loop, all
assets, input, audio, state, or save parity.

`platform_coverage` is an SDL-free compiled contract consumed by the platform
cards, F10 diagnostics, `--inspect-json`, and `--launch-check-json`. This
keeps every user-facing diagnostic on the same release/platform recovery fact;
it has no media path, archive-member, or guest-execution capability.

Every card-menu launch first revokes the prior host-side session resources
(textures, queued audio, text input and source-bound state) before the shared
runtime gate rehashes and acquires the new exact release. This lifecycle rule
does not touch user media and prevents old release-derived presentation data
from crossing a launcher relaunch boundary.

Each rehashed Atari report includes `ATARI LAUNCH BOUNDARY`, matching the card
label to a release-specific limitation: Millennium now stops before the
GEMDOS `Fcreate` at `$11ff6` only if its stack-derived Fopen RTS destination
is `$11fe6`; otherwise it stops after recording the Fopen return. Its Fcreate
result, input, and later launcher flow remain unobserved. Deuteros stops before
protected XBIOS/callback behavior, state selection, title, and gameplay. It is
a concise preservation diagnostic only, emitted after hash verification and
without invoking guest code.

### Scan-to-use identity binding

Recognition alone is not authority to parse a later version of a path. Before
each inspection report, title/bootstrap load, or reference-trace report,
Project Eon reopens the selected outer archive, verifies that exact in-memory
byte stream against the `ReleaseArchive` SHA-256, and only then walks its ZIP
directory or extracts a hash-addressed leaf. The release's game, platform and
language must also still form one exact compiled manifest record. A renamed,
replaced, truncated, or metadata-forged path is rejected rather than inheriting
an earlier scanner result. The original archive is still read in place; this
does not create a cache, unpacked copy, or mutation.

The same binding applies to external trace admission. A valid trace manifest
cannot lend provenance to an archive that changed after scanning: Project Eon
re-verifies the trace's selected outer archive before emitting its report.

### ZIP structural boundary

After an outer archive has passed that byte-identity check, its classic ZIP
directory is still treated as untrusted structure. Project Eon accepts only
unique, relative `/`-separated entry names (no NUL, backslash, absolute,
`.` or `..` component), and verifies every local header name, flags, sizes,
CRC and payload range against the central record before any leaf is exposed.
Local payloads and optional classic data descriptors must end before the
central directory; descriptors must repeat the central CRC and sizes. This
prevents a malformed archive from presenting ambiguous inventory paths or
from treating directory metadata as disk data. ZIP64, multi-disk, encrypted
and oversized records remain explicit unsupported boundaries.

| Game | Platform | Lang. | Bytes | Outer archive SHA-256 |
| --- | --- | --- | ---: | --- |
| Deuteros | Amiga | en | 4,066,771 | `f4dc8dd1c27c5d389837783becd9b95ab09b78baf40e94e39e2b7e590e470e04` |
| Deuteros | Atari ST | en | 3,021,682 | `c6856d0a7ccda925289c60f0675e7aaed616f8a0289c74698e87e1ee11e6c653` |
| Millennium 2.2 | Amiga | en | 2,558,009 | `2e27d7aeb8b8b7f2a75eda45b456ab42775a706aa85516c85e61ce94ec9eb400` |
| Millennium 2.2 | Atari ST | en | 1,524,836 | `ba1174123a0531abeab5788f4ac87a3c2500696bf1c87a7efd209441b3ebdf01` |
| Millennium 2.2 | DOS | en | 328,383 | `e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123` |
| Millennium 2.2 | DOS | es | 330,050 | `b40cc2f2c39cdb476b4a82bda7bffed1c80decdfb7fe41b1a38bf54343e0c0a4` |
| Millennium 2.2 | Amiga | en | 425,912 | `ec0424445d494809d2661492e289af71b056a429dde13b053a472ccc8347d4dd` |
| Millennium 2.2 | Atari ST | en | 299,516 | `0056e9fe1bae35ba61660a4b563772e4037e8a6390d1f579ec160044e80a1d69` |

Leaf counts are 17 Amiga ADFs, 18 Atari ST disks, one DOS floppy, three
DOS flat executables, one DOS COM program, 14 audio files, 12 game resources,
and one unknown item. Alternate/cracked dumps are comparative evidence; clean
dumps are preferred as semantic baselines.

## Machine-readable release/profile manifest

[`release-manifest.json`](release-manifest.json) is the canonical interchange
manifest for the currently verified corpus. Each parser profile names an outer
release SHA-256, a leaf SHA-256 and size, plus the exact byte span used as its
present evidence. The compiled `release_manifest` table uses the same records
for native recognition and tests prove every declared profile against the
user-supplied archive. A profile is not transferable to a matching filename,
a different language, an alternate/cracked dump, or another platform. The
manifest contains no game bytes and does not ask the runtime to extract, copy,
or mutate media.

The manifest has a source-parity test: the compiled profile table must exactly
reproduce each JSON record (ID, outer and leaf identities, size and span). This
prevents preservation tooling and the runtime from silently diverging. It now
includes every English DOS leaf consumed by a recovered parser (game flow,
static data, overlay, both video drivers, last screen, title library, launcher
and first decoded voice), alongside narrower instruction/resource windows where
a parser intentionally has a smaller evidence boundary.

It also records whole-image evidence for parser families whose inputs are
recovered from an original FAT12 image rather than exposed as an archive leaf:
the Millennium Atari ST PRG, configuration and auxiliary-resource chains, and
the separate physical control-text dump. Spanish DOS title, static-text and
launch-manual parsing is likewise anchored to its original floppy image. These
full-image spans are explicit preservation boundaries; a future sector-accurate
span may replace one only with a measured mapping and a regression test.

## Declarative recovery map

[`recovery-map.json`](recovery-map.json) is the companion index for recovered
code paths. It borrows the auditability of a declarative function map without
adopting a recompilation hook model: each entry names an exact outer-release
SHA-256, one existing bounded `parser_profile_id`, CPU family, observed source
address, evidence level, and preservation-document anchor. The profile ID
must resolve through `release-manifest.json`; an entry cannot be reported for
a sibling dump, matching filename, related language, or another platform.

The compiled `recovery_map` table and JSON are source-parity tested. During
`--inspect`, after the archive has been rehashed, Project Eon prints only the
rows admitted for that release as `RECOVERY MAP` diagnostics. This is a
read-only provenance report. The map contains no guest-to-host hooks, patch
targets, replacement byte sequences, emulation directives, or inferred code
flow; it never executes source instructions and never changes original media.

The companion declarative function map is now admitted through the same
runtime media boundary. Before a native adapter is constructed, Project Eon
re-hashes the parser-profile span named by every function-map row for the
selected release and requires it to equal that row's `source_span_sha256`.
This prevents the CLI/F10 diagnostic map from describing a detached leaf or a
changed profile interval. It remains provenance only: a matching span does not
classify bytes as code, establish reachability or ABI semantics, or authorize
their execution.

The separate compiled `startup_boundary` table contains one exact release
identity, parser profile, first observed source address, and an explicit
unresolved boundary for every inventory release. It is accepted only when the
same release hash still admits that parser profile. F10's read-only Modern
diagnostics may display this navigation marker as `STARTUP BOUNDARY`; it is
not a dispatch address, emulator hook, or claim that execution beyond the
recorded boundary has been recovered.

The SDL-free `runtime_diagnostics` composition is the single reader for the
CLI JSON inspector and the F10 readout. For every selected, rehashed release
it rechecks the game, platform, language, release hash, and parser-profile
binding of every startup, recovery-map, and function-map record before that
record is displayed. A mismatch throws and suppresses the report rather than
mixing provenance from related editions. The composition reports
`trace_admission=not-loaded` for media inspection: scanning or choosing a
release never implies that a reference trace, ABI, renderer, or game session
has been admitted.

`--inspect-json` exports every safe field from those admitted declarations:
the recovery-boundary CPU and documentation anchor, and the function-map
documentation anchor and `address_space`, in addition to their identities,
source/runtime addresses, evidence level, status and uncertainty. A function
map address defaults to `runtime`; the explicit
`image-relative-unrelocated` value means the original image offset is known
but GEMDOS relocation/load base is not. The latter is never displayed or
treated as a guest program counter. It deliberately omits
local source paths, captured events and original bytes.

Every bounded parser profile in the release manifest has exactly one map row.
This includes data and format readers as well as recovered control-flow
boundaries: a map address may therefore be a verified leaf/file offset rather
than a runtime entry point. The address is provenance, not a reachability or
execution claim.

The map is evidence-neutral between Project Eon's modes. Original mode uses it
only to identify proven source boundaries. Opt-in Modern presentation may
display the same diagnostics, but gains no authority to alter original media,
saves, or recovered game logic from a map entry.

### English Millennium DOS reference-trace adapter

The generic external reference-trace validator remains v1 provenance and
ordering evidence. Its optional v2 `millennium-dos-en-startup-v1` adapter is
the first deliberately narrow semantic schema: it accepts only the clean
English DOS outer archive and only declared observations of the already
byte-locked `MILL.COM`/`TITLES.EXE`/`2200AD.EXE` startup sites. The accepted set is the
`MILL.COM` raw `INT 21h` vector request whose setup site is `$0209` (the
`INT` opcode is `$020c`), title wrapper `INT 91h` at
`$0127`, the `2200AD.EXE` entry's first private-wrapper `INT 91h` at `$0124`
with its literal `AX=$001f`, `ES=CS`, and `BX=$d19e` setup, title input poll
and exit sites, the `$02cf` video-driver-load
boundary, and `$0337` DOS EXEC request for `TITLES.EXE` or `2200AD.EXE`.

The adapter validates literal image names, loaded addresses, operands and
declared target names only after the normal external event-file hash and full
outer-release rehash. It reports counts as diagnostics. It never invokes an
interrupt, opens/loads a driver, selects a driver, performs EXEC, supplies a
result/carry flag/register, replays a trace, or changes original media, saves,
or runtime state. This keeps recorded observation useful for preservation
without promoting an external capture into an emulator or synthetic game path.

On 2026-08-30, a private, explicitly configured DOSBox-X recorder capture
from this exact outer archive was assembled and accepted by the CLI's v2
validator with two ordered records: the `$02cf` `mcga.bin` driver-load request
and the `$0209` setup-site/`$020c` `INT 21h` vector request. Its event-stream
SHA-256 is `dc4a67ce61ed6bcd32767c2bf354444f525176ba81308cb9374d7718d1b7aa9a`.
The event stream and all provenance preimages remain outside the repository.
This validates only that narrow external diagnostic record; no return, driver
outcome, EXEC, child execution, input result, frame, audio checkpoint, or
game state is admitted. See [the capture ledger](MILLENNIUM_DOS_CAPTURE.md).

The first subsequent raw result reconnaissance is separately bounded. The
source bytes continue from `$020c` to `$020e`, and an external normal-core
probe observed `AX=$2591` at that first post-interrupt instruction. The later
`CALL $0511` begins at `$0210`; its caller continuation is `$0213`, before
`AND AL,AL`. The input-free timed probe did not reach `$0213`. This is a
recorded absence within one bounded run, not proof of a non-return or a reason
to assign a DOS/private-driver ABI. It remains outside the v2 event grammar
and Project Eon runtime.

One later private capture made the literal original guest DOS command tail
`mill.com 0` explicit and injected no device input. Its external v2 stream
(`cb55a2ad7935da29ff2b698be0abb162a1d61532a750d4cb585b1cd4a366c89f`) was
assembled and CLI-accepted as three ordered observations: the same two
`MILL.COM` records and the existing hash-locked title-wrapper request at
`TITLES.EXE:$0127` with `AX=$0000`, `ES=CS`, and `BX=$1ac4`. The separate raw
observer also reached `$0213` with `AX=$0000`. The command tail, result, and
all preimages remain external. This proves neither a generic input model nor
any result, private-wrapper return, title frame, audio, EXEC, or game state;
it merely removes the earlier input-free-run limitation for that one declared
command-tail condition. See [the capture ledger](MILLENNIUM_DOS_CAPTURE.md)
for exact timestamps, executable/configuration hashes, and the unaltered
archive proof.

A third external normal-core run retained that same command-tail condition and
observed two raw returns at `TITLES.EXE:$0129`, immediately after the declared
private `INT $91` request: `AX=$0101`, then `AX=$0000`. The observations are
ordered, hash-recorded, and intentionally raw only. They establish neither
the private-vector ABI, flags, record writes, branch choices, title pixels,
input result, nor game state. Eon does not consume either word as a runtime
result. The separately assembled v2 candidate remains the same three
diagnostic request events, with all raw evidence external; see [the capture
ledger](MILLENNIUM_DOS_CAPTURE.md#title-private-vector-return-reconnaissance-not-a-v2-event).

The same ordered five records are now retained by the strict
`millennium-dos-en-title-init-v2` adapter. Its validator requires the exact
driver-load and request prefix, then exactly `AX=$0101` and `AX=$0000` at
`TITLES.EXE:$0129`, and reports the result only as diagnostics. This captures
the real observations without allowing a trace to supply a private-vector
result to runtime code. Exact manifest, recorder, and preimage hashes are in
[the capture ledger](MILLENNIUM_DOS_CAPTURE.md#first-strict-title-init-v2-trace-diagnostics-only).

### English Millennium DOS startup prefix

The clean English `2200AD.EXE` has a caller-connected, hash-locked startup
prefix at `$d2b0`. Its static evaluator validates the local
`SS=CS`/`SP=$da00` setup and reports the first private `INT 91h` wrapper
(`$0124`, interrupt at `$0129`) as a recovery boundary. The caller-connected
runtime now executes the observed child's exact COM entry and this local setup
only as far as the wrapper CALL at `$d2c5`; it does not infer that the wrapper
or interrupt was reached. Any later continuation requires an explicitly
recorded returned `AX` word:
the original bytes store that word at `$d128`, copy its `AH` to `$4368` and
`$da05`, snapshot `$da00` at `$d12c`, and select `$d1a1` only when that
observed byte is one. A second observed private-interrupt return permits the
equal route's literal `$da05=1` store and RET. Other observed selector values
reach the first `INT 10h` palette request at `$0476`; selector two additionally
performs its encoded `$0107=$b800` word store. Eon reports that first request
as register zero/value zero and does not invoke BIOS, infer further loop
iterations, fabricate either interrupt result, or modify executable/save
media. This is a recovery boundary, not a claim that the original private ABI
has been reimplemented.

The typed startup continuation can record a BIOS return only after the
hash-bound selector path reaches the first palette `INT 10h` instruction at
`$0476`. Its hash-checked 23-byte callee span covers the `CD 10` instruction
and its following bytes; the immediate post-INT return IP is `$0478` (the
callee's later RET address is `$047c`). The observation carries its monotonic
sequence, INT instruction address/number, raw return CS:IP, returned `AX`, and
`FLAGS`. The runtime accepts only `$0476`/INT `$10`, return IP `$0478`, and the
observed child CS, then stores the receipt in a copy-only checkpoint. It does
not apply palette writes, invent loop iterations, or advance execution beyond
that external return. Wrong instruction PC, INT number, return CS:IP, stale,
duplicate, and pre-child observations are rejected.

The external DOSBox-X build at pinned source commit
`234797680781567e18c374c9e62da24de5423db0` now has a separate experimental
observer for the six `MILL.COM` post-INT `$21` loader sites. Patch SHA-256 is
`78f2926989e8db4d52b60603208df43acffdc881aa3ffb128d2b09315be8f44a`; its
arm64 macOS build is 15,809,768 bytes with SHA-256
`57020c1138879a6f53394f592b6f88bcd69875bfc06c98f7cd9b9a64372e8404`.
Both artifacts remain under the external cache; neither is a recorder release.
The observer requires an exact `MILL.COM` entry-CS map, matching software INT
dispatch and post-INT site, and `CD 21` source bytes. It records raw registers
and FLAGS. At `$0315` it snapshots only a carry-clear 1–4,366-byte DS:`$0000`
read buffer, hashes after guest execution stops, and writes only the digest.
The bounded sidecar uses mode `0600`, exclusive/no-follow creation and a
terminal count/overflow footer. No game run or capture used this observer.

This build contains no reviewed v21 event/result/input observers, so any future
receipt stays experimental and cannot establish playable behavior. A valid
loader-return observation could distinguish a DOS open/read issue from a
later driver problem; it would not prove that the digest matches the supplied
driver leaf unless that comparison is separately made.

The English DOS source is present in Downloads as
`Millennium-Return-to-Earth_DOS_EN.zip` (328,383 bytes, SHA-256
`e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123`). Its
member `millennium-return-to-earth-2-2/2200AD.EXE` is 54,391 bytes and hashes
to `427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`.
The already supplied direct file in `~/.projecteon/millennium-return-to-earth-2-2`
has the same size and hash, and the verified directory-set identity remains
`d938cd6a611a83897a745b257a371613b73a7dddffb2d336ec2167a192803783`. This
removes executable availability as a DOS blocker: the existing typed
title/EXEC bridge can admit this child after the required observed parent
returns and child-entry record. It does not remove the missing DOS private-
driver results. The Atari module contains a `2200AD.PRG` literal, but the
currently traced `$23422` caller bypasses it and requests `MILL22E.INF`.
The DOS `.EXE` is not a substitute for an Atari executable if another
hash-verified Atari caller is later found to request one.

### Stable evidence anchors

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| Deuteros Amiga clean system ADF | 901,120 | `6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38` |
| Deuteros Amiga clean data ADF | 901,120 | `99909db1e190be02e049084743af44f00e331be6bf2d97b4831ada5fe4c30b4a` |
| Millennium Spanish `2200AD.EXE` | 54,566 | `9f7d6f28f71eb7f2f6bb48cb3977efbf45049fc74083f8cbc865ec25396330c6` |
| Millennium Spanish `GX.LIB` | 311,420 | `e27d1c697da677994e2f864a776f4fc900c7feb4ec4b85500b2bfea3bc834767` |
| Millennium Atari ST Equinox disk | 819,200 | `3f090651ee586cf32a3f37f41b748ba36c78799e7bf761b66ddca2352579afe7` |
| Millennium Atari ST `DATA12.BIN` | 932 | `6f1e8ab7720c530f8cf5bfc07497824ff731ce977a15d941dad5acd999c6eeda` |
| Millennium Atari ST `MILL22B.INF` | 84,720 | `e315b0ec01f2fe429fdce101765577b893d031389c540de1fbe43eca121d53e9` |
| Millennium Atari ST `MILENIUM.TOS` | 49,269 | `4584ddc459e3bf03e642f3156fbedb74aa33a847db4937beb5635eb492e93686` |

## Verified format knowledge

- Nested ZIP parsing validates ranges, Deflate completion, output size, CRC-32,
  and SHA-256 before classification.
- ZIP parsing additionally rejects multi-disk/ZIP64 archives, encrypted
  entries, inconsistent central-directory extent, and local-header method,
  flag, filename, size, or CRC disagreement. For data-descriptor entries,
  central-directory CRC and sizes are authoritative because local fields may
  be placeholders; non-descriptor local values must match. The classic
  central directory must end exactly at the EOCD, and the EOCD comment length
  must reach the physical end of the supplied stream; a marker-looking value
  inside a comment cannot hide the actual directory. These checks are applied
  before recursively reading any DOS, Amiga, or Atari ST leaf bytes.
- DOS and Atari ST media use a native read-only FAT12 reader with validated
  geometry, bounded cluster chains, loop detection, and directory parsing.
- Standard Amiga ADF geometry is 80 cylinders × 2 sides × 11 sectors × 512
  bytes. Both clean Deuteros boot blocks pass the carry-around checksum.
- Deuteros identifiers are `DOS\0` (system) and `DEU\0` (custom data). Logical
  block 880 is game code/data rather than a normal AmigaDOS root directory.

### Amiga and Atari ST corpus boundary census

The platform labels in outer and inner archive names are catalogue metadata,
not release identity.  The following census is anchored in the complete leaf
image hashes and container bytes, rather than treating a `cr`, `a`, or `save`
name as a semantic property of the original program.

| Corpus | Supplied leaf media | Container fact | Admitted entry evidence | Documentation/control status |
| --- | --- | --- | --- | --- |
| Millennium Amiga | Six ADFs: five 901,120-byte images and one 698,368-byte image | `DOS\0` is present, but the usable program path is raw-sector data; the valid Razor filesystem has no game files. | The Defjam bootstrap requests ADF `+$6e000`/`0x24200` to `$41000`, then `+$2c000`/`0x16400` to `$68000`; the first transfer is materialized natively and stops at its `$41000` entry. | There is no live standalone manual recognised by the bounded filesystem readers. Visible function-key trainer text occurs only in altered variants and is not original control evidence. |
| Deuteros Amiga | Clean system/data ADFs plus comparative alternate, save, and modified images | The clean system disk is `DOS\0`; clean data disk is `DEU\0`, whose logical block 880 is custom raw data rather than an AmigaDOS root. | The clean system boot path loads `$5800` to `$20000` and has entry `$21734`; title-stage transfer remains separately bounded. | A genuine on-disk text block contains load/save prompts, but no caller-connected input binding is yet recovered. |
| Millennium Atari ST | Two physical-dump `.stx` images, one save image, and four one-disk `.st` variants | `.stx` is retained as a physical-media container and is not silently converted to a flat FAT image.  Five of the seven supplied images have a valid FAT12 volume. | The hash-identified Equinox FAT12 image admits a fully relocated native `MILENIUM.TOS` image and an exact read-only `MILL22A.inf` compatibility load. Native control follows `JSR $2a500`; an explicit typed SR observation selects either exact branch at `$2aa88`. A typed XBIOS selector-2 result then advances both paths from `$2a520` through the exact result store to selector 3 at `$2a52e`. The original Disk 1 STX has a bounded sector index, but no executable handoff has yet been linked to its physical loader bytes. | Original physical-dump bytes contain visible mouse/keyboard and prompt text, but no code-to-input map has been recovered. |
| Deuteros Atari ST | Eleven 737,280/1,056,768-byte `.st` images | The 737,280-byte game-media candidates have a BPB-shaped boot sector, but their apparent root records are not a live FAT12 namespace: entries carry impossible cluster/size combinations.  The raw protected boot chain is authoritative. | The hash-identified raw chain reaches the first and second stages through explicit nine-sector reads; its XBIOS callback and state selection remain boundaries. | The supplied game-media variants contain no standalone manual.  Embedded prompts are preserved as raw text only; a separate 1,056,768-byte development/tools disk is excluded from game-control evidence. |

This protects two easy-to-make mistakes: a structurally plausible BPB does not
prove a usable FAT filesystem, and a printable string does not prove an input
binding.  A future decoder must preserve the original container selected by
its hash, read it in place, and reject rather than substitute a different
platform's filesystem or executable.

The clean Deuteros Amiga system ADF has a directly observed embedded text
region at ADF `$78bc0..$78d0f` (336 bytes, SHA-256
`66b312b5e7b148bdfe0e43af4d6cc6f4b451ed05f83be8edd7a1e11f17264680`).
It includes the original byte sequences `LOAD`, `Press 'L'`, `SAVE`, and
`Press 'S'`, followed by the original data-disk prompt.  The raw text is
retained unchanged, but neither its record framing nor a code reference from
the input dispatcher to this block has been demonstrated.  Project Eon
therefore does not expose `L`/`S` as reconstructed gameplay controls.

Six unambiguous prompt literals within that block now have stable presentation
keys: the hardware-failure message and the five-part data-disk confirmation
prompt at ADF `$78c71`, `$78c93`, `$78caa`, `$78ccd`, `$78ce7`, and `$78cf3`.
Admission rehashes the complete clean system ADF
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`
and verifies every exact range before retaining copy-only tokens in the native
Deuteros Amiga session. Original and Modern resolve those same tokens through
all shipped PO catalogues. This does not establish record framing, expose a
disk-swap or confirmation control, or assign semantics to the adjacent
`LOAD`/`SAVE` fragments.

The Millennium Atari ST Disk 1 physical dump has a separate raw text
span at `$12420..$1258f` (368 bytes, SHA-256
`6330b762858bb4b1fb0bc17f4f577eca3b1e8de4c078fd3fc01192bcd05a89f7`).  It
contains `SAVE GAME`, `LOAD GAME`, `press left button to continue...`,
`MOUSE MODE`, and `KEYBOARD MODE`.  This is direct content evidence from the
SHA-256 `081d8bc102b8c7669c5cb21abace9b08532bc0b34164f11465d0c87b63a422fd`
physical-dump leaf, not an STX filesystem claim, executable entry point, or
SDL mapping.  It remains inspection-only until physical-track decoding and a
caller-connected control trace establish its use.

That physical-dump evidence belongs only to the recognised multi-member Atari
release that actually contains the STX leaf. The standalone Equinox archive
contains only the `$3f0906...` flat ST image, so its parser/recovery ledger does
not claim the `$081d8b...` STX as an available member. This is also an
admission invariant: selecting the standalone archive must start its native
Equinox bootstrap without borrowing unrelated corpus media.

`MillenniumAtariPhysicalControlTextEvidence` accepts only that full
physical-dump SHA-256 and the exact 368-byte span. It locates the five
printable literals at raw offsets `$12425` (`SAVE GAME`), `$12436` (`LOAD
GAME`), `$12445` (`press left button to continue...`), `$1255d` (`MOUSE
MODE`), and `$12572` (`KEYBOARD MODE`). This is a bounded preservation parser,
not an STX decoder, a menu model, or a control map: it neither assigns a key
or mouse action nor attempts to execute the protected physical media.

The same Disk 1 container now has a read-only, hash-bound STX sector index.
Its 80 track records expose 800 identified sectors without producing a flat
disk image. Its direct BPB is internally consistent with that physical view:
512-byte sectors, two sectors per cluster, one head, ten sectors per track,
800 sectors, two five-sector FAT copies, and a 112-entry root. The root is
read directly from logical sectors 11 through 17 through the STX CHS map;
six live 8.3 records are retained (`EXEC.TOS`, `MILL22A.INF` through
`MILL22D.INF`, and `DESKTOP.INF`). The two original FAT copies are **not**
identical: their exact five-sector SHA-256 values are
`2421cedef5612bca7bbc90168a7338d904f82ea1fdc09214c684424b428d9417` and
`22c2c826ed3de246e506187e16aea375dc2fee09a03abbc9140ebdd251640879`.
`AtariStStxFat12Root` reports both and deliberately declines to certify any
cluster chain or select either copy when they differ. It neither flattens the
STX container nor extracts a file or claims a boot or program handoff. Direct
original spans are T0/H0/S1 at container `$c0` (512 bytes,
SHA-256 `d0601ec6e1bbea0d5f4d5ba37130148e6670225b6337d001f4d4e6b8fc45fd08`)
and T1/H0/S9 at `$1570` (512 bytes, SHA-256
`096869a11a3f601c587bb915c6c93d7985f8eb2185dc2d0f2839286df9905dad`).
The latter contains the literal `MILL22B.inf` at sector-relative `$be`.
These are physical-container provenance facts only: Project Eon performs no
STX flattening, file-payload extraction, boot interpretation, or executable
handoff from them. The sector-backed root/FAT scan is read-only metadata, not
a claim that the container has been turned into a flat filesystem image. This
is read-only metadata traversal of physical sectors, never a flattened-media
substitute.

### Millennium Atari ST relocation evidence

The Equinox FAT12 `MILL22B.INF` chain is separately hash-identified (84,720
bytes, SHA-256 `e315b0ec01f2fe429fdce101765577b893d031389c540de1fbe43eca121d53e9`).
At file `+$11600` it has the isolated NUL-terminated literal `MILL22E.INF`;
the immediately preceding 14 bytes end in `RTS` at `+$115fe` and hash-lock the
literal's local provenance. Separately, the hash-bound caller at `$23422`
loads D7 with `$23400`, calls the local Fopen setup at `$11fce`, and therefore
statically requests `MILL22E.INF`. This does not establish that the caller is
reached, that Fopen succeeds, or that the file's records are decoded.
Project Eon records the name through its original FAT chain and does not
render its packed contents until a loader ABI, codec bounds, palette
association, and planar layout are independently recovered.

### Millennium DOS `LAST.LIB` screen evidence

The English DOS release contains `LAST.LIB` (18,117 bytes) with one literal
directory entry, `last`, at offset `0x6`.  The entry is a complete codec-2
indexed bitmap: flags `0x07`, 318 × 197 pixels, palette indices 0–15, and a
native 256-entry VGA RGB6 DAC plus its 16-entry logical-to-DAC translation.
Project Eon decodes that resource directly from the supplied archive in memory
and retains its original indexed pixels and palette before presenting RGBA.
The indexed-pixel SHA-256 is
`b13d52cab4ee715be28bca56997157fa102eaf86f53b0771c6b072dc0b701136`; the
derived RGBA SHA-256 is
`c0a556f3e618585967b9ed3d6c0606f958434c94def1afd0940658786a88dd17`.
The name `LAST.LIB` alone is not treated as proof of a narrative or gameplay
transition; no selection point is inferred until executable control-flow or
an original observation supports one.

The verified Equinox `MILENIUM.TOS` PRG has 227 compact GEMDOS relocation
sites. Project Eon retains each site and the original unrelocated big-endian
longword, without choosing a load base or producing a relocated copy. The
first site is offset `0x6`, value `0x0000115e`; the last is `0x1150`, value
`0x000139c8`. These values are read straight from the TEXT+DATA bytes in the
SHA-identified disk file and are native test anchors for future execution
research.

The exact PRG's loadable TEXT+DATA range (file `+0x1c`, 49,010 bytes) now also
has a byte-complete linear candidate report. Its retained external report
SHA-256 is `8c4acf574f52890a407f881e44bf41f4bb51ae5ccc7afd6ad240018bb30cc548`
(17,519 lines). Every address in that report is an unrelocated PRG
image-relative offset, not a GEMDOS runtime address. The report therefore
does not establish a load base, applied relocation, reachability, code/data
classification, TOS/XBIOS return, or executable behaviour.

The earliest literal TEXT path is independently anchored too. Entry offset
`0x0` is `BRA.W 0x24`; that bootstrap loads `A0 = 0x115e`, `A1 = 0x1232`, and
`A2 = 0x1d636`, then post-increment copies longwords while `A0 <= A1`. It
therefore transfers exactly `0xd8` bytes (inclusive source range
`0x115e..0x1232`) from original DATA into BSS at `0x1d636` and makes an
absolute `JMP 0x1d636`. Project Eon validates this first transfer and
materializes its exact destination bytes. It does not execute that preceding
branch or copy loop as general CPU instructions, nor does it infer the load
base selected by TOS. The separately hash-anchored BSS routine is now executed
by the bounded instruction subset described below.

The copied bytes start with a second strict stub: `MOVEA.L #0x77000,A1`,
`MOVEA.L #0x1d652,A0`, `MOVE.W #0x100,D0`, `MOVE.W (A0)+,(A1)+`,
`DBF D0,-4`, then `JMP 0x77000`. Thus it requests 257 original 16-bit words
from the literal address `0x1d652` into `0x77000` before the next transfer.
The source's provenance is now fully accounted for from the PRG layout and
that bootstrap. `0x1d636 - (TEXT + DATA)` establishes the observed load base
`0x116c4`, so `0x1d636` is the first BSS byte. The requested source begins
`0x1c` bytes into the transferred bootstrap: its first `0xbc` bytes are the
original DATA range `0x117a..0x1235`; its remaining `0x146` bytes lie in the
declared BSS and are therefore the loader-zeroed tail. Project Eon can form
that exact 514-byte source only in memory, retaining the original DATA bytes
and explicitly zeroing only the PRG's BSS portion. It neither unpacks nor
writes media and does not execute the preceding `JMP 0x1d636` instruction; the
isolated BSS routine is entered directly at its verified boundary.

The second copy is now materialized only as that exact in-memory 514-byte
target at `0x77000`. Its verified first instructions are `MOVE.W #0x2,-(A7)`,
`MOVE.L #0x1d6e4,-(A7)`, and `MOVE.W #0x3d,-(A7)` (followed by the original
`TRAP #1`). These bytes are validated against the source transfer and reported
for preservation; Project Eon does not invoke the trap, emulate a GEMDOS call,
or infer anything about the target's gameplay meaning.

The strict next boundary is now accounted for without crossing it. The literal
pointer `0x1d6e4` lies `0x92` bytes into that reconstructed source and names
the original NUL-terminated `MILL22A.inf` string. The target pushes access mode
`0x0002`, that pointer, and selector `0x003d`, then executes `TRAP #1`; this is
the documented GEMDOS `Fopen` interface. It then pushes the returned `D0` word
and selector `0x003e` (the GEMDOS `Fclose` selector), but no second `TRAP #1`
exists in this proven range. The following `TST.L D0; BMI.S -2` tests the
`Fopen` return and branches back to its own branch opcode on a negative OS
return. Project Eon records those exact offsets (`+0x0e`, the prepared
`Fclose` selector at `+0x12`, and the `+0x18` self-loop) and validates the
filename bytes. It does not issue either service, model GEMDOS return values,
turn the loop into host behaviour, or infer the later successful control path
as gameplay.

The requested file is genuinely supplied rather than synthesized. On the
SHA-identified Equinox disk, the FAT12 root entry for `MILL22A.inf` starts at
cluster 3 and is 7,506 bytes. Its exact file-chain SHA-256 is
`74d7d630779fd811aedcdbe31b14e54198eb9ffd673df512dd70b6165c4a37b6`; its
first recovered words are `0x4ef9 0x0002aa88`. Those are retained strictly as
file and machine-word facts, not interpreted as a configuration schema or
executed. `tools/analyze_atari_st_config.py` can produce an external,
byte-complete M68000 candidate report for this exact file. Its offsets are
file-image-relative and its entry is explicitly unproven: the recovered Fread
setup has competing candidate load locations, so the report neither chooses a
runtime base nor claims reachability. A read-only inventory scan covers all seven supplied Millennium ST
images: five expose valid FAT12 volumes and four contain a regular
`MILL22A.inf` entry. The other two are raw/protected media and therefore have
no FAT12 pathname namespace to substitute. Project Eon reads a present entry
only through its original cluster chain in memory, and never creates, changes,
or falls back to a synthetic `.inf` file.

The release-wide FAT12 diagnostic now distinguishes a matching filename from
the exact launcher pair. Of seven supplied Atari leaves, five are readable
FAT12 volumes and four contain a regular `MILL22A.inf`; all four have the
same verified configuration hash
`74d7d630779fd811aedcdbe31b14e54198eb9ffd673df512dd70b6165c4a37b6`.
Only one volume contains the exact `MILENIUM.TOS` hash
`4584ddc459e3bf03e642f3156fbedb74aa33a847db4937beb5635eb492e93686` used
by the bounded Equinox bootstrap. A shared configuration filename or hash is
not permission to pair it with another executable, flatten an STX image, or
use another variant as a launch fallback.

The Equinox bootstrap session additionally verifies both the complete original
819,200-byte FAT12 image (`3f090651ee586cf32a3f37f41b748ba36c78799e7bf761b66ddca2352579afe7`)
and its supplied `MILENIUM.TOS` chain before materializing any local loader
state. This keeps an otherwise valid FAT12 filesystem or matching configuration
file from being joined to unrelated program bytes.

The same exact Equinox FAT12 root is now retained as a 13-file,
cluster-addressed inventory. `DESKTOP.INF` is cluster 2, 555 bytes, SHA-256
`ce2aa85b442be281f25c22456c0d081d01b51108e96716bba9f867b7e791ab19`;
`MILL22A.INF` through `MILL22F.INF` occupy their original root records; the
four 7,313-byte `2200SAVE.*` files, `DATA12.BIN` at cluster 442 (932 bytes,
SHA-256 `6f1e8ab7720c530f8cf5bfc07497824ff731ce977a15d941dad5acd999c6eeda`),
and `MILENIUM.TOS` at cluster 540 (49,269 bytes, SHA-256
`4584ddc459e3bf03e642f3156fbedb74aa33a847db4937beb5635eb492e93686`)
complete it. `MILL22E.INF` remains an opaque 302,892-byte original cluster
chain (cluster 122, SHA-256
`9aeb6aafceab228521725ffe687cd3d95406d7f272bca77f855ebb600664b2af`).
The inventory verifies each original FAT chain and digest before exposing it
to the bounded Atari bootstrap session. This inventory alone establishes
neither load order nor file semantics. A separate direct-sector STX reader
now verifies the Disk 2 `MILL22E.INF` bytes by hash in memory; no original
image or extracted file is written to disk, and the gameplay path does not yet
consume the file.

| Original FAT12 entry | First cluster | Bytes | SHA-256 |
| --- | ---: | ---: | --- |
| `DESKTOP.INF` | 2 | 555 | `ce2aa85b442be281f25c22456c0d081d01b51108e96716bba9f867b7e791ab19` |
| `MILL22A.INF` | 3 | 7,506 | `74d7d630779fd811aedcdbe31b14e54198eb9ffd673df512dd70b6165c4a37b6` |
| `MILL22B.INF` | 11 | 84,720 | `e315b0ec01f2fe429fdce101765577b893d031389c540de1fbe43eca121d53e9` |
| `MILL22C.INF` | 94 | 9,597 | `a28a49eea33a14210193bbe6e36abf95700ac6789681bf1a9eac5d09a0999055` |
| `MILL22D.INF` | 104 | 18,428 | `de0a95d3e4659a305b3e55b3417a7648127b41866de0a0ca344a81c66979dbc0` |
| `MILL22E.INF` | 122 | 302,892 | `9aeb6aafceab228521725ffe687cd3d95406d7f272bca77f855ebb600664b2af` |
| `MILL22F.INF` | 418 | 22,123 | `26ef995a9c6a43647e7905477168980159d1426d90f901d4f4c32f7cf13e455e` |
| `2200SAVE.I` | 440 | 7,313 | `b0b91572a7cc8ca0b7b112a8ce09bcf0c6645c6b32df836ae8c2eb27d86c333a` |
| `2200SAVE.II` | 448 | 7,313 | `fa11ee72b3ca009d8a5d6cece8ff3f95b01b29ed53106e2d3730c9a545400065` |
| `2200SAVE.III` | 456 | 7,313 | `54519e0eebfe3f3a38b04e4b372caf67476148c135dafbfe8d0a4bcae601eae2` |
| `2200SAVE.IV` | 464 | 7,313 | `8c1709bb7aba3adc2e6538867383229c4d6a285d29a78fb431970d0d926ffbd2` |
| `DATA12.BIN` | 442 | 932 | `6f1e8ab7720c530f8cf5bfc07497824ff731ce977a15d941dad5acd999c6eeda` |
| `MILENIUM.TOS` | 540 | 49,269 | `4584ddc459e3bf03e642f3156fbedb74aa33a847db4937beb5635eb492e93686` |

### Millennium DOS/Atari ST save-artifact comparison

The verified English DOS archive contains a 9,538-byte `2200SAVE.I` with
SHA-256 `a9b3d77534d3d575012f9553bfed9520edf92a83af408c977e7f0fd226a470e7`.
The verified Equinox Atari ST disk contains the four 7,313-byte
`2200SAVE.I`–`2200SAVE.IV` files listed above. `MillenniumAuthenticatedSave`
admits only those five platform-plus-original-filename-plus-size-plus-digest
tuples and retains each supplied byte stream in memory only. It has no save
writer, serializer, import path, or compatibility fallback.

`MillenniumSaveByteComparison` is deliberately narrower than a format parser:
it reports shared physical length, equal/different byte positions, common
prefix/suffix length, and each side's unmatched tail. It does not name fields,
infer slot state, assert cross-platform compatibility, or treat matching bytes
as shared gameplay data. Against the supplied original media, DOS
`2200SAVE.I` and Atari ST `2200SAVE.I` share 7,313 positional bytes, of which
6,030 are equal; their common prefix and suffix are both zero and the DOS
artifact has a further 2,225 bytes. Atari `I`/`II` share 6,719 of 7,313 byte
positions (common prefix/suffix 22/6); Atari `III`/`IV` share 6,607 (4/8).
These are reproducible byte facts, not an inferred save schema. Any altered,
wrong-sized, wrong-named, or unrecognised save is rejected before comparison.

`project-eon --inspect-save <path>` is a separate, read-only diagnostic for a
user-supplied Millennium DOS `2200SAVE.I` file or the verified English DOS
archive which contains the supplied reference save. A direct file accepts only
the recovered 9,538-byte `$0056` envelope. An archive is admitted only after
its complete hash selects the English DOS release, then the expected save hash
is read directly in memory; it is never unpacked or copied to disk. Both
routes report the save SHA-256 plus all 38 recovered columnar records. A hash
matching the supplied English DOS initial save is explicitly labelled as that
reference artifact. Any other structure-valid direct input remains
**unverified provenance** and is reported only as a structure observation: it
is not selected as a release, persisted, converted, loaded into a runtime, or
written anywhere. This makes later
user-save preservation work auditable without confusing file-format validity
with an assertion of original-media identity or save compatibility.

The nonnegative fall-through after the self-loop is byte-verified. At
reconstructed target `+$1a`, 26 original bytes have
SHA-256 `663d5f1418326aa9c0efde064ad95bda21c84d7f23241ce3505f21f1f07474d0`.
They push literal buffer `$2a500`, count `$20000`, the OS-owned `D0` handle,
and selector `$003f`, then issue `TRAP #1`; `ADDA.L #12,A7` immediately
cleans the prepared arguments. `$003f` is the documented GEMDOS `Fread`
interface. Eon's exact-media compatibility path owns a private read-only
handle, reads all 7,506 bytes of the matching FAT entry into `$2a500`, and
never exposes create/write semantics even though the original access mode is
write-capable. This native result is not claimed as an observed TOS D0 value.

The immediate 14-byte suffix after that static Fread boundary is now
hash-locked as the loader-to-configuration-buffer transfer boundary. At
reconstructed target `+$34` (address `$77034`) its SHA-256 is
`845d677c7c17d2152f0e89e0a396b6bbfb1ed6a75479a325b39310bbf0d99e58`.
The original words are `TRAP #1`, `ADDA.L #12,SP`, and `JSR $2a500`; `$2a500`
is exactly the Fread destination previously prepared in the same immutable
target. The production runtime applies the exact configuration as one atomic
memory batch and follows this JSR plus the payload's leading absolute JMP.

The exact first six bytes of the supplied `MILL22A.INF` are
`JMP $2aa88` (`4ef90002aa88`, SHA-256
`5c2fb1d412ca66ba8928a77c22eb0351ab5d3d6fd9c04cff1b037f25a94c7829`).
If file byte zero occupied the `$2a500` Fread/JSR destination, this jump would
name file `+$588`. Native Fread establishes exactly that mapping. The
independently hash-validated candidate entry is file `+$5aa`, 34 bytes later;
the intervening bytes are retained as executable original code, not discarded
as a load-address disagreement. Native control reaches `$2aa88`; only an
explicit generation-owned SR/privilege observation may select its branch.
Both exact branches converge at `JSR $2a51c` and stop before XBIOS `TRAP #14`
selector 2 at `$2a520`.

The live Millennium Atari bootstrap session now executes a bounded 68000
instruction subset for the self-initializing BSS copy routine at `$1d636`.
The exact 28-byte instruction span hashes to
`bae3f526a7a7e42ca59d840ed80606f0f2b5a9f420fe221ddd30f04d9388e30b`. Starting
with the routine's own immediate register loads, it executes 518 instructions,
including 257 original word copies from the hash-bound DATA/zeroed-BSS source
to `$77000`, and stops at that original JMP target. The earlier 54-longword
bootstrap transfer remains bounded byte materialization. The Fopen argument
prefix and GEMDOS boundary at `$7700e` remain separately modeled; no trap is
invoked and no host stack address is invented. Production acquisition also
owns the exact PRG relocation image and narrow read-only config service
described above. It reaches `$2aa88` autonomously and `$2a520` after a typed SR
observation. This is not a general 68000 decoder or GEMDOS implementation,
and no Atari display state or gameplay is fabricated.

The static evidence records below are the contracts used to validate that
narrow service. Statements that a parser does not select a result describe
the parser in isolation; production selects only the exact, hash-bound
read-only compatibility result documented above.

The caller-connected local path also executes the target's complete 14-byte
Fopen prefix before that boundary. Its three original pre-decrement writes—
access mode `$0002`, pathname pointer `$0001d6e4`, and selector `$003d`—are
recorded as eight relative stack bytes in final memory order: `$003d`,
`$0001d6e4`, `$0002`. The record has stack delta `-8` but no chosen initial
A7 address: Project Eon does not allocate a host stack, invoke GEMDOS, choose
a file handle, or follow either result path. Execution stops at the original
`TRAP #1` at `$7700e`; this adds only byte-proven local 68000 effects between
the BSS jump and the existing operating-system boundary.

The immediate post-`Fopen` result gate is separately symbolically executed,
without supplying a GEMDOS result. Its ten original bytes at target `+$10`
(SHA-256 `d124b586e52a783689925186d8cc93366870526fd894567b7c55761a617807c7`)
encode `MOVE.W D0,-(A7)`, `MOVE.W #$003e,-(A7)`, `TST.L D0`, and `BMI.S -2`.
The first saved word remains an opaque D0 dependency; Eon records only the
known additional stack delta of `-4` and both original successors: the
negative self-loop at `+$18` and the nonnegative static Fread-preparation
entry at `+$1a`. It does not choose D0's sign, materialize a handle, invoke
Fclose/Fread, or treat either successor as dynamically taken.

The gate's nonnegative **static** successor now has its next local execution
prefix recorded too, but is not selected as a runtime outcome. At target
`+$1a`, 18 original bytes push literal Fread buffer `$2a500`, count `$20000`,
the opaque GEMDOS-owned `D0` handle word, and selector `$003f`. The resulting
relative frame has delta `-12`; its handle slot is explicitly reserved at
frame bytes `+$2..+$3` rather than populated by Eon. The prefix stops at the
original Fread `TRAP #1` at target `+$2c`. This is a caller-linked symbolic
continuation from one encoded successor, not a claim that Fopen succeeded or
that Fread is reached, called, or supplied a result.

The SDL launcher creates this bounded session only for the exact identified
Equinox image when the Atari ST Millennium card or CLI target is selected; it
does not reuse the DOS title flow for that platform.

The Equinox payload's first JMP is now traced through its first proven control
block. Its absolute references establish an observed load base of `0x2a4de`,
which resolves the target `0x2aa88` to file offset `0x5aa`. At that offset the
original sequence first invokes `TRAP #14` with selector `0x15` and a zero
longword argument, then `TRAP #14` with selector `0x06` and longword
`0x2a612`. It contains literal JSR destinations `0x2b55a`, `0x2aa68`,
`0x2aa0c`, `0x2b2be`, `0x2b448`, and `0x2aa0c`, before `PEA 0x2ab0a`, a final
`TRAP #14` selector `0x26`, and `RTS`. Project Eon verifies this exact byte
sequence in the original FAT chain and reports the control facts. It does not
name or emulate trap effects, execute the JSRs, synthesize a configuration,
or write any disk data.

The preceding loader bytes independently name an Fread destination of `$2a500`
and then encode `JSR $2a500`; the exact read-only compatibility service now
supplies that buffer. The supplied leading `JMP $2aa88` maps to file
`+$588`, rather than the separately bounded `+$5aa` candidate block. The
intervening 34-byte original prefix `$2aa88..$2aaa9` (file `+$588..+$5a9`,
SHA-256 `dede20eddbd8015da1d1a4f2f5e53424c2bc2195bff238d830ea24c9f522ea59`)
has an SR-dependent branch to `$2aaa4`; a typed SR observation selects the
original branch. The supervisor path applies only the directly encoded
`MOVEP.W`, `MOVE.B`, and SR effects; the user path bypasses them. Both execute
`JSR $2a51c` and stop before its first XBIOS trap at `$2a520`. A typed observed
selector-2 D0 result admits the exact `ADDQ.L #2,A7`, big-endian store to
`$2a50a`, and selector-3 stack prefix, stopping at the next trap at `$2a52e`.
The 20-byte continuation hash is
`751915c217471e4763ebeef2928dc4cca68bc481dae3113adabb441c2446ee2f`.
The following typed selector-3 result admits three more exact instructions:
stack cleanup, an atomic big-endian D0 store at `$2a50e`, and the selector-4
stack prefix. The bytes `$2a52e..$2a53d` hash to
`f4a7b019591ccff43e4478ac1549e262387ebfb22c16ded18457fe2aca6bbcc2`.
Execution stops before selector 4 at `$2a53c`; its result remains external.
A typed selector-4 D0 result admits only the exact low-word store at `$2a512`.
The enclosing 12 bytes hash to
`42c6d7ede7609ced9c859e6222d678edf861018b86ee80be2cfe6f8a23010e44`;
execution now stops before Line-A initialization opcode `$a000` at `$2a546`.
No Line-A registers, pointers, display state, or firmware effects are inferred.
A typed observation may provide returned A0 plus the exact values read at
`8(A0)` and `12(A0)`. The local 24-byte block hashes to
`1705523f57debe7644c3a874cd76e42464f1f34f227c9ee1247026afdb2f3539`;
the values are committed together at `$2a514/$2a518`. RTS reaches `$2aaaa`,
whose eight deterministic bytes hash to
`37f9fb95e45dc6c4807821ac79189a2d764fffe6bbbef6196ee17f3ad1a18684`,
then stop before XBIOS selector `$15` at `$2aab0`. No Line-A firmware state or
selector-$15 result is invented.
A typed selector-`$15` observation records the unused D0 return. The 16-byte
continuation hashes to
`de3f0996c3b76c20c1e83a686f9a97f7a5ad8f9575a03d8f01b7f4cadf45a233`;
it cleans six stack bytes, pushes pointer `$2a612` and selector 6, and stops
before `TRAP #14` at `$2aabe`. Selector 6 remains the external boundary.
A typed selector-6 observation records its unused D0. The 10-byte continuation
hash is `ba614a28f861921a263225ef85209b20dc2673ea3444cb556b88ca29b2b23163`;
after six-byte stack cleanup, execution stops before `JSR $2b55a` at `$2aac2`.
The separately inventoried file-`+$107c` candidate maps to `$2b57c` and remains
rejected. Direct inspection of the admitted memory at `$2b55a` instead yields
`48e7fffe61000038`, hash
`b1b4328c9f54737553994259dac4dfb0247bf422414ed05a1c5c6166ec37ba62`.
The native path executes its MOVEM save and BSR control transfer, stopping at
the newly exact external callee boundary `$2b59a`.
The first 16 genuine callee bytes hash to
`967cb0022c8e29e0bef0dae618b95750fff3afa255094f9356210f1c89686fa3`.
Native execution preserves the BSR return `$2b562`, derives A3 `$2b0e8`, and
atomically clears `$2b6b8`; it stops before the D0-indexed instruction at
`$2b5a6`. No source index or register value is invented. A generation- and
sequence-owned observation supplies D0 and the byte at derived address
`$2bdfd + sign_extend(D0.W)`. Production verifies it against owned memory.
The exact 12-byte instruction pair hashes to
`e87859079e18a266cc359d7e0be47667c5cfe79dbffa05daad80ee951fa777d7`;
both writes to `$2b6b0/$2b6b1` commit atomically. Contradictory, stale, and
revoked observations change neither checkpoint nor memory.
From `$2b5b2`, 48 hash-bound bytes
(`4345389397550c90280802d10a3f03b3e181745bcb98f8c693a2c0980722a1ef`)
perform the deterministic A1/A0/D7 setup and seven atomic initialization
writes. Execution stops before the next D0-indexed word read at `$2b5de`.
That read uses a typed D0/source-word observation at
`$2bdfe + sign_extend(D0.W)`, checked against owned memory. The 18-byte block
hashes to `6fae36f2f65050ca3ff99c8cb73f43a8c130dd4d252d4b7d38d0be9118eeba78`;
two direct word stores commit atomically before the next indexed read at `$2b5ec`.
That second read resolves through A3 plus the word just loaded into D0. The
first pass reaches `$2be08`; subsequent D0.W values and indexed addresses are
derived from the preceding observed word plus the exact `ADDQ.W #2,D0`.
Production rejects a fresh or contradictory D0 on later iterations and checks
each typed source word against owned memory. The exact 20-byte tail hashes to
`82379ace33d5464b74e03aa0669f8a1097498fd21ce3639c180ab5e21cac810b`;
it derives A0 `$56eee4`, atomically stores it at `$2b620`, increments D0.W,
decrements D7 to 1, and records the taken DBF target `$2b5b8`. Contradictions
and revocation commit no checkpoint or memory changes. The taken DBF edge
resumes at `$2b5b8`; its 42-byte loop-setup span hashes to
`9efa7511411f3ca6698746d8bac484420a14e67e35467be2909f3647b0612034`.
With A1 advanced to `$2b64e`, seven initialization writes commit atomically,
then execution returns to the D0-indexed word boundary `$2b5de`.
The remaining two iterations reuse the same typed source contracts; their
second indexed reads both resolve to `$2be0c` from carried D0.W state. A1 advances through
`$2b64e` and `$2b67e`; D7 becomes zero and then `$ffff`, so the final DBF
falls through to `$2b600`. Its 28-byte epilogue hashes to
`51ea54e46ad38380435c7a367889825fce566b4f33036fb5dd38846dafdf4ab7`.
Six direct initialization effects commit atomically, RTS returns to `$2b562`,
and execution stops before the saved `MOVEM.L (A7)+` restore frame.
That frame is one typed observation containing all 15 longwords in mask
`$7fff` order, its A7 address, and the required caller return `$2aac8`.
The exact MOVEM/RTS bytes hash to
`7f09b538ef863cae65b4a16e1301251bde1fed37c1dba591dd4ec9f4b34106b1`.
Restoration and RTS commit as one checkpoint transition; A7 advances by 64
bytes including the return longword. The caller's six-byte absolute JSR hashes
to `fd41f7c5a0cdb684768c3da230cb9ca56bac136abd2254b55090d6b1cf58da78`.
Execution stops before its target `$2aa68`.
The admitted bytes at `$2aa68` are not the older 22-byte-shifted candidate.
Their exact 12-byte prefix is `2f3c0002aa423f3c00264e4e`, SHA-256
`fd6e1ace58bbc4108fcc0b8a7f75103c04337c41d24b2c9de5907f9538aaf439`.
It pushes pointer `$2aa42` and XBIOS selector `$26`, then stops before
`TRAP #14` at `$2aa72`; no firmware result is inferred.
A typed selector-`$26` D0 return advances through exact cleanup and RTS bytes
(SHA-256 `59f7345ed980fd79117e7ad10db1a93c3872cafca3000afb7ef3f7eda5603adc`).
The caller then sets D7 to `$2a640` and reaches absolute `JSR $2aa0c`; its
12-byte span hashes to
`7218804023c2ec3e694e19b581efeb17703f7bfe78d77b6da330354cc23a18f2`.
The exact absolute JSR at `$2aa0c` (`4eb90002a5aa`) hashes to
`25939d2a8a98420749b181f742081cc576f302cffd0bea5b8008765af3b5d9f0`.
Its target `$2a5aa` pushes open mode 2, the proven D7 filename pointer
`$2a640`, and GEMDOS selector `$3d`. That 12-byte prefix through `TRAP #1`
(`3f3c00022f073f3c003d4e41`) hashes to
`bdfb77219a19903ee730f3361af0958841aae3570ef3ed0d2ea60c3b56a3491e`.
Execution stops at the trap instruction `$2a5b4`: no handle, filesystem
access, return value, or post-trap control flow is inferred.
A generation-owned typed observation may now supply the raw signed D0 return.
The exact 12-byte cleanup/store/test/RTS continuation hashes to
`dfe4c3bc4466d6d8772f3633cb125f64ea7a9114d3d0be45aca5be3daf28b30b`;
it atomically stores D0.W at `$2a5fa` without treating it as a valid host
handle. At `$2aa12`, nonnegative D0 takes BPL to `$2aa1c`, loads literal D0
`$7d42` and D1 `$2c24a`, then stops before `JSR $2a5c2` at `$2aa28`. This
22-byte branch path hashes to
`e3c9dfa674089f687e0042be07645d2d57bf321a76d53b0276f86ba8316f06f4`.
Negative D0 executes the original JMP to `$2a632`, whose `BRA.S $2a632`
is an exact failure spin; the 12-byte branch/JMP/spin path hashes to
`3a06cb0af877cc363d5ad25b670d680c77b4abcd00955b260c2139270b57426c`.
The positive `$2aa28->$2a5c2` call now executes five exact argument pushes.
The 16-byte prefix `2f012f003f390002a5fa3f3c003f4e41` hashes to
`6d2ddd7da4866769c78162433427fb37fe2f885926f429c098fca3062e282921`.
It passes count `$7d42`, buffer `$2c24a`, the word previously stored at
`$2a5fa`, and selector `$3f`, then stops at `TRAP #1` `$2a5d0`. Eon neither
reads a host file nor claims the buffer has been populated.
A typed selector-`$3f` observation supplies only raw signed D0; buffer bytes
are deliberately not required because the following original `TST.L D0`
does not branch. The 10-byte cleanup/test/RTS body hashes to
`9f590fdbc6197d898da37312cddcb27a0411bf687877778f77320cb5c61f8ed3`.
The caller's absolute JMP to `$2a5dc` hashes to
`a3bf89946746662879548e7a74f8f77c8d107c234cae2908c9b94abe94b19f89`.
There the exact 12-byte handle/selector-`$3e` prefix hashes to
`e815352850ca1cb7dffb7fa6d7e46d7775e82146695009e790e525daac17a2e9`
and stops at Fclose `TRAP #1` `$2a5e6`. No file bytes or host I/O are inferred.
The typed raw Fclose return advances through its six-byte cleanup/test/RTS
body (SHA-256
`1653b046f59ffdf7cdcdae81914ab08b45f9fd09915e21b1c27ea8c6021e0b2f`).
The caller consumes only two Fread-buffer words before its next call. A
bounded typed observation supplies exactly those four bytes at `$2c24c` and
`$2c24e`; Eon commits them atomically, loads D6/D7, and reuses the already
owned selector-3 pointer as A5. The 16-byte consumer/call span hashes to
`06aca8d014e4064f17c8dba3c9b19ed705214dcb63cc41b0b3d9f8da7a2cd782`.
Execution stops before `JSR $2b2be` at `$2aaec`; no remaining buffer is
invented or admitted.
The loaded `$2b2be` target begins at file `+0xdbe`, not the older candidate at
`+0xde0`. Its 32-byte deterministic setup hashes to
`73fd6f3a91efb666e74c8022cd546f20457e599c36268691b0a27f43b22dc2bd`.
It derives A3 `$2b2ba`, transforms D6/D7, stores both words atomically, copies
the owned A5 into A6/A0, sets D5 to 4 and clears D2. Execution stops before
`MOVE.B (A4)+,D0` at `$2b2de`, source `$2c250`.
A generation-owned observation admits exactly that byte. The production
facade rejects it unless it equals the byte in the hash-admitted
`MILL22A.INF` Fread image; the same check covers every later token payload,
so typed input cannot manufacture decoded pixels. Rejection leaves both the
consumer checkpoint and native memory unchanged. The 12-byte
read/copy/mask/branch span hashes to
`948e269d0e24d6ec05013d07ffe3d3ba66400189b98a30d676b44e5b39683fe6`.
Bytes with no `$c0` bits reach the first pair copy at `$2b2ea`; a bit-6-clear
value reaches `$2b3b8`, a bit-7-set value reaches `$2b376`, and bit 6 alone
reaches the next source read at `$2b338`. The exact nonzero bit-gate span
hashes to `4b98ca43cbf9af758b5d56087a8d113f23fedf107e1320a2a6ee137d6cfe92c3`.
On that zero-bit path a second typed observation supplies exactly the two
bytes at `$2c251..$2c252`. The exact eight-byte pair-copy/A5-advance/D6-
decrement prefix at `$2b2ea..$2b2f1` hashes to
`8b97786735b1f1be41f931a62098f2f1080b5067b2db2a9835125619ad3b7623`.
Eon atomically retains those source bytes and copies them to the owned A5
destination, advances A4 by two and A5 by eight, and decrements D6. The exact
48-byte counter continuation at file `+0xdf2`, runtime
`$2b2f2..$2b321`, hashes to
`9b3476f5d2ecb028149eec6ee575cd79c7c9f94589a7e7398d794ecd176f04ef`.
Eon now executes its normal-path D6 run dispatch, D7 row dispatch, four-plane
D5 dispatch, A0/A5/A6 address updates and D2 run countdown. It returns to the
typed pair boundary, the next typed token boundary, or the proven RTS at
`$2b3c6` according to those owned counters. No new source byte is admitted by
that deterministic transition.

The other three token forms are now native under typed source observations.
Bit 6 alone uses the low six bits as a run length, reads one byte and repeats
it into both bytes of every destination word. Its exact 68-byte path at file
`+0xe32`, runtime `$2b332..$2b375`, hashes to
`6429d7b0634cff176ec01486b3f4e05bd648e3de11a67edd151f8345724b6701`.
Bit 7 plus bit 6 uses the low six bits as the run length and writes the two
typed source bytes in reversed order; its exact 66-byte path at file
`+0xe76`, runtime `$2b376..$2b3b7`, hashes to
`dbf80460ade3c9cc5fba8b4a62937920cc9e131052d3a48bfc8b0981e150a9b9`.
Bit 6 clear with bit 7 set forms a 14-bit run length from the token's low six
bits and one typed count byte, then joins that same reversed-pair path. Its
exact 14-byte prefix at file `+0xeb8`, runtime `$2b3b8..$2b3c5`, hashes to
`72fa63385edc5122cd3fe1c4031d0a0089a187d498c04ff1f8be912f4462b0c5`.
Each admission atomically retains only its consumed source bytes and the
statically derived destination words. The common counter engine bounds output
at the next token or routine RTS; no display or renderer interpretation is
assigned to the decoded words.

After the decoder reaches its verified RTS at `$2b3c6`, the exact 18-byte
caller continuation at file `+0xd36`, runtime `$2aaf2..$2ab03`, hashes to
`155575e295ad1e7831c0eef9809316db6f68321beb0661c03b7c14bb141f793e`.
It loads A3 `$2a64c`, A4 `$2a66c`, and calls `$2b448`. The callee's exact
62-byte deterministic prefix hashes to
`748d9b2df05839b68583069e29ff34954477ce7a367b0a88ef9e9bad7abfa0ca`.
Eon clears eight longwords at the decoder's final A5, then copies the 24
original longwords at `$2a66c..$2a6cb` to `$2b3c8..$2b427` in one atomic
batch. Those 96 immutable source bytes hash to
`a2263d35c251e787a9a5705a5277bcf641321817f825e7689081280fbd157dfe`.
The existing 16 destination words at `$2b428..$2b447` are admitted as one
ordered typed observation. The exact 40-byte span at file `+0xf86`, runtime
`$2b486..$2b4ad`, hashes to
`0866601f1a271ee74b399dd544b5b1ced15693e600c30034531a094dbc41d746`.
For each of 16 groups it adds the three adjacent byte pairs in the copied
source, stores each low sum byte back at the first byte of its pair, and adds
carry weights `$0100`, `$0010`, and `$0001` to that group's destination word.
Eon commits the 48 byte writes and 16 word writes atomically. Execution then
stops at `TRAP #14` `$2b4ac`, with selector 6 and pointer `$2b428` retained;
the XBIOS result is accepted only as a generation-owned typed D0 observation
and is not assigned palette, display, or timing semantics. After that return,
the exact 16 bytes at file `+0xfae`, loaded runtime `$2b4ae..$2b4bd`, hash to
`9e3fd4aeca606c5560b204d12a20a77de12552ded7fa64a0677cca56c4676bf1`.
They clean six stack bytes, overwrite D0 with `$00004e20`, execute exactly
20,000 `SUBQ.L`/`BNE.S` delay iterations, then decrement D7 from 6 to 5 and
take the first outer `DBF` edge to the corrected loaded address `$2b46e`.
This transition changes only
typed register/control state, so it has no runtime-memory effect batch to
commit. Each of the six recurrent passes now admits the current 96 source
bytes and 16 destination words as one typed observation, checked against
native memory by the production facade. The exact recurrent setup, arithmetic,
and trap span `$2b46e..$2b4ad` hashes to
`a50d1864336da9b76c9594f94b2eb736108d738d0aefc6443a91c8e8fdd7088b`;
each pass atomically commits its 48 byte and 16 word effects, then requires a
new typed selector-6 return before its delay and D7 transition. After pass
seven, D7 becomes `$ffff` and falls through to the terminal selector-6 trap
at `$2b4c2`. Its exact ten-byte path at file `+0xfbe` hashes to
`876ea72e7f61e2604ffa34d0fae7a6c1b3f880aa43e88006af18e1f67677c967`.
A final typed raw return owns the six-byte cleanup and local RTS at `$2b4c6`.
The RTS destination is now a generation-owned typed stack observation. Only
the exact return `$2ab04` is admitted; the stack address is retained without
reading or fabricating unrelated stack contents. The 12-byte caller span at
file `+0x604`, runtime `$2ab04..$2ab0f`, hashes to
`ae672762da7616abc67d0a1e5a5aaf3ab540b96b94b9689b31f8a11a8de256d7`.
It loads D7 with the corrected second configuration filename pointer `$2a634`
and calls the already bounded `$2aa0c` helper. That helper deterministically
reaches the existing GEMDOS selector `$3d` boundary with open mode 2 and D7
as its filename pointer. A dedicated second-config observation accepts the
raw signed D0 return only in that caller context and atomically stores its low
word at `$2a5fa`. The exact shared helper then dispatches a negative return to
the proven `$2a632` failure spin. A nonnegative return loads D0 `$7d42` and D1
`$2c24a` and reaches the existing `$2a5c2` Fread helper boundary. Reusing that
path is justified by the identical `$2aa0c` call target; no open operation,
file content, handle validity, or filesystem effect is inferred.
On the success path, dedicated typed Fread and Fclose observations retain only
their raw signed D0 results. The shared Fread helper uses the already proven
handle slot, buffer `$2c24a`, and count `$7d42`; its exact cleanup then reaches
the selector-`$3e` Fclose boundary. The six post-Fclose bytes hash to
`1653b046f59ffdf7cdcdae81914ab08b45f9fd09915e21b1c27ea8c6021e0b2f`
and reach RTS `$2a5ec`. A separate typed stack observation admits only its
second-caller return `$2ab10`. The exact 22-byte caller span hashes to
`eea2683953b1fe18e3e7b88e1744fa10a9684444fe183d283efee9f54302c1a0`;
it restores A3 `$2a64c`, A4 `$2a66c`, pushes the PC-relative pointer `$2ab2c`
and selector `$26`, and stops at XBIOS trap `$2ab24`. The selector result and
all referenced-data meaning remain external until supplied as a typed raw D0
observation. The exact four-byte cleanup/RTS suffix hashes to
`2b1d33a613d225ccb932ee7c7ad5efb29dcdd736ba28ad3c4b75162694bc09ed`
and reaches RTS `$2ab28`. Its typed stack destination is fixed to the original
staged PRG caller `$77042`. The exact 22-byte caller continuation, SHA-256
`dc2a50400e22fdbe4870f790d4f70c7446caa379dc68281a0445db4ee027fe4d`,
retains the literal stack longword `$11e00`, pushes open mode 2 and filename
pointer `$1d6d8`, and stops at GEMDOS selector `$3d` trap `$77056`. No meaning
is assigned to the preserved longword or service result. The filename pointer
is now resolved through the exact bootstrap DATA-to-BSS-to-target copies: its
12-byte NUL-terminated source is at `MILENIUM.TOS` offset `$121c`, runtime
source address `$1d6d8`, and hashes to
`393a936fc20d9f40ecace75f74947833d28e947e3ba9a987761a7d1eb92a575b`. The
hash-bound `$77042..$77057` caller passes that pointer, whose contents are
`MILL22B.inf`. The matching regular FAT12 root entry is cluster 11, 84,720
bytes, SHA-256
`e315b0ec01f2fe429fdce101765577b893d031389c540de1fbe43eca121d53e9`.
This proves the requested pathname and the corresponding supplied file. Its
first six bytes are an absolute `JMP $1c62c`; with the caller's `$11e00`
destination, that target is file offset `$a82c`. The following 24 bytes hash
to `f97319598c3c193dc292abbf86c0b94c814f4b9ecafcdba612bb0116660c93b6` and
decode to a status-register branch followed by three hardware-initialization
instructions. This identifies a code-shaped entry and validates its bounded
address mapping, but does not prove that Fread returns the bytes or that the
entry is executed. A
nonnegative admitted Fread count up to 84,720 copies that prefix of the
immutable, hash-verified file into the original `$11e00` buffer; a negative
result copies no bytes, and larger counts are rejected. This advances the
caller past the read. A typed signed raw result admits the exact handle-word
push, pending selector `$3e`,
test and branch. Negative results reach the `$77060` self-loop through the
10-byte span SHA-256
`d124b586e52a783689925186d8cc93366870526fd894567b7c55761a617807c7`.
Nonnegative results additionally push buffer `$11e00`, count `$20000`, the
handle word and selector `$3f`, reaching trap `$77074`; the complete 30-byte
span has SHA-256
`2ceb9e3c6a8c2882f13708d64367b0a9f8bf18ee7456ea396a3e600734825476`.
The raw Fopen return and Fclose result remain external; the hash-bound filename,
Fread destination, and admitted file-byte transfer are explicit native facts.
Typed Fread results of either sign follow the same eight executed bytes,
SHA-256
`368338a18784d37b5867fa551121703b2fb0ab613db51cbc5b2c08e14f474558`,
which remove 12 stack bytes and reach the pending selector `$3e` trap at
`$7707c`; the runtime applies the matching prefix of the admitted FAT file to
the `$11e00` destination, as described above. A typed Fclose result similarly
has no inferred meaning. Its exact cleanup and branch reach `$770a2`, write original constant `$361436a7` to
`$2ab2c` and `$11dfc` atomically, and stop at local RTS `$770ba`. The
concatenated executed span hashes to
`aa177208872c4125af13601feb4566003e5fb01c851c44f8b7f4904fb5f52b52`;
the skipped embedded strings are not executed. The bootstrap entered this
staged target with `JMP $77000`, not a call, so no return destination exists in
the admitted instruction stream. Eon accepts the terminal RTS destination only
as a typed even 24-bit address, retains it, and stops without inventing a
caller continuation.
No selector-3 return, display, input, or other firmware effect is inferred.

The hash-identified `MILL22B.INF` module now has a separate bounded entry
session. After the loader's typed final RTS observation, the runtime advances
the entry edge only if the observed return address is `$11e00` and all six
original jump bytes are present in native memory. It does not mark that
deterministic jump as externally observed. Other return destinations leave the
entry session at its boundary. This reaches `$1c62c` without inferring a
GEMDOS return. Before accepting the typed SR/privilege observation at that
exact PC, it checks the
complete 24-byte entry prologue and the local helper bytes through the
`$1f92e` TRAP against loaded native memory. A transfer shorter than the six
entry bytes cannot advance. An observed supervisor path records the original ordered writes to
`$ffff8800`/`$ffff8802`, applies the later `$0300` SR value, and joins the user
path at `$1c648`; an observed user path takes the original branch and emits no
hardware writes. Both paths execute the local call and relative argument
pushes to the first XBIOS boundary, selector `$26` at `$1f92e`. The relative
stack bytes are `$0026, $0001f934`; no host stack address or service return is
created. This executes only the hash-bound module prefix and still does not
establish screen contents, input handling, or a playable game state.

The exact continuation bytes at `$1f930` are `ADDQ.L #6,A7` followed by `RTS`
at `$1f932`, returning to `$1c64e`. That caller pushes a zero longword and
selector `$15`, reaches its next XBIOS trap at `$1c654`, removes six bytes at
`$1c656`, then calls `$11e18` at `$1c658`. This is the statically identified
successor boundary, not an admitted runtime continuation. The module alone does
not establish selector `$26`'s hardware or memory effects, its return register
contract, or that the service returns. Admitting a continuation requires a
generation- and sequence-bound trace of the actual trap A7 and six argument
bytes, post-service PC/SR/registers and memory effects, plus the return address
at the stack location consumed by the local RTS; it must resolve to `$1c64e`.
The subsequent trap observation must establish selector `$15` at `$1c654` and
its actual zero argument frame. No service name, result, or firmware behavior
is assigned by this static map.

The following hash-bound local path is now admitted only from a typed
selector-$15 return. `MILL22B.INF` file `+$a854` maps to `$1c654`; its 10-byte
`TRAP #14; ADDQ.L #6,A7; JSR $11e18` caller span hashes to
`b553e819435703a8ba790781ccc1137f9e88d1d4827a47d289695445f7256131`. At
`$11e18` (file `+$18`), the 42-byte sequence that calls selectors `$2`, `$3`,
and `$4` and stores their observed D0 values to `$11e06`, `$11e0a`, and the
low word at `$11e0e` hashes to
`569b54f0d351f7db543b15c4e0227fd9b21e078dadffaa45ee767d1d1ceae474`. Each
external result is checked against its generation, sequence, trap, argument
word, post-service PC and A7; the corresponding original-width memory store
is applied atomically. Selector values and results remain uninterpreted.
After the last store, execution stops at file `+$42`, loaded address `$11e42`,
before Line-A opcode `$a000`. The 44-byte prefix through that opcode hashes to
`3b64ebbfce7fcec18135159b6d2338fcf3695e67e378c1983d28c63cb0b35e88`; the
opcode word alone hashes to
`20b64b56f584ec6c5184846cbeb974347b5e4c25cb49628ce1426fd0d2128ae7`. No
graphics effect, frame, or gameplay meaning is inferred.

The exact post-opcode local continuation is also hash addressed. File `+$44`
through the Line-A suffix RTS is 22 bytes, SHA-256
`5ab9d1696078069db836401df103614c0cb0862dd25d8dde549ee7f96dd2aa06`; it
loads longwords from A0+8 and A0+12 into A3/A4, stores those raw values at
`$11e10`/`$11e14`, then returns to `$1c65e`. Runtime accepts these reads only
as an opaque external observation with exact addresses and bytes, matching
known native memory where available, and an RTS stack value of `$1c65e`.
The caller at file `+$a85e`, loaded `$1c65e`, is 96 bytes with SHA-256
`3eac6059a1d4d063b2d8f107b236aa76f63e324aea672e5fc49561ac25309a35`. It
stores the observed post-Line-A D0 at `$1ff66` (the local suffix leaves D0
unchanged), compares the previously
observed longword `$11dfc` to `$361436a7`, and on mismatch stops before the
unadmitted JMP `$2637e`. On equality, local instructions set addresses
`$12424`, `$12428`, `$12430`, `$12434`, reset A7 to `$1cada`, and call the
14-byte local routine at `$1c5a0` (file `+$a7a0`, SHA-256
`08f40fb3653f5428f32760d322ce08e49e55f940b74bee9472ada9637e13ba0c`). The
routine stores `$1cae0` at `$1242c` and returns to `$1c6be`. The next local
callee begins at file `+$1160c`, loaded `$2340c`; its 22-byte prefix hashes to
`e773ba06fbe710796e42e0b323b3ed2b63a9d97d6b087e1f8386e060c1096be2`. It
calls the local copy helper at `$14e20` (file `+$3020`, 40 bytes,
`5a59557110f2435a7c795c82d11a2bde496acacf30be05f532024a62f21a9f39`), which
copies `$5f00` bytes from observed `longword[$11e0a] + $1680` to `$27326`. The
observed source byte span is required; known-memory conflicts, wrapping,
unaligned addresses, and overlapping ranges are rejected. The next local call
at `$2010e` (24 bytes, SHA-256
`02d0c1902077eccefdd88b85e64823bd1a004f7375afa357ac679074c8af3377`) resolves
the table word at file `+$af36` / `$1cd36` (SHA-256
`7c8f3f81b07b41558863745af3bf20d0efc594947659ed7b9390a0b6d9d77244`) to
macro bytes at file `+$c0cf` / `$1decf` (SHA-256
`dec3e22f141ef825023ad1a061227f60183668a5d254310d9f057c06a466183a`); the
dispatcher `$1fffc` (51 bytes, SHA-256
`07c62426cd5874d72fac9ef033d9c5a53512248062c7b59afa7f2f6d855066d5`) and
command handler `$2009e` (60 bytes, SHA-256
`1c40ffe44b9d4365635b1e802e7472bc32f45dcd0cbe64f474b7361074c71e33`) consume
the first command only. The original bytes at `$1decf` are `16 01 06 10`;
handler `$2009e` consumes opcode `$16` and operands `$01,$06`, leaving the
next token `$10` at `$1ded2` and returning to dispatcher PC `$20026`. Its
bounded arithmetic produces low-word offset `$1e01`; with raw selector-3
longword `$00080000`, the `$1ff66` store is `$00081e01`. The dispatcher first
sets `$1ff76` to 1. The native session first records that next-command
boundary, then its hash-gated local continuation consumes the remaining
tokens, operands, text, second `$16` command and terminating NUL. A separate
read-only disassembly confirms the full 44-byte macro through NUL at
`$1defa` (file `+$c0cf`, SHA-256
`c4c430dfed566d9f150ff3bc759f97d9642d6b819db86a00d638cd44cfc2f037`). Its
two operand handlers at `$1ffa0` and `$1ffca` read the runtime word at
`$11e0e` and store pointers at `$1ff5e` and `$1ff62`; their 40-byte hashes are
`2fcb317f626e51083cc64349aa163c086c887339e6acc0b3977c9a50fa3e60d9` and
`163b347c6a3fe378ece8ee2382581ff88a6f28f682dbb10df84e7f15860b781c`. The
positive-mode raster routine at `$201e0` (112 bytes, SHA-256
`b17d55dd892c07ea84a53cd1c6ba2a07e212ed2f6cfa9f3632363c6cdaabf970`) reads
glyphs at `$1fc86` and changes the screen addressed by `$1ff66`. Static control
flow then reaches GEMDOS `TRAP #1` selector 7 at `$11ebc`. The native
continuation now applies the exact glyph/mask writes to owned memory from the
current selector-4 word and typed `$5f00` screen source, then stops at that
external trap with selector 7 prepared. It does not execute a Crawcin result.
The patterned test buffer is not a recovered display frame and proves no
pixel parity.

The later static route at `$2341c` prepares selector 7 at `$1cad0`, with call
returns `$23422` at `$1cad2` and `$1c6c4` at `$1cad6`; its six-byte stub at file
`+$b8` hashes to
`418247414cff2845909ba70c0283db550e2719ff7b39ca694994faf43c5a13ce`. Atari's
November 26, 1985 GEMDOS quick reference names selector 7 `Crawcin`, a raw
character read from standard input without echo, and says GEMDOS returns LONG
values in D0 ([GEMDOS Quick Reference, pp. 74–75](https://bitsavers.org/pdf/atari/ST/Atari_ST_GEM_Programming_1986/GEM_0087.pdf)).
The return path has been statically followed through caller `$23422`, helper
`$14e48`, and flag check `$1fc10`. If the runtime byte at `$1fa0f` is zero,
the code reverse-copies the materialized `$5f00` bytes from `$27326` to
`longword[$11e0a] + $1680`, overwrites Crawcin's D0 with `$17bf`, and proceeds
to GEMDOS selector `$3d` at `$11fd8`. Thus Crawcin is not a wait boundary on
this path. If `$1fa0f` is nonzero, the code clears it and reaches unclassified
Line-A opcode `$a00c` at `$1fc82`; D0 use and service effects are unknown.
The initial module byte at `$1fa0f` is zero, but runtime mutation has not been
observed, so this branch point remains an explicit preservation boundary.
No key mapping or gameplay action is inferred. The raw D0 result has no
established gameplay use on the zero-flag path.

For provenance, the 128-byte caller span at file `+$11622` / `$23422` has
SHA-256 `e729e876017d21231785dd9cbfb6b919bbd42e548c6da3d5d1f6e88a9d58876f`,
and the 128-byte helper span at file `+$3048` / `$14e48` has SHA-256
`2a330a38ccc81c772a6c79dc384b6c017e2b0484ef3cdf75afb937b9a02937d9`.
The `$1fc10` helper span (114 bytes; file `+$de10`) hashes to
`45c2b6f36d77764a33fea38d513a18d3b2cb32a52560b248516e27be36946a05`; the
eight-byte `TST.B`/`BEQ` at `$1fc6e` (file `+$de6e`) hashes to
`5a60f4ddcb2df53fe59220ea036e24031f8393ca951735aeb2983bce78655d58`; RTS at
`$1fc84` (file `+$de84`) hashes to
`1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad`.
The native session accepts a typed observation of the current `$1fa0f` byte
and post-BEQ PC only when those spans match both the source module and loaded
native memory. It records the successor but applies no effects and executes
neither path; no emulator capture has supplied such an observation yet.

### 2026-12-05 supplied Millennium Atari STX disk inventory

The user-supplied outer archive `millennium_2_2_ed.zip` at Downloads and
`~/.projecteon` is byte-identical (256,541 bytes, SHA-256
`7933ac74a69f14564c318143a22172147286f201f3f3c297045c0d90ac8e4c17`). It
contains two nested ZIPs. `millennium_2.2.zip` (71,047 bytes, SHA-256
`52db19e34f1738e0d63d5e15c6574e534e8cf256aa3136218d0927679f440cb1`)
contains `Millennium 2.2.stx` (423,696 bytes, SHA-256
`081d8bc102b8c7669c5cb21abace9b08532bc0b34164f11465d0c87b63a422fd`).
`millennium_2.2_(b).zip` (186,180 bytes, SHA-256
`2191c7afc23f0c0191b1c659d787192ac425c6f271112c74b514a56af77e9e77`)
contains `Millennium 2.2 (B).stx` (381,456 bytes, SHA-256
`4b55a53285240541c42374dc8275ae7c73d182fc3872514727d9d1795d8ce7f8`).

Both images have PASTI header `RSY\0`, version 3, 80 track records, revision
0, and a complete set of 512-byte sector descriptors. The first disk has
10 sectors per track, 800 sectors, one side, and FAT12 BPB geometry of 800
sectors; its root names are `EXEC.TOS` (221 bytes), `MILL22A.INF` (7,506),
`MILL22B.INF` (84,720), `MILL22C.INF` (9,597), `MILL22D.INF` (18,428), and
`DESKTOP.INF` (478). The second has nine sectors per track, 720 sectors, one
side, and FAT12 BPB geometry of 720 sectors; its root names are `MILL22E.INF`
(302,892 bytes) and `MILL22F.INF` (22,123). No `2200AD.PRG` is present in
either root. The separately admitted Equinox `.st` disk root also lacks that
file. Sector reconstruction and directory inspection were performed only in
process memory; no game file or disk image was written or extracted.

The PASTI field layout follows the community reverse-engineered format
description, which warns that its notes may contain errors; the supported
claims above are limited to the exact hashes, bounded descriptors, internally
consistent sector geometry, and FAT12 directory entries. This inventory does
not establish STX runtime compatibility, game execution, or a playable state.
The parsed format reference is [Pasti File Documentation, version 0.5](https://info-coach.fr/atari/documents/_mydoc/Pasti-documentation.pdf#page=3).

The `$11fc8` local span contains an 11-byte `2200AD.PRG` literal at file
`+$24a` (SHA-256
`c1e91c254fbd9599cbcc171800552a8f802e0192f1be7d1c6ac7c78acd79c4a3`). That
literal does not identify the filename used by the current `$23422` caller:
the caller sets D7 to `$23400` and enters Fopen at `$11fce`, skipping the
preceding instruction that assigns `$1204a` to D7. The NUL-terminated string
at `$23400` is `MILL22E.INF`, SHA-256
`cbab92d2cbc98b50247cb4ab0c9679b2285ff95a0416922aaba8685434a2ae57`. The
typed boundary now binds selector `$3d`, pointer `$23400`, and mode 2 to that
caller. `MILL22E.INF` is present in the supplied Disk 2 STX root (302,892
bytes, SHA-256
`9aeb6aafceab228521725ffe687cd3d95406d7f272bca77f855ebb600664b2af`) and in
the active Equinox one-disk FAT12 root at cluster 122 with the same size and
hash. The source bytes are available through either supplied layout; mode-2
write behavior still requires an Eon-owned private overlay.

The Fopen return suffix stores D0.W and returns to `$23434`. The caller's
nonnegative route makes three Fwrite calls using runtime buffers at
`$23008`, `$12430`, and `$12434`, followed by Fclose; the negative route
branches to `$2340c`. Those buffer values and GEMDOS results remain external.
The native path must keep the original STX bytes read-only and use an Eon-owned
private overlay for any required write behavior. The root inventories still
show no `2200AD.PRG`, but that absence is not evidence that the `$23422` path
requests it or that another executable must be supplied.
The next 12 bytes at file `+$1da` / runtime `$11fda` hash to
`b8822e86ef570519d8a3ebedfb3164a8e05d3e6305b3f7ca862bdf874439ae59` and
decode locally as `ADDQ.L #8,A7`, `MOVE.W D0,$12056`, `TST.L D0`, and `RTS`.
The session accepts the raw GEMDOS return state only at `$11fda`, requires its
A7 to still point at the observed argument frame, reads the dynamic RTS
address from the following four stack bytes, applies only the word store, and
records the flags resulting from the original `TST.L`. It does not infer a
success or failure result, nor execute the caller after `RTS`.
For reproducibility, the full 25,870-line, image-relative linear candidate
listing is retained only in the external cache at
`~/.cache/project-eon-tools/millennium-atari-module-20261002-followup/mill22b-image-relative-linear-candidate.txt`
(SHA-256
`3447de30457c3de0a05a5588cfc47dbca8c50fcccfe4645503be957fad3be8e8`). It is
code/data-unclassified output, not an admitted runtime trace; only the
explicitly identified spans above support the recorded facts.

The second literal `TRAP #14` argument is not a palette and no service meaning
is assigned to it. At runtime address `0x2a612` (file `+0x134`) the exact 24
original bytes have SHA-256
`815bea3862908e01557486cae7d42132853c94348b49b920f9d3e88e14956c51` and form
two NUL-terminated strings: `MILL22D.INF` and `MILL22C.INF`. Project Eon
validates and reports those bytes as a bounded preservation fact only; it does
not open either name, invoke the trap, or presume the following JSR is
reachable because both preceding XBIOS return values are unrecovered.

The first of those literal JSRs is also bounded against the genuine file
chain. Address `0x2b55a` maps to file offset `0x107c`; its eight verified
bytes are `03 5a 4c df 7f ff 4e 75`. Project Eon retains the first word
`0x035a` only as an original dynamic-bit-operation boundary because its effect
depends on register state supplied by the caller. The complete following
local sequence is `MOVEM.L (A7)+,D0-D7/A0-A6` (`0x4cdf`, mask `0x7fff`) and
`RTS` (`0x4e75`). This does not execute the JSR, model the caller's registers,
or claim a routine-level meaning beyond the directly verified bytes.

The entry's second literal JSR target, `0x2aa68` (file `+0x58a`), is bounded
separately. It begins `0x0880 0x000d 0x6714`: an immediate-bit instruction and
its original conditional short branch. The branch target is `0x2aa82`; it
skips the 20-byte middle path and joins it at `0x2aa82`, a literal JSR to
`0x2a51c`. After that call returns, control falls through to the entry block
at `0x2aa88`, whose first original JSR at `0x2aaa0` targets `0x2b55a`.
Project Eon reports this converging control shape and
validates every byte through the following call, but does not invent D0,
evaluate the branch, execute either call, or assign a platform effect to the
intervening instructions.

The shared call target `0x2a51c` is now independently bounded at file
`+0x3e`. Its complete 32-byte local body begins `0x548f`, stores the literal
`D0` word through opcode `0x33c0` to `0x2a512`, contains original Line-A word
`0xa000`, stores longwords to `0x2a514` and `0x2a518`, then returns with
`0x4e75`. The Line-A instruction is deliberately opaque: Project Eon does not
choose a firmware implementation, invent register or RAM contents, execute
the helper, or treat those slots as a host-side configuration model.

The repeated entry-block JSR target `0x2aa0c` is a separately verified
forwarding boundary at file `+0x52e`: `JMP 0x2a5dc`. The 12-byte destination
at file `+0xfe` begins `0x3f01`, pushes literal selector `0x0019`, executes
`TRAP #14` (`0x4e4e`), performs original stack cleanup `0x504f`, and returns
with `0x4e75`. These are exact original machine-code facts only. Project Eon
does not invoke the trap, infer a selector meaning, choose a Line-A/XBIOS or
firmware implementation, or synthesize a result or configuration state.

The older static candidate formerly mapped to `0x2b2be` is bounded at file `+0xde0`.
Its initial original words are `0x1400 0x0200 0x00c0 0x6600 0x003a`; the
conditional branch's exact destination is `0x2b300` (file `+0xe22`), where
the original bytes begin `0x0802 0x0006 0x6700 0x0090`. Project Eon preserves
the two D0-dependent gates and their literal branch shape only. It does not
choose a D0 value, execute either path, infer a consequence, or admit this
34-byte-shifted candidate as the loaded runtime target.

That candidate's complete local routine is hash-locked through its `RTS`:
`$2b2be..$2b3a5`, file `+0xde0..+0xec7`, 232 bytes, SHA-256
`85c58759b0cb2f067734fb006aa543fc74926422187506914c823ceaaf9c6cd8`.
Every path remains local original code, but its branches/copies depend on
caller-owned D0, A3, A4, A5, A6 and loop registers; it crosses no native
service boundary and provides no recoverable input or display state. Project
Eon validates this immutable span and does not execute it or use it as a
replacement configuration result.

The direct target `0x2b448` is preserved through its complete local setup
prefix at file `+0xf6a`: it loads `D7=0x0006`, `A5=0x2b428`,
`A4=0x2b3c8`, `D6=0x000f`, `D5=0x0002`, and `D4=0x0100`. This is only direct
instruction/dataflow evidence. Project Eon stops before the ensuing loop body
and does not dereference the pointers, execute its loops or traps, or infer a
meaning for those registers and constants.

The immediately preceding 34 bytes are independently hash-locked as a static
adjacency anchor, not a newly claimed call path. At `0x2b426` (file `+0xf48`)
their SHA-256 is
`6f135d6e68a1b6c48826ae484223166f4e6061cd4b6b5cbc2d0dfcc2bc8fb550`.
They set literal `D0=0` and `D1=7`, contain `DBF D1,-4` back to `0x2b430`,
push `A3`, set `A5=0x2b3c8`, set word `D0=0x17`, and contain `DBF D0,-4`
back to `0x2b442`, before falling through to `0x2b448`. This is an immutable
68000 byte/control-flow fact only. No original callsite to `0x2b426`, loop
entry, pointer contents, native-service effect, or game-state result is
asserted or emulated.

The first local loop after that setup is fully bounded as bytes at `0x2b464`
(file `+0xf86`): a 22-byte original block ending in `DBF` opcode `0x51cd`
with displacement `-20`. The taken backedge returns to `0x2b464` itself; the
adjacent setup had supplied literal `D5=0x0002`. Project Eon validates this
exact backedge but does not run any iteration, read the loop's pointed-to
data, derive an iteration outcome, or translate it into replacement game
state.

The immediate fall-through after that inner `DBF` is also bounded. At
`0x2b47a` (file `+0xf9c`), the original six-byte path is `0x548d 0x51ce
0xffde`: the first word advances `A5`, and the second is an outer `DBF` with
displacement `-34`. Its taken target is `0x2b45c` (file `+0xf7e`), whose
verified prefix is `0x3a3c 0x0002`, the local D5 setup. Project Eon records
the backedge and literal setup only; it runs neither loop, accesses no loop
data, and invokes no native service.

The target's full local prefix is now also linked: `0x2b45c` contains exactly
`0x3a3c 0x0002` (`D5`) and `0x383c 0x0100` (`D4`), then falls through at
`0x2b464` to the already verified 22-byte inner-loop body. This is a strict
control/dataflow continuation, not an execution model: Project Eon does not
run an outer or inner iteration, read the referenced data, or derive state.

The only strict fall-through fact after the outer `DBF` is now documented up
to its first native-service boundary. At `0x2b480` (file `+0xfa2`) the
original pushes longword `0x2b428`, pushes selector `0x0006`, and reaches
`TRAP #14` (`0x4e4e`). Project Eon validates the exact 12 bytes and stops at
that opcode: it does not invoke or emulate the trap, infer its service, read
the argument's data, or manufacture a return value.

The 26 original bytes immediately after that opcode are separately retained as
a hash-addressed preservation anchor: address `0x2b48c`, file `+0xfae`, SHA-256
`34d497b9c4408944ea24d4eede21838f691c43d5a0d772db922187bed0e87fc8`.
This does **not** establish that the suffix executes: reaching it requires a
native `TRAP #14` return that Project Eon does not emulate. Its instruction
words are now also decoded literally: `ADDQ.L #6,SP`; `MOVE.L #0x4e20,D0`;
`SUBQ.L #1,D0` and `BNE.S -4` back to `0x2b494`; then `DBF D7,-78` to
`0x2b44c` (DBF is relative to its extension word); selector `0x0006` and another `TRAP #14`; followed by the same
stack cleanup and `RTS`. This records bytes, operands, and PC-relative
targets only. Loop effects, native service calls, return values, and any
resulting game state remain unrecovered rather than inferred.

The tail's corrected `DBF` target is also linked to its complete 24-byte setup
prefix at `0x2b44c` (file `+0xf6e`, SHA-256
`85f6e69ef8d058c021e0c70fe51375ef2f09a2c67c798c73f066ffdb6f14a187`). That
prefix is the literal A5/A4/D6/D5/D4 setup and falls through to the separately
validated loop body at `0x2b464`. This establishes a static byte/control-flow
relationship only; it does not make the native trap return, recurrence, or
loop effects runnable.

For the next disassembly phase, Project Eon now keeps a fail-closed whole-file
inventory of all 19 original `0x4eb9` absolute-JSR encodings. The first is at
file `+0x50c` to `0x2a5aa`; the last is at `+0xdb2` to `0x2aa78`. This is
explicitly a byte inventory, not a reachability claim: only the six encodings
in the independently verified entry block are established callsites. The
other patterns remain preservation anchors until their surrounding control
paths are proven from original bytes.

One of those inventory-only targets is now retained as a complete bounded
body, without promoting its caller to a live path. The original encoding at
file `+0xdac` names target `$2b576` (file `+0x1098`). The contiguous span
through `RTS` at `$2b5f8` is 132 bytes and has SHA-256
`07e36fd52b00af1557c0da08efc7388d9d7cf6567e9c24102267db80b34adcd8`.
It starts with original words `0x7000 0x47fa` and ends `0x4e75`. Project Eon
records this only as immutable disassembly evidence: the inventory establishes
an encoding, not reachability, register inputs, a calling convention, routine
meaning, native-service behaviour, or a game-state effect. The bytes are not
executed or translated into replacement logic.

### Millennium AmigaDOS filesystem evidence

The Millennium archive contains six independently cracked images. The two
Razor images are standard 880 KiB `DOS\0` ADFs with an intact root block at
block 880. The verified Razor image has SHA-256
`fe83c10119ef9bf2953b6fcd9a13d07f2c276215aaa64e2e541402a527a616f2` and
root volume label `Millennium (Crack Razor)`. Its 72 root hash slots contain
no file entries: game content is loaded from raw sectors (not fabricated as
filesystem files). Four other supplied Millennium variants have game code at
the boot-declared root-block location, so they are correctly rejected as
non-standard AmigaDOS volumes.

`AmigaOfs` is therefore a strict, read-only OFS/FFS reader for future standard
images: it validates root, directory and hash-chain block types; detects
cycles; bounds every block reference; and refuses incomplete file chains. It
does not infer missing files or mutate image data.

### Millennium Amiga raw-loader evidence

The hash-identified Defjam ADF has SHA-256
`8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c`.
The relocated bootstrap's common reader at `$661da` copies `D7` to `D2`,
chunks `D0`, and calls `$66216`. That routine writes `D0` to
`IORequest+$24` (io_Length), `D1` to `+$28` (io_Data), and `D2` to
`+$2c` (io_Offset). Earlier documentation inverted length and offset; all
raw-resident mappings derived from that inversion have been revoked.

The authoritative caller-connected transfers are:

| Disk offset | Length | Destination | SHA-256 |
| ---: | ---: | ---: | --- |
| `0x6e000` | `0x24200` | `$41000` | `df97c7f6cd622b16b9ffb57bc562906e349c18c56ed8abeb564c6f411e64891c` |
| `0x2c000` | `0x16400` | `$68000` | `3337a21984346f06f295c9cfbb89d2a0c0d622853dd2e11cf14a5c5cc29a276f` |

This correction is also structurally proved: the first range ends at
`$65200`, before the live relocated loader at `$66032`. The reversed
interpretation would overwrite the reader while it was executing.

After a typed successful trackdisk return, the native runtime atomically maps
the exact `0x24200` source bytes to `$41000..$651ff`. The stage begins
`BRA.W $410bc`. Its first `0x1550` bytes hash to
`7d2149f414d292415adc8aa5193463fad43a62d311a5ab86bf552adb5bfd68f2`
and statically establish the register-save/vector setup through `ILLEGAL` at
`$410de`, which uses exception vector address `$10`. A typed register/vector
observation now advances the native session through the exact `BRA.W`, saved
`A6`, `MOVEM.L D0-A7`, saved-register patch, vector read, `PEA`, and vector
installation. The final register table, transient stack cell, and vector
write are committed atomically.

The next admission is frame-complete rather than an emulated 68000
exception. It requires the observed handler PC `$410e0`, the six-byte format-0
frame (saved SR plus saved PC `$410de`), its stack address, and all eight
vector-table longs read from `$8..$27`. The third long must equal the old
vector `$10` already retained from entry. The handler restores that vector,
snapshots the eight longs at `$4108a`, installs `$41172` at vector `$10`, and
reaches the second `ILLEGAL` at `$410fc`. Frame, snapshot, and vector update
are one fail-closed memory batch.

The second complete format-0 observation admits only the clear-bit route at
`$41172`: saved PC must be `$410fc`, the frame address must be even, and SR
high-byte bit 7 must be clear. The handler installs vectors 8 and 9, changes
the saved PC to `$410fe`, updates the saved SR, retains its temporary D0/A0/A1
stack image, and performs the exact media-derived transform
`D503FFE1 XOR B503FFEF = 6000000E`. `RTE` executes that new branch with the
trace bit set; the resulting vector-9 exception saves resume PC `$41110` before
the encrypted `$ff89` word is executed. Frame, stack, vectors, cursor,
ciphertext save, and code transform are one atomic batch.

The first trace-handler pass is also native behind a separate complete format-0
observation. It requires vector address `$24`, handler `$411ac`, saved PC `$41110`, an even bounded
frame address, and the handler's live SR separately from the saved SR; Eon does
not synthesize the processor exception transition. The exact handler masks the
live SR, preserves D0/A0/A1, restores `$d503ffe1` at `$410fe`, advances the
cursor to `$41110`, saves the genuine `$ff896076` ciphertext, and derives the
key from the genuine preceding long `$4accd533`. The resulting atomic transform
is `$ff896076 XOR $2accb533 = $d545d545` at `$41110`.

Eon executes that exact `ADDX.W D5,D2`, including X/N/Z/V/C, then consumes ten
complete vector-9 frames at `$41112,$4112e,$41166,$4115e,$41132,$41162,
$41152,$41106,$4116a,$41142`. Each handler restores the preceding ciphertext,
saves and transforms the current long, and exposes one unconditional `BRA.W`.
The final branch reaches `$411d8`. All ten frames, temporary stacks, cursor,
ciphertext, and transformed instruction writes form one atomic batch. The
The next eight trace frames decrypt and execute three LEAs, two MOVEQs, the
genuine table word `$059a`, and `ADD.L A2,D1`, leaving D0=`$7`, D1=`$41656`,
A0=`$411fa`, A1=`$8`, and A2=`$410bc`. The final pass decrypts `$411ee` to
`MOVE.B D4,$a183ec32`. On a 68000 the externally presented address is the
low 24 bits, `$83ec32`; Eon does not infer whether a particular Amiga memory
configuration acknowledges that cycle. Instead it requires a typed, complete
14-byte group-0 bus-error observation: saved SR `$a700`, saved PC `$411f4`,
IR `$13c4`, fault address `$83ec32`, SSW `$0005`, and the installed vector-2
handler `$415d6`. This preserves the failed write as an observation rather
than emulating it.

The genuine handler bytes at `$415d6` are `JMP $424f6`. The caller-connected
prefix there saves A1=`$8` at `$4198c`, copies the observed exception-frame
SP to A1, and loads A0=`$dff000`. It then reaches `MOVE.W #$0f00,$180(A0)` at
`$42504`. Eon admits that hardware effect only when a typed observation names
the exact base, register and value. The same observation supplies the even,
24-bit ExecBase value read from address `$4`; no ExecBase value is inferred.
The deterministic continuation saves D0=`$7` at `$40ffc`, sets SP=`$65134`,
loads the observed ExecBase into A6, and stops before `JSR -150(A6)` at
`$4251a`. A typed observation can now admit the exact `-$96` return at
`$4251e` and the following `-$9c` return at `$4252c`, retaining both D0/SR
pairs without interpreting privilege state. The intervening D0 literal
`$7fff0`, second ExecBase read from `$4`, and A1 push to `$65130` are
byte-proved; its address derives from the observed even 24-bit post-return A7.
The push commits atomically only after both returns validate, and
the chain initially stops before `$415ea` at `$4252e`. A further typed service
observation now names that local call, the ExecBase reread from `$4`, the
`OpenLibrary` call at `$415f6` / vector `-$228`, its `$415fa` return, and the
returned D0, SR and A7. Only a nonzero even 24-bit library base is admitted.
The exact stage bytes identify `graphics.library`, requested version zero,
the original zero word at `$4198a`, and `ADDQ.W #1`; consequently the graphics
base write at `$41844` and resulting open count one commit as one atomic batch.
The runtime also requires both resident count bytes to remain initialized and
zero before the increment. A changed or missing count rejects the entire
transition, including the graphics-base write; replay cannot increment twice.
The returned ABI value is not synthesized or interpreted. The successful
local return then enters `$41ae4` / `$4163a`, proves allocation flags `$10002`
and size `$7d00`, and initially stops before Exec vector `-$c6` at `$4164a`.
ExecBase is validated above every reached negative vector offset, so
vector-address subtraction cannot underflow. A typed allocator result can now
admit the exact `$4164e` return, D0/SR/A7, allocation size `$7d00`, and the
allocator's cleared-memory guarantee. The nonzero even 24-bit base plus size
must remain wholly inside the 24-bit address space and may not overlap any
byte already owned by native runtime memory. Eon then materializes
exactly `[base,base+$7d00)` as zero-filled owned memory and writes that same
base to `$41ad2` and `$41ace` in one atomic batch; invalid size, clearing,
bounds, vector or return data commits none of it. The local consumer loads the
hash-bound request at `$41892` and stops before graphics.library vector `-$168`
at `$41666`. No graphics service result or display effect is inferred.

A single typed graphics-initialization observation can admit the exact returns
from `$41666/-$168`, `$41676/-$cc`, and `$416b0/-$186`, including each D0, SR
and A7. Their internal library writes remain external and are not synthesized.
After all three contracts validate, the local `$4167a..$4177f` continuation
atomically initializes the proven RastPort/BitMap/View records, copies the 40
original bytes at `$4186a..$41891` to `$4195e..$41985`, and derives four plane
bases at allocation offsets `$0000`, `$1f40`, `$3e80`, and `$5dc0`. The end
cell `$41ae0` is exactly `allocation_base+$7d00`; every derived plane remains
within the owned allocation. Invalid call order or return metadata commits no
record or pointer writes. The chain stops before graphics.library vector
`-$c6` at `$41780`, with A1 request `$41900`; no view/display effect is claimed.

The next bounded continuation accepts four typed graphics.library returns at
`$41780`, `$417b4`, `$417c6`, and `$417d2`, with vectors -198, -216, -210,
and -222. It validates the local stack progression (S, S-8, S-4, S), then
atomically stores the bitmap reference, local setup fields and saved pointers,
and clears the owned `$7d00`-byte allocation. Library-internal writes are not
synthesized. The exact `$42546` write of `$c000` to `$dff09a` and immediate
`$4254c` write of `$83ff` to `$dff096` are retained as typed original effects,
never host hardware writes. Execution stops before JSR `$42552->$41d4a`; no
device-call result or visible display is claimed.
Frame materialization and
the A1 save are one atomic batch; the later D0/ExecBase materialization is a
second atomic batch, and an invalid hardware or ExecBase observation commits
neither.
The reproducible disassembly report has SHA-256
`df257ab7e2eb2abbe5a9fcad32cedc4cc11a1bd0a515dd4fc8a850b11378941e`
and 1,595 lines. FS-UAE source revision
`f362278ccd4c60991caac3b4d240d4a3f751bea2` was retained externally as a
cross-check for its explicit 24-bit address-space model; it is not embedded
or treated as a substitute runtime.

The bootstrap relocation itself remains bounded by its final source-byte
observation at `$70400`; the exact caller then performs `JSR (A3)` at
`$662e4` with `A3=$41000`. No emulator or synthetic bytes are used by
this native transfer.
### Deuteros Atari ST protected-media boot chain

The supplied Atari ST collection consists of protected/cracked raw `.st`
images; it does not include a pristine, ordinary GEMDOS release.  Although the
boot sector retains a 720 KiB BPB (512-byte sectors, two heads, nine sectors
per track), its FAT root area is overwritten by loader/data bytes.  Project
Eon therefore must not present this medium as a valid FAT12 filesystem.

The release-wide scanner classifies every supplied Atari leaf before selecting
the single hash-bound recovery chain. The present archive has 11 Atari leaves:
10 are 720 KiB protected-media candidates; nine have the exact checksum/BPB
boot envelope; three contain the Replicants first-stage shape; two contain a
`KILLER_BOOT` marker; and one is nonstandard geometry. Of the ten 720 KiB
candidates, one fails the first 68000 boot-branch envelope; none fail the
BPB or word-checksum gate. These are census facts, not editions to merge: Eon
never borrows a first stage, marker, boot branch, or raw resource from one
variant when launching another. The scanner does not
interpret a FAT namespace, execute a branch, invoke XBIOS, or load a sector.

Both verified evidence disks retain the Atari boot-sector word checksum of
`0x1234`.  Replicants Disk 1
(`aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee`)
branches to `$1e`; its literal XBIOS `Floprd` argument setup at boot offset
`$50` reads track 70, side 0, sectors 1 through 9 (4,608 bytes).  The SHA-256
of that direct sector interval is
`dad3594c53375bd8285ef33e2d685bd38a5b38d930f2ea1305d117d63667f168`.
This is a raw first stage, not a resource archive and is only read in memory.
Its word branch enters at stage offset `$9c4`; there it validates bytes
`$0006..$0440` (exactly `$43b` iterations) using seed `$22225555`,
`ADD.B (A0)+,D1` / `ROL.L #8,D1` and
expected value `$7ae26af7`.  Only on that validation path does the recovered
code request the next raw interval: track 2, side 0, sectors 1 through 9 to
RAM `$70000`.  Its callback chain pushes `$70000` at `+$a74`, then after the
read pops that preserved value at `+$ac8` and copies 4,608 bytes to `$1e00`.
These are control-flow facts, not claims that the next interval is a title
screen; the latter remains unclassified. `ADD.B` updates only the low byte of
`D1`, so its carry never propagates into the upper 24 bits before the longword
rotate; Project Eon models that operand width explicitly.

That track-2 interval has SHA-256
`2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7`.
The complete-disassembly inventory now records it as a separate executable
image: disk offset `$4800`, length `$1200`, load address and entry `$70000`.
The `$70000` value is therefore a runtime destination, not a disk offset. A
fresh external byte-complete linear listing has 1,547 lines and SHA-256
`59bbbb22f803004b69d62d23ce5a5a455dcd9b781c9551882d28a43712be6555`.
This listing is candidate classification only; it does not prove that every
byte is reachable code or provide any XBIOS result.
The SDL Atari ST launch path now creates a bounded session for this exact
Replicants Disk 1: it reads those two original raw ranges in memory, verifies
both hashes and the first-stage checksum, then records the second-stage
dispatcher. It stops before `Floprd`, callback/XBIOS behavior, state
selection, or a display is invented; other protected disks are detected but
never substituted for this profile.
The release-neutral protected-media preflight borrows the already verified
disk span only long enough to derive its boot profile; it no longer creates a
second full-disk buffer for that inspection. A later bootstrap session retains
an owning read-only image only when it needs its documented sector ranges.
The first-stage copy is now retained separately as a hash-gated, isolated RAM
record: its literal byte loop copies the complete 4,608-byte track-2 interval
from `$70000` to `$1e00`, preserving the same SHA-256 at both locations. Its
direct-entry source offset `+$c4` therefore maps to relocated `$1ec4`.
This proves only the bytes a local copy would produce if its preceding service
returned and the loop were reached. It neither asserts either condition nor
executes the copied dispatcher, reads its runtime state, selects a vector, or
calls XBIOS.
At its loaded address `$70000`, it is executable code rather than a resource.
Its SR-dependent entry paths rejoin at track-2 `+$18`; Eon executes that
common, hash-locked 12-byte local suffix (SHA-256
`b40da514f09891a46ce07d1def675f82f77b7752f8153beb7638bdf5aea973ee`):
`LEA $2478,SP` followed by `JMP $1ec4`. It deliberately does not choose an SR
branch or manufacture an incoming status word. Because the preceding copy has
now been proven to source `$70000`, that jump maps exactly to track-2 byte
offset `+$c4`. Execution stops before that copied dispatcher: its first
instruction consumes runtime RAM at `$25fc`, and its connected path later
reaches the undocumented supervisor callback/XBIOS boundary. The dispatcher
stores a runtime word at `$1eaa`, indexes a vector table at `$1eac`, calls the
selected address, then forwards returned `D1`/`D2` values to raw reader
`$70030`. The state word and selected handler are runtime-dependent: Project
Eon does not assign a title/game meaning, load a guessed sector, or manufacture
state. Its local raw-reader routine at `+$60` caps each XBIOS request at nine
sectors and maps linear tracks from `$50` onward to side 1.

The first six static table slots are `$1f1a`, `$1f2e`, `$1f50`, `$1f1a`,
`$1f1a`, and `$1f52`; they are all code addresses within the copied track-2
interval. The `$1f1a` vector returns raw-loader arguments: destination
`$13200`, byte count `$4800`, linear sector `$4`. `$1f2e` returns destination
`$b000`, byte count `$5e400`, linear sector `$4c` after an observed GEMDOS
call. These returned values flow to `$70030` through the proven dispatcher,
but state selection is still not emulated and no sector is read by this parser.
Slot 2's `$1f50` is a literal branch to `$1f1a`; slots 3 and 4 point directly
to `$1f1a`. Thus all three aliases share only the already-proven state-0 raw
arguments, without a new state interpretation.

Within the third distinct table body (`+$152`, hash
`eaee587850078d67a72dcf0da4b45e672c89a1352b040db580bedc0ba3b20e97`), the
28-byte interval at `+$170` is independently hash-locked to
`92cb6cf8a41c55df8459a9608c9626ff7cc831cceb69dd2b5531ac766b111552`.
Its literal-pointer and loop encoding loads `$57a00` and `$b006`, sets the
word counter to `$9392`, and contains `MOVE.B (A0)+,(A1)+` followed by a
`DBF` backedge from `+$184` to `+$182`. This is an instruction-layout record
only. It does not establish a table index, table call, loop execution, return,
destination contents, disk operation, or game-state meaning.

`build_deuteros_atari_state0_raw_load_plan` now models that one wholly static
dispatch result without selecting it at runtime: destination `$13200`, length
`$4800`, linear sector 4, represented as four original nine-sector reads from
Disk 1 offsets `+$4800`, `+$5a00`, `+$6c00`, and `+$7e00`. Their independent
SHA-256 values are respectively
`2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7`,
`c5cef5d02d47d09a758487e873ce1e86a9905b0e62241fc3bff7a8bf9114718a`,
`2515d3507aa37eaf5bbc0dd12f72a8dcc44712e4773a1e9e3f57517f8a21777c`, and
`510e1793d5d08ef18d5bc5039f5843aa403024c63abaad000078c61f65011e34`.
The concatenated raw span is hash-locked to
`88afae4bd5182d916183b01bf688ab524d739749e84a092eda1435e386b57b58`.
No consumer, format, state-selection source, or title/game semantics are
inferred for these bytes.

The state-0 span's first `0x1200` bytes are byte-identical to the already
validated track-2 loader (`248925…81d7`): at state-0 base `$13200` they contain
the same stack setup, absolute jump `$1ec4`, copied dispatcher at `+$c4`, and
raw-loader argument vector at `+$11a`. `parse_deuteros_atari_state0_duplicate_stage_prefix`
asserts this identity and the duplicated parser boundaries. It does not claim
that `$13200` or `$132c4` is entered: the proven original path instead copies
the track-2 bytes to `$1e00` and enters `$1ec4`; no loader-return continuation
selecting the duplicate has been recovered. The remaining state-0 chunks stay
unclassified raw data.

`DeuterosAtariBootstrapSession` validates this same state-0 prefix once from
the exact four raw requests and retains only its length, entry/dispatcher
offsets, and stage hash in the active diagnostic checkpoint. It immediately
discards the materialized raw span and never selects state 0, enters its
duplicate, or assigns it a title/game meaning.

`build_deuteros_atari_state1_raw_load_plan` records the second vector's
equally static read as 84 original requests: 83 complete nine-sector side
spans followed by one seven-sector span. It starts at Disk 1 `+$55800`, loads
`$5e400` bytes to `$b000`, and has SHA-256
`0d5ccb3a337fcbd4d34d34b3ad24f20c3bb2edca7e7b734b8abb14f6c0a30f47`.
It has no unique GEM, DEGAS, or other image-resource header paired with a
proved consumer, dimensions, and palette. Header-like words inside this raw
protected-media interval are therefore not promoted to artwork. Project Eon
does not render the interval or choose state 1 merely because its physical
span can be calculated.

The second direct table body at track-2 `+$12e..+$14f` gives that state-1
plan a caller-connected boundary. Its complete 34 original bytes are
SHA-256 `0bc76b22089d008e4ce90d63216c75acbe0786b0a06127fbd66ef0dc252949ac`.
They push literal longword `$00002630`, then word `$0026`, and reach `TRAP
#14`; `ADDQ.L #6,A7` follows the trap. The remaining literal instructions
load `$b000`, `$5e400`, and `$4c` into the same raw-loader argument registers
recorded by the state-1 plan, then `RTS`. The byte count and six-byte cleanup
are instruction-layout facts, not a claim about the XBIOS selector, its
return, state selection, game semantics, or a successful read. The live
bounded Atari session and `--inspect` retain this hash-validated provenance
record without invoking the trap or materializing its state-1 media.

Within that unselected state-1 span, Disk 1 `+$9d800` (state-1 `+$48000`)
contains the exact branch encoding `60 00 09 c2` (`BRA.W` with literal
displacement `$09c2`). A byte-bounded printable block begins at Disk 1
`+$9d80a` and spans `$438` bytes; it has SHA-256
`8dd46e7c760a38d07273b18a4cbd3c03eb44a6b57c8c401580dd47fa4646484e` and 18
printable runs. This is crack-era raw-media metadata, not recovered original
game presentation: Project Eon neither displays, translates, parses, nor
assigns a consumer or control-flow target to it.

The classification is now itself byte-addressed rather than being inferred
from a printable-byte count. The first 55-byte run at state-1 `+$4800a`
hashes to `785ebbc9d234032ee38c1cb5444ac1b5d46db21151ffad08d7b1898d6e6ce52a`;
the two following 55-byte game-name marker runs at `+$48046` and `+$48082`
share hash `f0eb99896cde59d36a075e624092cbf02de3ce0d201ca3c5050c13f9c65720dc`.
`DeuterosAtariState1SkippedAsciiBlock` retains only their offsets, lengths and
hashes. It does not expose their strings to the launcher or treat those names
as title assets: the surrounding unconditional branch remains the evidence
that this is a skipped presentation block in the supplied cracked release.

The sixth vector (`$1f52`) makes two further static calls to `$70030`.
`build_deuteros_atari_state5_raw_load_plan` records its first as ten complete
nine-sector reads from Disk 1 `+$55800` (length `$b400`) to `$b000`, SHA-256
`9659b21315e5c0528020be0b41eb75d57428f41b3b632fabfebe16d34038d298`.
It then copies `$9393` bytes from RAM `$57a00` to `$b006` before the second
static raw plan: 68 complete nine-sector reads from Disk 1 `+$60c00` (length
`$4c800`) to `$16400`, SHA-256
`6b3e27702649ac201c4ecf92ad54f40656fd4d8633fadf5790014da34ce03ac6`.
These are preserved instruction/dataflow facts only; they do not authorize
Project Eon to select vector 5, perform its runtime callbacks, or infer title
or game semantics for the loaded bytes.

The two vector-5 reads are physically contiguous (`+$55800..+$60c00` then
`+$60c00..+$ad400`) and together form the first `$57c00` bytes of the separate
state-1 interval. `validate_deuteros_atari_state5_state1_prefix` compares the
two in-memory spans directly and locks their shared prefix to SHA-256
`ed55ad2a893a87af9f11d269faa6358420c47ed6beb1fee7a177e9beaed1e77c`, while
also retaining state 1's full independent hash. This is a media-geometry and
byte-identity fact only: overlapping physical reads do not prove vector
selection, load success, ownership, resource type, or any title/game meaning.
The active native bootstrap session verifies the same two direct read spans
against its temporary state-1 interval and retains only the shared prefix's
source offset, byte count, and SHA-256 in diagnostics before both temporary
raw vectors are discarded.

The live `DeuterosAtariBootstrapSession` retains these three static plans,
the vector-5 return profile, and the XBIOS callback-byte boundary after
validating the same original second stage. Thus the SDL launch request and
`--inspect` share one hash-validated provenance record; retaining it does not
substitute a title or game runtime. The session also validates the complete
Replicants Disk 1 leaf before it reads either boot stage, so matching stage
prefixes from another protected-media variant cannot enter this runtime path.
read a selected state, invoke XBIOS, or materialize a title/game surface.

The native diagnostics path additionally publishes a narrow
`DeuterosAtariBootstrapCheckpoint` only while that exact hash-gated session is
active. It contains the two stage hashes, statically recovered entry/dispatcher
addresses, the observed XBIOS selector, and raw-plan counts/source offsets.
It contains no emulator registers, RAM, source path, disk bytes, selected
vector, or service result. This makes static disassembly facts available to
the launcher/runtime diagnostic layer without upgrading them into dynamic
trace evidence or gameplay parity.

For native-engine development, a later ordinary Hatari/Capstone cross-check
located the observed display transition's original bytes at Disk 1 offset
`$9d800`, inside the separately verified state-1 raw interval beginning at
`+$55800`. The bytes begin `60 00 09 c2`, disassembling as `BRA.W $b256` when
observed at relocated `$a892`; the following local instructions prepare
`Setscreen(-1, -1, 0)` through `TRAP #14`. This identifies a concrete original
code/data edge to recover as a renderer-side native transition. The observed
relocation itself remains an implementation target, not a guessed memory map,
and no Hatari machine state is retained by Eon.

The native `DeuterosAtariState1DisplayServiceBoundary` now locks that edge to
the unselected state-1 source interval rather than the observed emulator PC:
the branch is state-1 `+$48000`, SHA-256
`6321ea5a7fcf59fb3f07d02b6bd333a62b9c897be5a67b233a83b3c935a38bf6`, and
targets `+$489c6`. Its 18-byte local setup has SHA-256
`a07c7766104d5bf581862d24de4e594b60414625824e8360b1677cf92e88c6f3`; it
encodes one literal `-1` longword push, a second stack-copy longword push,
XBIOS selector `$0005`, `TRAP #14`, and 12-byte stack cleanup. The source
bytes alone do not encode the third service argument seen by Hatari, prove a
raw-read result or relocation, or show that the call returns. The session
also retains the already parser-validated skipped-ASCII profile as offsets,
run count, and one block hash. It never retains the raw state-1 bytes, calls
XBIOS, exposes the ASCII strings, or exposes a display.
`--runtime-diagnostics-json` publishes this only as the optional
`atari_bootstrap_checkpoint.state1_display_service` object for the active
Replicants session; non-Atari sessions emit `null` rather than a fabricated
cross-platform checkpoint.

For reproducibility, an ordinary Hatari 2.6.1 diagnostic boot was also run
against the read-only mounted Replicants Disk 1 and a user-supplied TOS 1.62
image. The respective SHA-256 values were
`aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee` and
`220fc9b35fd99908db9f9075fb3d850bf196d25741405ac6fa062facbbbd1583`.
Hatari selected STE mode, loaded TOS at `$e00000`, and confirmed that TOS
patches were disabled. An initial non-benchmark run did not reach its bounded
300-VBL exit before the host safety timeout. A later explicit-STE, write-
protected, no-input benchmark run did complete 300 VBLs and reported
`XBIOS 0x08 Floprd(..., 0, 1, 70, 0, 9)` at PC `$18c4`, independently matching
the static track-70/side-0/sector-1/nine-sector request shape. Neither run
establishes a guest frame, XBIOS ABI result, boot/game parity, or a recovered
runtime transition: ordinary Hatari trace output is not an admitted recorder
receipt. The logs remain external diagnostic evidence; recorder admission is
still governed by the separately pinned recorder policy.

The vector's immediate static continuation is now bounded too. Track-2
`+$1a2` (Disk 1 `+$49a2`, copied RAM `$1fa2`) is exactly `60 00 ff 70`,
SHA-256 `4d11113ca2040c3c0d8e9fe7fc7ef2b65175cc580b8a4b81466908ae7c537896`.
Its `BRA.W` displacement is relative to the extension word, so it resolves to
track-2 `+$114` / copied RAM `$1f14`. The target is exactly six bytes,
`30 38 1e aa 4e 75`, SHA-256
`506215d03a2272be5f938a8926864075fc50a79d8c2fc23f22955d290fe0c98f`:
literal `MOVE.W $1eaa,D0; RTS`. This links the post-read branch to the original
dispatch-word return only. It does not select vector 5, give the word game
meaning, perform raw reads, or emulate XBIOS.

A separate copied-dispatcher route reaches an explicit supervisor-callback ABI
boundary. At track-2 `+$d2` it pushes literal callback `$1fa6`, then selector
`$0026`; those 10 bytes have SHA-256
`11b26d5900e614547617a9c95611515e8238184756a0a18c7ff18b1ec372657b` and
are followed by `TRAP #14`. The callback at track-2 `+$1a6` is 12 bytes,
SHA-256 `1f8bdb0e61454fef9acb0dc3abcf7bfed2621828937380b415ab85d4f57ef143`:
`MOVE.L (A7),D0; LEA $7b000,A7; MOVE.L D0,-(A7); RTS`. Project Eon records
these literal operations but does not emulate XBIOS, supply a callback frame,
or infer what frame or return path that ABI would establish.

The 20 original bytes immediately after that `TRAP #14`, at track-2 `+$de`,
are SHA-256 `ed326a1d22a28ce5646b242c947c5120cb0855d6d05080e35ce398d48d459f56`.
They read longword `$25f4`, compare it with literal `$00071100`, then use
`BEQ.S +8` to join at `+$f2`; the not-equal route contains `BSR.W +$714`
and `BSR.W +$1032`, resolving from their extension words to `+$800` and
`+$1122`. This is deliberately recorded as a post-service control gate, not
as an XBIOS or callback return value: the read is a distinct RAM location and
neither its provenance nor either subroutine's effect has been recovered.

The not-equal branch's two local BSR targets are now individually
hash-validated, but remain behind that runtime-dependent comparison. The first
target at track-2 `+$800` is 48 bytes, SHA-256
`bb662ff9f02861d2bc40c9d3d2ca97a662abc494ec20a4037807a81b22ca95a6`.
It loads `$00071100`, stores it at `$25f4`, prepares literal stack words
including selector `$0005`, then reaches `TRAP #14` at `+$824`. The following
`ADDA.L #12,A7` and `BRA.W +$08e8` (to `+$1116`, calculated from the branch
extension word) are recorded only as post-trap byte layout; Project Eon does
not claim that the trap returns, invoke it, assign a service meaning, or
execute the branch.

The second target at `+$1122` has a 22-byte prefix, SHA-256
`c74fb6b1e03cf6a123698e0356f3c9dbc45e637d9ce2a9479fef37eec6cbfd8c`.
It loads literal words `$7e00`, `$20000`, and `$9000` into the original
register setup, then its `BSR.W -$1106` resolves from its extension word to
the local range wrapper at `+$30`; that wrapper reaches the already bounded
XBIOS-facing raw-reader at `+$60`. Those values are only caller-side
machine-code facts. Project Eon does not select the comparison path, perform
the raw read, infer a disk result, or follow code after that raw-reader/XBIOS
boundary.


### 2026-12-06 Millennium DOS function-$19 driver boundary

The Eon-native English title path now reaches its second post-video private
`INT $91` request at `TITLES.EXE:$0127`: AX=`$0019`, ES:BX=`CS:$0fe9`, with
CS stored at `$0ff1`. The exact English MCGA driver
(`bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228`)
maps function `$19` to `$09ee`. Its 366-byte routine through RET at `$0b5b`
hashes to `fd71f9abe89356426b1d498dd77601ec34e57cfbbfbb5f2b3f62b2577097acc4`;
it reads/writes VGA DAC ports `$3c7/$3c8/$3c9` and polls `$3da`. Eon's
current virtual palette does not model this 255-entry read/modify/write path.

The exact English EGA640 driver
(`ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a`) maps
function `$19` to `$0234`, whose single `RET` byte hashes to
`ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e`.
The EGA common dispatcher prefix at file offset `$0000` (19 bytes, SHA-256
`a7d507882cf6bfe5b51db64b2dfb3ea8dd66f9d032b52622af2edac0a5ba81aa`)
indexes the function table and reaches this handler; it returns through IRET
at `$0012`. The function-$19 table word at `$0052` hashes to
`443b6f5c7c7688b177851fac2b3fca8e27b16bc36a28b3d20c7967c26be2e3bf`.
Static inspection does not support the earlier `$01e5`/`$0d22` claim for this
function-$19 path; `$01e5` belongs to the function-zero handler. The title
caller prefix at file offset `$0ef3` (16 bytes, SHA-256
`d17cc200504c832c3062e1c6951c753a8819c0fd1255b7273c28b3fcf1f3e363`)
performs a balanced CALL/RET and INT/IRET sequence and resumes at `$1c14`,
where it explicitly sets AX to zero before the next call at `$1c17`. Eon may
therefore model this exact EGA no-op as its own compatibility continuation;
the checkpoint remains explicitly unobserved and does not advance the raw
observation API. MCGA still stops at `$0127`: its function-$19 routine performs
VGA DAC reads/writes and polls `$3da`, which Eon's current palette service does
not model.

The Eon-owned EGA continuation was then exercised with the exact English DOS
release (`e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123`),
explicit `ega640` profile, and recovered startup input `0`. The CLI native-step
diagnostic accepts 17 steps and reaches `$1406`. Its normalized descriptor
and following words are read from initialized Eon runtime memory after
real-mode segment aliases are resolved to the allocated library segment; each
read is checked against the exact `TITLE.LIB` bytes and tagged as Eon-owned,
not an external observation. The exact P00 record's codec selector is `$02`,
which branches into the payload decoder at `$1406`. The Eon continuation now
checks the exact 19-byte decoder span in `TITLES.EXE`, the loaded P00 source
pointer, the selector/count words and the Eon paragraph-arena destination.
It decodes P00's 64,000 indices and writes them to the live first title buffer
in one runtime-memory transaction. The native diagnostic accepts 18 steps,
reports destination `$4124:0000` for this run, and verifies output SHA-256
`85ec11c9f943672df2ba2a4e2837ce1f3158d61648ec07bcdc84b381bd24f4ee` before
stopping at `$1488`. This is an Eon-owned codec continuation; it does not
establish that the original decoder returned, that the buffer is displayed,
or that the following mode/palette continuation ran. No EGA runtime frame or
gameplay is demonstrated. The default MCGA profile still stops at the
function-$19 INT `$91` boundary `$0127`.

That shared range wrapper is now independently bounded as 48 original
track-2 bytes at `+$30`, SHA-256
`132ce2473e3764453bba01308e1f5044dc748bbea8b01975b67a259aa57cea7e`.
Its `DIVS.W #$1200,D7`, saved-register sequence, and `BSR.W +$24` statically
target the raw reader at `+$60`. Later literal branches target `+$2a`,
`+$5e`, and its save/call loop at `+$34`; `+$5e` itself branches to the
six-byte `MOVE.W $1e28,D7; RTS` helper at `+$2a`. This is a verified control
layout, not an interpretation of `$1e28`: Project Eon neither supplies a RAM
value, infers an XBIOS/raw-reader result, nor claims that any caller reaches
or returns through the wrapper.

The wrapper's direct `BSR.W` target is also separately bound as the complete
74-byte raw-reader call layout at track-2 `+$60..+$a9`, SHA-256
`a5bec9d04daa8ce600add594f6325030acd2ad8535910dee62497da90d572c90`.
Its literal setup begins with `MOVEQ #9,D2`, compares against `$1200`, and
has byte branches to `+$72` and `+$82`; the later fixed ABI encoding has
selector `$0008`, opcode `TRAP #14` at `+$9c`, literal cleanup `$14`, then
the bytes `MOVE.W D0,$1e28; RTS`. These are hash-validated machine-code and
branch-layout facts only. Project Eon neither executes the ABI call, asserts
that it returns, treats `$1e28` as a particular status/result, nor performs a
disk operation from this routine.

The copied dispatch table's three distinct direct target bodies are now bound
separately from the runtime-dependent `JSR (A1)`. Table slots 0, 1, and 5
refer respectively to track-2 `+$11a..+$12d` (20 bytes, SHA-256
`04c8eba86a6259f8d0b175fa18792cc64263863db51e76f9de839eec5c79ce0f`),
`+$12e..+$14f` (34 bytes, SHA-256
`0bc76b22089d008e4ce90d63216c75acbe0786b0a06127fbd66ef0dc252949ac`),
and `+$152..+$1a5` (84 bytes, SHA-256
`eaee587850078d67a72dcf0da4b45e672c89a1352b040db580bedc0ba3b20e97`).
The 2-byte `BRA.B -$38` at `+$150` is likewise bound to the first body's
start. These are direct table/linkage and byte-span facts only: Project Eon
does not provide a table index, claim that an indirect call reaches or returns
from any body, execute a raw read or ABI call, or assign a state/game meaning
to the literal code.

The 26-byte suffix after the third body's independently bounded transfer loop,
track-2 `+$18c..+$1a5`, is SHA-256
`45ac9d176b63fa93e16475543939d2f16b4e98cc839b44d2ce2ba9358e978083`.
It contains two literal immediate-adjust encodings (`$b400`), a literal
`MOVE.L #$4c800,D0`, then `BSR.W -$170` to the already bounded local range
wrapper at `+$30`, and `BRA.W -$90` to the separately bounded dispatch-word
return at `+$114`. Both 68000 word-branch targets are calculated from their
extension-word address. This connects static byte boundaries only:
Project Eon neither selects this vector, executes its transfer/call/branch,
assigns a meaning to the registers or literals, nor performs raw-media I/O.

The copied dispatcher also contains the first byte-proven state-selection
mechanics, separated around the existing XBIOS boundary. Before that boundary,
track-2 `+$c4..+$cf` is 12 bytes with SHA-256
`03cf620d981a775fd1adabe55deea940e08760e3e49c62cd0643c22b5aa08082`:
`MOVE.L $25fc,D0; MOVE.W D0,$1eaa; LEA $2478,A7`. This records only that the
low word loaded from RAM `$25fc` is written to the dispatch word at `$1eaa`.
It does not supply or identify the value at `$25fc`, or attach a game meaning
to either address. A separate 22-byte table-lookup layout at track-2
`+$f2..+$107` has SHA-256
`8e8551a51a7b989e6d2b7d1535819dea658a4e3e64562737755125c13c8f0d3c`:
it restores `A7`, loads table `$1eac`, reads `$1eaa`, shifts the word left by
two, loads `0(A1,D0.W)` into `A1`, and encodes `JSR (A1)`. That block lies
after the unmodelled supervisor-service boundary, so Project Eon does not
assert that it is reached, that its JSR executes, that the index is bounded,
or that any table vector is selected. The two independently hash-locked
layouts make the original input-and-lookup relationship inspectable without
inventing XBIOS, callback, or boot-state semantics.

The 18 literal bytes immediately after that indirect call, track-2
`+$108..+$119`, are independently hash-locked to
`e9ae4bd51bb06c6cb57ac7f26e81497995f7639f99a12e2a149194a39589e16c`.
They encode `MOVE.L D1,-(A7); ADDA.L #$1200,D4; MOVE.L D2,D7; BSR.W -$e2`
to the local range wrapper at `+$30`, then `MOVE.W $1eaa,D0; RTS`. This is a
post-indirect-call register and branch layout, not proof that any table
handler returns, that D1/D2 carry a particular game meaning, or that the
wrapper/raw reader is reached. Project Eon records the original `$1200`
increment and branch target without executing or supplying their inputs.

#### Deuteros Atari ST dynamic-trace acquisition boundary

There is no further caller-connected static parse that can establish a
runtime state after this point. The supplied Replicants Disk 1 bytes prove
the code *requests* the supervisor callback and later indexes the six-entry
table, but they do not contain the callback frame, the service result, or the
RAM values that determine the branch and indirect call. A next recovery step
therefore requires an external trace made from this exact outer archive
(`c6856d0a7ccda925289c60f0675e7aaed616f8a0289c74698e87e1ee11e6c653`), the
hash-identified Replicants Disk 1
(`aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee`), and
the second-stage interval
`2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7`.

The trace must retain the emulator/ROM/configuration identity and input
timeline already required by the reference-trace format, plus these raw
observations in execution order:

- the `TRAP #14` at copied-stage `+$dc` (RAM `$1edc`), including the incoming
  A7/SR, selector `$0026`, callback argument `$00001fa6`, and the service
  return PC/A7/SR/D0;
- callback entry at RAM `$1fa6` and its return, including the incoming stack
  longword read by `MOVE.L (A7),D0`, the outgoing A7 after it is set to
  `$0007b000`, and the returned PC/A7/SR/D0;
- the values and provenance of RAM longwords `$25f4` and `$25fc` at the
  comparison/input-capture sites, the resulting branch PC at copied-stage
  `+$ee`, and the word written to `$1eaa` by the hash-locked
  `+$c4..+$cf` block;
- when the table lookup is reached, the table base, shifted index, resolved
  `A1` target, indirect-call entry/return PCs, and that callee's returned
  `D1` and `D2`; and
- the first subsequent raw-reader call/return at copied-stage `+$60`, with
  its complete XBIOS input frame and result, before any claimed load,
  resource type, palette, or display state.

The physical stage offsets above map to copied RAM by adding `$1e00`; the
original source remains the hash-locked track-2 interval, not an emulator
snapshot. A trace missing any one of these observations may still be kept as
preservation evidence, but cannot choose a dispatch vector or justify a
runtime implementation. No current parser, test, or launcher path supplies
these values, calls XBIOS, or synthesizes a fallback screen.

`deuteros-atari-st-boot-v1` is now a reference-trace v2 diagnostics adapter
for exactly this acquisition contract. It pins the outer archive, Replicants
Disk 1, and copied second-stage interval hashes, then accepts only the raw
`trap`, `callback`, `state`, `table`, `frame`, and `raw-reader` observations
specified in `REFERENCE_TRACE_FORMAT.md`. Admission reports counts only; it
does not replay values, invoke XBIOS, install a callback, choose a dispatch
target, or treat a captured frame/result as a runtime input.

The byte-proven continuation after that wrapper boundary is retained without
asserting that the raw reader returns. At track-2 `+$1138`, the next 38 bytes
have SHA-256 `5b1480495df8defe3e1264dd083ec1c91134c01e56d3d94e060c583ee9b54a89`.
They place RAM `$20000` and literal selector `$0006` before `TRAP #14`, then
lay out `ADDA.L #6,A7`; a copy loop from `$20020` through the longword pointer
at `$25f4`; and `RTS`. The loop begins with `D7 = $1f3f`; its `DBF -4` targets
the preceding `MOVE.L (A0)+,(A1)+` at `+$1156`, giving a literal 8,000-longword
layout if reached. Neither selector `$6`, the pointer's provenance, service
return, copy outcome, nor the enclosing raw-reader return is inferred or
executed by Project Eon.

The other post-service layout is bounded independently. The first callee's
literal `BRA.W +$08e8` at track-2 `+$82c` resolves from its extension word to
track-2 `+$1116`. The 12 target bytes have SHA-256
`8778c08ae16a5f66009dda8d60a0dacba267cca4d29211a11fd2e30c40a7796b`:
`MOVE.L #$0000b000,D0; MOVE.L D0,$25f0; RTS`. This records a target which is
encoded after the selector-5 `TRAP #14` boundary; it does not assert that the
service returns, that the branch is taken, that the target executes, or that
either RAM address/value has a game meaning.

The supplied unlabelled Disk 2
(`5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193`)
branches to `$22` and carries the literal `KILLER_BOOT\0` marker.  Its
complete 512-byte boot sector is now a separate static-disassembly image at
the established boot address `$1000`; its first instruction branches to
`$1022`, and that location branches to `$1030`. The exact sector SHA-256 is
`169991a2e9f6210b3285f8bf0afcdcccf9b652f87bce52ac44a57b0490a1329f`.
Its byte-complete external listing has 191 lines and SHA-256
`3ed535b76b5f73b66c9a097813a50aef732fc38f2a571ef2246046ffbc29c2be`.
This mapping does not make the reset vector at RAM `$4` known.
Its
post-BPB setup copies ten longwords from boot offset `$f0` (the `LEA
$000e(PC)` at `$de` resolves from its extension word at `$e2`) to RAM `$8`,
then jumps to relocated address `$12`. The 40 copied bytes have SHA-256
`21a5d61e2289fe2f2141d3710fad31faf42e96f59c5fba768819380e8f595a8d`.
There, the relocated continuation clears eight longwords at a time beginning
at `$32`, advances by `$20`, and loops without a counter or return. Project
Eon executes one bounded, local-only prefix of this exact protection path in
an isolated sparse-write record: it copies the ten original longwords to
emulated `$8..$2c`, enters the direct relocated `$12` continuation, records
the first eight zero longword writes at `$32..$4e`, and stops at the proven
backedge to `$30` with the next address `$52`. It never reads the separate
reset-vector cell at `$4`, follows `JMP (A0)`, invokes an ABI, wipes host
memory, or infers any resource/title semantics. The runtime reports these
boundaries rather than inventing a GEMDOS title path or unpacking media.

`DeuterosAtariKillerBootHandoff` now binds the complete caller-connected
relocation edge rather than only its resulting clear-loop shape. The 24-byte
setup at boot `+$d8` hashes to
`1ce81773d11374cac65ce69742a475e0731cbc8798f7c7bd374c04a2d2a7d150`; it
contains `DBF D7,-4` after `D7=$0009`, so the literal ten-longword copy is
encoded in the original boot sector, followed by `JMP $0012.w`. The destination
is within the relocated source span: `$12 - $8 = +$a`, whose first word is
`LEA +$1c(PC),A0` (`$41fa`). Separately, relocated offset `+$8` is the literal
`JMP (A0)` (`$4ed0`) after `MOVEA.L $0004.w,A0`; this is a vector-cell boundary,
not evidence that Project Eon may read or follow RAM `$4`. The parser validates
both hashes, the direct relocation relationship, the relocated continuation,
and the distinct indirect-jump layout. `execute_deuteros_atari_killer_boot_prefix`
adds the bounded direct `$12` branch described above; it neither chooses a
reset vector nor executes the indirect branch or unbounded loop, and it
attaches no game semantics to the protection code.

There is a separate static boot-entry route on the same supplied Disk 2. The
eight bytes at boot `+$6c` (`LEA $1156(PC),A0; BSR.W $10c6`) hash to
`5e21bb3b7a3bc300d36f330a3112efbc5388515eb0441f23d9205bcc26df3d95`.
The 18-byte callee at `+$c6` hashes to
`218908b4c5751ffa0b5b19aaebd278df41e29a8f70cd6285a0e05ee9e07f5c04`:
it saves A0, applies `EORI.B #$b9,(A0)+` until the transformed byte is zero,
then pushes GEMDOS selector `$0009` and executes `TRAP #1`. The first
caller-connected encoded span is boot `+$156..+$189` (52 bytes), hash
`56ca6d45903d6cd36809ebbba04adcf398197a84e1e41e1bf0e1e3d53de9e7f2`.
`decode_deuteros_atari_killer_boot_message` evaluates only that bytewise XOR
in a new host vector; its 52 resulting bytes, including the zero terminator,
hash to `9dfdd91bcc5c6b21d7d0751be79a527449045168d77f2f12240598384f898485`.
It neither modifies the supplied boot bytes nor invokes GEMDOS, displays the
decoded protection text, emulates a condition selecting this caller, or
assigns any title/game meaning. The `TRAP #1` service/frame and all later
boot-entry control remain explicit preservation boundaries.

Static inspection finds no next disk-stage load in the Killer Boot vector
route. The route copies only boot-sector bytes `$f0..$117` to RAM `$8..$2f`;
the direct `$12` continuation enters the proven local clear loop, while the
separate relocated `$10` path reads RAM `$4` and jumps indirectly. Neither
path contains a caller-connected disk read before those respective boundaries.

### Deuteros Amiga execution chain

Opcode-validated 68000 decoding proves:

```text
boot block
  decoded read: disk 0x2c00, length 0x1600 -> memory 0x12800
  entry 0x12a4e
    profile D0=0
      decoded read: disk 0x5800, length 0x4200 -> memory 0x20000
      JMP 0x21734
```

The main loader at `$21932` computes an unchecked `D0 × 4` address from
`$21708`. Caller-connected recovered paths prove only selectors zero and one,
which name these verified bundles:

| Disk offset | Length | Objects | Mode |
| ---: | ---: | ---: | ---: |
| `0x1b800` | `0x2f3f4` | 4 | 0 |
| `0x4ba00` | `0x215f0` | 6 | 1 |

Each 60-byte header has a big-endian length, object count, seven relative
channel pointers, six relative auxiliary pointers, and a mode word. The native
importer rejects an out-of-range bundle or non-null pointer. Raw instruction
listings are reproduced only into the external analysis cache and are never
retained in Git.

The three following longwords (`0x37000`, `0x59600`, and `0x6e000`) are raw
main-stage bytes adjacent to the two proven entries. Their locations begin
with values that cannot bound a source range within the supplied system ADF.
Eon therefore records neither as a resource-table entry, never probes it as
media, and requires a caller-connected selection trace before extending this
two-entry contract.

The live Amiga session also binds the separate clean Disk 2 image
`99909db1e190be02e049084743af44f00e331be6bf2d97b4831ada5fe4c30b4a` and
requires its `DEU\0` custom-media header. The opening presently reads only
the caller-proved Disk 1 ranges, but it cannot silently omit, replace, or
reinterpret Disk 2 while later game paths are still unrecovered.

`inspect_deuteros_amiga_data_disk_header` independently binds the genuine
Disk 2's 1,760-sector geometry, valid boot checksum, root block 880, and its
opaque first `0xc8` bytes (SHA-256
`3494ee5dc34793d7f09fdf2d8141be2ce5a0f07c78d6be5ccc12397bca7d9c06`). It
records the eleven literal `DEUTEROSDATA` markers in that prefix but does not
treat them as a directory, decode a data file, or attach semantics to the
remaining custom-media sectors.

After the verified opening handoff, `DeuterosAmigaTitleStageSession` now
executes the complete local profile-one prefix exactly once: its two sparse
title-RAM stores followed by `A7 = $40b62`. It records that result in a
one-way local-prefix advance and stops before the original `MOVEA.L $4.W,A6`
Exec-base read at `$40456`; no Amiga address space, Exec base, vector call,
or title display is fabricated.

The caller-connected bootstrap transfer immediately before that prefix is now
an explicit native state machine as well. Starting from the exact `$12ffc = 1`
return produced by the recovered `$0f` opening command, it validates profile
table `$12a36`, profile-one routine `$12b30`, its original destination/length/
track constants, the complete stage SHA-256, and the stage's absolute `JMP
$40426`. These synchronous advances record a read-only transfer checkpoint;
they do not allocate Amiga RAM, perform host disk I/O, add timing, or execute
an unknown service. Only after the entry dispatch is validated does the live
opening construct the existing title-stage session, which still stops before
the unresolved Exec-base read.

The first auxiliary pointer is a palette bank. The interpreter's command 4
multiplies its operand by 32 and copies 16 words from this bank to each active
display list. The words are standard 12-bit Amiga RGB4. Bundle 0, palette 1 is
anchored by `000 886 664 442 220 a60 840 620 080 ff0 004 008 02f 0cf fff e40`;
the native decoder expands every nibble exactly to 8-bit (`n × 17`).

### Deuteros Amiga opening audio

Channel opcode `$0b` passes its two words to `$22ab8`: the first is a sound
index and the second is a four-bit Paula-channel mask. The initialization
routine at `$212ca` installs bundle auxiliary pointer 3 in `$22aa6`; pointer 4
is subsequently consumed as the following resource, giving a strict boundary
for this table. In bundle 0 this is `0x121b4..0x122de`: 21 exact 14-byte
records plus four raw tail bytes (`0001ce8e`) which the 14-byte stride cannot
reach. They are retained as a bundle-relative offset, length and SHA-256
(`3f82cccd0194a3cda5510304a0696c3a9436c38e798c73441c1d9d9d6868ce0d`),
rather than treated as padding or a guessed twenty-second sound record. The
runtime does not make a second copy; the original ADF remains their byte
source.

The complete 298-byte table at ADF `0x2d9b4..0x2dace` is SHA-256
`04491b3f24bc635cfc7be4cfdad4536dc83fa8c3056848092aecb662594b68a4`.
The native source view carries that table hash and, for each record, its
bundle-relative descriptor offset, descriptor hash and DMA-byte hash. This
lets a renderer or audio sink cite the precise original descriptor it observes
without retaining a path, extracting media, or assigning timing to the
control words.

Every record contains a bundle-relative DMA address (longword), DMA length in
words, Paula period, volume, and two raw control/parameter words. The
hardware routine at `$22bea` copies the first ten bytes directly to
`AUDxLCH`, `AUDxLEN`, `AUDxPER`, and `AUDxVOL`; the remaining two words are
retained verbatim because `$22c08` onward uses their individual flags for
runtime modulation and looping. The native reader validates the boundary,
nonzero period/length, `volume <= 64`, and that the complete `length × 2` DMA
range remains inside the original bundle. Each descriptor retains a
non-owning span into the already owned, verified ADF rather than duplicating
its PCM range; the sound bank cannot outlive that ADF. It neither converts,
unpacks, copies, nor writes the game media.

The opening's second scheduler tick proves live use of entries 1 and 2:
`$0b,$0001,$0001` then `$0b,$0002,$0002`. They share source offset `0x2a8b`
and length `0x40bc` words (`0x8178` bytes; SHA-256
`f23fcd05f543be31726271b08ebfe7d907acfe31d1780aaf286fd2db701ae5d5`), while
their original periods are respectively `0x01c0` and `0x01c2`. SDL playback is
now enabled for the recoverable first DMA pass. The native Paula mixer takes
only an emitted `$0b` event with a nonzero bundle-table index, applies its low
four mask bits to AUD0..AUD3 exactly as the four `lsr.b` tests at `$22ad6`
through `$22b62`, and replaces each selected channel's DMA state. It uses the
original signed 8-bit sample bytes, original `AUDxPER`, and original
`AUDxVOL`; nothing is unpacked, filtered, looped, clipped, or replaced with a
generated waveform. The PAL sample clock is `3,546,895 / AUDxPER` Hz, carried
through the host's 48 kHz renderer as an integer phase accumulator so host
rounding cannot change the sample boundaries. Amiga's physical output routing
places AUD0/AUD3 on left and AUD1/AUD2 on right.

This is intentionally narrower than a guessed general sound driver. `$22bea`
first copies the descriptor to the four AUD register blocks, then executes the
raw words at offsets 10 and 12 through the modulation/loop branches at
`$22c08..$2301a`; their service cadence relative to the title scheduler has
not yet been proved. Project Eon therefore plays the authentic initial DMA
span and stops at its original `AUDxLEN × 2` byte boundary. Sound index zero
is also rejected for playback because `$22abc` selects the private `$22aaa`
descriptor rather than source PCM from the bundle. SDL receives at most one
20 ms host queue of this verified output. The mixer returns a short final
buffer at an original DMA boundary rather than padding a host callback with
made-up silence. The unresolved control-word service timing remains a preservation
research item, rather than a reason to invent looping or modulation.

#### Deeper first-DMA driver boundary

The two descriptors which the genuine opening emits on scheduler tick two are
not plain one-shot records: entries 1 and 2 both carry control word `$0202`,
with parameter words `$01c4` and `$0554` respectively. This is direct
on-media evidence that the subsequent service cannot safely be replaced by a
generic SDL looping rule. The initial descriptor copier and its following
control path are independently located at `$22bea..$2301a` (system ADF
`+0x83ea`, 1,072 bytes, SHA-256
`204033c2290a8457ed1b7c84191ed1794219d24278753be58c7173269e67a7a8`). The
control-only portion begins at `$22c08` (ADF `+0x8408`, 1,042 bytes, SHA-256
`0db998f5fa68023e02c6e1010d55618877da84c07723f3622e6ee835d5bf38c9`).

Its four repeated channel lanes read the descriptor's offset-10 control word,
branch on individual bits 8, 9, 11, 12, and 13, and consume mutable original
state including `$22a20`, `$22a16`, `$22a30`, and the per-channel AUD block.
The opening VM proves neither the writer/cadence for those state cells nor the
DMA-completion / register observation that selects each branch. In particular,
the two nonzero initial parameter words are not sufficient evidence for a host
loop length, modulation interval, period slide, or volume envelope. Project
Eon therefore keeps the raw fields in `DeuterosAmigaSoundRecord`, hash-locks
the descriptor table, records the observed code hashes above, and stops playback at the original initial DMA
length. Advancing that behavior requires a caller-connected trace which
captures those state values and service timing; no synthetic silence, loop,
or envelope is introduced meanwhile.

### Deuteros channel programs

Each non-null channel pointer begins with ten bytes copied verbatim into the
interpreter's 24-byte runtime state: two longwords and one word. The command
stream follows immediately and is word-opcoded. Routine `$214aa` recognizes
the complete range `$00`–`$14`; Project Eon now decodes the exact operand
shapes (zero, one, or two big-endian words/longwords) and rejects unknown or
truncated instructions without assigning guessed higher-level meaning.

Bundle 0 has four channels, all headed `00ff0000 00000003 0001`; their first
opcodes are `$13`, `$04`, `$03`, and `$03`. Bundle 1 has six channels headed
`00ff0009 00c60003 0001`; the first starts with command `$04`, operand `$0010`,
while the remaining five start with `$05`. These values are asserted directly
against the clean system ADF.

Auxiliary pointers 4 and 5 delimit a big-endian longword index and its payload
blob. Bundle 0 reserves 160 index slots, with 143 populated boundaries for 142
records in a `0x1ce96`-byte blob. Bundle 1 reserves 128 slots with 75 boundaries
for 74 records in a `0xb95e`-byte blob. In both, record 0 starts at offset zero, subsequent used
offsets strictly increase, and the unused table tail is zero-filled. The parser
validates these invariants but does not yet label the record contents as
graphics until the consuming routine is fully traced.

Routine `$20c8c` proves that this bank contains four-bitplane bitmap records.
For the normal path, each record begins with total planar words per row and a
height. The RLE control byte's top two bits select literal words, a repeated
byte-pair, a short repeated word, or a 14-bit-length repeated word. Decoded
words cycle through planes 0–3 for each 16-pixel group; bit 15 is the leftmost
pixel. All 74 records in bundle 1 use this normal path. Bundle 0 mixes 72
normal records with 70 bit-15 records; `$20eb2` proves those use the same RLE
classes but store each complete plane sequentially. Both paths now decode
natively, covering all 216 records in the two verified bundles.

`inspect_deuteros_amiga_bitmap_catalog` is the bounded preservation inventory
for that complete set. It records each source-relative record boundary, raw
record SHA-256, dimensions, and decoded-index SHA-256 while immediately
discarding decoded pixels. `--inspect` reports each bundle's record and pixel
totals, so diagnostics can identify the exact original-backed graphic evidence
without exporting, caching, or relabelling the commercial assets.

As a stable decoded-output anchor, bundle 0 record 1 is 48×17 pixels, has 311
nonzero pixels, and its 816 palette indices have SHA-256
`fca175276cfe376b85e936f455aa9e89d1a0d4c89a61d2b6ce317fa6aa58a6a3`.

### Channel runtime

The native, SDL-independent channel VM mirrors the 24-byte state consumed by
`$21380` and the opcode effects at `$214aa`. Implemented state transitions
include bitmap selection, signed coordinates, palette selection, timer waits,
audio-position waits, stepped vertical motion, relative jumps, one-level
calls/returns, sound events, alternate-resource selection, input gates, and
transition requests. Random opcodes require an explicit original-compatible
random source; absence fails closed instead of inventing a sequence. The
implemented `$2016a` source indexes the current bundle at
`(seed + vblank_counter) & $3ffe`, reads one big-endian word, adds 14 modulo
16 bits, then adds that result to the 16-bit seed. VBL interrupt `$207fe`
advances the 32-bit counter by four between scheduler calls. With the verified
zero start phase, the first opening random command occurs on tick 145 at
counter `$240` and returns/seeds `$0011`. A VBL can race the very first
scheduler call on original hardware, so an alternate startup phase remains an
explicit runtime parameter rather than being erased from the evidence model.

The installed main-stage wrapper `$207ec..$207fd` maps to ADF `+$5fec`, is
18 bytes, and hashes to
`c0ecf9daaaa819323440cc2eff30be3c2984a8554d9fdb5307e7ea2af85f43fa`.
It saves D0-D7/A0-A6, calls `$207fe`, restores them and returns D0=0. The
callback `$207fe..$20869` maps to ADF `+$5ffe`, is 108 bytes, and hashes to
`0e1f71cfdcd6b0d5e5f206ab945a56a260e7bb9fa09abe85dfc519eab9170813`.
Each invocation adds four to `$2079e`. When `$207ea` is nonzero it increments
word `$207b0`, selects one of four 10-byte rows at `$207b2`, and copies two
words into each palette structure addressed by `$2197a/$2197e` at offsets
`+$2a` and `+$2e`. When `$207eb` is nonzero it calls `$22bea` before returning.
The isolated deterministic helper verifies the callback hash from owned
memory and stages its counter/palette writes. The exact main-stage loader maps
ADF `+$5800..+$99ff` to RAM `$20000..$241ff`, so runtime `$22bea` maps to ADF
`+$83ea`. On the admitted disk-1 ADF SHA-256
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`, the
1080-byte runtime routine span `$22bea..$23021` hashes to
`ac71cc9f850f2b1165a42d7583d22c8ef7091fbc960f5610537311ee732b3dc7`. Its
first 1072 bytes hash to `204033c2290a8457ed1b7c84191ed1794219d24278753be58c7173269e67a7a8`;
the 1082-byte source admission span at ADF `+$83ea` hashes to
`6f4ad399c05cf86ca968ca4dbfd8009c1219dc44eabd67bde05de17369ba19f7`.
At VBL, the coordinator rechecks the 1080 owned runtime bytes before invoking
the bounded `consume_deuteros_amiga_owned_audio` model. Callback RAM writes and
consumer descriptor/seed writes remain private until all reads and writes
succeed. Custom-chip writes are returned as ordered hardware intents, not
stored as RAM or executed against hardware; this path does not start host
audio. Any hash, ownership, or missing-ROM failure leaves native memory
unchanged, retains the stop before `$20860`, and blocks later scheduler work.
Native tests cover the callback counter plus consumer descriptor writes and
the `$dff096` intents while asserting those addresses are not present in
runtime RAM. Direct-media tests cover counter wrap, all four ring rows, both
palette roots, missing memory, invalid pointers and altered callback code. The
native launch path verifies the 44-byte AddIntServer caller span and separate
six-byte JSR/RTS span, checks the owned interrupt-node fields, and records
registration against the active runtime generation. Its SDL loop uses a
50 Hz elapsed-time accumulator, independent of presentation cadence, and
resets it on generation changes. Stale generation ticks are rejected. Keep
the opening's independent tick phase and native main-stage phase separate;
do not equate renderer frames with VBLs or infer hardware audio behavior.

Command `$10` has a deliberately narrower meaning than its former
`transition_requested` event name suggested. The original dispatcher at
`$2162a` writes `$ffff` to `$210f4`; after `$21380` returns, the main loop
tests the byte at `$21856` and its nonzero branch at `$2185c` continues at
`$21892`. This is a verified main-stage request edge, not evidence for a
title, menu, or gameplay destination. Exhaustive control-flow walks of the
four bundle-0 and six bundle-1 channel streams (including their valid relative
jumps, calls/returns, and every `$11` branch displacement) contain no
reachable `$10`. The recovered opening input route reaches `$0f`, then `$05`
and `$00`, rather than `$10`. Consequently Project Eon does not synthesize a
channel state or expose a user input that would request this unproven later
continuation.

That continuation is separately preserved as raw static evidence. Main stage
`$21892..$218cb` maps to ADF `+$7092`, is 58 bytes, and hashes to
`120fba90e0b4fa9e96d8a6cf95fbac512d67d7daa42c3776ce0d3066b3f02ee9` on the
clean system disk. Its exact control-flow encodings are: zero branch `$21898
→ $218a2`; two local BSRs `$2189a → $2229c` and `$2189e → $224a2`; JSR
`$218a2 → $22a5a`; an equality loop `$218b6 → $218ae` after reads from
`$2079e`; JSR `$218b8 → $208ba`; bit-6 test at `$218be` with zero loop
`$218c6 → $218be`; and final branch `$218c8 → $217f6`.
`DeuterosAmigaChannelRequestContinuation` retains these byte-addressed facts.
The production native outer-loop transaction reaches this entry only from the
owned `$210f4` request test. It selects the `$2126a` branch, uses typed port
observations for the reached bit-5 and bit-6 polls, admits both ordered
graphics-library returns, and follows the asynchronous counter receipt back
into fresh `$21276` preparation. It does not synthesize a port/library result
or assign gameplay semantics to the request.

The first direct BSR target is independently retained as `$2229c..$2232f`,
ADF `+$7a9c`, 148 bytes, SHA-256
`d1a162af50f92b60d03b1da4ab186a547e46d145b0599cfbbeff7fb5af324ac1`.
It encodes a bit-5 test at `$222ac` with zero branch `$222b4 → $2232c`, a
literal counter `$000f` and DBRA `$222e0 → $222be`, two `-$c0(A6)` ABI calls
at `$222fc` and `$22312` using A6 from `$12fec`, a subtract-eight test at
`$2231c`, two `$21698` calls, and `RTS $2232a`. The complete range is
hash-locked by `DeuterosAmigaChannelRequestFirstCallee`. The reached native
fade transaction performs the 16 bounded RGB4 updates, admits both ordered
`-$c0` graphics calls, and repeats for the owned 32-step counter. The bit-5
register value and both call results remain typed external observations; no
display meaning is inferred.

The second direct BSR target is separately hash-locked at `$224a2..$224cb`
(ADF `+$7ca2`): 42 bytes, SHA-256
`d4e9a1ee0065537a627cdd9ee8827f11d5fa28e0f860aacb21bbdc7e11784bd1`.
It encodes a longword transfer `$224e6 → $006c`, four literal word clears at
`$dff0a8/$dff0b8/$dff0c8/$dff0d8`, a literal `$000f` at `$dff096`, and RTS
`$224ca`. `DeuterosAmigaChannelRequestSecondCallee` gates those encodings. A
completed fade reads `$224e6` only from owned memory, applies the exact
low-memory and custom-register writes atomically, returns, and invokes the
native software-sound reset. These raw writes are not host-audio playback and
do not recover the asynchronous `$224cc` cadence.

The production front end advances Deuteros through one bounded deterministic
session driver. It crosses an admitted profile-1 or profile-5 `$13000`
program-entry transaction, then dispatches every currently proven argument-free
title-stage local advance and the main-stage local driver. Classification is
performed against a private session copy; exactly one matching owner
transaction is then committed. Its result distinguishes an external
observation boundary, a finite step cap, an inactive session, and a leaf
failure, and retains the current `stop_before_address`. Repeated calls at an
external boundary are inert. The driver never manufactures an Exec, graphics,
input, hardware-register, counter, media, or service return.

The following JSR target `$22a5a..$22b89` maps to ADF `+$825a`, is 304 bytes,
and hashes to `d5fdbdacd004d2cf377ea0dbaefb9d8b308ba23b568cfb3785456622bde49d19`.
It initializes literal zero at `$22a30`, starts with mask `$000f`, branches
over embedded bytes at `$22a6a` to `$22ab8`, and ends at RTS `$22b88`.
Its static descriptor facts include base `$22a6e`, stride `$000e`, source
record `$22aaa`, payload addend `$32a24`, flag cell `$22a6c`, and encoded flag
values `1/2/4/8`. `DeuterosAmigaChannelRequestFollowingService` reports those
facts only: no embedded descriptor, flag, or runtime-cell write is applied.
The adjacent entry `$22b8a` is deliberately outside this hash range because
it begins a separate caller-state-dependent path.

That adjacent entry `$22b8a..$22be9` maps to ADF `+$838a`, is 96 bytes, and
hashes to `10ed8be15c107dbb56ca98eb8d17ffd2bce3910dd169d67ba058447c9031b1ff`.
It tests `$22a30`, branches `$22b90 → $22b94` or returns at `$22b92`, then
encodes four conditional copies at `$22bb2/$22bc2/$22bd2/$22be2` and final
RTS `$22be8`. Its multiplication literal `$000e`, pointer cell `$22aa6`,
descriptor base `$22a6e`, field offset `$000a`, and stride `$000e` are raw
facts only. No caller register, pointer, branch, read, or write is supplied,
dereferenced, or executed by Project Eon.

Static call-site review found literal JSR targets to `$22bb4` at `$23e40` and
`$23e4e`; the latter is reached from the title-stage loop at `$4057a` after its
preceding call returns. Under the admitted direct load map, `$22bb4` is ADF
`+$8bb4` and lies two bytes into the MOVE instruction beginning at `$22bb2` in
the hash-bound `$22b8a..$22be9` routine. Decoding the target as an entry yields
an invalid 68000 instruction. No currently admitted startup or sparse-memory
mutation writes this target span, and the known main-stage reload restores the
original bytes. Static evidence cannot decide whether an unmodeled runtime
writer patches the span or whether the call target/profile is wrong. Keep both
calls unresolved: do not execute the target or synthesize a return. Resolving
it requires an admissible observation of PC/exception vector, bytes
`$22bb2..$22bb9` immediately before either call, and write chronology since the
main-stage load. The read-only audit and its generated listing remain in the
external tool cache; only these hashes, addresses, and uncertainty are
preserved here.

The opening program provides tick anchors from genuine data. Tick 1 only
decrements initial waits. Tick 2 selects palette 1, enables the input gate, and
emits sound `(1,1)` then `(2,2)` and immediately consumes the newly yielded
timer once, as the original scheduler does. Tick 3 selects bitmap 1 at word
coordinate `x=8`, pixel coordinate `y=183`; its blank-backed 320×200 frame has
SHA-256 `d841fd0e6e01c09f7dc8ce6cd2bda1828a0eb62c5f198750403aa996cd7d48d4`.
Tick 4 enters stepped mode 6, moves to `y=181`, and leaves timer 38.

While this recovered opening is active, the launcher exposes a compact
machine-notation overlay: scheduler tick, original VBL counter, current raw
palette index, active channel count, and the `$2171e` gate bit. These values
are queried directly from the opening VM and never drive host input or title
logic. They make the rendered opening's provenance inspectable without
interpreting a channel as gameplay or drawing any synthetic status screen.

### Deuteros Amiga title input and bootstrap handoff

This is a control-flow fact, not a reconstructed game-menu interpretation.
Channel 3 of bundle 0 begins with `$03,$0050` and then `$14,$0001`. The
scheduler at `$2140c` resumes `$14` only after both the global gate at
`$2171e` is set and the previously-polled input word at `$21720` is nonzero.
The opening's `$13` sets that gate on tick 2. With continuously asserted prior
input, the real channel reaches `$0f,$00000b38` on scheduler tick 82; `$0f`
adds it to the verified main-resource base `$32a24`, stores `$3355c` at state
offset `$0c`, and replaces the selector with `$fe`. The VM separately retains
the raw bundle-relative `$0b38` operand for its alternate-resource event,
without giving either value an invented gameplay name.

The native real-media conformance test hashes the decoded RGBA surface after
every one of the 82 held-input scheduler ticks. Its 82 expected SHA-256 values
were derived from the hash-recognised English Amiga ADF at test-recording time;
the test contains hashes only, never source pixels. This makes a changed timing,
palette, blit, or handoff frame a deterministic preservation failure while
keeping the original media external and immutable.

The launcher keeps that held signal scoped to an active opening session. It
clears it before a new Deuteros session and when the Modern F10 renderer dialog
opens, so a host-modal transition cannot leak a stale Space/Enter/South hold
into the next recovered `$14` poll. Closing the dialog requires a fresh host
press; it does not manufacture an original CIA sample, title command, or input
past the Exec/graphics boundary.

Separately, the main loop polls active-low CIA-A port-A bit 6 at `$bfe001`
after `$21380`. Once the gate and recorded input are both set, the first-buffer
path branches to `$21982`. For the opening's initial index zero, `$21982`
writes one to `$21704` and calls `$218cc`; its confirmed post-display path
increments that value to two and branches to `$21a4c`. That routine writes one
to `$219f4`, copies it to bootstrap return slot `$12ffc`, and returns.
Bootstrap table entry one at `$12a3a` is routine `$12b30`: it requests raw
decoded track data from disk offset `0x6e000`, length `0x6ca00`, into memory
`0x13000`. Project Eon retains these load constants as `title_handoff_profile`;
the first word of that real stage is verified as `JMP $00040426`. The target
is range-checked against the loaded interval and retained as `title_stage`;
the runtime still reads this source ADF range in place and does not unpack it.

When—and only when—the live opening VM reaches that exact `$0f` handoff with
raw operand `$0b38`, `DeuterosAmigaTitleStageSession` now opens the same ADF
interval read-only. The session validates the existing title-stage opcode
profile and binds the caller-proven bootstrap profile one to its exact local
entry-prefix result, exposing only disk provenance (`+0x6e000`, length `0x6ca00`,
destination `$13000`, entry `$40426`) and hash-validates whole-stage SHA-256
`48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03` for the
verified clean system ADF; altered stage bytes fail closed. It never creates a title bitmap, inferred registers,
global work memory, or replacement menu: its next execution requirements still
cross unrecovered Exec and graphics-library vector boundaries.

The explicit no-SDL preservation probe can prove this handoff without creating
an emulator session: `--opening-ticks 128 --opening-input-held 1
--opening-continue` reaches the handoff on native opening tick 82, then runs
one already-proven title-stage local transition. On the admitted English Amiga
release it stops before the unresolved external observation at `$40456`.
Its JSON contains only release identity, event counts, the tick count, and the
next boundary; it never serializes ADF paths, bytes, registers, or service
returns. A non-held probe is intentionally not equivalent: after 1,024 ticks
it remains in the opening and does not cross the handoff.

The accepted v15 visible VNC physical-input capture on 2026-10-05 is stored
outside the repository at
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261005-vnc-user04/`.
Its verified `run-status.txt` SHA-256 is
`25b800156a5f379588d26f615c5cf952a204bb274cb16ff370bb6b0698c984ed`; the
host-input, raw-PC, and title-display stream hashes and sizes are recorded in
`DEUTEROS_AMIGA_TITLE_CAPTURE_STATUS.md`. The raw-PC stream (v9, 1,295
records) includes chronology-linked post-input samples at `$21822`, `$2182a`,
`$21834`, `$2185e`, `$1edac`, `$1f056`, and `$1fbe6`; the v10 display stream
(2,049 records) links to host-input ordinal 10. The visible game reached its
English language selection and then requested the data disk in DF0. Because
the final screen change occurred near timeout, the capture does not prove
which later key was accepted or that gameplay began. It establishes a
hash-bound, manually operated host-input-to-title path only.
The later v15 VNC follow-up left DF1 empty and visibly selected disk 2 in
DF0 through the normal FS-UAE menu. Its verified run-status SHA-256 is
`029aafae0676cdbc91560b6dfab58432906967b6da8dfe6dcc218041de2b0dfc`; its
trace remains at the `$210d4` / `$21822/$2182a/$21834/$2185e` poll loop and
has no title-display receipt. Emulator-level disk insertion is therefore
confirmed, while guest response, title continuation, and gameplay remain
unproven. Detailed artifact hashes are in
`DEUTEROS_AMIGA_TITLE_CAPTURE_STATUS.md`.
The root title-stage parser enforces that same complete stage identity before
it accepts any opcode window, so a matching entry or palette prefix cannot
substitute altered bytes elsewhere in the original `ADF +0x6e000`,
`0x6ca00`-byte stage.
The entry begins by preserving the bootstrap's `A1` value at `$206a0`, storing
the passed mode word at `$4040e`, and comparing its low byte with five. The
meaning of those mode values and the later gameplay dispatch remain unknown.
For the live profile-one handoff, `DeuterosAmigaTitleStageSession` now exposes
the two direct pre-Exec stores as an immutable sparse state record:
`$4040e.w = $0001` and `$19d52.b = $01`. This is a direct result of the
hash-validated entry instructions, not a title-stage RAM image: the incoming
controller longword is still unavailable, no other title RAM is initialized,
and neither the source ADF nor a host-side Amiga memory map is changed.
After this handoff, the launcher also presents those two numeric writes and
the one local A7 setup value as a compact provenance row beside the raw palette
strip. It obtains all three values from the session's hash-validated sparse
records; the row is machine notation rather than a title screen, title text,
or a guest-memory allocation.
The same admission also verifies the immediately following hash-locked local
graphics-setup and display-clear profiles.  This binds the twenty-word RGB4
source at `$1ed24` (destination operand `$12ecc`) and the `$1f40` four-byte
clear-loop descriptor to the live, read-only title-stage session.  The session
does not execute either helper, resolve the externally supplied `$12ff4` base,
or clear host memory; it rejects a stage whose entry prefix is intact but whose
later setup bytes no longer match the verified clean stage.
`DeuterosAmigaTitleHandoffRoute` additionally binds that live event to the
six original command bytes at ADF `+$1c28a` (`00 0f 00 00 0b 38`, SHA-256
`9f3880bf72d32f0fc119b941527dfe6004e18ad7e0fdfc40fe87eb6a13fe9c41`) and
to the verified main-stage return cell `$12ffc` with profile value one. Its
resulting original pointer is `$32a24 + $0b38 = $3355c`. This is a narrow
caller-to-session admission check: the VM retains the `$0f` command's exact
bundle stream offset, absolute ADF offset, and channel index. The session
requires the original command at ADF `+$1c28a` (bundle `+0x0a8a`, channel 3)
as well as its `$0b38` operand, so another `$0f` event, an equal operand in
another bundle or channel, or altered command bytes cannot open the title
stage.
For mode five it copies the byte to `$3717e` and writes `$0101` to `$38092`;
every other path writes byte one to `$19d52`. The shared prefix is now
opcode-validated through `$40574`: it installs stack `$40b62`, loads Exec base
from `$4`, calls vectors `-$96` and `-$9c` with literal `D0=$7fff0`, calls the
original internal setup sequence, copies `$1f168` to `$1f974` and `$410d8`,
and prepares custom base `$dff000` with words `$7fff/$7fff/$c000/$87ff` at
offsets `$40/$42/$9a/$96`. It then distinguishes a mode-five call to `$36a8c`
from the normal call to `$1fb9a`. `DeuterosAmigaTitleStageProfile` records all
of these as initialization requirements only: Project Eon does not call Exec,
write the custom chip, allocate memory, or infer the calls' higher-level
effects. After that shared setup, the recovered
recurring loop starts at `$40574`, calls `$222c0` then `$23e4e`; a mode/input
change clears `$40410`, and the loop compares it with `$0000ea60` before the
original `$4069a` dispatch, subject to another original-state check. The strict
parser validates these operands directly and does not claim their gameplay
semantics.

The first common internal setup callee is independently hash-locked as a
caller-connected ABI boundary. `$1ed80..$1edf5` (ADF `+0x79d80`, 118 bytes,
SHA-256 `42c96aa502e36711ed274b9ddf4d2d1de53abfebb4ebdf88fa99346d2b03e30b`)
passes the literal NUL-terminated `graphics.library` at `$1ed02`, zero in D0,
and Exec base `$4` to vector `-$228(A6)`. A zero D0 result takes the original
self-loop at `$1edf6`; a nonzero result is stored at `$12fec`, the same raw
cell later supplied to graphics-library vectors. This does not establish the
vector ABI, the result value, or whether the original call returns.

The next direct setup call at `$1f172` enters local helper `$1eda6` and clears
word `$1f16c` after it returns. `$1eda6..$1edf5` (ADF `+0x79da6`, 80 bytes,
SHA-256 `d6b37bc6431a1fe9145ae9403a5165028ccfd856a6529d1752f824b166807223`)
copies the externally established longword at `$12ff4` to `$1f168` and
`$1f164`, copies exactly twenty original RGB4 words from `$1ed24` to
`$12ecc`, then adds `$7d00` to `$1f168` and stores the result at `$1f16e`.
The 40 source bytes hash to
`5903a1c83619d7667c04ac1f3c923dfaa3a1ce0d090d6fd95109616a9b506a55`.
`DeuterosAmigaTitleGraphicsSetupProfile` reports this provenance only; it does
not resolve `$12ff4`, write title-stage memory, open a library, or turn those
palette words into an SDL title screen.

The engine-owned `DeuterosAmigaTitleOpenLibraryBoundarySession` now makes the
preceding transition explicit without implementing Amiga Exec. It admits only
an observation newer than both exact Exec returns and matching entry `$1ed80`,
name `$1ed02`, Exec-base source `$4`, call `$1ed8c`, vector `-$228`, and return
`$1ed90`. D0 and SR are retained verbatim as value-only evidence. Observed
`D0=0` stops at the original `$1edf6` self-loop; an observed nonzero D0 retains
only the proven sparse-store destination `$12fec` and stops at caller return
`$40472`, before `$1f172` consumes unresolved graphics/display state. No host
library is opened and neither outcome is a title-display or parity claim.

For a nonzero admitted return, the same session can now advance through the
remaining caller-connected local instructions. It retains the observed D0
store at `$12fec`, records the original one-word increment operation at
`$1ed70` without inventing its prior or resulting value, returns to `$40472`,
and follows the exact direct calls `$40472 -> $1f172 -> $1eda6`. Execution then
stops before `$1eda6` reads the unresolved external display-base cell `$12ff4`.
No palette copy, derived framebuffer pointer, display clear, or graphics ABI
call is performed by this continuation.

The following boundary accepts a strictly later, explicitly addressed read
observation only at instruction `$1eda6` from cell `$12ff4`. With that raw
value, the engine can describe the hash-proven local effects: copies to
`$1f168/$1f164`, the twenty original RGB4 words at `$12ecc`, the checked
`+$7d00` pointer at `$1f16e`, zero at `$1f16c`, caller copies to
`$1f974/$410d8`, and the `$1f182` clear plan of `$7d00` bytes in four-byte
writes. These remain sparse values and a bounded write plan; the host does not
allocate or clear that address range. The session stops at `$40498` before the
first custom-chip write and therefore claims neither display output nor a
graphics/hardware ABI implementation.

The clean disk 1 bytes at ADF `+$79da6` begin `20 39 00 01 2f f4`: a
six-byte `MOVE.L $12ff4,D0`. The following address `$1edac` is therefore a
hash-bound post-load sampling boundary for raw D0. It can report the value
observed after the read when reached, without assigning that value validity
or rendering semantics.

The next native boundary admits the four custom-chip writes only as an exact,
strictly ordered observation sequence: `$40498/$40/$7fff`,
`$4049e/$42/$7fff`, `$404a4/$9a/$c000`, and `$404aa/$96/$87ff`, all relative
to `$dff000`. Project Eon performs none of these hardware writes. Once all four
are observed, the hash-locked caller continues through `$404b0 -> $1ef74` and
retains the local descriptor/request plan (`$1ef48`, callback `$1f056`, request
`$1eefa`, command 9). In the verified system ADF
(`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`), the
hash-locked caller span is ADF `+0x79f74`, length `0xde`, SHA-256
`f571a8e5e48c29fe3d6f493e503e2a3a0b3328ac4cafb425808eff48804c4f27`.
The caller bytes set the handler priority to 127, set
`io_Data` to `$1ef48`, and at `$1f04e` call Exec `SendIO` (vector `-$1ce`)
with A1=`$1eefa`. The request's device name at `$1edfc` is `input.device`,
and command 9 is `IND_ADDHANDLER`. The Eon descriptor plan stops before this
call at `$1f04a`; it does not assert request acceptance or handler execution.

The input-handler `SendIO` boundary now accepts a return only when its
sequence follows all four admitted custom-chip observations and its identity
matches base source `$4`, call `$1f04e`, vector `-$1ce`, and return `$1f052`.
D0 and SR are retained verbatim without interpreting the SendIO result. The
hash-proven `$1f052` RTS then returns to `$404b6`, where the session stops
before the next unresolved direct call to `$206d4`. This does not assert that
a callback was installed, invoked, or associated with a host input/device.

At `$206d4`, a separately hash-locked 14-byte prefix (SHA-256
`a5c916b3959fe074f18e12a12d0488a38b2c8b638079fb05d1ad3a0739848001`)
clears A1 and calls Exec vector `-$126` from base `$4` at `$206de`. The native
session accepts only an exact, later return observation at `$206e2`, retaining
D0/SR verbatim. The following 38 local bytes (SHA-256
`b1cc2be3a282d4a49fdc161f1d6b8c74a03be4a7aa5b13b8f2300f179dbb8cde`)
save observed D0 and describe the literal `$2061c` descriptor fields, including
pointer `$206ac`. Execution stops at `$20708`, before another Exec-base read
and vector `-$162` call at `$2070c`; neither Exec service is identified or
implemented.

The Eon-owned path now has a separate, provenance-tagged `FindTask(NULL)`
compatibility contract for this exact caller. It reserves an opaque 32-byte
Task token and 256-byte stack in an unoccupied aligned range of Eon's 24-bit
runtime map. The token is an Eon address only: its storage is zeroed and no
AmigaOS Task fields or observed Task pointer are claimed. After rechecking the
full title-stage identity and both hashes above from owned runtime memory, the
service applies the literal descriptor fields at `$20624..$2062f`, saves the
Eon token on its Eon stack, and stops before `$20708`. It does not call or
modify `DeuterosAmigaTitleServiceSetupBoundarySession`, add a raw observation,
or cross the next `-$162` call. Runtime diagnostics expose this checkpoint
separately as Eon compatibility state; it is not evidence that AmigaOS
`FindTask` returned this address, nor does it make the title playable.

The Eon-only continuation also models the next hash-bound `AddPort` call at
`$2070c` (vector `-$162`, return `$20710`). The preceding local code sets
A1 to the MsgPort at `$2061c`; its Node name/priority and task signal fields
are initialized from the exact code span at `$206e2..$20707` (SHA-256
`b1cc2be3a282d4a49fdc161f1d6b8c74a03be4a7aa5b13b8f2300f179dbb8cde`). At
the call boundary, the message-list bytes `$20630..$20637` are zero. The
eight-byte AddPort call hash is
`913043cfe14c05c8e74c79915e6922eb2ccd071169a85e1ab0b47f85925ff795`.
Because AddPort is a void API, Eon does not synthesize a return value. It
initializes the owned MsgPort message-list sentinel and records the port in
an Eon-private registry; it does not claim or mutate Exec's public port list.
The exact following 30-byte caller tail (SHA-256
`f4312fcc6e66dd97c124f167ac5634d69bd32071fada15f48194324bb1b29dd7`)
stores `$205e4` at `$20698`, stores `$2061c` at `$205f2`, clears D0/D1, and
reaches `$2072e` before OpenDevice vector `-$1bc` on the observation-only
route. Its raw Exec-return records are unchanged. The Eon route's separate
trackdisk continuation is documented below; neither route has yet established
visible gameplay or an AmigaOS public-port list.

The next eight-byte Exec boundary at `$20708` hashes to
`913043cfe14c05c8e74c79915e6922eb2ccd071169a85e1ab0b47f85925ff795`.
Only an exact later return from call `$2070c`, vector `-$162`, to `$20710` is
admitted, with D0/SR retained as uninterpreted values. The following 30 local
bytes hash to `f4312fcc6e66dd97c124f167ac5634d69bd32071fada15f48194324bb1b29dd7`:
they establish the literal `$205e4` pointer at `$20698`, link `$2061c` at
offset `$0e`, and clear local D0/D1. The session stops at `$2072e` before the
next Exec-base read and vector `-$1bc` call at `$20732`.

At `$2072e`, the next exact call block has SHA-256
`0a982fb16e92100a04d3528d727297363de61d99ac61f8a193c4ee6c55ac4888` and
calls OpenDevice vector `-$1bc`, returning at `$20736`. Its local operands are
A0=`$206ac` (`trackdisk.device`), A1=`$205e4` (the IORequest), D0=unit 0,
and D1=flags 0. The request's reply-port field at `$205f2` points to the
MsgPort `$2061c`; its device, unit, command, flags, and error fields are zero
before the call. The exact following 64-byte body hashes to
`e5f6841f53d99f63a4c4de84abc98d334f2a376cea4acbf279f5534c4e79b063`; it
tests D0, loops at `$2073a` for nonzero, and on zero initializes the next
request through `$20776`.

The Eon input-device service at `$1efb0` is bound specifically to
`input.device`, request `$1eefa`, and its callback registration profile; it
does not cover `trackdisk.device`. A separate Eon trackdisk service now binds
to the persistent, read-only system ADF in `DeuterosAmigaOpening` and accepts
OpenDevice only for the exact clean English Disk 1 hash
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`, unit 0,
flags 0, name `$206ac`, and IORequest `$205e4`. This Eon virtual-device
contract returns success (D0=0) only for that admitted media identity. The
hash-locked zero-result body at `$20736..$20775` then marks the first request
inactive and initializes the second request descriptor at `$20676`. The Eon
route separately advances the second AddPort and local tail. For the exact
hash-verified English Disk 2, its explicit virtual-device policy supplies
unit-1 OpenDevice success (D0=0); this is not an observed original result.
The Eon route applies the zero-result branch through `$207ca`, marking the
request reached through `$2069c = $2063e` at `$2066e/$2065c`; it then copies
the literal controller request pointer through `$206be` and applies the exact
`$403e6` pointer seed, stopping before `$403f4` at `$404ce`. It reads and
mutates no Disk 2 payload bytes. The observer-only path remains stopped at
`$20732` and still requires the typed original return. The standalone trackdisk reader covers four bounded
`ETD_READ` extents, but runtime read results are not integrated yet: do not
claim disk payloads or successful DoIO returns before the read and memory
commit lifecycle is transactional. See the [OpenDevice Exec
autodoc](https://developer.amigaos3.net/autodocs/exec.library/OpenDevice.html).

The `-$1bc` boundary bytes at `$2072e` hash to
`0a982fb16e92100a04d3528d727297363de61d99ac61f8a193c4ee6c55ac4888`.
An exact later return at `$20736` retains D0/SR and follows the original test:
nonzero stops at the `$2073a` self-loop. Zero admits the next 64 local bytes
(SHA-256 `e5f6841f53d99f63a4c4de84abc98d334f2a376cea4acbf279f5534c4e79b063`),
which mark the first `$205e4` descriptor inactive, restore the genuinely
observed first `-$126` D0 value, and place it in the literal `$20676`
descriptor. The session stops at `$20776` before another `-$162` Exec call at
`$2077a`; it does not infer why either branch occurs.

The Eon-owned path continues separately: it registers the second zeroed
MsgPort in its private registry and applies the exact local tail at `$2077e`.
The unit-1 OpenDevice call at `$2079c` is admitted only against the exact
English Disk 2 hash and validated custom `DEU\0` header. The Eon virtual
device policy returns D0=0 for that exact request, then the hash-bound zero
branch applies through `$207ca`, marking the request at `$2063e+$30` and
`$2063e+$1e`. The helper at `$206be` copies `$205e4` from
`$20698` to `$206a0`; the exact `$404c2->$403e6` seed stores `$1c482` at
`$1f97c`. Execution stops before `$403f4` at `$404ce`. This is not a claim
about original OpenDevice behavior, and no Disk 2 payload is read or written.
The observation-only checkpoint still stops at `$20776`.

On the admitted zero path, the repeated eight-byte `-$162` boundary at
`$20776` has SHA-256
`913043cfe14c05c8e74c79915e6922eb2ccd071169a85e1ab0b47f85925ff795`.
An exact later return at `$2077e` retains D0/SR without interpretation. The
following 30 local bytes hash to
`ee1c0c590b6037a7e59608bb83dae26c4ffc510fd53e3a8b05ccff78fab8c2c0`;
they establish `$2063e` at `$2069c`, link descriptor `$20676`, and set literal
D0/D1 to 1/0. Execution stops at `$2079c` before the next `-$1bc` call at
`$207a0`.

The final eight-byte Exec boundary in `$206d4` starts at `$2079c` and hashes
to `0a982fb16e92100a04d3528d727297363de61d99ac61f8a193c4ee6c55ac4888`.
An exact later `-$1bc` return at `$207a4` selects one of two paths in the next
40 bytes (SHA-256
`cdf3332e5b071d102231d45ecf0b05a87728df49a7f08ff27ffc2e92f055e416`):
nonzero copies the first pointer cell `$20698` to `$2069c`; zero marks the
second descriptor reached through `$2069c` inactive at offsets `$30/$1e`.
Both join at RTS `$207ca`, return to `$404bc`, and stop before the unresolved
call to `$206be`. No pointer target is dereferenced by the host model.

After either admitted final `$206d4` outcome, `$20698` still contains the
literal first descriptor pointer `$205e4`. The complete local `$206be..$206d3`
helper hashes to
`cdcda125af5c05d4d88e7d486f15f50bd87c4641a38e9c8a4e29a9394152317a`;
its caller-connected path copies that value to controller cell `$206a0` and
returns at `$206d2`. The caller then sets D1 to `$13000` and invokes the
separately hash-locked `$404c2 -> $403e6` pointer seed, which records literal
`$1c482` at `$1f97c`. The native session stops at `$404ce` before the opaque
`$403f4` service batch. These are sparse local effects only; no pointer target
is dereferenced and no service return is assumed.

The first `$403f4` batch target `$403c8..$403e5` is independently hash-locked
(SHA-256 `3f9cf2302a4078faddd0796fc05268386d46c4be64f294b8082ba085b9609f5f`).
It supplies `$1ed24`, `$12e12`, and D0 `$14` to graphics vector `-$c0` at
`$403e0`. Admission requires the exact observed library base previously
returned by OpenLibrary at cell `$12fec`, an ordered return at `$403e4`, and
retains D0/SR verbatim. The batch then reaches `$20510`; its complete 38 bytes
hash to `60ee2fcb4a18f62cd2066aba2429e760a64f14cd3f07f3cfe8467972030008bc`.
Only the three literal writes before its runtime read are exposed. Execution
the observation path still stops at `$2052a` before its typed runtime-word
observation; it does not fabricate a graphics return or an observation result.

For the distinct Eon-native startup policy, `$20276` is within the
hash-locked title load image: runtime `$20276` maps to ADF offset `$7b276`,
whose exact big-endian word is `$0000` in stage SHA-256
`48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03`.
The Eon startup services do not write that cell before this local routine.
They therefore apply the fourth `$20510` store using the original loaded
word, execute its RTS, and stop at caller continuation `$40400` before the
next graphics-service call. This records the actual initial load value and
does not claim that `LoadRGB4` copied pixels.

The `$2052a` boundary now admits only a strictly later 16-bit observation from
exact source `$20276`. That value is retained unchanged for the original
`$2027c` destination and atomically published into Eon's private native-memory
image; the hash-proven routine then reaches RTS `$20534`. A failed memory
transaction cannot consume this observation. The value is still not assigned a
timer, device, or gameplay meaning.
The enclosing batch advances through direct call `$40400 -> $1f37a` and stops
at `$1f37a` before its first unresolved nested call to `$20094`. The observed
word is not assigned a timer, device, or gameplay meaning, and `$20094` is not
entered or presumed to return.

The existing hash-locked `$20094..$200f9` profile now has an active first ABI
boundary. It admits only a return newer than the `$20276` observation and
matching library-base cell `$12fec`, the exact previously observed OpenLibrary
value, call `$2009c`, vector `-$19e`, and return `$200a0`. D0/SR remain raw
evidence. The following local instructions set D0 to `$ffffffff`, load
descriptor A0 `$1ffda`, and reload the same library-base cell. Execution stops
at `$200b0` before vector `-$198`; no graphics service effect is inferred.

The second active `$20094` boundary requires the same `$12fec` library-base
identity, a strictly later observation of call `$200b0`, vector `-$198`, and
return `$200b4`. D0/SR remain raw; only D0's instruction-defined low byte is
committed to private native-memory destination `$20092`. The hash-proven local continuation
records literal pointer `$1ffe6` at `$2008e`, descriptor `$1ffda` words
`10/10/12` at offsets `6/8/4`; those four literal local effects are committed
with the result byte as one atomic private-memory transaction. The exact
A0/A1/A2 inputs for the next call remain metadata only.
It stops at `$200f4` before graphics vector `-$1a4`, without applying any
graphics effect or dereferencing the destination pointer.

After the verified opening handoff, the launcher may show the first sixteen
raw RGB4 words at the independently hash-validated `$1ed24` source as a small
palette-evidence strip. `DeuterosAmigaTitleStageSession` decodes only those
literal 12-bit colours from the original in-place stage after range checking;
it does not invoke graphics.library, allocate a display, use the palette to
colour a reconstructed bitmap, or present the strip as an original title
screen. The launcher uses all twenty words copied by the graphics-setup
routine, while the separately modeled transition only consumes its first
sixteen. The surrounding launcher text explicitly preserves that boundary.

The immediately following caller-connected local callee is now bounded too.
`$1f182..$1f195` (ADF `+$7a182`, 20 bytes, SHA-256
`9b02afb723e201cacb93d18d87613dee0f56369707867989209a41d9430ec5f3`) loads
its destination only from the externally established `$1f168` cell, clears D1,
and uses original `DBRA D0,-4` with initial D0 `$1f3f`.  It therefore encodes
exactly `$1f40` sequential four-byte zero writes followed by RTS `$1f194`.
`DeuterosAmigaTitleDisplayClearProfile` preserves that loop and its source
hash, but does not resolve `$1f168`, allocate or clear host memory, name the
target a screen, or treat the preceding graphics-library call as having
returned.

The next contiguous routine `$1f196..$1f22f` (ADF `+$7a196`, 154 bytes,
SHA-256 `31fc346d9d2647001899a2e939482aa97bd8bc94221ae81384787997928bb42b`)
is separately hash-locked as `DeuterosAmigaTitleFourPassByteCombineProfile`.
It returns unless unsigned D2 is in `$0040..$0137` and D3 is in
`$0024..$006f`; accepted values have `$40` and `$24` subtracted, respectively.
The low nibble of D0 selects an eight-byte record from `$1f8ec`; the routine
uses a D3 stride of `$28`, then reads its base from the same unresolved
`$1f168` cell. It derives one bit and performs four identical byte-combine
passes separated by `$1f40`, finally restoring A0/A1 and returning at
`$1f22e`. This establishes exact local gates, table/pointer operands, and
four-pass shape only. Project Eon supplies no D0/D2/D3 values, does not read
the table or unresolved base, performs no byte writes, and does not call the
routine a renderer or infer a UI/control effect.

When that counter reaches the verified threshold, the call at `$405b6` enters
`$4069a`. This transition sets byte `$202c6`, saves and clears word `$202b8`,
then copies exactly sixteen RGB4 words from `$1ed24` to `$40678`. Each copied
word is ANDed with `$0eee` and shifted right once before being written. It then
uses the original graphics-library base from `$12fec` for vectors `-$c0` and
`-$1a4`; both vector calls and all operands are opcode-validated. Project Eon
records this as a timed title display transition, not as a guessed description
of a menu or gameplay screen.

The caller's immediate control-flow conditions are also retained. It enters
`$4069a` only when `$40410 >= $0000ea60` and word `$22d34` is not `$0011`.
The fully local gate at `$4059e` (ADF `+0x9b59e`, title-stage `+0x2d59e`) is
40 bytes with SHA-256
`47c56a2ad892d973cc967bca2a8c3b34338ffbdbff3b1b57ecef63cc6d8d7200`.
Project Eon evaluates its unsigned threshold and inhibit comparison directly
from hash-locked original bytes. Both skip routes converge at `$405c6`; only a
dispatched transition whose original call returns would reset `$40410`. The
evaluator does not mutate a counter or invoke `$4069a`.

Its prefix before the first graphics.library vector is independently executable
as a read-only in-memory preservation model. At `$4069a` (ADF `+0x9b69a`,
title-stage `+0x2d69a`), the exact 72 bytes hash to
`fda01edebbc2e99372cb22a858269202343f98d31bee1e473f751048666759ca`.
They set `$202c6` to one; read sixteen RGB4 words at `$1ed24`; apply
`AND.W #$0eee` then `LSR.W #1`; write the results at `$40678`; save and clear
`$202b8`; and prepare A0=`$12e12`, A1=`$40678`, D0=16 and A6 from `$12fec`
for `JSR -$c0(A6)`. The source is ADF `+0x79d24` / title-stage `+0xbd24`, 32
bytes SHA-256 `6920018538a18ca186ef36431678de4fc8f7bc68ac6b481e82086dbda54ff1e1`.
The recovered transformed sixteen-word result serializes to SHA-256
`e8f4bdf6b52bc849b626145464ccbc2701c6869cc97e62ef9dcfecb660a01aa8`.
Project Eon models no graphics vector, custom hardware, or title screen here:
callers must establish the original gate before this prefix can ever be part of
a live session.
Immediately after the routine returns, it writes long zero to `$40410` before
resuming the normal loop. This is a verified reset/gate relationship only:
Project Eon does not assign gameplay meaning to `$22d34` or synthesize either
state value at run time.

Both timer skips converge at `$405c6` (ADF `+0x9b5c6`), whose ten bytes hash
to `68ccbd8edf32800e43fe55c47356e162896b8500b01d2e9fd461191ba1760736` and
test byte `$1bf36` before branching to `$40638`. The clean original state word
at ADF `+0x76f36` is zero (SHA-256
`96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7`). The
zero branch's 60-byte response loop at `$40638` / ADF `+0x9b638` hashes to
`b47192ea229873ef1ae47f841d044393bfd3e7e1a7fc0ca92308a555c2eb84d0`.
It calls `$1f238`, treating its low-byte return from the locally recovered
but runtime-dependent helper as an explicit input; a
non-`$43` response returns to `$40574`. A `$43` response XORs `$1bf36` with
`$0101`, and the verified clean-state route emits literal `$0f00` writes to
`$dff180` before further helper responses. Project Eon records this as a
hash-locked machine-write trace only: it neither calls the helper nor writes
the custom chip, and it leaves the unrecovered nonzero-state route unmodeled.

The same `$4069a` routine has a bounded, verified two-call return phase. Its
first `-$1a4` setup supplies `$12e12`, `$1ffda`, and `$20056`, then stores the
third address in `$2008e`. On return it snapshots words `$1ffc8`, `$1ffce`,
and `$1ffd4`; while all three still compare equal, the original tight branch
loops at `$4071a`. The bytes do not identify a concurrent writer or permit
Project Eon to provide one. When a comparison differs, the second `-$1a4`
setup instead supplies `$12e12`, `$1ffda`, and `$1ffe6` and again stores its
third address in `$2008e`. The routine subsequently clears `$202c6`, invokes
`-$c0` with `$12e12`, `$1ed24`, and count 16, restores the saved `$202b8` word
from the stack, and returns at `$4077c`. The parser opcode-validates every
fact here; the addresses are preserved as raw machine-state boundaries rather
than named as a presumed menu, fade, or gameplay subsystem.

### Deuteros Amiga post-transition control loop

Immediately after the previous transition return at `$4077c`, original code
at `$4077e` clears word `$407e6`, then invokes `$3f7a8`, `$1f9a4`, `$1fe7a`,
`$3fbf8`, and `$1f238` in its original order while preserving that word on the
stack. Its feedback tail at `$407ba..$407e5` (ADF `+$9b7ba`, 44 bytes SHA-256
`b4212844a9f0fb4008caad00950e613b70581a5552cacabc253ea0966ed16df3`)
compares the helper's **low byte** against `$1b`, `$20`, `$2e`, and `$2c`.
`$1b` returns; `$20` and unmatched bytes loop without a local write; `$2e`
increments the low byte at `$407e6`; and `$2c` has the net low-byte effect
`-1`. Project Eon can evaluate that exact local feedback trace with explicitly
supplied helper response bytes, but neither calls the helper nor writes title
state. It does not assign names such as “selection”, “menu”, or “start game”
to the control word, helpers, or literal response values before the original
subroutines are independently recovered.

The title response helper is now recovered as far as its own original runtime
data boundary. `$1f230..$1f259` (ADF `+$7a230`, 42 bytes, SHA-256
`ed2794b7bb16f17ca9690b367c9465c75ff52838356bf6b46d9744cb16da1054`) first
loops on word `$1eed6` while it is zero. It then reads that word again; the
second zero branch reaches RTS `$1f258`. On the nonzero route, it reads one
byte from `$1eec0`, copies twenty subsequent bytes downward by one address
with `DBRA` initial value `$13`, decrements `$1eed6`, and returns. The direct
call sites include the known `$40638` and `$407b4` title response paths.
`DeuterosAmigaTitleResponseQueueProfile` hash-locks this exact wait/shift
shape. It does not supply the pending-word value, read or return a byte, model
concurrency, or make any writes to the original in-stage byte region.

The direct callers enter at `$1f238`, eight bytes into that helper, and skip
the initial spin loop. The hash-locked body `$1f238..$1f259` is 34 bytes with
SHA-256 `9c0ffcff9d88feedca2b8079b14f5a32fb51dac94bee60e1c477c746e7c6c4f0`.
Its zero-count branch returns at `$1f258` with low byte zero and no memory
write. With a nonzero count it returns the first byte from `$1eec0`, copies
bytes `$1eec1..$1eed4` down to `$1eec0..$1eed3` (20 bytes), decrements
`$1eed6`, then returns at `$1f258`. The direct callers `$40638`, `$40662`, and
`$407b4` all encode `JSR $1f238` in six bytes with SHA-256
`88e2b3531aa5cb582d1ed1a672f9a524c89cbdf572c7a7d77c8cc7f4e6db695d`; their
return addresses are `$4063e`, `$40668`, and `$407ba`, respectively.

For a nonempty, explicitly supplied original-memory snapshot,
`evaluate_deuteros_amiga_title_response_queue_once` now models the local half
of that path: it returns byte zero, copies original snapshot bytes 1 through
20 down to positions 0 through 19, and reports `pending - 1` as a new trace
value. It rejects zero pending count because the original then loops while an
unrecovered concurrent writer may change the word. The helper does not call a
callback, decide how a frame was produced, write title memory, or bind either
result to host presentation/input.

Static backtracking identifies a producer for that same byte region but also
the next hard input boundary. During title setup, `$1ef74` places callback
address `$1f056` in the original descriptor at `$1ef48 + $12`, then reaches
Exec vector `-$1ce(A6)`; neither registration result nor callback invocation
is available in the supplied ADF. The candidate callback itself is wholly
present at `$1f056..$1f14f` (ADF `+$7a056`, 250 bytes, SHA-256
`ff4b055b2d5128465c891debcad00ff4e53cbf661de47b9ee3d6278f33d5e5f8`). Its
local byte-one path reads caller-owned A0 offsets `$8` and `$6`, rejects a
repeat, values at or above `$50`, and a pending count at or above `$14`, then
copies one byte from table `$1ee20` to `$1eec0 + [$1eed6]` and increments
`$1eed6`. That connects the static callback path to the recovered response
queue, but does not prove an original callback invocation, device return, or
caller PC. The Eon-owned `input.device` compatibility path now maps physical
host keys and mouse events through the hash-locked callback profile and writes
only to generation-owned runtime memory. It applies an explicitly declared
host-key policy; it does not establish an original user-control mapping or
assign a gameplay meaning to the returned bytes. The separate Eon response-
queue service consumes bytes only when supplied explicit evidence for one of
the hash-bound callers `$40638`, `$40662`, or `$407b4`. SDL events do not
dispatch those calls automatically, and no title/game-state transition or
playability is implied.

`DeuterosAmigaTitleCallbackRegistrationProfile` now hash-locks both the
registration body (`$1ef74..$1f051`, ADF `+$79f74`, 222 bytes, SHA-256
`f571a8e5e48c29fe3d6f493e503e2a3a0b3328ac4cafb425808eff48804c4f27`) and
the callback. Direct instructions establish request `$1eefa + $1c = 9`,
`$1eefa + $28 = $1ef48`, descriptor `$1ef48 + $12 = $1f056`, and the call to
Exec base `$4`, vector `-$1ce`. The immediately following original instruction
at `$1f052` is `RTS`, so the local routine does not inspect a service result
before returning; this still does not identify the service ABI or establish
that it returns. The callback's producer route begins only for
the byte-one comparison at caller-owned `A0 + $4`; its direct bounds are word
`A0 + $6 < $50` and pending word `$1eed6 < $14`, after which it indexes
the exact 160-byte original interval `$1ee20..$1eebf` (SHA-256
`2f00ffdf05ab28379e97e91e98fa764e45769d7ea55363846543becf7552e265`) and
writes `$1eec0 + [$1eed6]`. The `$50` bound plus the original conditional
`+$50` adjustment proves this is the complete locally addressable source
interval; it does not prove the meaning of any byte. These are an ABI-shaped
data path,
not proof of the request type, callback event names, input device, or any
runtime value supplied by Exec.

The same hash-locked callback has two additional locally bounded routes. Before
its branch checks it mirrors caller byte `A0+$4` into `$1ef2e`. The byte-two
route first rejects nonzero `$1ee16`; with word `A0+$6 = $00ff`, it copies
words `A0+$a` and `A0+$c` to `$1ee10` and `$1ee12` then reaches unresolved
service `$20118`. Otherwise it masks `A0+$6` with `$007f`, accepts only `$68`
or `$69`, derives a two-bit value from word `A0+$8`, and stores it at `$1ffd4`.
The byte-one producer stores word `A0+$8` at `$1ee0e`; its low three bits select
whether the bounded source index from `A0+$6` addresses the first `$50` bytes
of `$1ee20..$1eebf` or the second `$50`. Project Eon records these exact
operands and bounds only. It neither supplies an A0 frame nor calls `$20118`,
Exec, or a device, and does not give the bytes, words, or destinations a
presumed control/input meaning.

For preservation experiments, the accepted byte-one producer arm is also
available as a deliberately detached, controlled trace. After validating the
same callback and table hashes, `evaluate_deuteros_amiga_title_callback_producer`
accepts only caller-supplied `A0+$6 < $50` and pending count `< $14`; it
records the original mirror to `$1ef2e`, word copy to `$1ee0e`, the table index
(`A0+$6`, plus `$50` when low three bits of `A0+$8` are nonzero), and the one
original byte that would be written at `$1eec0 + pending`. It returns the
incremented count as a trace value only. It does not invoke a callback, map
host input, write the queue, or make the accepted arm evidence of an original
input device or title-menu action.

The callback's independently bounded byte-two arm is exposed on the same
terms. `evaluate_deuteros_amiga_title_callback_second_event` takes an explicit
value for the original `$1ee16` gate plus caller-frame words; it returns before
the arm when that gate is nonzero. With word `A0+$6 = $00ff`, it reports only
the two local word copies to `$1ee10`/`$1ee12` and stops before service
`$20118`. Otherwise it masks that word to `$007f`; only `$68` or `$69` reach
the local two-bit carry trace from `A0+$8` and the intended `$1ffd4` store.
The evaluator does not invoke the service, register or invoke a callback, map
host events, or write title-stage state. These remain raw control/data-flow
facts, not a recovered input ABI or menu action.

Read-only `--inspect` diagnostics now report the callback registration, its
Exec-vector boundary, byte-one original-table/queue operands, and byte-two
gate/service operands. The report is intentionally static provenance; it does
not display a decoded event, evaluate either controlled trace, or imply that
the original callback registration or input path ran.

The third helper's concrete next boundary is also recovered. At `$1fe7a`, the
raw title image masks `D0` to `$0000ffff`, performs original unsigned divides
by `$0064` and `$000a` (with the two intervening original subroutine calls),
adds `$0030`, clears byte `$1fe54`, and then executes an absolute `JMP
$1fbe6`. Both `$1fe7a` and `$1fbe6` are range-checked against the same
title-stage load interval (`$13000` plus the profile's original length). This
proves the direct recovered route after the transition remains in title-stage
code; it is explicitly not evidence of a handoff to the separately loaded
main/game stage. Project Eon preserves the arithmetic, write, and destination
without inventing menu or gameplay labels.

The two word-displacement `BSR` instructions in that selector are separately
resolved from their extension-word bases: `$1fe84` (`+$0022`) and `$1fe92`
(`+$0014`) both target `$1fea8`, with return PCs `$1fe88` and `$1fe96`. The
complete 54-byte helper `$1fea8..$1fedd` maps to clean system ADF `+$7aea8`
and hashes to
`403b91aa579587ca205d941e39181972a27121d5c42389f58ca82f962178c3a0`. The
title-stage profile now verifies this whole body and its terminal RTS. The
bounded code reads `$1fe54`, selects raw immediate bytes `$30` or `$20` on
its zero-D0 paths, and on its nonzero-D0 path stores byte one to `$1fe54` and
adds `$30` to D0's low byte. It preserves that D0 value around its local BSR
to `$1fbe6`, restores it, swaps D0, and returns; one zero-D0 branch reaches
the swap/RTS without the BSR. These are local byte/register/control-flow
effects, not labels for an input, menu item, or gameplay action.

The v16 physical-input trace now confirms that this selector and its calls
actually ran after input ordinal 36/frame 11329. Caller-site samples at
`$1fe84/$1fe88` and `$1fe92/$1fe96` record D0 `$00310000` and `$00300000` at
the respective return PCs; the full trace identity and exact sequence range
are recorded in `DEUTEROS_AMIGA_TITLE_CAPTURE_STATUS.md`. The v3 bridge grammar
keeps call sites distinct from caller return locations. This trace confirms
only the local title-stage route; the `$1fbe6` dispatch data and transition to
the separately loaded main stage remain unresolved.

The selector destination is now also bounded. `$1fbe6` tests signed byte
`$1f98c`: zero enters `$1fc22` (which immediately tests `$1f98e`), while the
positive `BPL.W` target is `$1fc9c`: this is the sibling route's `tst.b
$1f98e`, immediately after the prior route's `RTS`; it does not target the
middle of an instruction or return directly. Its clear/set variants begin at
`$1fca6`/`$1fd7a`, use the same `$1f99c` pattern-table and `$1f974` destination
pointer cells, combine bytes across eight rows by four planes, and increment
`$1f974`. Clear uses literal `$28`/`$1f40` strides; set loads stride cells
`$1f994`/`$1f998`. This is a concrete original byte-combine/pointer effect,
not an inferred resource or UI label.
For zero, a clear `$1f98e` enters `$1fc2c`; a set value enters `$1fd0a`. Both
preserve registers and traverse eight rows by four planes using pattern-table
pointer cell `$1f99c` and destination-pointer cell `$1f974`. The clear route
combines source cells `$1f970` and `$1f96c`, uses literal row/plane advances
`$28`/`$1f40`, then advances `$1f974` by the long in `$1f9a0`. The set route
uses long stride cells `$1f994`/`$1f998`, source cell `$1f96c`, and increments
`$1f974`. These are raw byte-combine and pointer effects, not names for
resources or UI. The negative fall-through calls `$1fc24`. On that negative
path, the original preserves D0/D5, suppresses a service call if D0 is `$0020`,
otherwise supplies literal D0/D1 values `$0013`/`$000c` to `$3fbf8`, then runs
a `$00004e20` decrement loop before restoring registers and returning. These
are opcode-validated control-flow, call, and timing facts from the raw title
stage; Project Eon does not name the state bytes, service, or output, and does
not synthesize their unknown data.

The non-suppressed call's ABI boundary is now bounded too: it pushes A0 and A1
after saving D0/D5, calls `$3fbf8`, then pops A1/A0 before the delay. Both the
suppressed and service paths converge on `move.l (a7)+,D5`, `move.l
(a7)+,D0`, `RTS` at `$1fc20`. Thus this routine returns its incoming D0/D5;
the service's internal output and purpose remain intentionally unknown.

### Deuteros Amiga title-stage exits

The title entry's locally verified low-byte-five arm is also retained without
assigning it a gameplay meaning. At `$40438` (ADF `+$9b438`) its 16 bytes hash
to `c4f5b0fa571dc0c932e9bb3df9f48e4c4336840d49ae2368e69fffa8c05c87a7`.
Only when an explicitly supplied incoming word has low byte `$05` does it
record the low-byte store to `$3717e`, literal word `$0101` at `$38092`, and
branch to the pre-existing hard Exec boundary `$40450`. No controller value,
write to original media, or Exec vector call is performed.

The raw title-stage has three independently validated tails that leave its
loaded interval. They begin at `$37f56`, `$38038`, and `$38068`. Their prior
render/control work is intentionally not named, but each tail copies the
incoming controller pointer from `$206a0` to bootstrap cell `$12ff8`, writes
respectively long profile values `2`, `4`, or `3` to `$12ffc`, and performs
`JMP $12800`.

The first of those exits has one additional bounded local transfer before its
already verified profile-two tail. At `$37f56` (ADF `+$92f56`), the exact
40-byte prefix hashes to
`51b8d6875ea6d0c35557c358d4fe22e4cac6cff79ead9df604d213cab1adfe1c`.
Conditional on its two original calls to `$3880a` and `$204fa` returning, it
copies exactly `$9392` bytes from loaded title-stage address `$13006` to the
original runtime address `$66000`, then reaches the still-unexecuted BSR at
`$37f7a`. The source maps directly to ADF `+$6e006`, remains inside the same
title-stage interval through `$1c397`, and hashes to
`2951d0ae6dd01f84c1fb9b6cbb766c15378af1abb9a91fa5ded748d70b3e90eb`.
Project Eon exposes only a read-only copy trace and those genuine source bytes:
it does not call either helper or the BSR, write `$66000`, infer a title choice,
or create replacement data.

The BSR's return continuation is a separate explicit ABI boundary. Only when a
caller supplies that `$37f7a` returned does Project Eon inspect its following
28-byte tail at `$37f7e` (ADF `+$92f7e`), SHA-256
`bacc75771f84068878d031ad87b0708c08911e85b605436c29d8d4c1faa2884c`.
The original instructions name controller source `$206a0`, bootstrap cell
`$12ff8`, profile-two cell `$12ffc`, and `JMP $12800`. The evaluator exposes
only those instruction destinations and the literal profile: it does not read
or materialize the controller longword and does not execute the jump.

The BSR target itself is retained as static provenance, without treating its
calls as executable behavior. `$37f9a..$38031` (ADF `+$92f9a`, 152 bytes,
SHA-256 `b076611efd33354e311dc9f64b57454e31cddd69c0749a05034f0d828a5b36c1`)
loads literal D1/D7/D0 values `$12800`/`$2c00`/`$0600`, then calls `$208c0`.
It writes word `$000a` and long `$1ef48` at offsets `$1c`/`$28` from `$1eefa`,
and makes raw Exec-vector calls with A1 equal to `$1eefa`, `$1eefa`, `$1eed8`,
`$2063e`, and `$20676` at vectors `-$1ce`, `-$1c2`, `-$168`, `-$1c2`, and
`-$168`. A longword comparison `$20698` versus `$2069c` selects the unequal
path at `$38014`; all paths return at `$38030`. The parser records only these
instruction operands and branch addresses. It neither calls `$208c0` or Exec,
reads the compared state, assigns a purpose to any work area, nor asserts that
the BSR returns.

The analogous second exit is independently bounded after its four preceding
calls. Only when a caller explicitly reports returns from `$3880a`, `$204fa`,
`$37efa`, and `$37f9a` does Project Eon inspect the following 28 bytes at
`$38046` (ADF `+$93046`), SHA-256
`cf80103d5a580dc1e59f1090169c769a66a5d34c1112f14456e00713f1d078da`.
Those instructions name controller source `$206a0`, bootstrap cell `$12ff8`,
literal profile-four value at `$12ffc`, and `JMP $12800`. The evaluator does
not invoke any predecessor, read controller data, manufacture a return, or
execute the jump.

The third exit has its own 48-byte predecessor chain at `$38062..$38091`
(ADF `+$93062`, SHA-256
`e3b5d4b2448f33178f748a9a235c270c45e2c83e2b0ba9f4bd8e41ab3ee2fb80`). Its
four calls are `$3880a`, `$204fa`, `$37efa`, and `$37f9a`; their return is
again an explicit caller-provided boundary. Only then does the evaluator
inspect the distinct 28-byte tail `$38076..$38091` (ADF `+$93076`, SHA-256
`25c2f6bf241a863d0b16359553dfae9a82953dfbc25035db71634a0b369df217`). It
records the same raw controller source/destination operands, literal profile
three at `$12ffc`, and `JMP $12800`, without executing calls, reading the
controller longword, or taking the jump.

`$12800` resets the original stack/Exec state and jumps to bootstrap dispatcher
`$12a4e`. The original six-entry table at `$12a36` resolves profiles 3 and 4
directly to `$12b1c`; profile 2 selects `$12b44`, whose sole instruction is
`BRA.B $12b1c`. `$12b1c` is the already verified profile-zero loader: it
returns destination `$20000`, length `$4200`, and track `$4`, whose raw stage
entry is `$21734`. Therefore these three original title exits demonstrably
re-enter the raw main-stage load path. They are not yet interpreted as named
choices, game modes, or completed gameplay transitions. Project Eon records
only this opcode-validated profile and load-chain evidence; it performs no
media extraction, generated state, or guessed post-handoff simulation.

The full six-entry bootstrap table is also preserved: `$12b1c`, `$12b30`,
`$12b44`, `$12b1c`, `$12b1c`, `$12b46`. The recovered title exits do not
select entry five. Its first instruction is nevertheless independently
verified as `BSR.W $12932` at `$12b46`; no return value or continuation is
assumed, so this remains a hard bootstrap boundary rather than a fabricated
title or loading path.

The direct callee has one further independent, straight-line boundary before
its own unknown library call. `$12932` loads the controller pointer from
`$12822`, writes long `$00000001` at `+$24`, word `$0009` at `+$1c`, and byte
zero at `+$1e`, then loads `A6` from `$0004` and calls vector `-$1c8(A6)`.
Project Eon validates these raw writes and stops at that call; it neither names
the fields nor assumes the vector returns.

### Deuteros Amiga re-entered main stage

After any of those title exits, the original raw track is loaded again at
`$20000` and enters `$21734`. The first instructions save incoming A1 and D0
verbatim to longword `$20976` and word `$21704`, install stack `$22296`, then
request the literal memory ceiling `$7fff0`, then call raw addresses `$20068`
and `$2013a`.

The profile-two runtime now owns that first entry prefix. It accepts only a
typed D0 observation at exact entry `$21734`; A1 is not caller-supplied again,
but comes from the controller longword already admitted at `$206a0`, copied
through `$12ff8`, and retained by the same title session. Before committing,
the coordinator reconstructs all `$4200` resident bytes at `$20000` and
requires their SHA-256 to remain
`a82c0d6a12e156e0832d632a6c40dd58713a00b611dbcba7289aa16b0969a0a6`.
It then atomically writes A1 to `$20976` and D0.W to `$21704`; stack `$22296`
is retained as a register result rather than a memory write. The first Exec
call at `$2174a`, vector `-$96`, return `$2174e`, now requires an exact typed
return. Its D0 result is retained without meaning. The following original
instruction replaces it with literal `$0007fff0`, reloads the Exec base from
`$0004`, and calls `$21758`, vector `-$9c`, return `$2175c`. That second Exec
return and the following `$20068` and `$2013a` local returns are exact, ordered
typed boundaries. The `$2013a` observation supplies the longword read from
`$20128`; Eon clears `$2012c`, copies that value to `$20510` and `$20c20`, and
continues through exact typed returns from `$2177c->$22a5a` and two consecutive
`$22bea` hardware-service calls. The caller then writes `$7fff` to custom
registers `$dff040/$dff042`, `$c000` to `$dff09a`, and `$87ff` to `$dff096`.
Its two nested pointer chains rooted at `$12e00/$12f00` remain typed runtime
observations; their final pointers are copied to `$2197a/$2197e`. Execution
then follows the caller-connected `$217d8->$20994` edge. The exact 14-byte
prefix at ADF offset `0x6194` has SHA-256
`a5c916b3959fe074f18e12a12d0488a38b2c8b638079fb05d1ad3a0739848001`:
it clears A1, reloads the Exec base from longword `$0004`, and reaches the
external call at `$2099e`, vector `-$126`, whose return address is `$209a2`.
Eon exposes that call as a typed boundary and does not infer its return or
effects. Its exact typed return is now caller-connected to the next 44 bytes
(SHA-256 `2dd0b05e3fef1b0fdfb3ab2b9b1324e371f1335247b9424e212b8f50e5c2c5e7`).
Those instructions write longword `$20982` at `$2095e`, bytes `$7f`, `$04`,
and `$01` at `$2095d`, `$2095c`, and `$20963`, then preserve the observed D0
verbatim as a longword at `$20964`. The writes commit as one big-endian batch.
Execution stops at the next external call `$209ca`, vector `-$162`, return
`$209ce`. Its typed return then follows the exact 38-byte continuation at ADF
offset `0x61ce`, SHA-256
`f3c3c6520108823762e82c5ff8dae039b89b7961a23698df640eb88c74f34b76`.
The observed D0 is not interpreted and is overwritten by the original code.
The continuation atomically writes longword `$2091c` at `$20976` and
longword `$20954` at `$2092a`, loads A0/A1 with `$20982/$2091c`, clears D0
and D1, and stops at external call `$209f0`, vector `-$1bc`, return `$209f4`.
The call is the exact `OpenDevice` vector. Under the admitted system ADF
(`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`),
runtime `$20982` maps to ADF offset `$6182`, whose 17 bytes are the
NUL-terminated string `trackdisk.device` (SHA-256
`328c81f7b783dc49911b968c76e7cbd6766925678e06ba8c1ea0adc84498e76b`). The
typed return now carries the pre-call register image and is accepted only for
A0 `$20982`, A1 `$2091c`, D0 unit 0 and D1 flags 0. The title-stage state
machine enforces those exact call registers itself, while the runtime
coordinator additionally checks that the string and complete `$34`-byte
request span are owned in native memory. This identifies and validates the
requested device call, but does not emulate `OpenDevice`: its D0 result and
device-side effects remain externally observed. No memory batch is emitted
until that complete typed return is supplied. A nonzero D0 follows the exact terminal
branch at `$209fa` without writes. Zero follows the 30-byte local span,
SHA-256 `93b5af841a21c4972e899f8112960b10e7cf6d702e7bd7bf1e29351ceac66c8f`:
it atomically writes longword `$ffffffff` at `$2094c` and byte zero at
`$2093a`, returns through `$20a10->$217de`, loads D1 with `$20000`, and stops
before the stateful bit-set at `$217e4` against `$bfe001`. The 14-byte caller
prefix has SHA-256
`bddd50234d5142a95cb582e1829eb49a00a79ff2f3307f8af4de8f880994e3f9`.
The native integration test rejects a wrong call address or any mismatch in
A0, A1, D0 or D1 without changing the owned-memory checkpoint, then accepts
the exact observed register image and follows the observed zero-result path.
It rejects replay of the accepted observation. This validates the call
boundary; it is not an SDL input mapping or a live OpenDevice capture.
The next typed observation owns the prior byte read at CIA-A port A `$bfe001`
and the word read at `$21704`. The exact 26-byte span beginning at `$217e4`,
SHA-256 `cb9046ad20fffc0a52f43431949927b4d159ecc795fe5f62dbbd01accd0684c7`,
begins with `BSET #1,$bfe001; MOVE.W $21704,D0; BSR $21926`. Both the initial
main-stage path and recurring outer-input path execute the exact 14-byte
prefix in the bounded 68000 interpreter, seeded only with the observed CIA
byte and owned `$21704` word. They verify the changed port byte and D0 word and
stop before the BSR; `$21926` remains a distinct typed call boundary. On the
initial path, the caller plan also mirrors the admitted word to `$21704` and
`$21706` as one memory batch. The owned word must agree with resident runtime
memory; a mismatch, wrong address/bit, replay, or memory failure commits none
of the expected writes. The CIA operation is retained only as raw stateful
hardware evidence; no device, audio, timing, or gameplay meaning is assigned.
The normal initial native route now invokes the same bounded `$22a5a` reset
effects through the Eon-owned sound-descriptor helper after the ADF resource
transfer. It advances the session to `$21816->$21276` without constructing an
emulator-return observation. The separate observation API remains available
for externally captured evidence. The ordered typed `$217f8->$22a5a` return
admits the exact 30-byte span at
`$217fe`, SHA-256
`382932f57f5d3d181f93727198a6f5b7d6fff91522eed0438778a43e8ca417d5`.
It atomically clears words `$21720` and `$2171e`, writes word one at `$210f2`,
and reaches `$21816->$21276`. A bounded native-body candidate describes the
deterministic first `$9a` bytes of that callee, SHA-256
`f86946a0b1323b9f85c0ab5259395fa11962961c72ca17bc02ab230bc008dbed`.
It requires every source byte through `$32a24+$3b` and the longword at
`$12fec` to exist in owned native memory before committing anything. It
copies the raw count, rebases seven nullable longwords and the later required
and nullable pointer fields by `$32a24`, records the raw presence flag and low
byte, clears `$210f4/$210f6`, and commits the complete destination set as one
batch. M68000 long addition is represented by unsigned 32-bit wraparound.
The resulting pointers are retained as raw values and are not dereferenced.
The exact A0, derived A1, D0, and owned A6 values for the pending first
`-$c0(A6)` call at `$21310` (return `$21314`) remain in the owned plan. Eon
executes the `LoadRGB4` palette effect from the owned 16-word table and then
continues to the second call. Because the API returns void and system calls
do not preserve D0, Eon marks D0's high word unknown after this call; the
recovered path sets its low word to 16 and later overwrites D0 before using it.
The library
base comes from the admitted nonzero `OpenLibrary` result stored at `$12fec`.
The original `-$c0(A6)` call resolves to graphics.library `LoadRGB4` in the
Amiga OS LVO table ([autodoc](https://d0.se/autodocs/graphics.library/LoadRGB4)).
Its inputs are A0=ViewPort, A1=RGB4 word table, and the
low word of D0=count. On the second call the recovered A0 is `$12f12`, A1 is
reloaded from owned `$21266`, and D0 low word is `$0010`. LoadRGB4 returns
void; the caller preserves the first call's D0 high word while setting the
low word to 16, and consumes no result from the second call. This standard
LVO identification does not establish the in-memory ViewPort layout. The
caller relationship is now
explicit: `$217ec` reads the typed re-entry D0 low word preserved at `$21704`,
`$217f2` enters `$21926`, and its fall-through reaches `$21932`; there is no
intervening RTS. Only selector zero or one is accepted against the two bounded
`$21708` table entries. A typed `$2196e` retry-port observation must show raw
bit 10 set before return. The matching genuine ADF probe and body are then
copied atomically to `$2ad24` and `$32a24`; wrong selector, retry state, media
identity, or batch failure writes nothing. The test path explicitly supplies
selector zero through re-entry D0, rather than choosing a resource in the
host. The earlier nonzero OpenLibrary path is also now connected to its exact
`move.l D0,$12fec` at `$1ed96`: only the already typed `$1ed8c`, vector
`-$228`, return `$1ed90` result is written, as one big-endian atomic batch when
the proven local path advances. A zero return retains its original terminal
loop and never writes the cell. The later main-stage reload does not cover
`$12fec`, so this owned value survives alongside the transferred `$32a24`
payload and permits the `$21276` body to reach `$21310`. A previously observed
graphics-base value is not used as a substitute; ownership comes from the
actual caller return and store instruction.

The subsequent typed `$1eda6/$12ff4` display-base read now commits the
already recovered complete local display setup, rather than discarding its
plan: the two original base pointers, the palette descriptor word 20 at
`$12ec6`, its `$12ecc` pointer at `$12ec8`, all 20 original palette words at
`$12ecc`, the base+$7d00 pointer, local zero word, caller pointer copies, and
the 8000-longword clear of the observed display buffer. The observed source
cell is retained separately as read evidence. The existing hash-bound setup
and clear profiles supply every destination, palette value and loop length.
The complete transaction validates even 24-bit buffer bounds and agrees with
any already owned source bytes before committing memory and session state.
Invalid address, replay or batch failure leaves both unchanged. Tests compare
all 20 colors with the original title palette and verify all 32000 cleared
bytes. This establishes native buffer contents, not a displayed title frame
or a new graphics-library return.

At the opening-to-title handoff the coordinator now retains the `$1ed70` word
from the completed, hash-admitted `$13000` title-stage load in native runtime
memory. The later ADDQ therefore consumes owned mutable RAM; the ADF remains a
read-only load source and is not consulted as a substitute at execution time.

The preceding nonzero local route also applies the instruction-defined
`addq.w #1,$1ed70` against the already owned big-endian word, including
16-bit wraparound, in the same transaction as the `$12fec` library-base
store. A missing counter byte rejects the whole transaction; the runtime no
longer records this deterministic effect without executing it.

The two subsequent `-$c0(A6)` returns now have a strict ordered continuation:
`$21310->$21314`, then `$2132a->$2132e`. The 32 bytes at clean disk-1 ADF
offset `$6b14` (runtime `$21314..$21333`) hash to
`3c03bd624f997572d76c303a2e14e9f1838f8473d8efa30be4484e9ad61e047f`.
After the first return, Eon reloads A1 from owned `$21266` and A6 from owned
`$12fec`, sets A0 to `$12f12`, and changes only D0's low word to `$0010`.
Its high word comes from the typed return, not from a fabricated zero.
After the second LoadRGB4 call is executed natively from the owned palette,
execution enters the local `$2132e->$20888` call without asserting an opaque
library return. Its 44 bytes at ADF offset `$6088`
hash to `4b31f3ba22021d8fdd1bbf5909614083d96c973fcfa9d5dd5eccb4fb90898a18`.
The native prefix writes bytes `$02/$c4` at `$20872/$20873` and longwords
`$20880/$207ec` at `$20878/$2087c` as one atomic big-endian batch. A1 becomes
`$2086a` and the entire D0 becomes 5. Execution stops at the `$208b0` read of
ExecBase at address 4, before the `-$a8(A6)` call at `$208b4`. No library base
or service result is fabricated. Out-of-order, mismatched, and replayed returns
do not advance the observation session or repeat the stores. The observation
API still retains the first graphics return's D0 high word when present; the
native route instead marks it unknown and proceeds because it is not consumed.

The owned dependency-chain checkpoint now includes value copies of the loop
preparation and graphics-continuation plans. After preparation its stop is
`$21310`; after the first palette service it is `$2132a`; after local request
setup it is the actual pending read at `$208b0`, not the later `$208b4` call.
These newest reached states take precedence over older service-setup stops in
the existing developer-panel summary. Copy mutation cannot change runtime
ownership. Tests also check the retained D0 high word (`$12340010` for an
observed `$12345678`) and the exact owned A6 value.

The native Deuteros main-stage driver now executes the palette calls at
`$21310` and `$2132a` as void graphics.library `LoadRGB4` services. The first
uses A0 `$12e12`; the second uses A0 `$12f12`. Both require the exact `-$c0`
vector, A1 pointing to 16 initialized big-endian RGB4 words, and D0 low word
16. Each copies those 16 palette values into native renderer state and
recolors any owned pending/displayed frame, then
follows only the source-bound local stores through the owned ExecBase read at
`$208b0`. It records no fabricated library return registers. The first call's
D0 high word remains explicitly unknown because the API does not define it;
inspection of the caller shows it is not consumed before its low word is set
and D0 is overwritten. This native compatibility service reproduces the
recovered palette effect, not full Amiga copper-list
behavior; the ExecBase read remains an external boundary.

The `$208b0` ExecBase read and `$208b4/-$a8` return now have one typed
service observation. It requires the exact read address 4, even nonzero
24-bit base, call, vector, return `$208b8`, and increasing sequence. Existing
owned base bytes must agree. The observed base is committed atomically with
the session advance; it is not a guessed OS address. The six-byte call/RTS
span at ADF `$60b4` has SHA-256
`1bc5d4252f7ba616e4c3fc2f7da46952324958dffc5850067b577a29db3fef31`.
The mapped caller bytes prove D0=5 and A1=`$2086a`; the owned node at
`$2086a` has type `$02`, priority `$c4`, `is_Data=$20880`, and
`is_Code=$207ec` at offsets `$08/$09/$0e/$12`. The service boundary now
checks those owned node fields before accepting the return, so this path
represents a registered interrupt node instead of treating AddIntServer as a
no-op. The original caller overwrites D0 from `$2126a` at `$21334`, so its
AddIntServer return value is not consumed. Native registration and callback
cadence remain distinct from full Exec behavior; do not claim OS equivalence.
The following 14-byte caller span at ADF `$6b34` hashes to
`2b80d3a7163220dee854c81927ae70652eac4a0b9d39ac4582de7220ee9a23d4`.
It overwrites the service result D0 with the owned longword at `$2126a`.
Nonzero stops at `$2133c->$22330`; zero reaches local entry `$21342`.
The nonzero branch now has an admitted native continuation. Its complete
`$22330..$224a1` span maps to ADF `$7b30`, is 370 bytes, and has SHA-256
`d1e2913dafc4221717f31032d4856643feb83b65546a9536db3365f1c43562ea`.
A typed observation supplies only the byte read at `$bfe001`; native code
applies the original bit-one set, state/custom-register clears, maximum-word
scan, and exactly 15 `$22452` relocation records. Zero record pointers skip
all other record reads. Nonzero records preserve the old end-minus-start
delta, type two redirects the end to `$22a24`, and A1 advances by twice the
unsigned word at offset four. The scan retains signed `CMP.W/BGE` and low-word
DBRA behavior, including 65,536 iterations when `(count-1).w` starts at
`$ffff`. Finally the old longword at `$006c` is saved to `$224e6` and `$224cc`
is installed before returning to `$21342`. The interrupt body itself is not
executed or assigned semantics. Every access and write remains in cloned
owned memory until the full operation and state transition commit; invalid,
missing, stale, repeated, odd, or out-of-range input publishes nothing.

The main-stage loader contract proves disk `+$5800` is loaded at `$20000` for
`$4200` bytes. Using that exact mapping, `$224cc` corresponds to ADF `+$7ccc`.
The 30-byte prefix `$224cc..$224e9` is SHA-256
`67858c74d3f4e217fd0797f2415989c7a309d385479512ac7b57759a557b2663`.
Its decoded instruction shape saves D0-D7/A0-A6, tests bit 5 at custom
register `$dff01f`, branches from `$224d8` to the register restore at `$224e0`
when clear, and otherwise calls `$224ea`; both paths restore the saved
registers and jump to `$10000` at `$224e4`. The parser hash-binds this exact
prefix and verifies its source-to-runtime mapping. This is static structure
only: it does not establish that the vector is invoked, how often it runs, or
any audio, DMA, or game-state effect. The local wrapper at `$224ea` calls
`$22816`; its return-bounded `$22816..$229e7` span maps to ADF `+$8016`, is
`$1d2` bytes, and has SHA-256
`661854d6976ab520b0398e2545003d3fe59692fc0de54f0f810f379cf25ccaf8`. The
parser hash-binds that exact span and verifies the source-to-runtime mapping.
The exact linear decode shows four ordered word additions from `$229ea..$229f0`
into `$22a02..$22a08`, followed by raw word writes to `$dff0a6..$dff0d6`.
Four branches test and clear bits 0..3 at `$229e8`; each taken path reads a
pointer cell at `$229f2..$229fe`, writes the longword at pointer+8 and word at
pointer+12 to the corresponding `$dff0a0..$dff0d4` addresses, then clears the
pointer cell. A later pass rebuilds those flag bits and D3 bits from the four
pointer cells and writes D3 to `$dff096`. The tail reads `$2229a`, multiplies
it by each word at `$22a0a..$22a10`, shifts D0.W right by eight, and writes
that word to `$dff0a8..$dff0d8`; the span ends at RTS `$229e6`.
The native `evaluate_deuteros_amiga_installed_interrupt_worker` translates this
exact sequence over an explicit bounded memory scenario. It atomically returns
the resulting owned-memory copy and ordered custom-register write intents; it
does not apply device effects or run from the game loop. The coordinator also
offers an explicit diagnostic entry point that requires the active Deuteros
Amiga runtime generation, a short caller label, and at most 64 KiB of supplied
hypothetical memory. It reparses the worker from the active hash-verified ADF
and returns only the ordered write intents and worker identity; it neither
reads nor changes live runtime memory, devices, session, frame, input, or audio.
The label records the caller's scenario description, not evidence of an
observed interrupt. Scenario tests cover
the four pointer branches, zero/nonzero pointer cells, word wrap, the low-word
multiply/shift result, and rejection without publishing a partial result when
an accessed range is unaligned or outside supplied memory. These results are
instruction translation only: they do not establish custom-register device
effects, audio meaning, real invocation, caller cadence, or captured game state.
When `EON_REAL_DATA_DIR` is configured, the focused
`deuteros-amiga-interrupt-worker-real-media` CTest locates the known ADF hash in
the supplied ZIP archives without writing extracted members to disk, parses
the installed worker, and passes that identity through a one-channel scenario
with an explicit test record. Scenario memory is test input, not a recovered
state.

The active runtime now also exposes an observed-entry path for the installed
worker. It requires the current runtime generation, increasing nonzero trace
sequence, PC `$22816`, an aligned owned stack slot containing the nested-BSR
return `$000224ee`, an owned vector at `$6c` targeting `$224cc`, and exact
hash-bound resident bytes for the handler, call stub, and worker. The
translator reads through a sparse accessor over owned runtime bytes, rejects
missing pointer targets instead of padding them, and applies changed software
memory bytes atomically. The resulting custom-register values remain intents;
they do not write Paula registers or establish sound, real interrupt
invocation, or cadence. The entry API accepts supplied observations, so it is
not a recorder-backed invocation receipt.

On the zero-pointer branch the full `$21342..$2137f` record-construction
loop is native. Its 62 original bytes at ADF `$6b42` have SHA-256
`0f6c9cbfd143d0540aeb4caa006c61840bc342237d219e77f4b59d9d5f3029c0`.
The loop reads the owned word at `$21248`, iterates pointers from `$2124a`,
and advances destination records from `$210f8` by 24 bytes. Nonzero pointers
copy two longwords and one word, then store pointer+10 at destination+16;
null pointers leave their destination record unchanged. SUBQ.W/DBRA semantics
are retained: a zero count means 65536 iterations. Reads require aligned,
owned 24-bit memory; unknown high-address aliasing is not invented.
Writes execute in original instruction order against a private memory copy,
so overlapping sources see earlier stores. Each original store is tracked as
an internal batch, while publication of all memory and session changes is
atomic. Missing source bytes or an invalid access discard the entire attempt.
The genuine resource-zero test constructs four records with 16 stores and
checks their copied bytes and advanced pointers. Execution falls through to
`$21380`; it does not fabricate a return from `$21276`. The nonzero optional
branch reaches this same construction only after its `$22330` transaction
commits; the zero branch enters directly.

The first processing pass at `$21380..$21439` is now native as well. The
194-byte span through the following pending bit test (ADF `$6b80`) hashes to
`777b0e4dc59422f31892aabdb2ea934596a11ee31861be74eaa251c719751dee`.
It skips null continuation pointers, clears inactive/unrecognised record
pointers, decrements type-3 words, compares type-5 conditions, handles the
type-6 low-byte test/full-word decrement and position addition, and checks
the two type-20 flags. All reads require owned bytes and all writes remain
private until the complete pass succeeds. A path requiring `$214aa` rejects
without publishing earlier record updates; its command interpreter is not
silently treated as a completed call. The real four-record initialization
uses type 3 and decrements each countdown from 1 to 0 while preserving its
continuation pointer. The next boundary is the bit-5 read at `$2143a` from
`$dff01f`, before `$21442->$21698`. No timing, frame, audio, or input meaning
is assigned to that raw hardware read.

The first buffer switch now accepts an exact typed `$2143a/$dff01f` bit-5
read and the counter-selected buffer-pointer read. The 56-byte clear routine
at ADF `$6e98` hashes to
`e537c609f36408953a72013a90cb2f44b16769130dffce866ea15e189e8fcf9e`;
the following 96-byte record walk at ADF `$6c48` hashes to
`6cf485579953c408c31d2409669cc943431ecb878bae5dae7669f03159046f44`.
The owned `$21696` word increments with 16-bit wraparound. `$12ff4` is read
unconditionally; odd parity then selects `$12ff0` at `$216b0`, while even
parity retains `$12ff4` from `$216a4`. Existing pointer bytes must match the
observation. The selected address is stored at `$20128`, and 8000 longwords
are cleared with aligned 24-bit bounds. The native post-clear walk counts
active records with the original byte-width wrapping and admits selector
`$ff` without drawing. Other selectors require their real renderer paths and
reject the transaction rather than fabricating a draw. Both internal memory
batches and the session transition publish atomically. The supplied opening
resource takes the four-active/no-draw route and reaches `$216d0`, before its
view-selection and library call. This is not a displayed-frame or parity claim.

The typed `$2143a/$dff01f` sample is a hardware-register read used to admit the
buffer switch, not a RAM store. The runtime retains it only in the typed
observation/session transition; it does not create an initialized linear-memory
byte at `$dff01f`. The subsequent `$216f2` wait likewise uses its observed bit 5
to publish an already prepared frame without writing the custom-chip address
into RAM. Regression coverage asserts `$dff01f` remains unowned after both
accepted paths while the actual RAM pointer, counter, buffer clear, and frame
effects still commit. This corrects memory modeling only; no new runtime
observation or gameplay behavior is claimed.

The view-selection prefix is now locally executable from those owned values.
The 34 bytes at ADF `$6ed0` hash to
`7c319ba8ad1cc091e22888583653e0edb3657dd007626b4590ca3f000b550585`.
The counter at `$21696` selects A1 `$12e00` when even or `$12f00` when odd;
A6 is reloaded from the owned `$12fec` cell. No host-selected view or library
base is substituted. The admitted preceding no-draw path establishes a zero
D0 high word, so the counter word is retained exactly. This register-only
advance changes no memory and stops before the `-$de(A6)` call at `$216ee`,
return address `$216f2`. Its library effects and following hardware wait
remain separate from the native prefix.

The first view return and its hardware wait now have ordered typed admission.
The library return must be exactly `$216ee/-$de->$216f2` and precede the
sample sequence. The 12-byte wait/RTS span at ADF `$6ef2` has SHA-256
`3ee8aeaeb214bfb7cf210c7575043595d87340370ea8f85eda94eb51d53961a7`.
Each sample is the exact bit-5 read at `$216f2/$dff01f`. A clear bit retains
the wait and requires a fresh sample, without accepting another library
return; a set bit follows `$216fc`, the caller RTS at `$214a8`, and the
initial `$2181c->$21380` continuation; the following view call instead
returns to the outer caller at `$21822`. Samples commit their typed hardware
observation and session state atomically. They do not materialize the
custom-chip read as ordinary linear RAM. Replay and changed call metadata
commit nothing.
Tests cover two clear-bit samples followed by release. The next processing
pass now executes the owned `$214aa` command route described below. No synthetic wait result,
displayed frame, or graphics-library side effect is implied.

The owned command interpreter is gated by the complete `$214aa..$21695`
span (ADF `$6caa`, length `$1ec`, SHA-256
`2f007bcc643fd3ac70ddbf8f38fdb256c4a81253e11b28862cf596b235ab357a`).
It reads the transferred command bytes from owned runtime memory and applies
local selector, position, timer, mode, relative-call/return, alternate-resource,
input-gate and transition-request stores in original instruction order.
Dispatch uses `CMP.B`, preserving the full word stored by `MOVE.W`; word
arithmetic wraps while pointer arithmetic follows the original 32-bit operations.
Reads must remain aligned, owned and inside the 24-bit address boundary.
Local command returns revisit the same scheduler record at `$2138e` rather
than advancing to the next record. A shared 4096-command budget bounds both
command branches and zero-duration scheduler revisits; exhaustion rejects the
entire private pass. Store batch identifiers include the starting committed
batch count so later successful passes cannot collide with the first pass.

Palette operations retain an explicit resumable-position checkpoint at `$214ee`
before palette MOVEM. The native caller continuation preserves record address,
cursor, scheduler index, the original iteration count and remaining command
budget in local state rather than fabricating guest-stack observations.
It computes the palette address from owned `$21266` plus the signed word
result of `index << 5`, writes the index to `$210f6`, loads owned `$12fec`,
and stops before `$21514/-$c0` with A0 `$12e12` and D0 low word 16.
Ordered typed returns must match `$21514->$21518` and `$2152a->$2152e`.
The first restores the palette source, selects A0 `$12f12`, reloads the
owned library base and preserves the returned D0 high word when setting
the count to 16. The second restores the original record/cursor and resumes
`$214aa` using returned D0. No palette-library memory side effects or rendered
colour change are implied by a return packet.

Native scheduler resumption starts at the saved command cursor in the saved
record, not at record zero or its earlier stored program pointer. Budget and
iteration count survive the service boundary. The genuine path finishes the
second record's one-tick wait and gives records three/four their `$50` waits,
then decrements those to `$4f` before reaching `$2143a`. Tests verify call
order, replay rejection, register restoration and these exact timer values.
Frame-clear/count batch identifiers now include the admitted sequence, allowing
the following even-counter buffer at `$80000` to be cleared and selected
without colliding with the first frame's batch identifiers. The complete
second no-draw walk, even view at `$12e00`, and return to `$21822` are tested.
The outer input gate and opaque/masked sprite-bearing frames are now connected
as described below; saved-scanline paths are now implemented separately.

The native saved-scanline routines at `$21034..$210f1` (ADF `$6834`,
190 bytes, SHA-256
`892369e47ef3e15d3637798ac0f7e85208751c8a7d9ada8efb93bb9c0838c411`)
are hash-gated alongside the sprite dispatcher. Selectors with bits 15 and
14 set draw the low-byte bitmap index opaquely, then save full 40-byte rows
from all four planes into `$23028`. The header at `$23024` stores row count
and source Y; the record selector becomes `$ffff`. Bit 13 dispatches restore
before the other flags. Restore uses the record's current Y, not the saved
origin, and bottom-clips destination rows while retaining the original saved
row count for source plane stride. This saves the post-draw image, not a
pre-draw background. Empty, negative and out-of-frame geometry remains an
explicit boundary rather than reproducing an unbounded DBRA loop.
Tests exercise all 142 genuine resource bitmaps, full-width saved bytes,
selector mutation, and restores at Y=0, 10, 190 and 199. These are controlled
native test states, not capture evidence or proof of a displayed game frame.
The genuine first record at resource offset `$382` executes opcode `$13`,
setting `$2171e` to one, then executes sound arguments `(1,1)` and `(2,2)`
through the native descriptor routine below. It yields timer one, which the
same scheduler pass decrements to zero, then reaches the second record's
palette boundary with cursor `$32a6e`. The second record's real palette operand and
the third record's real selector/coordinate/wait commands are also tested
directly from the transferred bytes. These tests are source-data execution,
not emulator capture or proof of rendered/audio parity.

The sound staging routine `$22ab8..$22b89` (ADF `$82b8`, length `$d2`, SHA-256
`592bc54b35e0075154b66abcc615e3bab580626898d3801e2142cdf8bd658614`)
now executes as a native local function. It tests D0's low byte, selects
the real internal `$22aaa` descriptor for zero, or applies `MULU.W #14`
and signed `ADDA.W` to the owned `$22aa6` table pointer. Four `LSR.B`
steps select channels. Each selected channel ORs its bit into `$22a6c`
and copies three longs and one word into `$22a6e + channel*14`, adding
`$32a24` to the first long only. Reads and writes remain sequential even
under overlap, and all stores remain in the scheduler's private transaction.
Tests compare both initial channel descriptors against the real table bytes.
These are software staging records, not AUDx writes. The separate `$22bea`
consumer and hardware cadence must be connected before claiming audio output.

The random routine `$2016a..$20193` (ADF `$596a`, length `$2a`, SHA-256
`6abfc259f7293f1d5155b0f352c03dd6ccfb7dd2757d35ca91e33716bb27230d`)
also executes natively. It combines the owned seed at `$20168` and the
owned long counter at `$2079e`, masks the low-word index with `$3ffe`, reads
the original resource word at `$32a24 + index`, adds 14 with word wrapping,
and updates the seed. Full D0 arithmetic is retained; neither a host clock
nor a host PRNG supplies input. Opcodes `$0a` and `$11` use that result for
their original masked timer and byte-threshold/word-displacement branches.
The native call uses local preservation of the caller's resource/record
references, not fabricated guest-stack observations. Tests derive the expected
random timer and new seed from the genuine owned bytes.

The outer input route `$21822..$21897` (ADF `$7022`, length `$76`, SHA-256
`55047c31e4eb79f3c68741aa644f8686203f7f948be1475855e3d79df14c8a27`)
now executes native conditional logic from owned state. Two separate ordered
port observations are admitted only at the reached instructions: `$21822`
reads `$dff016` with immediate bit 10 (memory byte bit 2, mask `$04`), and
`$2185e` reads `$bfe001` bit 6. A clear sample sets its original byte latch
at `$21721` or `$21720`; a released sample does not clear a latched value.
The `$2171e` gate, high byte of `$210f4`, and low-word parity of `$21696`
select the original paths. Counter reads preserve D0's upper word.
The primary route can stop before `$21850->$218cc`, enter `$21892`, or
require the secondary observation. The secondary route either returns through
`$2181c` to the native scheduler or stops at `$21982`. Cleanup and transition
effects beyond those entry boundaries are not invented. The local transition
prefixes below now continue those entries without inventing hardware timing.

The SDL host now supplies the reached `$21822`, `$2185e`, and `$218be` port
reads from current physical input state. Left mouse, Space/Return, and gamepad
South hold the active-low CIAA fire pin (byte bit 6); right mouse controls the
active-low POTINP byte bit 2 tested by the game's bit-10 operation. Idle values
set those bits. Each sample is submitted only when the owned main-stage plan
stops at that exact read; other port boundaries remain external. This restores
the host-to-owned-input path but does not establish a complete playable game
or prove later screen transitions.

For a possible physical-input probe, the exact bytes at `$21866` are `66 08`
(`BNE.B $21870`) immediately after `$2185e`'s `BTST.B #6,$bfe001`. A trv2
Capstone 5.0.7 sweep of every even instruction start in the Disk 1 image
(archive SHA-256 `7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533`,
ADF SHA-256 `6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`)
main-stage span (`ADF +$5800`, runtime `$20000..$241ff`) found no decoded
direct branch/call target to `$21866` or absolute memory operand into the
probe instruction span `$21850..$21870`; the byte pair at that address matches
the branch encoding. This narrows, but does not eliminate, alternate entry:
indirect control flow, dynamically loaded code, or writes through computed
addresses are not ruled out by this scan. If a future recorder observes PC
`$21866`, it should also require `memory_opcode=0x6608`. Given the straight-line
`BTST` predecessor, SR.Z=1 means bit 6 was sampled clear and BNE is not taken;
SR.Z=0 means bit 6 was set and BNE is taken. The observation would identify
the tested port-bit value and branch condition only; it would not by itself
prove the source of that bit, a control meaning, or a visible gameplay change.

The v19 visible Fire-button capture at
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261006-vnc-v19-firehold01/`
passed receipt verification (receipt schema 29). It records two host-delivered
action-33 down/up pairs, at frames 888 and 1142, and 128 post-input samples at
each of `$2185e/$21866`. Every `$21866` record has memory opcode `$6608` and
pre-instruction SR `$0000`; since `$21866` immediately follows the hash-bound
`BTST` at `$2185e`, Z=0 records the taken branch to `$21870` for all sampled
iterations. The raw-PC stream contains 1,024 records, SHA-256
`050f99a2f5dbf82ec6d7aa096bbaa56b30cbcf1fc6752ee8d67f90fb74c12f2f`; 768
chronology links reach host-input ordinal 4. The VNC-visible display remained
on the animated logo, and no title-display or late-input sidecar was produced.
This adds branch-outcome evidence only; the PC sample does not expose the CIA
read value, the memory effects along `$21870..$21897`, or an accepted visible
transition. Both clicks were down/up events in one frame. Original archives
remained unchanged and all raw capture output stays external.

The v19 held-Fire language-selector capture at
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261006-vnc-v19-fire-drag-long01/`
passed receipt schema 29 verification. Its host receipt has 24 records; a
visible drag holds action 33 from ordinal 7/frame 1689 through ordinal
24/frame 1699. The late raw-PC sidecar records `$21866` at ordinal 9/frame
1690 with opcode `$6608` and SR `$0004`. Z=1 means the immediately preceding
hash-bound `BTST.B #6,$bfe001` sampled bit 6 clear, so `BNE.B $21870` was not
taken. The exact fallthrough instruction at `$21868` stores one to `$21720`;
the recorder does not directly observe that write. Later held-input samples
at ordinals 15 and 19 also have Z=1, while the ordinal-24 release-linked
sample has Z=0 and takes the branch. This joins sustained visible input to
the raw poll outcome while keeping the latch write a static deduction.

The same capture contains 1,914 raw-PC observations (SHA-256
`062ff0d21c3c65679c3026d1fc917f3212f698b9308ddf96450128c8892e0f45`) and 34
late-PC rows. They link `$218cc`, title setup `$40450/$4046c`, display setup
`$1ed80/$1eda6/$1edac`, and `$1fbe6` selector code to input ordinal 24. The
single joined late-selector row at `$1fbe6` records `$1f98c=$00`,
`$1f98e=$00`, and D0 low byte `$31` (ASCII `1`), without proving a language
choice. Its sidecar SHA-256 is
`698d1e4c979fb00572de895d0c9835bbb91cdcf2aa154989c40093185bfd303c`. The
bounded title-display sidecar records 2,048 register writes, SHA-256
`31c59f4a028b7aa762940b611b01455e085d8d2d0d7e967b1ba0ae2e3e4b2fe0`. The
language selector was visible during the run, but a subsequent `1` key attempt
is absent from the host receipt. Therefore English acceptance, a complete
frame, and gameplay remain unproven. The archives remained unchanged and all
raw evidence remains outside the repository.

The outer transition route now executes `$21982..$219a1` (ADF `$7182`,
32 bytes, SHA-256
`1bb5e5d88bc798b71c2be31317a318b306fe3f9a33d826a371c43146ec668e85`).
Its selector comparison is byte-sized: low bytes above two return to the
scheduler, values below two write word one to `$21704`, and low byte two
enters cleanup without changing the selector. The loaded word preserves
D0's upper word until the cleanup prefix replaces D0 with `$2126a`.

Both cleanup prefixes are gated independently: `$21892..$218a7` (ADF
`$7092`, 22 bytes, SHA-256
`ad500a8045f2fd575caca0cd20a759ebd75fa2ece38dec837b0a091008d6079a`)
and `$218cc..$218e1` (ADF `$70cc`, 22 bytes, SHA-256
`55ced0c423fcf313bbfae51804be04bd5cdd7c72464122d179e7e0abf2e54fc8`).
Nonzero `$2126a` enters the native `$2229c` fade below, preserving its
return address separately. Zero invokes native `$22a5a..$22a69` (ADF `$825a`,
16 bytes, SHA-256
`ec2f836b1613a0aaf24099396c38c467d04c937cafaaeb5d529494491700ecf9`):
clear byte `$22a30`, select all four channels and tail-call the existing
`$22ab8` descriptor staging routine with sound zero. This is a software
descriptor reset, not proof that hardware sound stopped. Execution then
stops before the asynchronous counter read at `$218a8` or `$218e2`.
The primary `$21850` BSR retains its enclosing `$21854` return separately
from inner call boundaries; branch-entered cleanup has no such return.
Tests cover byte-versus-word selector distinctions, D0 word preservation,
all four original reset descriptors, and both fade and counter boundaries.

The fade at `$2229c..$2232f` (ADF `$7a9c`, 148 bytes, SHA-256
`d1a162af50f92b60d03b1da4ab186a547e46d145b0599cfbbeff7fb5af324ac1`)
now initializes word `$2229a` to 256 and clears byte `$207ea`. Each ordered
raw `$222ac/$dff01f` bit-5 observation either remains waiting unchanged or
advances the 16 owned palette words at `$12ecc`. Each positive RGB4 component
decreases by one, following the original word/byte arithmetic. D0's upper
word survives the palette loop. The native plan calls graphics vector
`-$c0` at `$222fc` (return `$22300`, A0 `$12e12`) and then `$22312`
(return `$22316`, A0 `$12f12`), retaining A1 `$12ecc` and reading A6 from
owned `$12fec` for each call. Typed returns are ordered and fresh; only the
second return permits the private transaction to subtract eight from the
owned counter. Nonzero repeats the original raw-port wait; zero reaches
the first `$2231e->$21698` final buffer pass. Both final clears and the fade
return now execute natively as described below. No host timer or assumed vertical-blank cadence
substitutes for observations, and palette-service side effects remain an
external contract rather than a claim of displayed graphics.
Tests exhaust all 4,096 RGB4 words through 32 fade steps, retain colors on
clear port samples, and exercise both palette-return continuations, missing
counter rejection, incorrect return rejection and the final buffer boundary.
These controlled test states and return packets are not capture evidence.

The final fade calls at `$2231e` and `$22324` both invoke the already
hash-gated `$21698..$216cf` routine (ADF `$6e98`, 56 bytes, SHA-256
`e537c609f36408953a72013a90cb2f44b16769130dffce866ea15e189e8fcf9e`).
Each increments word `$21696`, unconditionally reads `$12ff4`, replaces
the selected buffer with `$12ff0` on odd counts, writes `$20128`, and clears
exactly 32,000 bytes using 8,000 longword stores. These calls do not execute
the distinct `$21448` sprite walk or `$216d0` view selection. Both calls run
in one private native-memory transaction; read-through writes preserve
sequential pointer/counter semantics and shared-buffer aliasing.
The published batch contains unique final byte values, not a bus-write trace.
Missing owned pointers or invalid geometry reject the transaction without publishing
either clear. Before cleanup, A0 is the second buffer's end and D0 is zero.
The `$2232a` return restores the exact fade caller and enters its
`$224a2` cleanup call: `$2189e` returns to `$218a2`, or `$218d8` returns
to `$218dc`. The enclosing `$21854` return remains separately retained.
Tests cover both parities, `$ffff` word wrapping, aliased buffers, the
unconditional even-pointer read, 16,004 ordered stores across both calls,
both return routes and rejection outside the reached fade boundary.

Cleanup `$224a2..$224cb` (ADF `$7ca2`, 42 bytes, SHA-256
`d4e9a1ee0065537a627cdd9ee8827f11d5fa28e0f860aacb21bbdc7e11784bd1`)
now executes in that same private transaction. It reads owned `$224e6`,
restores longword `$6c`, clears the four AUDxVOL words at `$dff0a8` through
`$dff0d8`, and writes command `$000f` to `$dff096`. These are raw write
values, not a DMACON readback value or proof of host audio acknowledgement.
The following `$22a5a` clears `$22a30` and stages sound zero on all four
channels. A0 becomes `$22aaa`, A1 `$22a98`, D1's low word zero, and D0
the final staged descriptor pointer; the buffer-end A0 is no longer current.
Missing owned vector/descriptor bytes reject the entire operation.

The subsequent waits are independently hash-gated: `$218a8..$218bd` (ADF
`$70a8`, 22 bytes, SHA-256
`7306f2b341dc8ff55c9462f50d18805388f7afb1fcdf57b94f8724355adaad65`)
and `$218e2..$218fd` (ADF `$70e2`, 28 bytes, SHA-256
`5be290bea6b600957b902a1ae117cfac9bde4031eb049a9fc2e84e8fc4a0f752`).
An ordered typed observation of longword `$2079e` supplies the initial D0
snapshot. Later observations at `$218ae` or `$218e8` load D1 and wait while
equal; any unequal 32-bit value, including wrapping to zero, continues to
`$208ba`. The second route writes the original D0 snapshot, not the changed
D1 sample, to `$12fe4` before call `$218f8` (return `$218fe`). The first
calls `$218b8` (return `$218be`) without that store. Each sample, optional
store and next boundary publish atomically, with stale sequence, wrong
instruction and wrong source rejected. No host timer supplies these values.
Tests cover vector/control writes and descriptor reset, both counter routes,
equal waits, wrapping values, source rejection and completed-route replay.
The `$208ba` service and following request/selector prefix now continue as
described below; resource loading and the special transitions remain next.

The caller-connected `$208ba..$208cf` service (ADF `$60ba`, 22 bytes,
SHA-256 `39462818fb46b6471a5da64f7418aa41afb7ab4ca5638bf6f51e633cd91de13d`)
uses request `$2086a`, constant D0=5 and ExecBase read at `$208c6/$0004`.
Its typed vector `-$ae` return must match call `$208ca`, return `$208ce`
and the already owned ExecBase. The restart caller then reaches the raw
bit-6 wait at `$218be/$bfe001`: clear repeats, set branches to `$217f6`.
That 14-byte tail at ADF `$70be` has SHA-256
`d5c8e3beb0a3a7c46521529e2ea9e893475b8e8f1a4dc14cdba972671327d56e`.
No host key/button meaning is assigned to the sample.

The released-input branch now executes `$217f6..$2181b` (ADF `$6ff6`,
38 bytes, SHA-256
`69391ead2846fc91a8f586be0b31ec56ad003bf55bb8b121880c6d32362deadc`)
natively: sound-zero descriptor staging, clear words `$21720` and `$2171e`,
set word `$210f2` to one, then enter `$21816->$21276` with return `$2181c`.
It does not reload media or clear the frame counter. On that reached edge,
the session discards only the prior loop's prepare/graphics/request/command
continuations and resets the initial-view caller selection. Historical
bootstrap receipts, media ownership and the global observation sequence
remain intact. A fresh `$21276` preparation exposes the fresh `$21310`
palette boundary rather than the previous loop's caller. Prepare, request,
ExecBase and record-copy effect batches now use fresh generation/sequence
identifiers; replay rejection still applies within each admitted batch.
Controlled restart tests verify that held samples preserve flags and that
released samples clear both full words, reset all four descriptors, set the
active count and retain the frame counter. Repeated full end-to-end restart
presentation still requires its caller-connected external service returns;
these unit states are not capture evidence.

The transition caller instead reaches `$218fe->$20a74`. The latter's
28-byte body at ADF `$6274` has SHA-256
`db700cbcff6287cd6b7cdf212734082006b4efb099a35620c4f6fd83a10b5447`.
Native code reads the owned request pointer at `$20976`, writes word 5 at
offset 28 and byte zero at offset 30, then validates the ExecBase read at
`$20a86/$0004` and typed vector `-$1c8` return at `$20a8a->$20a8e`.
These are caller request writes, not invented operating-system effects.
The post-return `$21904` selector word increments with word wrapping while
preserving D0's upper word. Two reaches `$21a4c`, three reaches `$219f8`,
other values below five reach `$21926`, and values at least five execute
MOVEQ zero (clearing all D0 bits) before `$21926`. The 40-byte caller at
ADF `$70fe` has SHA-256
`3c7021b0eaad2abf2832f6ec87569933b1ac93d97a07e584179fc148f707a9fd`.
The later selector store and resource loader are not silently executed.
The proven resource-zero/resource-one route now explicitly executes the
selector stores and read-only media transfer described below; other entries
remain separate preservation boundaries.
Tests connect both counter exits to these services, reject incorrect bases
and vectors, exercise both raw wait outcomes and cover selectors 0 through
4, `$fffe` and `$ffff`. Typed service packets are controlled tests, not
capture evidence. All request writes and accepted continuations publish
atomically; missing owned bytes and stale/wrong observations leave the
committed session unchanged.

Recurring resource loading now admits the reached `$21926..$21979` path
(ADF `$7126`, 84 bytes, SHA-256
`4a0160ddf682249e0e9528cf64b55d932aedb923830a1df5a2b950abdea0729b`).
The selected low word must match the observed resource index and the owned
`$21708 + index*4` table entry must equal the supplied ADF transfer offset.
For the two proven entries, native state writes `$21704/$21706`, receives
the four-byte probe at `$2ad24` and the complete original payload at
`$32a24`, and records the released bit-10 retry sample at `$2196e/$dff016`.
Each transfer has a fresh sequence-qualified batch ID. Original archives
remain read-only and in place; no extraction or installation is performed.
The retained primary BSR return `$21854` enters the native sound/flag restart
and fresh `$21276` preparation within the same private transaction. A
branch-entered route without that known return stops at `$21978`; no return
address is invented. Bootstrap receipts are not overwritten by recurring
loads. Tests connect selector outcomes to resource admission, checking both
known and unknown returns, mismatched selection, held retry samples and
unproven resource indices. Existing genuine-media tests validate both
resource payloads. Complete recurring presentation still requires fresh
external service returns after the new loop preparation.

The special state-two transition `$21a4c..$21aab` (ADF `$724c`, 96 bytes,
SHA-256 `b4131d411ffccdfb4e1885f51d9103a58b6f51da2cfa747c73d316fe9ca83b8d`)
now writes longword one at `$219f4` and conditionally invokes the separate
`$21aac..$21ac5` buffer clear (ADF `$72ac`, 26 bytes, SHA-256
`9385027511cf7607d75a92799940c7f72815d7077cfb1031e03024e752631636`).
Nonzero owned word `$21706` clears exactly 32,000 bytes through `$12ff4`;
zero skips it. Unlike `$21698`, this routine does not increment `$21696`
or write `$20128`. It leaves A0 at the buffer end when called.
The source establishes D1=`$12800`, D7=`$2c00`, D0=`$600` before the first
service, and pushes D1 at `$21a74`. Ordered typed Exec returns must match
`$21a80/-$1c2->$21a84` and `$21a8e/-$168->$21a92`, with their distinct
ExecBase reads at `$21a7c` and `$21a8a`. The second caller uses A1=`$20954`.
After the second return, owned `$20976` is copied to `$12ff8` and owned
`$219f4` to `$12ffc`. The final RTS consumes the pushed `$12800`, so the
native boundary is that handoff address, not the enclosing outer return.
No service side effect or execution of the handed-off program is invented.
Read-through private writes preserve aliasing; admission publishes unique
final bytes rather than pretending to provide a bus trace. Tests cover both
clear branches, both service continuations, incorrect vector rejection,
metadata copies, unchanged display selection/counter and the handoff target.

Re-entry at `$12800` now continues through five separately ordered typed
Exec returns. The fixed stack initialization target `$12dca` is retained
as native metadata, not presented as a captured CPU stack. Calls
`$1280a/-$96->$1280e` and `$12818/-$9c->$1281c` require the matching
owned ExecBase; the second caller's D0 is the literal `$7ff00`. The
dispatcher copies the low word of owned `$12ffc` to `$12a34`, retaining
the complete long in D0, and copies `$12ff8` to `$12822` before entering
`$128b4`. Three further returns at `$128be/-$126`, `$128ea/-$162` and
`$12910/-$1bc` execute the original local structure writes in order. The
first raw result is stored at `$1286e`; the second local prefix selects
`$12826/$1285e` and clears D0/D1. Nonzero final D0 reaches the original
`$1291a` spin boundary. Zero writes the request sentinel and flag, then
compares only the low word of `$12ff4` with `$ab00`: equal reaches
`$12a7e->$12932`, otherwise `$12a76->$13000`. No successful OS side effect
is inferred from a zero return alone.
Additional source gates are: ADF `$2c00`, 34 bytes, SHA-256
`738a37158f9c902fe59296a26e7b10c37f6c1a5d32fc31fb4993b0dac83945a4`;
ADF `$2e4e`, 28 bytes,
`0d987c03f02053576c609c61d047314734a51df9177ca4839d63d358197afeef`;
ADF `$2cb4`, 14 bytes,
`a5c916b3959fe074f18e12a12d0488a38b2c8b638079fb05d1ad3a0739848001`;
ADF `$2cc2`, 112 bytes,
`406f40d565e692115dda63337cc69f092c761e6e99c89277c3ec358aa0686530`;
and ADF `$2e6a`, 20 bytes,
`bedb8bc8fe1f8e906c074b54fa78bcf9fb5ecfba6a8708099258ea392f30e2b5`.
Tests cover profiles 0–5 and a long with nonzero upper bits, raw result
storage, both final result branches and the low-word comparison. These
are controlled native tests, not new emulator capture evidence.

Sample bytes, latch writes, trace sequence and next boundary publish atomically.
Wrong bit/address/order or replay leaves committed state unchanged. The test
fixture's two clear samples with the genuine enabled gate re-enter the native
scheduler: record zero selects sprite 1 at `(8,183)`, records zero/one finish
their one-tick waits, and records two/three reach timers `$4e`. The following
buffer attempt now executes the opaque sprite path described below.
Separate condition tests vary
only private runtime flags/counter to cover latched release, even/odd paths,
the transition request and D0 high-word retention. They are not captures and
do not establish a mapping from host buttons or keys to those port bits.

The native opaque bitmap path is gated by `$20c8c..$20ca9` (ADF `$648c`,
30 bytes, SHA-256
`788a4592d40da7cbacb0f4beb68af5ef811d42fbad23ac90dacaa2467ca6d695`)
and `$20d8e..$20fb1` (ADF `$658e`, 548 bytes, SHA-256
`01ea72727e1bcbbf64021ac52ad184c31c6841e9cb70e59181348f6a0e9884b8`).
It reads the owned `$2126e/$21272` table/data pointers, applies the original
word-shift/signed table displacement, and writes the four planes selected by
owned `$20128`. The next indexed offset supplies a preservation bound rather
than being represented as an original executed read. Unsupported flags,
negative/off-screen coordinates, invalid dimensions, zero runs and truncated
records reject the entire private frame instead of inventing clipping or data.

The decoder writes the original `$20c10/$20c12` dimension words and the
`$20c14/$20c16` sequential-plane work cells where applicable. It supports
literal words, repeated bytes, reversed-byte word pairs and extended pair
runs. Both interleaved-plane and sequential-plane output follow the native
loop's termination and lower-edge height adjustment. A read-through byte
overlay preserves the order of source reads and writes, including repeated
destinations. Its final unique bytes publish atomically with the buffer clear,
counter and active-record count; the consolidated delta is not a bus trace.

For the first genuine sprite, the compressed record is ADF `$2e6f2`, 298
bytes, SHA-256
`f7d59685a8baf42b3c89af586d3d07b4312d11801963f72f2fa9f741c758cf5f`.
It produces a 48-by-17 image at pixel `(128,183)` from the record's word
coordinate `(8,183)`. The complete 32,000-byte planar buffer has SHA-256
`f80cb36153a70203f4d42d6abb286f0f83038f4b6f7ed83e489915b2f03e91f1`.
Tests compare all 142 real bitmaps against the independent asset decoder at
an unclipped origin, and test partial lower-edge clipping of the first sprite.
The next genuine pass moves that sprite to y=181 and now renders the masked
second sprite through the route below. Saved scanlines and alternate resources
remain explicit boundaries. Owned bitplane bytes are not yet proof of a displayed frame,
palette-library effects, or end-to-end gameplay parity.

The masked route extends the dispatch gate to `$20c8c..$20cc5` (ADF `$648c`,
58 bytes, SHA-256
`8ff4fab0b4a3e04504ee99a0deece00dc0c903f89ceec4dfe95f94a1916b7f62`).
Its cache/position prefix `$20cc6..$20d8d` (ADF `$64c6`, 200 bytes) has SHA-256
`ed3de6026c302373de3a7841d87a30ad71611859bafdc4d78fcce24e0ec09eaf`;
the merge routine `$20fb2..$21033` (ADF `$67b2`, 130 bytes) has SHA-256
`96e344839df3e0fc7b2106541b7fea45de269e0c14e5d592a4ad3debbfe7448f`.
The native implementation retains the full selector cache key at `$20c8a`,
decodes its low-byte bitmap index into the original `$2ad24` scratch buffer
using the owned origin words at `$20c70/$20c72`, and caches the dimension long
at `$20c18`. A cache hit restores that long to `$20c10` because intervening
opaque draws overwrite the shared dimension cells.

For each word group, coverage is the OR of the four source plane words.
Each destination plane becomes `(destination | coverage) & (source | ~coverage)`
with 16-bit masking. Source rereads and plane stores remain sequential in the
private overlay. Top/bottom clipping follows the original signed-y path;
fully-above negative-height results return without drawing, while the original
zero-height loop case is an explicit unsupported boundary rather than an
invented no-op. The actual fourth buffer, including the clipped masked image
at `(112,199)`, has SHA-256
`4fb915381f0db119da828286b42ed06dadf29486310df04cae2b249e40849f23`.
Tests cover all 142 original bitmaps over a nonzero background, cache reuse
after an opaque draw, top/bottom clipping and the zero-height boundary.
These are native buffer tests, not captured displayed frames or proof of
graphics-library side effects. Saved-scanline/alternate-resource paths and
the complete presentation bridge remain to be connected.
Wrong call order/address, replay, revoked ownership, or batch failure cannot
partially advance the owned session. No memory batch is emitted for the
register-only entry prefix or the nonzero terminal branch. A wrong entry,
missing/replaced resident stage, replay, or revoked owner produces no partial
write. All observed results and service effects remain deliberately uninterpreted.

The main-stage parser opcode-validates that straight-line path and the first
recurring loop at `$217f6`. The loop calls `$22a5a`, clears words `$21720` and
`$2171e`, sets `$210f2` to one, calls `$21276` then `$21380`, and probes bit
10 at `$dff016` plus bit 6 at `$bfe001`. These are deliberately raw addresses, values, and bit tests:
their gameplay/UI semantics are not claimed. The parser reads only the
already supplied ADF in memory, rejects mismatching bytes, and neither
unpacks nor writes game data.

The next input-originated branch is also verified at `$21982`: it reads word
`$21704`, compares it unsigned with two, and writes one back to `$21704` when
the value is below two. Both the less-than and equal-to-two paths enter
`$218cc`; values greater than two instead branch to `$2181c`, the scheduler
call already present in the loop. This is retained solely as an opcode-level
clamp and branch map. `$21704`, `$218cc`, and `$2181c` are not assigned guessed
mode, screen, or gameplay meanings.

The greater-than-two route is now bounded further without executing guessed
main-game logic. It branches to `$2181c`, whose first instruction calls the
original scheduler at `$21380`. That routine starts at state base `$210f8`,
loads its channel count from `$21248`, and advances 24 bytes per slot. It
tests the active program longword at `+16` and a selector word at `+6`; the
raw comparisons accept selectors `$03`, `$05`, `$06`, and `$14`. The original
uses the word at `+8` in these paths before resuming its opcode dispatcher.
After the channel walk, it probes bit 5 at `$dff01f` and conditionally calls
`$21698`. These are opcode-validated scheduling and timing/service facts only:
they do not name the channel fields, emulate a hardware interrupt, or invent
any gameplay state. The bounded native VM already uses this original 24-byte
layout for its verified opening commands; parsing this continuation keeps the
post-input route anchored to the same supplied ADF bytes.

The full immediate control-flow consequences are now opcode-validated as well.
Both paths at or below two reach `$218cc`, whose shared tail reads `$21704`,
increments the register value, but does not write that increment back. Result
two branches to `$21a4c`; it writes longword one to `$219f4`, then the common
return tail copies incoming controller `$20976` to `$12ff8` and `$219f4` to
`$12ffc` before `RTS`. Thus an initial value below two clamps to one, produces
result two, and requests bootstrap profile one without asserting a menu or
gameplay interpretation. An initial value equal to two instead produces result
three and branches to `$219f8`. That path writes five to the same `$219f4`
cell, calls `$20b42`, and compares D0 with literal `$4452f018`: equality jumps
to the shared `$21a56` return tail, while non-equality continues its original
polling loop. Values above two bypass `$218cc` entirely and resume `$2181c`
(the scheduler path), leaving this post-service state unchanged. Project Eon
reports these original branch facts only; it does not synthesize a main screen,
interpret the sentinel, or mutate supplied media.

The held-Fire path into `$2185e` now continues through the hash-bound native
instruction span at ADF offset `$705e`, runtime `$2185e..$21892` (end
exclusive), SHA-256
`82eaf3c25827471bcc4005c155722c63bd6913af294677ab592162b13904fd86`.
The executor preserves branch instruction addresses and the status register
at each decision. It reads `$2171e` only when `$21870` reaches its test,
`$21720` only when the latch test at `$21878` is reached and no earlier store
supplied that byte, and `$21696` only on the counter path at `$21882`. It
supports only the verified continuation to `$2181c` or `$21982`; other
instructions, missing reached memory, and altered source bytes remain explicit
unsupported cases. The byte-level path and raw memory addresses do not establish
controller meanings, gameplay effects, or runtime reachability beyond the
observed held-Fire entry.

The complete native `$219f8` transition is now separately hash-gated and its
bounded local execution is implemented. The 84-byte caller span at ADF
`$71f8` has SHA-256
`6abeabdf2cdef119f5497a0ea8825ff303cf2e973b6884802b8d2113113b047f`;
the 52-byte `$20b42` probe service at ADF `$6342` has SHA-256
`27d12e97f218e7dc0823d8c7fb5ffb49626729e51d8ba1eb6b1feedad32486bc`.
The native helper stages the selected original disk's complete 1,024-byte
boot block in owned memory at `[$2097a]`, stores its big-endian longword at
offset `$3fc` into `$2097e`, and compares it with `$4452f018`. A match reaches
the shared `$21a56` profile-five tail. A mismatch unconditionally executes the
already recovered 32,000-byte clear, prepares the exact `-$c0` palette call,
and, only after that typed return, renders the original command stream at
`$219a2` through the native `$20580` renderer. That 80-byte stream has SHA-256
`31d7d5d5e78bc9da63a9e7b4e19d5f0fbc382e6f18da1f41073750c65bf2d9e7`.
The resulting state waits on bit 6 of `$bfe001`; a held sample remains at
`$21a40`, while a pressed sample retries at `$21a02`. Tests use both genuine
system and data disks, proving the expected markers `$4452f018` and
`$8b632804` without altering either source. The production coordinator now
owns this transition as an atomic native transaction. The launcher, runtime
host, and native-session facades require an explicit `dos` (system disk) or
`deuteros_data` selection; `unknown` and every wrong-order callback fail
without publishing memory or session state. The coordinator reads the selected
ADF boot block directly in place, journals all native-memory effects in a
private copy, retains only the typed transition plan across palette/input
callbacks, and clears that plan on retry or runtime reset. Source revocation
rejects all three public operations. This is not a trackdisk emulation
contract: the helper never treats a media read as an observed operating-system
return, retains no media bytes, and never modifies the selected disk.

The re-entered stage's raw resource loader at `$21932` is independently
validated. It shifts its incoming D0 index by two, reads the selected longword
from `$21708`, and uses that as a physical ADF offset. It clears `$2ad24`,
transfers exactly four bytes from that offset there, restores the original
offset, and uses the resulting big-endian longword as a second transfer length
to `$32a24` from that same offset. The shared transfer routine chunks requests
at `$1600`; after the transfer it tests bit 10 at `$dff016` and retries from
`$2196e` while clear. This is a verified original resource-to-memory effect,
not a claim about the resource's format, any destination cell's role, or a
request to unpack/copy media. Project Eon exposes the fixed data-flow facts,
and has a read-only model for a successful nonzero pass: it retains the exact
source table index, source ADF offset, probe/payload destinations, length word,
and a bounded non-owning view of the original bytes (including that length
word). Its source ADF must outlive the transfer. It rejects a length outside
the physical ADF and returns no payload for the original zero retry condition.
It never writes, extracts, unpacks, or duplicates game data.

`inspect_deuteros_amiga_main_resource_catalog` reports the two
caller-proved, complete source spans with SHA-256 while retaining no source
bytes. It rejects index two or above, because `$21932` alone proves no maximum
selector and adjacent raw longwords are not a preservation-safe catalogue.

The first direct consumer of that transferred memory is now bounded too.
Routine `$2016a` saves A4, loads it with the exact transfer destination
`$32a24`, combines the word at `$20168` with the longword at `$2079e`, masks
the low word with `$3ffe`, reads one big-endian word at that A4-relative
offset, adds `$000e`, adds the result back to `$20168`, restores A4, and
returns. The main-stage command dispatcher reaches this routine from two
separate validated compare/call arms: command words `$000a` at `$2159c` and
`$0011` at `$2163a`. This proves a resource-to-control data path after the
loader without naming the resource, treating it as an extracted file, or
assigning gameplay semantics to the state cells.

The consumer's layout and index behavior are now directly observable too. It
is not a separate table after the loader's four-byte probe: the second transfer
begins at the same ADF offset, so `$32a24+0` remains the resource's big-endian
length longword. `$2016a` forms `(seed + low_word(counter)) & $3ffe`; this is
an even byte offset in the first 16 KiB of the exact raw transfer, from which
it reads one big-endian word. It adds `$000e` modulo 16 bits and adds that
result to the seed. For genuine bundle 0 with zero seed/counter, the observed
word at `$0000` is `$0002`, the intermediate result is `$0010`, and the
resulting seed is `$0010`; with that seed and counter `$00000004`, it reads
`$0a78` at `$0014` and produces `$0a96`. Bundle 1 has the same first observed
`$0002` word. Project Eon exposes this only in verification output and an
in-memory model that rejects malformed length, destination, or range facts.
It neither labels these values nor changes source media or save state.

The next consumer is the already opcode-validated channel interpreter at
`$214aa`, not a resource decoder or renderer. Its `$000a` arm calls `$2016a`,
ANDs the returned word with the following original stream word, stores the
masked result as state `+8`, writes selector `$0003` at state `+6`, and
returns to the scheduler. Its `$0011` arm calls the same routine, masks the
result to four bits, reduces it by the first following stream word when that
value is not smaller, multiplies by the second following stream word, and
adds the product to the current command-stream address. Thus the proven
effects are a timed control yield and a bounded original command-stream
choice. Neither arm uses the word-plus-14 value as a file/resource selector,
bitmap index, palette index, or a rendering address. The live opening now
uses the completed `$21932` transfer held in memory as its `$2016a` source;
it verifies the transfer's leading length and destination through the same
strict sampler before every word read. This replaces no game data, unpacks
nothing, and preserves the previous raw-ADF reader solely for independent
parser tests.

The first renderer use of the input path's `$0f` result is bounded at
`$21448`. The render pass walks the same 24-byte channel states, ignores
selector `$ff`, then compares selector `$fe` before its ordinary bitmap route.
For `$fe` it loads A4 from state offset `+$0c`—the exact `$32a24+$0b38`
pointer installed by `$21610` for the first accepted opening input—and calls
`$20580`; non-`$fe` live selectors call the indexed-bitmap compositor at
`$20c8c`. `$20580` is a real byte-stream interpreter, but it writes through
global original video pointers (`$20510`, `$20508`, `$2050c` and related
state) rather than the channel's X/Y fields. Project Eon records and tests
this exact A4/call boundary, then deliberately leaves the `$fe` pixel effect
unrendered until the setup and all stream control classes are fully recovered.
It does not reinterpret those bytes as an indexed sprite, create a synthetic
frame, or write/unpack media.

The renderer-only evidence now includes the local main-stage video link at
`$21768` / ADF `+0x6f68`: its 20 bytes hash to
`66c68dea1896b857f9cda825ef5511b34254ceed8db8a1b1481c3e3477514194` and
copy `$20128` to `$20510` and `$20c20`. It follows external initialization
calls, whose ABI is still not emulated; the subsequent local copy is recorded
only as raw provenance. The original `$2069c` position helper is also locked
as 48 bytes at ADF `+0x5e9c`, SHA-256
`b167cbda0c4e419b50e8dea16172b80a3db31e52385fe606efd146a54ce4d772`.
It bounds the `$20128`-relative `$20510` calculation used by the observed
`$20580` stream without materializing the unknown runtime value of `$20128`.
For the verified selectors one/zero, the exact original masks at `$20490` and
`$20488` are required. Altering the raw video-link bytes fails closed before
any host-frame pixel is written. The accepted `$20580` glyph writes update the
same persistent four-plane compositor surface as the other original Amiga
channels; a later channel pass retains those pixels. This is restricted to the
one hash-locked stream and does not infer the unresolved external init ABI.

The same first accepted input channel has a bounded post-renderer tail in the
real bundle: immediately after `$0f,$00000b38` are `$05,$0008,$0044,$00`.
The scheduler's selector-five arm at `$213be` resumes only if the low word of
`$22a20 - 1` equals state word `+8` (`$0008`) and state word `+10` (`$0044`)
is strictly below `$22a16`. It then dispatches `$00`: `$214ae` clears selector
`+6` only. On the following scheduler visit, selector zero reaches `$2142a`
and clears the program longword `+16`. Project Eon models those two original
in-memory effects across two scheduler calls; it neither manufactures an
audio clock nor substitutes a completion screen.

The first fully observed `$20580` stream is now executed as a strict in-memory
trace. The opening input path supplies `$32a24+$0b38`; its original bytes are
`$16,$0f,$30,$10,$01,$11,$00`, then the eleven bit-7-clear glyph bytes
`please wait`, followed by `$00`. `$20580` therefore calls `$2069c`, which
sets `$20510` to `$20128 + $1e0f`; `$10` and `$11` select `$20488 + 8` and
`$20488` for `$20508` and `$2050c`; each glyph calls `$206e6`. The latter
writes through original global font/video pointers. This first stream now has
a fully verified pixel path: the raw main stage initializes `$20538` to its
embedded `$201b0` 8-bytes-per-glyph font and `$2053c` to one byte of horizontal
advance. `$206e6` reads each glyph row, then writes each of the four Amiga
planes using `(~glyph & secondary-mask) | (glyph & primary-mask)`. The exact
selector tables are raw bytes at `$20488`; for the observed selectors 1/0,
the result is plane 0 for set glyph bits and no plane bits for clear glyph
bits. The verified `$1e0f` display offset is byte 15 of scanline 192, so the eleven
8x8 original glyphs fit through scanline 199. Project Eon applies precisely
those writes to its existing in-memory four-plane-equivalent frame; it does
not create a font, artwork, or source-media output. Any other command class,
global layout, or out-of-plane write is rejected as a preservation boundary.
The production native main-loop frame transaction now uses the same recovered
operation for selector `$fe`. It reads the stream and the `$20128`, `$20508`,
`$2050c`, `$20510`, `$20538`, and `$2053c` globals, selector masks, and glyph
rows only from owned native memory. Pointer updates and bitplane bytes remain
in the frame's private
write overlay until the entire scheduler walk succeeds, so a missing byte,
unsupported opcode, exhausted command budget, or invalid display extent
publishes neither partial pixels nor partial global state. This closes the
previous selector-`$fe` exception in the production path without reopening the
ADF or adding an emulator to the runtime.
At the caller-connected tick-82 title handoff, the resulting original-derived
320×200 RGBA compositor surface hashes to
`61eed88676355d0a136c943ffaa37396ba5220b7ea751b8cab6d0b125b3dd4c9`.
The native test obtains that value from the supplied hash-verified clean ADF;
it covers the final frame that SDL preserves when title-stage execution stops
at the unresolved Exec ABI boundary. It is a regression identity for the
recovered opening render route, not evidence of a reconstructed title screen
or menu.

The host scheduler treats that handoff as terminal as well: after the one
caller-connected handoff tick, it performs no later opening-VM catch-up calls.
The coordinator retires its Paula mixer before it publishes the title-stage
boundary, while SDL clears any already queued host PCM. SDL may
continue to present the hash-regressed final opening frame, but it never
advances an invented title-stage clock. In **Original**, that frame is sampled
with nearest-neighbour scaling. In **Modern**, only the opt-in, memory-only
renderer transforms (such as Scale2x, smoothing, scanlines, frame, output
resolution, and aspect ratio) may affect that same recovered frame; they
cannot alter the ADF bytes, its SHA-256 identity, the title-stage palette
provenance strip, or resume execution beyond the unrecovered boundary. The
palette strip represents raw RGB4 setup words, not a generated title image.

The compositor draws channels in ascending order into a persistent four-plane
display. X is measured in 16-pixel words and Y in scanlines. Bit 15 alone
selects `$20fb2` masked drawing where palette index 0 is transparent; an
unflagged selector overwrites the complete rectangle. Original code clips
vertically but trusts horizontal coordinates, so native code validates the
horizontal range instead of silently changing it.

The stateful paths are now also recovered from the shipped `$20c8c` code.
Bit 13 branches directly to `$21092`, which restores rows from the single
global scratch buffer at `$23024` at the channel's current Y coordinate.
Selectors with bits 15+14 (`$c000`) first clear both flags, take opaque
`$20d8e` decoding, then `$21034` copies each affected complete 320-pixel row
from all four planes into `$23024` and writes `$ffff` back to that channel's
selector. Thus the later bit-13 route restores exactly that sole buffer; it is
not per-sprite storage and is not inferred as a conventional background erase.
Project Eon follows this order with one persistent compositor buffer, rejects
a restore before a genuine save, and validates the `$ffff` state transition.

### Millennium DOS execution model

#### Title-to-game hand-off

The clean English DOS `TITLES.EXE` (7,022 bytes, SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`)
is a separate flat binary, entered at loaded address `$1b80`. Its code at
`$1c14` loads title resource index zero through its resource routine. The
direct near-call there targets `$1725`. Its first 13 original bytes end in
literal `JLE +$01` at `$172f` to `$1732`; the sequential byte is `RET` at
`$1731`. This is a caller/callee byte boundary only: the comparison condition,
callee return, and any resource effect remain unmodelled.
The `$1732` JLE target's first direct near-call is at `$173d` to `$1390`,
anchored by its first 16 raw bytes; no call or data effect is inferred.
The `$1390` callee is anchored through its first direct near-call at `$13bb`
to `$013c`; this is a static address edge only.
The `$013c` target is anchored for 16 bytes through its terminal `RET` at
`$014b`; no operation or return effect is inferred.
The English title-flow parser requires the complete `TITLES.EXE` and
`MILL.COM` leaf hashes before it exposes those anchors, so a same-size image
with matching local bytes cannot be substituted for either original program.
transition routine at `$1941` starts with `CX=$25` and `DX=$0170`, so the
verified title transition contains 37 steps with that original stride.

The title/resource chain is now byte-locked through that transition. Main
`$1c14..$1c1f` (file `+$1b14`, SHA-256
`056142489c8d70d88640c5dd0dea385fd4a3d561efe95cb57625773840ca1327`) sets
index zero, calls `$1725`, then `$1004` and `$1941`. `$1725..$1767` (67 bytes,
SHA-256 `37ec3f970f81219815bf524c6db54a12a0961d7e7452c3e2527fe422401339d9`)
reaches the 333-byte codec-2 reader `$1390..$14dc` (SHA-256
`c4e0a56ba09831d80112d3f630e070886a66b70a62251ae90e89f98281a94b52`) for
P00, then private `INT $91` wrapper `$0122`. The 39-byte `$1941..$1967`
transition (SHA-256
`f22c9595e6b1c590877b354721e6102d8107c5d6c7336b2d3491cfcaf3f8a627`)
advances original runtime offsets by 368 and requests P01 through P25. Those
37 records occupy `TITLE.LIB` `$2941..$4813` (7,890 bytes, SHA-256
`f0ecbfd374b1c6122b407b29a6fe4a872a45a0a21e9ef6584e74829e06b5514d`), but
write only to runtime buffers. Project Eon decodes them as a read-only patch
sequence: P01 through P25 are codec-2 16x23 (368-index) records, matching the
`$0170` stride. P01's decoded index hash is
`330db310a838487f4afea0011c1ba5f381e4ed7ad97d95e4745e7be2d2d8aaa1` and
P25's is `d7e44c796aed167010cdef9ab7ccef38b3b260854b51b2fba818972f30dd35dd`.
The preservation parser additionally records each unmodified source span,
requires P01 through P25 to be contiguous, and exposes the bank identity in
inspection diagnostics. That bank SHA-256 is computed directly over the
immutable original `TITLE.LIB` range, without a second source-byte copy. It
also requires the full English `TITLE.LIB` leaf
hash before admitting that transition, so a valid LIB directory with matching
P01–P25 records cannot silently stand in for the original resource bank. For
the supplied release, P01 is `+$2941`, 213 bytes,
SHA-256 `ed4cf68627d93c10545d741facfa43701774e0bb8fa28c14292877dc81b556b2`;
P25 is `+$473e`, 213 bytes, SHA-256
`b523a32da572fe7e5e93ad5f8b51675c04d85053934e051d03223a9fa1e19ba1`.
This improves provenance of genuine transition resources without treating
their decoded 16×23 regions as independently displayable frames.
The static mode-2 path bounds each post-stream XLAT range (P02: `00 cc 00`),
but does not establish a selected display mode. Segment setup, private-driver
effects, composition, color handling, cadence and host-visible transfer remain
unrecovered; Project Eon does not draw an inferred transition or claim extra
title frames.

The main title loop's byte-locked call at `$1c28` targets the unique helper at
`$0d0a`, which polls DOS `INT 21h`, `AH=$06`, `DL=$ff`; after that call, the
local path branches out of the loop only after the returned `AL` is nonzero. These caller/callee
addresses are exposed as hash-bound parser provenance for a future reviewed
recorder configuration only; they do not establish a character, key name, or
return ABI. Cleanup writes zero to the process status byte at `$1a0e`, and the
common exit stub at `$1a12` executes `INT 21h/AH=$4c`. Thus the verified title
program itself does not execute the game binary: it exits with status zero.

The complete caller range `$1c28..$1c69` (file `+$1b28`, 66 bytes, SHA-256
`d08916b10f92fe78e643a3335680c341f2347c361cded2419954422c0c37e6dd`) makes
the input boundary precise. It only performs `AND AL,AL` and sends every
nonzero result to `$1c54`; it neither stores nor compares a scan code, so no
key name or control binding is proven. Eon's host bridge therefore enables
SDL text input only while the verified title boundary is active and sends an
availability observation only for non-empty UTF-8 text input—never for a raw
physical key event. It does not decode, preserve, or assign meaning to that
text, and stops text input immediately after the one original title hand-off.
Leaving an interactive launcher title visit also stops host text input and
discards that one-shot session. A later visit constructs a new boundary from
the same verified title profile; no observed hand-off, host text state, or
original media state is carried across visits.

#### Required dynamic trace contract for the next playable DOS increment

No supplied archive contains this trace. A future recorder may extend the
English DOS adapter only after retaining the existing outer-release and event
file hashes and adding ordered, exact observations of all of the following:

1. The `$0d0a` `INT 21h/AH=$06,DL=$ff` return at `$1c28`, including the
   returned `AL` and flags, followed by the actual `$1c54` branch decision.
   The input character itself must not be promoted to a host control name.
2. Every return from the five `$0122` private `INT $91` calls reached by
   `$1968/$1931`, with full AX, flags, ES:BX input record identity and the
   visible destination/write ranges produced by each call.
3. The return/flags from `$12c0`, `$0916`, and DOS `INT 21h/AH=$4c`, then
   the parent `MILL.COM` child-status observation that determines whether its
   next EXEC request is `2200ad.exe`.
4. For `2200AD.EXE`, the exact first `$0124` private-wrapper return (AX and
   flags), the resulting `$d128/$da05` bytes, and each selected driver/file
   operation through the first presentation write. Any INT 91 return must
   identify the already hash-bound EGA640 or MCGA driver and its complete
   record read/write ranges.

The capture must preserve loaded image identity, program-counter addresses,
ordered ticks, register inputs/outputs, flags, and memory ranges as hashes or
bounded byte observations. It must not replace unknown results with zero,
derive a frame from P01–P25, or record host-generated pixels as original
writes. Only such a trace can authorize a new bounded runtime evaluator; until
then, Project Eon deliberately stops at the title availability boundary.
The static exit chain reaches `$1968`
and embedded bytes at `$1884` spelling `    LOADING    2`. `$1968` loads AX=5
and calls `$1931`; that local loop runs five times, loading AX=`$0013`, calling
the private `INT $91` wrapper `$0122`, then helper `$1917`. This establishes a
caller-connected private-driver boundary only: ABI, helper effect, destination,
composition and BIOS-visible output remain unknown. No post-key loading frame,
transition, resource effect, process exit, launcher return, or game startup is
executed or drawn by Project Eon.

`MillenniumDosTitleExitClosure` now preserves the narrower local tail as its
own hash-locked profile. `$1c54..$1c69` (file `+$1b54`, 22 bytes, SHA-256
`d0981a03e0f8fdc9449e080668b7808952a48d0d3de4beb3a528ba5fc0f05951`) first
calls `$1968`, then `$12c0`. Only if both native calls return do the following
original instructions clear `$1a0e`, restore SP from `$1aa0`, and call `$0916`;
the direct `JMP` at `$1c67` targets `$1a0f`. That 11-byte tail (file
`+$190f`, SHA-256
`b8160617c570a0dafcfea4e57187b7dd9182ced8da1153f6f77c63d5e7fe6a88`) calls
`$112e` before the existing `INT 21h/AH=$4c` bytes at `$1a12`. The local-call
returns, the process termination effect, and whether the program ever returns
to `MILL.COM` remain explicit boundaries; the runtime does not perform any of
them.

`MillenniumDosTitleToGameSession` now makes that caller-connected closure a
typed manual-recomp path while preserving every external result. Construction
requires complete original `TITLES.EXE` SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`
and `MILL.COM` SHA-256
`4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e`.
It requires exact returns `$1c54->$1c57` and `$1c57->$1c5a`, records only the
instruction-defined `$1a0e := 0` write, explicitly observes the stack word at
`$1c60` from `$1aa0`, then requires `$1c64->$1c67` and `$1a0f->$1a12`.
The DOS termination observation must be exactly `$1a18`, `AX=$4c00`.

The parent half is equally strict. After the title child terminates, the
original title EXEC at `$0337` must return with carry clear; its child-status
request at `$0348` must then be explicitly observed with carry clear and
`AL=0`. Only that instruction-selected path reaches the immutable game EXEC
call `$024c -> $031c`, `DX=$069a`, whose bytes name `2200ad.exe`. That call is
a separate sequenced observation and must precede a later child-entry record.
Carry set or nonzero title-child status is rejected rather than routed to the
game. The game EXEC call proves the request, not DOS success, child loading,
driver-vector survival, the `2200AD.EXE` entry, GX loading, or a navigable
frame. The deeper `$1968` and `$12c0` callees remain explicit call-return
observations because their private-driver effects require the already
documented ABI evidence; no result is synthesized.

The release runtime owns this continuation only after its existing
`MillenniumDosTitleSession` has actually reported `handed_off`. It then
reopens the verified release read-only and admits the exact MILL.COM and
TITLES.EXE code-image descriptors. Monotonically sequenced typed observations
cover the exact returns and runtime values; the copy-only checkpoint retains
only the current boundary, generated byte effect, restored stack word, and
child status. Reset and host revocation hide and destroy it. Its final
`$024c -> $031c`, DX `$069a` EXEC boundary does not admit or infer the child.
The current English startup still stops at the separately documented sound
driver boundary, so this route remains fail-closed until that predecessor
return is recovered; Spanish media cannot borrow the English continuation.
The game EXEC request has a separate typed child-entry observation. It accepts
only a later-sequenced record after the distinct game EXEC call observation,
tied to call `$024c`, helper INT 21h at `$0337`, `AX=$4b00`, `DX=$069a`,
parameter block `$067a`, child `IP=$0100`, and a nonzero child code segment.
Provenance must label either an observed process entry or an explicit result
from Eon's DOS compatibility service. The record also supplies the child's
actual initial `SS:SP`, used only to describe the stack writes from the
original PUSH/POP pairs. The earlier title-child status `AL=0` opens the game
EXEC boundary but never marks game-child entry observed.
The sequenced EXEC-request observation is available through the launcher,
session-controller, and runtime-host facades; each layer retains the active
title-handoff and revocation checks. No facade fabricates the DOS return or
the later child-entry receipt.

After that transfer record, the runtime checks the exact seven-byte
`2200AD.EXE` COM entry prefix at file offset `$0000` / loaded `$0100` (SHA-256
`f1f5e9feec70638ff17dd1c96e8542bb8f989aaaafaa856910a3d7eded4575e7`). It
records the original `PUSH CS; POP DS; PUSH CS; POP ES; JMP $d2b0` effects,
then follows only the already hash-admitted local setup at `$d2b0..$d2c5`.
The copy-only checkpoint records the four PUSH CS writes at the original
entry-stack word `SS:(SP-2)`, then `DS=ES=SS=CS`, `SP=$da00`, and the pending
`CALL $d2c5 -> $0124` with `AX=$001f`, `BX=$d19e`. It stops before that CALL;
the wrapper, private `INT 91h` result, and any driver behavior remain external.
The static native-process checkpoint gains the child-entry sequence and CS
only after this transfer is observed, and still does not claim that the
private-interrupt boundary at `$0129` has been reached.
When the second exact call return produces the instruction-defined
`$1a0e := 0` byte effect, the coordinator applies it to `NativeRuntimeMemory`
as one generation-qualified, fully admitted batch. Session and memory copies
commit together, so a wrong site, stale/duplicate sequence, duplicate batch,
or memory rejection changes neither side. Reset/revocation discard the batch
with the owning generation. The private admission helper deliberately requires
an already handed-off owned title session; it is the integration point for a
future proven sound-driver-to-title chain, not a public ABI bypass.

The local helper `$1917..$1930` is 26 bytes at file offset `+$1817`, SHA-256
`d006afa900700e8775106dc025fb4efc8051ec789ad2ea74b62e98e3f29d7925`. Each of
its five calls starts a fixed 15-iteration selector loop. Selector `$18f9` adds
the unknown word at `$1181` to accumulator `$18f7`, masks the result with `$03ff`,
loads one original byte at that resulting offset, and reduces values at or
above `$24` by `$18`. Its caller then adds one and calls resource loader
`$1712`. This establishes only a bounded potential resource index path; the
state word, accumulator, loaded byte, destination buffers and all resulting
rendering remain unknown.

`$1712..$1767` is 86 bytes at file offset `+$1612`, SHA-256
`073684a388877e8cb3ffa5184e1dbd7d4a8e1d965487ea0e074106fd71fe61e1`.
`$1712` is a local index-to-buffer setup routine, not a recovered renderer. It
zero-extends the selected byte, multiplies it by `$0170`, and stores the word
at `$1341`. It then consumes one 4-byte entry from the fixed 15-entry original
table `$1768..$17a3` (SHA-256
`9c40c1fa63248237383703aa0aaf6659630e8d4fb48bc6ddd1c633ed4d26846f`). Its
first words are `$001c,$002e,...,$0118` in `$12` increments; every second word
is `$007c`. `$1712` copies these words to local cells and calls private INT 91
wrapper `$0122` with AX=`$0006`. This proves original offset setup and table
identity only—not a resource name, visual coordinates, blit ABI, or visible
pixel result.

The caller supplies an ES:BX record to AX=`$0006`: `$1712` sets ES=CS and
BX=`$1349`; `$174a` writes the current `$1768` table words to `$134f` (record
`+6`) and `$1351` (record `+8`). The pointer field at `$1349` has no runtime
instruction writer, but its initial loaded bytes are a valid far pointer: at
TITLES.EXE file `+$1249` (runtime `CS:$1349`), four bytes
`3d 13 00 00` have SHA-256
`0fe4ae7ad8740c2e8658b7d61b121433eec9eabcf0f7a406b88142f92c31e7e0`, so the
offset is `$133d` and the initial segment is zero. The exact `$135e..$1387`
setup span (file `+$125e`, 42 bytes, SHA-256
`c35f93db0d58443d76374684ed2c54ce78ddb7fc8e01ffa809026382450b4868`)
selects the second owned DOS allocation via `$0110/$0112` for non-mode-one
paths, writes its offset/segment to `$1341/$1343`, and writes CS to `$134b`.
Thus the runtime far pointer at `CS:$1349` resolves to `CS:$133d`.

That pointed-to structure has fields `$133d` (height), `$133f` (width),
`$1341` (source offset), and `$1343` (source segment). `$174a` copies
`$1357/$1359` to `$133d/$133f`; `$1712` replaces `$1341` with the selected
index multiplied by `$0170`; `$1343` retains the source segment from the
selected DOS allocation. EGA640 function `$0006` confirms this interpretation:
at `$08d9` it loads DS:DI through the caller's `ES:BX`, then reads the pointed
structure's `+$04` source offset, `+$02` width, `+$00` height, and `+$06`
source segment at `$08dc/$08df/$08eb/$08fb`. The pointer's owner and record
layout are therefore resolved; this does not establish which exact source
bytes are consumed after clipping or what EGA plane writes result.

The EGA640 field reads now resolve to the caller's structure layout. MCGA is
distinct: it reads the word at its pointed source `+$02` (`$0731`) and executes
`LDS SI,[SI+$04]` at `$0736`, making source `+$04` a second far-pointer
operand on that path. The EGA caller layout must not be transferred to MCGA;
its pointed-to format and owner remain unresolved, as do the EGA source
buffer's consumed byte layout and all hardware plane-write effects.

Further static spans in the exact English EGA640 leaf narrow the native
function-$06 work. The post-clip setup `[$08be,$0990)` is 210 bytes with
SHA-256 `3f2c67493d986f57d2638f6e3d9e93152a191488c52d320704b2b483b4ecc5a1`.
It reads descriptor fields `+$12`, `+$0c`, `+$0a`, `+$06`, `+$08`, `+$10`,
and `+$04`, configures EGA graphics-controller registers through port `$03ce`,
loads the descriptor's source far pointer, derives row/column-related values,
and calls two internal helpers. Helper `$027a` is the 33-byte span
`[$027a,$029b)`, SHA-256
`cceae5cb879902fae6770a871673219767fafc8a97294f6119a80c70a7f01756`; its
instructions derive a destination byte offset and bit mask from AX/DI and
return those values in AX/DI/CL/AH. Helper `$0678` is the 31-byte span
`[$0678,$0697)`, SHA-256
`15544c1ae33a631e03b85114ae99df98acbca27cf43e8bcb0c72d1031da07a04`; it
compares AL with driver-local `$008a`, performs a table-indexed lookup on the
lower path, and returns with carry set on the other path. The subsequent
pixel loop and branches begin at `$0990`; `[$0990,$0a5d)` is 205 bytes with
SHA-256 `bcdcc3e580e34e54cd34874b33209fc17b13178e6a89903dc47dba4ed6c716a5`.
These spans identify the instruction work needed for a bounded implementation,
but do not yet establish its complete source-byte traversal, all loop exits,
or EGA plane-write results.

`MillenniumDosVideoFunctionSixEgaAddressSession` validates the exact English
EGA640 leaf and the `$027a` span, then replays its straight-line 16-bit
register arithmetic from explicit AX/DI inputs. Its call/return is now
connected to the Eon function-six runtime path and initialized stack memory.
The focused helper profile tests still cover zero, ordinary, and wrapping
inputs. This does not establish historical caller registers or SDL output.

`MillenniumDosVideoFunctionSixEgaRegisterSelectSession` now separately
hash-binds `[$08be,$08cf)` (17 bytes, SHA-256
`ec377e6f1dc21f69c18eb35c2c296b2710b79d1ed703dcd5bcb3ff037b3fa49f`). It
accepts the exact descriptor-byte read at `ES:BX+$12`, then an explicit
`PUSHF` stack write at `SS:(SP-2)` from `$08c4`. CF/OF/ZF/SF/PF are checked
against `OR AH,AH`; AF is left unconstrained because the instruction leaves
it undefined. The session returns the raw stack word and the following
`OUT $03ce,AX` intent, with AL=`$03` and AH equal to the byte shifted left by
three at 8-bit width. Real-media profile tests cover wrapped descriptor
offset, stack-pointer wrap, zero and nonzero data, and rejection of an
inconsistent flags word. The port intent is sequenced after the observed
stack write at instruction `$08ce`. The active runtime applies that write only
to Eon's virtual VGA model, then continues through hash-bound prepare and
helper prefixes; it does not write physical hardware.

`MillenniumDosVideoFunctionSixEgaPrepareSession` hash-binds
`[$08cf,$0908)` (57 bytes, SHA-256
`df73f0a058e8d97c52737e21126267255990167706120c96f5391521b09e60ce`) and
continues after that port intent through the instruction immediately before
CALL `$027a`. It requires nine ordered typed reads: descriptor `+$0c`, its
source-structure far pointer, structure `+$04` source offset, `+$02` width,
`+$00` height, descriptor `+$0a` stride, structure `+$06` image segment, and
descriptor `+$06` and `+$08` drawing coordinates. It checks the source structure
can contain all four words without 16-bit offset wrap. The bounded result
records `ceil(width/4)` under the original 16-bit add/shift arithmetic, the
low word stored at `CS:$01c3`, both pushes after the earlier `PUSHF`, and
`BP/SI = (descriptor_y >> 2) + source_offset + width_groups*stride` modulo
16 bits. The active runtime reads these operands from owned memory, applies the
derived stack and byte-count writes, and connects the `$027a` call and return.
The real-media profile test also exercises descriptor-offset wrap and the
source-structure upper bound; those standalone scenario values are not
captured observations.

`MillenniumDosVideoFunctionSixEgaAddressCallSession` hash-binds the three-byte
CALL at `[$0908,$090b)` (SHA-256
`7e1cb43c7f70a40f329aa06de63a54a1eaba7ad1dcea4a8a6ebc332e5a375a11`). It
connects only a completed prepare outcome, validates the near-call push of
`$090b` at `SS:(SP-2)`, evaluates the already hash-bound `$027a` register
arithmetic from prepared AX/DI, then requires the `$029a` RET stack read of
that same word. It reports the restored SP and helper registers. The real-media
profile test covers the full EGA register-select, prepare, CALL, helper, and
RET sequence. The active Eon path now continues through the separately
hash-bound `$090b..$091a` caller span and `$0678` lookup, applying its typed
stack effects and reading its threshold/table cells from the loaded driver
image. The admitted `$1937` function-$13 handler returns with DX=`$03da`; the
lookup preserves it on the threshold-failure route or replaces it with the
second table word on the indexed route. The next `$091a` alignment prefix uses
owned descriptor bytes and applies its mask bytes to Eon driver memory, then
stops at its hash-bound branch target. No latch/plane writes or SDL frame are
claimed.

`MillenniumDosVideoFunctionSixEgaLookupSession` now hash-binds helper
`[$0678,$0697)` and its function-$06 call at `$0917`. The session requires an
explicit near-call push, the DS:`$008a` threshold byte, and (on the lower path)
the DS:`$008e+AL` XLAT byte, two ordered table words, the saved-BX pop, and the
matching `$091a` return. It applies the signed-byte `CBW`/shift arithmetic and
the 16-bit `BX+$006e` table offset; RET preserves carry from that ADD on the
lookup path, while the compare-failure path explicitly sets carry before RET.
Return registers, stack restoration, and carry are reported without plane
writes. The native profile regression covers the threshold failure and signed
lookup outcomes with typed scenario inputs; the active runtime separately
connects the helper to its owned descriptor and validates lookup inputs
against initialized memory. It tracks DX through the function-$13 return and
the lookup helper's optional table replacement.

The supplied driver images add one ABI-independent local fact for that exact
function number. In both hash-identified `EGA640.BIN` (dispatch target `$0d37`)
and `MCGA.BIN` (target `$0905`), AX=`$0013` loads DX=`$03da`, repeatedly reads
the VGA status port until bit `$08` is clear, then repeatedly reads until bit
`$08` is set, and returns. Project Eon records this read-only vertical-retrace
wait but does not perform host port I/O or infer that it produces a frame.

The same supplied driver dispatch tables connect `$1712`'s AX=`$0006` request
to EGA640 `$08a6` and MCGA `$0705`. Their hash-bound 24-byte entry prefixes
are now modeled separately because the arithmetic differs:

- EGA640 `[$08a6,$08be)` hashes to
  `2a1d0e9f0ff2244c61ec6ff127fcb83b3375230f2a5175c60a2ad7b2c10e2e20`. It
  reads width at `ES:BX+$10`, takes its signed-nonpositive branch to the
  separately hash-bound single-byte RET at `$08a5` when applicable, then
  computes the 16-bit value `$0140 - X[ES:BX+$08]`. A signed comparison
  decides whether that value is written back as clipped width to
  `ES:BX+$10` at `$08ba`; the session stops before `$08be`.
- MCGA `[$0705,$071d)` hashes to
  `2186cda3575ed970bbb56e9a0fade7dd44af32ea4b6edaf22dccc4a209abe54d`. It
  computes the same 16-bit X limit but uses an unsigned comparison against
  width for the conditional write at `$0712`, then performs a separate signed
  nonpositive width test at `$0716`. It stops at the internal RET `$079c` or
  before `$071d`.

Each word read is a typed, sequenced observation at the exact instruction and
`ES:offset`; effects retain the previous and resulting descriptor word. This
preserves 16-bit wrap and the two targets' distinct signed/unsigned branch
rules. It does not validate an image extent, establish the AX=`$0006` caller's
runtime reachability, or model the later far-pointer reads, helper calls, VGA
I/O, loops or pixels. This is a clipping-prefix model, not a host blit or
frame-parity claim.

A static follow-on audit of that MCGA leaf found a directly modelable
independent memory-effects span `[$071d,$072d)` (16 bytes, SHA-256
`de4e68006f0e2cd60399d7ab8821fcb0eb132c7b9a740e517f22629cb3411a7c`). It
reads an index byte at `ES:BX+$12`, reads a table byte at `DS:$00b0+index`,
then stores that byte to `DS:$07b9`. The later conditional reads `CS:$07b9`,
so DS and CS must remain independent unless equality is an explicit runtime
input. A standalone native observation model validates the exact descriptor
read (`$071d`, `ES:BX+$12`), index computation (`DI=$00b0+zero_extend(byte)`), DS table
read (`$0728`), and DS store effect (`$072a`). Its segment types keep DS
distinct from CS. This static path identity does not establish reachability
from the clipping prefix.

The next MCGA setup span `[$072d,$073a)` (13 bytes, SHA-256
`dcdc5c863885078f886d34950293217ae1b92eb4374df134c26822412c577bce`) pushes
DS, loads the far pointer at `ES:BX`, reads a word at the first pointer's
`DS:SI+$02`, loads another far pointer from `DS:SI+$04`, and pops into CX.
The standalone typed observation model records the initial `PUSH DS` at
`SS:(SP-2)`, validates the ordered descriptor and source words, preserves the
LDS segment changes, and stops after the `POP CX`. The descriptor far pointer
must not wrap at `ES:BX`; the first pointer offset must be at most `$fff8` for
the second four-byte pointer read. The inputs are explicit memory observations,
not decoded source-format claims. The subsequent register setup through but
excluding CALL `$076f` is `[$073a,$076f)` (53 bytes, SHA-256
`0ca0880330e05646d246c3031d6751066f50e1c282f5f389ade1009571a880a4`). Its
standalone typed observation model begins from an explicit AX/BX/CX/DX/SI/DI,
DS/ES/SS:SP snapshot; it does not assume the preceding pointer span was reached.
It records the initial `PUSH DS`, sets DS from CX, applies the signed 16-bit
`IMUL` product to DX:AX, and preserves each subsequent 16-bit register update
through the final `MOV AL,[ES:BX+4]`. Descriptor reads are supplied as ordered
raw observations at offsets `+$0a`, `+$0c`, `+$06`, `+$08`, `+$10`, `+$0e`,
and `+$04`. The resulting stack writes retain their instruction addresses and
SS:SP offsets, including normal 16-bit SP wrap. To keep the `+$10` word access
inside the descriptor's 16-bit offset range, BX must be at most `$ffee`.
Execution stops immediately before CALL `$076f`; target `$0666` remains an
opaque helper boundary, with no helper meaning or blit inferred. These hashes
and facts are preservation metadata, not permission to copy or publish
disassembly.

The English MCGA helper target `$0666` is independently hash-bound as
`[$0666,$0681)` (27 bytes, SHA-256
`31abe7cebe0a9fca4b7efca96e5d76636b878c28e59999e3b473df21e0dcf182`) within
the exact 4,366-byte English driver (SHA-256
`bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228`). Its
standalone model observes `DS:$00ac` at `$0666`; an unsigned `AL >= byte` takes
the `STC; RET` path, while the lower path saves BX at explicit `SS:(SP-2)`,
sign-extends AL, shifts AX left twice at 16-bit width, sets BX from AX, then
adds `$80` with 16-bit wrap. It retains the carry from this ADD because the
caller tests CF after return. The lower path accepts explicit DS word reads at
BX and 16-bit `(BX+2)`, restores BX from an explicit SS:SP stack read, then
accepts the RET return-word read from SS:SP. The upper path accepts its RET
word read directly. The model records raw typed memory observations and
register/stack effects only; it assigns no meaning to the lookup words and
does not establish caller reachability or render pixels.

The two later MCGA copy loops are independently anchored at file offsets
`[$078b,$079d)` (18 bytes, SHA-256
`9f2573a0ea405375df0169035c80a9fca97f27720fb5fb51a8f7cb9f5d45a3bc`) and
`[$07a1,$07b5)` (20 bytes, SHA-256
`b4fe25daa057cf4c4b8d1b31e81956dd822dd1bf5fe3cde4b9f464cabd9f4146`) in the
4,366-byte English `MCGA.BIN` identified above. Both begin with `MOV CX,AX`,
use a `SHR CX,1` / `REP MOVSW` / `RCL CX,1` / `REP MOVSB` sequence, then add
DX to DI and BX to SI, decrement BP, and branch while BP is nonzero. The
second loop has an unconditional leading `MOVSB` and `DEC CX` before its
word/byte phases. Since the REP word copy exhausts CX and does not change CF,
the following RCL restores the bit shifted out by SHR; the final REP byte
phase therefore copies the odd tail (or, in the second loop, the odd tail of
the post-leading-byte count). BP zero at entry means 65,536 loop iterations
under the literal 16-bit DEC/JNZ sequence.

The standalone observation session takes AX/BX/CX/DX/SI/DI/BP, DS/ES, and DF
as explicit input, and emits per-REP element counts plus starting and ending
16-bit SI/DI offsets for each phase and row. CX is recorded in the register
snapshot and is zero at loop exit. SP/SS, flags, and the RET stack effect are
not modeled. The session is bounded to at most 4,096 rows; inputs that exceed
that bound are rejected. It stops before RET. A separate memory executor now
consumes this hash-bound loop plus explicit initialized guest-memory bytes and
an explicit A20 policy (`20-bit wrap` or `21-bit unwrapped`). For each MOVSW
iteration it reads both source bytes before either destination write; later
iterations see earlier writes, preserving overlap and DF behavior. It
preflights all source bytes under a 1,048,576-byte hard bound, then applies the
unique final destination bytes as one atomic `NativeRuntimeMemory` batch. The
real-media test uses fixture bytes only for executor mechanics and covers
forward/backward copies, overlap propagation, an A20 alias, and rejection of
missing source bytes without memory mutation. This model does not establish
which A20 policy the running guest uses, connect runtime register/memory state
to the loop, prove driver reachability, row geometry, or pixel meaning. The raw
static listing remains only in the external cache, not in the repository.

### Millennium DOS MCGA function-six overlay loop

The MCGA non-`$88` branch is the hash-bound driver file span
`[$07b5,$07c7)` (18 bytes, SHA-256
`1f74b1e9894303e3e6772b8c95a687554f7b989175ea27e756f24293d32fcded`), with
the same offset in the loaded driver's CS address space. Its instruction path
performs one entry `XCHG AX,CX`, then repeats `PUSH CX; LODSB; OR [ES:DI],AL;
INC DI; LOOP`, adds DX to DI and BX to SI, restores CX from SS:SP, decrements
BP, and branches back to `$07b6` until BP is zero. The caller now exposes the
explicit register snapshot at `$07b5`; the bounded native model checks ordered
DS:SI source-byte reads, ES:DI destination-byte reads and OR writes, DF-directed
SI stepping, forward DI stepping, 16-bit offset wrap, and the explicit SS:SP
push/pop observations. A changed popped CX is used as the next row's count;
physical segment aliasing is represented only by supplied observations. CX or
BP zero has the literal 65,536-iteration 16-bit effect and is subject to the
explicit row and byte bounds. These facts do not establish that this branch
runs in the game or assign recovered pixel meanings to the writes.

The English caller continuation `[$076f,$07b5)` (70 bytes, SHA-256
`87b113c1820aef3d1f65a1c1f5e23e47678f4d947ed27aa2d271516891fd5c0f`) now
connects the typed `$073a..$076f` setup outcome to an explicitly supplied
`$0666` helper outcome. It checks the `$076f` CALL return address `$0772`, the
helper's input registers/segments/stack offset and its returned carry, then
records the five caller POP observations. When helper carry is set, it models
the `$079d` stack cleanup and requires the caller's RET word at `$SS:$SP`.
With carry clear, it observes `CS:$07b9`; value `$88` selects the even/odd
width branches, seeds the matching `$078b` or `$07a1` register/address model,
and requires the loop's RET word at the restored caller stack offset. Thus
these modeled paths end at `$079c` or `$07b4` with an explicit return IP.
Other mode-byte values stop at `$07b5`, the separate overlay path, without
claiming its behavior. The overlay loop, source/destination memory contents,
pixel result, device reachability, and game-level rendering remain unmodeled.
The local common descriptor-byte observation type is shared by the existing
table and register-setup spans so callers can compose their APIs without
duplicate type definitions.

An isolated composition session now accepts only the typed caller outcome at
`$07b5` with five ordered stack restores, a `CS:$07b9` read at `$077f` whose
value is explicitly not `$88`, a matching register snapshot/stack pointer, and
the `$076f` CALL return word `$0772`. It continues the existing hash-bound
`[$07b5,$07c7)` overlay model using observations sequenced after that branch
byte, then requires an explicit return-word read at the original
`SS:SP = overlay SS:SP` at `$07c6`. Its result stops after consuming that RET
word and records the supplied return IP and wrapped final SP. This composition
does not establish reachability of INT91 or any graphics/device effect. The
source file is English `MCGA.BIN`, 4,366 bytes, SHA-256
`bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228`; caller
span `[$076f,$07b5)` SHA-256
`87b113c1820aef3d1f65a1c1f5e23e47678f4d947ed27aa2d271516891fd5c0f`; overlay
span `[$07b5,$07c7)` SHA-256
`1f74b1e9894303e3e6772b8c95a687554f7b989175ea27e756f24293d32fcded`.

### English DOS game callers for MCGA function six

A fresh complete linear candidate report was reproduced from the exact direct
media set `d938cd6a611a83897a745b257a371613b73a7dddffb2d336ec2167a192803783`
using `tools/analyze_dos.py`, for `2200AD.EXE` (SHA-256
`427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`) and
`MCGA.BIN` (SHA-256
`bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228`). The
27,249-line report is external at
`/Users/bosse/.cache/project-eon-tools/dos-caller-scan-20261005/capstone/english-dos-linear-candidates.md`,
SHA-256 `97c22a80a3b065feba83ecf2d7e727fdbba7ea9cab49537abf6c7f503e648fe1`.
Its code/data classification is explicitly unproven.

Within the report, game-image caller candidates at `$5d7c`, `$6b0c`, and
`$ad15` load `AX=6` and execute a near CALL to the exact private-INT wrapper
at `$0124`. The first two set `ES=CS` and use `BX=$6a62`. The `$5d7c` caller is
inside a `CX`-counted loop and is preceded by selection and storage of a word
at `CS:$6a5a`; the `$6b0c` caller is also in a `CX`-counted loop and is
preceded by writes of `CS` at `ES:$6a62` and `ES:$6a64`. The third caller at
`$ad15` sets `ES=CS`, `BX=$abd2`, and stores `CS` at `CS:$abcc` and
`CS:$abd4`. Its CALL at `$ad18` encodes `E8 09 54`; the 16-bit near-call target
wraps from `$10124` to `$0124`. The wrapper's only syntactic `INT $91` in the
image is at `$0129`; the image also has one syntactic `INT $93` at `$0136`. In
`MCGA.BIN`, the complete linear candidate scan finds six `INT $92` byte
patterns and no syntactic `INT $91` or `INT $93`; these are occurrence counts,
not a control-flow proof. The two `$0124` caller candidates establish a
source-level AX=6 request and descriptor address, but do not prove runtime
reachability, installed-driver identity, the interrupt result, descriptor
contents, or rendered pixels. The MCGA caller sessions remain unconnected to
these game call sites and to live guest memory.

The accompanying clean `MILL.COM` (1,445 bytes, SHA-256
`4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e`)
has a caller-side sequence at loaded `$023d`: it loads `DX=$068f` (the
NUL-terminated `TITLES.EXE` string at file `$58f`) and near-calls `$031c`
from `$0240`; after the explicit `AND AL,AL` / conditional branch bytes, it
loads `DX=$069a` (the adjacent `2200ad.exe` string at file `$59a`) and makes
the same direct near call from `$024c`. This is the exact DOS title-to-game
hand-off used by the native parser. It establishes only literal dataflow and
control edges: Project Eon does not assign a DOS/EXEC meaning to `$031c`, the
post-call `AL` tests, or either callee return.

The typed child-entry bridge preserves the real EXEC chronology: the parent
reaches its `$024c -> $031c` request, then DOS enters the exact English
`2200AD.EXE` COM image at IP `$0100`; only after that process exits can the
parent observe its `$0337` EXEC return and `$0348` child-status query. The
child-entry receipt is sequenced before those parent-return observations and
is hash-bound to the admitted child image. A reference trace containing only
the parent's return/status observations remains a post-exit boundary; it
cannot be used to execute the child's earlier startup prefix retroactively.

The directly called local bytes at `$031c..$034d` are separately anchored by
the parser. Their first local branch is the literal `JC +$05` at `$0345`:
the taken target begins at `$034c`, while the sequential bytes are
`B4 4D CD 21 C3` and end in `RET` at `$034b`. The branch target's next 14
bytes are `BA 70 03 89 D2 B4 09 CD 21 B8 0A 4C CD 21`; the first following
byte, at `$035a`, is the static text-data boundary. This is a static byte/control
fact only; in particular, Project Eon does not interpret the interrupt bytes,
the carry condition, or the return as DOS behavior.

Immediately before the title-string setup, `$0210` starts with a direct near
call to `$0511`, followed by `AND AX,AX` and literal `JE +$03` at `$0215` to
`$021a`; the unbranched bytes `$0217..$0219` are `05 02 00`. The rejoined raw
sequence reaches another direct near-call at `$0231` to `$02cf`, then the
bytes through `$023c` precede `DX=$068f` at `$023d`. These are preserved as
caller-side static dataflow and control edges only. Neither call, the `AX`
condition, nor the interrupt bytes in this range is given an execution or DOS
meaning.

The `$0231` direct call's local target is `$02cf`. Its hash-anchored first 19
bytes are `B8 00 3D CD 21 73 0C 0E 1F 8B 16 D5 05 B4 09 CD 21 EB 87`.
They contain the first local split, literal `JNC +$0c` at `$02d4` to `$02e2`.
The sequential bytes end in literal `JMP -$79` at `$02e0` to `$0269`.
This records only direct byte control edges: no carry condition, interrupt,
callee result, or higher-level behavior is inferred.

The `$02d4` JNC target at `$02e2` is anchored for its first 14 bytes:
`50 93 33 D2 33 C9 B8 02 42 CD 21 72 E7 50`. Its next direct control edge is
literal `JC -$19` at `$02ed` to `$02d6`. This remains raw static control/data
evidence only; Project Eon infers no carry, interrupt, result, or DOS effect.

The `$02ed` JC target at `$02d6` has its own 12-byte anchor:
`0E 1F 8B 16 D5 05 B4 09 CD 21 EB 87`. Its sequential control byte is the
same literal `JMP -$79` at `$02e0` to `$0269`; this is an observed byte-level
join, not evidence about either condition, interrupt, callee result, or DOS.

At the joined `$0269` path, the parser anchors the opening 16 bytes and the
later `B8 08 25 CD 21 58 22 C0 74 14` branch-tail at `$02aa`. The first next
direct control edge in that tail is literal `JE +$14` at `$02b2` to `$02c8`.
This remains a raw static address/byte fact only, with no interpretation of
the intervening interrupt bytes, condition, result, or DOS behavior.

The `$02b2` JE target has the exact seven-byte prefix `B4 4C CD 21 32 C0 CF`
at `$02c8..$02ce`. `$02ce` is the first terminal control-transfer opcode
boundary; the parser stops there and does not infer an interrupt or transfer
effect from any of these bytes.

MILL.COM's first private `INT 91h` boundary now has a proven source ABI without
inventing a DOS segment. Before its `$0204` call to `$02cf`, selector `$01`
keeps `DX=$0617` (`ega640.bin`) and selector `$02` selects `DX=$05f9`
(`mcga.bin`). `$02cf` opens that original file, seeks to the end, rounds its
length to paragraphs, allocates a DOS segment, rewinds, and reads the original
file length to `DS:$0000`, then closes it. There is no embedded blob, copy
loop, or decompression stage in this loader. Its result segment remains
unknown: the only byte-proven relation is `MOV DS,AX` after the allocation and
before the read.

After that loader returns, `$0207` clears `DX`, `$0209` loads `AX=$2591`, and
`$020c` executes `INT 21h`. Thus the raw vector request has interrupt number `$21`
and the exact source ABI `DS:$0000`, whose code bytes originate in the selected
original external file. Project Eon does not assign a numeric DOS segment,
assume any DOS call succeeds, or infer handler execution/return behavior.

The loaded `ega640.bin` (4,632 bytes, SHA-256
`ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a`) and
`mcga.bin` (4,366 bytes, SHA-256
`bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228`) both
start an `INT 91h` dispatcher that doubles `AX` into their local word table.
The English driver parser verifies those complete leaf hashes before accepting
any local dispatch or instruction anchor; a same-size altered or look-alike
driver is rejected even if its inspected prefix still matches.

The original `MILL.COM` driver choice is now separately byte-locked. Its
45-byte command-tail scan at loaded `$019d..$01c9` (file `+$009d`, SHA-256
`157c83c6cdef55dfb7531bceee1759884f68237f445437553d36c12f167d6eba`) reads
PSP `$0080`: `e`/`E` sets AL `$01`, `m`/`M` sets AL `$02`, and an unrecognised
token loops. An empty tail calls `$05a1`; its 66-byte detector
`$0593..$05d4` (file `+$0493`, SHA-256
`9228c64e003a093dcdebda600fe969e4112079e454834133559c0b52f4cf351c`) makes
hardware/physical-memory observations and returns `$00`, `$01`, or `$02`.
The subsequent 48-byte map `$01de..$020d` (file `+$00de`, SHA-256
`57d768c01d59a98d7a5cc452a871be2fa2c7e20c272e88da82e644635ac57be3`) maps
AL `$01` to `ega640.bin` at `$0617` and every other value to `mcga.bin` at
`$05f9`, before the existing load-to-`DS:$0000` / vector-install boundary.
This proves original input-to-request control flow, not a host policy. Project
Eon does not derive the default selector from host hardware. Its runtime now
accepts a typed observation of the selector and `$0204` loader entry; that
interface does not produce or authenticate the observation.

The active release-runtime facade owns a hash-bound
`MillenniumDosVideoDriverLoadSession`. It validates the selector mapping and
loads only the matching exact EGA640 or MCGA leaf after explicit DOS
open/seek/allocation/rewind/read/close results. Only a complete read emits
byte effects at the observed segment and offset zero. The session exposes the
`INT 21h` request at `$020c` (`AX=$2591`, `DX=0`) and retains its separately
supplied raw DOS result. Native tests use synthetic selector and DOS-result
observations; no captured selector, DOS return, IVT content, INT 91h handler
dispatch, or handler return is established. No private service may yet be
selected from these profiles.

The exact English EGA640 and MCGA function-$00 spans are hash-bound against
the full leaf identities and checked instruction by instruction through the
first byte of the successful continuation. EGA640 file offsets
`[$01c8,$01ec)` (36 bytes) have SHA-256
`457990d045815f27b50e45c0e26a7e7b1cbe18d754a20fabcab065f340142c4d`; MCGA
`[$01e6,$020a)` (36 bytes) have SHA-256
`fb21e417ebf59d096edf515db6258423a2e304ce513b125a075e15f0a23723e8`. The
cached-mode `JNE` at function offset `$0a` targets the mode setup at `+$13`
(`$1db` / `$1f9`). The BIOS INT opcode bytes are at EGA640 `$1d6` (conditional
current-mode query), `$1de` (set mode), and `$1e2` (verify query); MCGA `$1f4`,
`$1fc`, and `$0200`, respectively. The mode-match `JZ` at `+$1e` targets the
successful continuation at `+$23` (`$1eb` / `$209`, beginning with `C6` in
EGA640 and `BF` in MCGA). The standalone function-$00 session stops at that
continuation without executing it. It retains each typed external BIOS result,
and models only the first query's returned AL write to the verified driver-
local cache. On mismatch it applies the proven local AX zeroing and stops at
the RET opcode (`$1ea` / `$208`); it does not execute RET or claim a caller
return. It does not synthesize BIOS results or infer hardware behavior.
Spanish driver parsing retains its separate identity and has not been extended
by this English-only instruction check.

A separately hash-bound step advances from the mode-match target using only
the raw verify-query `CX`. EGA640's continuation prefix
`[$01eb,$01fd)` (18 bytes, SHA-256
`8dd5795f1822c4eda3f039dd2409feeafe139770e4aa782bbbbdfc70bb46cd95`) writes
zero to driver-local `$0192`, sets `BX=$72`, clamps `CX` to four, copies `CX`
to `SI`, and stops before `PUSH SI` at `$01fd`. MCGA's prefix
`[$0209,$021f)` (22 bytes, SHA-256
`a661c390d71832a868a237e975ba4a181d32e4914bd1b5bc0a86b1fb8ee4b0fc`) sets
`DI=$84`, clamps `CX` to eight, and decrements it into `SI`. Only `CX=$0001`
branches to `$023d`, where execution stops before the target. For every other
value, including zero, it sets `BX=$fa00` and `AX=$0001`, then stops before
the private `INT $92` opcode at `$021f`. No stack write, video I/O, INT $92
dispatch, handler result, or graphics effect is modeled.

EGA640's next prefix `[$01fd,$0207)` (10 bytes, SHA-256
`eea3f3e5c3ee34063ddb6aba69216ef578da41d9799d20da871fa3de40613795`)
executes `PUSH SI`, `DEC SI`, and its conditional branch. The session requires
an explicit SS:SP input and records the pending little-endian word write at
`SS:(SP-2)` with 16-bit SP wrap; it does not mutate memory. For a one-count
input, execution stops before `POP AX` at `$022e`. For every other count,
including zero, it stops before VGA `OUT DX,AX` at `$0207` with `DX=$03ce` and
`AX=$ff08`. Neither the port write nor its hardware effects are modeled, and
the one-count path does not read the caller's stack. On that path, the exact
seven-byte prefix `[$022e,$0235)` hashes to
`95351aea2a6e098b77833519af453ff759b1ceb9d68f14ebf225dc1f623110ef`.
`POP AX` consumes the value from the immediately preceding local push and
restores the supplied SP; execution then stops before the DS-relative store
to `$008a` at `$022f`. With explicit DS input, the following five-byte span
`[$022f,$0234)` hashes to
`a02ba4468a67b0925404cee676b85998fd85097bac82e4a05dba50a54bf154ef`; the
session records the pending byte write of AL to DS:$008a, sets `AH=$04`, and
stops at the RET opcode `$0234`. It does not mutate memory or read the caller
stack/RET destination; no return is claimed.

The EGA640 multi-count prefix `[$0207,$022e)` (39 bytes, SHA-256
`dab8f18d22093825280d90c323e994d8c1ee8a8cb3d8eb321cd4d4dc16a09a50`)
is now modeled for the bounded loop after an explicit `DS` input. It records
the ordered `DS:$008e` and `DS:($008e+SI)` bytes, descriptor words at `DS:BX`,
and the `ES:0000` `$1f40`-byte zero-fill for each selected plane. `ES` begins
at `$a400` and advances by `$0400`; `BX` advances by four. At most three
iterations are admitted for nonzero counts because the preceding function
clamps the requested count to four and the stack prefix decrements it before
this loop. `DI` ends at `$1f40`, `CX` at zero, and `SI` at zero. A zero `CX`
decrements to `$ffff` and is rejected as outside the
bounded step. After the loop, execution stops at the balancing `POP AX`
`$022e`. Both EGA count paths now
consume their immediately preceding pushed value, restore the supplied `SP`,
and, with explicit `DS`, record the `$008a` byte write and `AH=$04` through
the RET opcode `$0234`. An exhaustive raw-byte scan of the hash-admitted
EGA640 leaf found no `E8 rel16` encoding whose target is function-zero entry
`$01c8`; this does not exclude indirect dispatch or callers outside this
driver. The session accepts the near-RET word only as a typed stack
observation at the exact `SS:SP` restored by the local POP, then records the
16-bit `SP+2` effect without interpreting or executing the supplied return
IP. The outcome records the outgoing `$ff08` write to VGA port `$03ce` at
`$0207` as an I/O intent; no device response or graphics effect is inferred.
These local effects are driven by the typed BIOS `CX` scenario input, not
captured runtime observations.

The read-in-place loader audit additionally binds `$02cf..$031b` (file
`+$01cf`, 77 bytes, SHA-256
`5c7f7ec03aa3109d4df2fbdec457ca7e2be412fc9d818bd07252a039fb8c6671`)
and the vector-install request `$0207..$020d` (file `+$0107`, seven bytes,
SHA-256 `3ddea3ddd44ab8bff9643c6f3d0bf0d46ef382aabdc799a0e4858ce84748eb09`).
The loader checks the read carry flag but does not compare returned AX with
the requested length. A carry-clear short read therefore does not establish
an exact loaded driver, even if the original caller proceeds to install its
vector. Native ownership must retain the actual loaded range and require the
complete identified leaf before dispatching a recovered driver routine.

Both identified drivers' function `$13` contains the same 14-byte routine
(EGA file `+$0d37`, MCGA file `+$0905`, SHA-256
`3bc140d91abbde582da6b63df063ad9ca92aeea2fd74d285d5eda8e9aa24f440`).
It polls status port `$03da` until bit `$08` clears and then sets. These reads
remain external device inputs. A standalone session now hash-binds this span,
accepts ordered raw port-byte observations only at the reached first/second
poll addresses, and stops before the function's RET. It neither reads the
VGA port nor manufactures a value. The MCGA dispatcher also has a conditional
postlude at file `+$0012`, 19 bytes, SHA-256
`b730298f05c412e926887cdef49cfed19e5c4aac7e211cecdaa95a1d17fac316`:
nonzero driver cell `$01e5` invokes `$0d22` before IRET. A completed retrace
poll alone therefore does not establish a completed MCGA interrupt return.
No device values, selected driver, or callback result are inferred here.

A separate hash-bound interrupt session now connects a typed request at the
title wrapper's `$0127` (`AX=$0013`) to the exact driver table entry and
function `$13` poll loop. The EGA dispatch prefix at file `+$0000..+$0012`
hashes to `a7d507882cf6bfe5b51db64b2dfb3ea8dd66f9d032b52622af2edac0a5ba81aa`;
its handler table begins at `$0020`, and IRET is at `$0012`. MCGA's prefix
through its conditional IRET (`+$0000..+$0024`) hashes to
`e61647601d433d528ab51403c7a73371d58bdbfe0bd25789e936489844f3630f`; its
handler table begins at `$0032`. After the poll, the session records the
hash-bound local zero store at driver `$01e4`, accepts the byte at `$01e5` as
an explicit input, and stops at IRET when that byte is zero. A nonzero byte
continues into the separately hash-bound callback prefix `[$0d22,$0d35)` (19
bytes, SHA-256
`4a470e322e180bdecc72bee6717ea0452be755951694ef22cfdd85c76763de56`). Its
first typed read is the byte at CS:`$0c88`, requested by `$0d22`: nonzero
branches to `$0c94`; zero reaches the word comparison at `$0d2d`, CS:`$0d18`.
That second value branches to `$0d10` when zero and falls through to `$0d35`
otherwise. The `$0c94` continuation is separately bound to `[$0c94,$0ca2)` (14
bytes, SHA-256
`91446b8b0a3831742642aa0595e2f78301c3e35f5eb6bebf33afa0189070e0ed`). It sets
CS:`$01e4` to one and accepts a typed word read from CS:`$0c92` at `$0c9a`. A
zero value enters the exact eight-byte register-save prefix
`[$0ca2,$0caa)` (SHA-256
`c90ef65a769b324457f6bc0e6f81080f22469104f0b043e68ab26567ebe28e02`). Given
explicit registers and `SS:SP`, the session records the ordered `PUSH DS`,
`PUSH ES`, `PUSH DI`, `PUSH SI`, `PUSH DX`, `PUSH CX`, `PUSH AX`, and
`PUSH BX` writes and stops at `LES DI,[CS:$0c8c]`. The exact six-byte local
continuation `[$0caa,$0cb0)` (SHA-256
`92199fd27b5088357175f6a411260f71fb0a76e84be89e97d495671bcfd700f4`) accepts
that typed far pointer, records `ES:DI`, pushes `DI` to the same owned stack,
and stops before the first descriptor-word read at `$0cb0`. The continuation
`[$0cb0,$0cd5)` is 37 bytes with SHA-256
`13c1a9d77ce02dfcc56d498a528a051e37c5a12698254e70c1208b4160e74f7c`.
Statically, it saves the first three bytes at `ES:DI`, sets `DS=ES`, and copies
`3*CL` bytes from `ES:(DI+3)` to `ES:DI` with `CLD; REP MOVSB`; it then writes
the saved three bytes at `ES:(DI+3*CL)`. `CL` is the byte previously set at
`$0ef9..$0efe` from the low byte of the word at the caller record's `ES:BX+4`
minus one, so the local touched span is at most 768 offsets (`CL+1` three-byte
slots, with `CL` in 0..255). With an in-range buffer this is a left rotation
of its first three-byte slot to the end of that span; this structural reading
does not establish the caller field's semantic meaning. The driver supplies
no bound check for the far pointer or the target buffer extent, and a base
offset above `$fcff` can wrap the 16-bit string offset. The 768-byte arithmetic
ceiling therefore does not prove the actual buffer is safe to access. The next
instruction starts VGA status-port polling at `$0cd8`; the later palette loop
restores the caller's saved `SI` offset while `DS` still equals the target
buffer's segment, then reads that byte stream and writes the VGA DAC. This static
profile does not execute those device operations or admit descriptor bytes as
runtime evidence. A nonzero value
executes the hash-bound decrement/jump `[$0d11,$0d18)` (7 bytes, SHA-256
`ac86356c47ac73bde697d8ca755674ac5b0847c8f18a82e5bc8b821140359ef4`), then
the flag-clear/RET prefix `[$0d04,$0d11)` (13 bytes, SHA-256
`e8dfe66cd147eb9087b4d06a5f7b2d1923da7f5a7878663a97dbd0e09cd98473`). The
session records the 16-bit decremented counter, clears `$01e4/$01e5`, and stops
at RET `$0d10`. Like the later callback RET at `$0dca`, this returns to
`$0024`, the return address of the dispatcher CALL at `$0021`; this destination
is statically hash-bound, not a captured stack observation. The `$0d35`
continuation is now bound through its first flag write: `[$0d35,$0d54)` (31
bytes, SHA-256
`64b62dfa3070346ec8c3be344e278d9da3196949f56c66fafb722d0f3314ad5d`). The
session records CS:`$01e4=1`, then accepts explicit register values and SS:SP
at `$0d3b`. It records the nine ordered 16-bit stack writes. A fresh word read
at CS:`$0d18` loads CX at `$0d44`; a typed far pointer read at CS:`$0d1a` loads
DS:SI at `$0d49`. The typed word at DS:`SI+8` at `$0d4e` selects `$0d54` when
zero or `$0dad` when nonzero. These values are scenario inputs, not captured
title-runtime observations. At `$0d54`, a second typed far pointer from
CS:`$0d1e` loads ES:DI. The callback span `[$0d54,$0d69)` (21 bytes, SHA-256
`46bff2ad876711a99fe2de1331a888ba00255f5a3fcf1e5eb5b8e385af5c96cc`) then
reads the byte at DS:SI at `$0d59`: 1 selects `$0dcd`, 2 or 3 selects `$0dcb`,
and 0 or 4..255 selects `$0dad`. The authenticated loop body
`[$0dad,$0db5)` (8 bytes, SHA-256
`04de57200f0abc417bc2ed36052791161e8430819c378f87db5f2a8878a102a6`)
decrements the typed word at DS:`SI+8`, advances SI by `$0c`, and decrements
CX. The model records these as explicit memory/register effects and reaches
`$0d4e` for a nonzero CX or `$0db5` for zero. The two-byte span
`[$0dcb,$0dcd)` (SHA-256
`576c81f81d170ff0d2580e411b96e98c074321d8ff24b5d9d9a9f311b8a30d39`) jumps
to `$0e46`, also recorded as a boundary. These scenario inputs do not establish
runtime values. The authenticated setup span `[$0e46,$0e71)` (43 bytes, SHA-256
`8e9f07aba6a866c0c1ebd9192f5191d9b9c13608d07c74927adf6f1731cf4a3d`) accepts
the descriptor byte at DS:`SI+2` at `$0e49`, the byte at DS:`SI+1` at `$0e55`,
and the word at DS:`SI+6` at `$0e62`. With `h` and `w` denoting those bytes,
`limit` the word, and `video` the previously supplied ES:DI pointer, its local
effects produce `CX=3*(h+1)`, `SI=video.offset+3*w`, `DI=SI+0x900+3*w`,
`DX=limit`, and `DS=AX=video.segment`, with 16-bit register wrapping. It stops
at `$0e71` before reading DS:`SI+0x600`. The authenticated loop span
`[$0e71,$0e8f)` (30 bytes, SHA-256
`23e2eb1588993fbf470114728fb5a7969573135dcd191a8812b82ea28d75fe51`) now
accepts the byte at DS:`SI+0x600` at `$0e71` and the word at DS:`DI` at `$0e77`.
A carry from their word addition, or a sum at least `DX`, selects the reduction
route; a non-carrying sum below `DX` proceeds to the word write. The reduction
route reads DS:`SI+0x300` at `$0e7f`, then accepts the byte read/modify/write at
DS:`SI` at `$0e83`. It adds the supplied density byte, subtracts `DX` from
`AX`, and repeats that byte update while `AX >= DX`. The word write at `$0e8b`
records ES:`DI`, then advances `DI` by two, `SI` by one, and decrements `CX`
through the `$0e8d` LOOP. Each transition is bounded; the model returns to
`$0e71` for another pixel or stops at `$0e8f` before the saved-register pops.
These are scenario inputs, not captured title-runtime observations. The local
epilogue `[$0e8f,$0e9c)` (13 bytes, SHA-256
`814984d5a32a5352b29097d23ace8eece29207312cf71f8e9d8ed494c6d217ff`)
accepts the two SS:SP words consumed by POP SI/POP DS as explicit observations,
then accepts the descriptor word at restored DS:`SI+0x0a`. It records the
16-bit decrement; a zero result clears DS:`SI` before the local JMP at `$0e99`
reaches boundary `$0d6a`. The hash-bound palette-descriptor prefix
`[$0d6a,$0d82)` (24 bytes, SHA-256
`a833f1826f7252c09cebd89a0ebbd5a80e11d0fd6e913e26f30383e3bb4be228`)
increments DS:`SI+3`, clears it when the incremented byte exceeds the count at
DS:`SI+2`, sets `CX=count+1`, loads the source index from DS:`SI+1`, and sets
`DX=$03c8`. The authenticated `$ee` at `$0d82` records an `OUT DX,AL`
effect at port `$03c8` with the supplied AL value, without writing to hardware.
The model then stops at `$0d94`, where the local poll span `[$0d94,$0d99)` (5
bytes, SHA-256
`e18d42465d19b1d9e34ae1529f154742a8f6815863fa90a6f589099fab753594`) accepts
explicit VGA status-port `$03da` reads; bit 0 clear loops at `$0d94`, and bit 0
set advances to `$0d99`. The saved-register and pointer-arithmetic span
`[$0d83,$0d94)` (17 bytes, SHA-256
`aa90f0362964c219d1d6f47b40f1c901ca310ea9b44333c748439b27c5954245`) is
authenticated; PUSH DS/SI and the instruction-by-instruction arithmetic are
not separately represented. On the set branch, the model records DX=`$03c9` and accepts the
fresh far pointer from CS:`$0d1e` at `$0d87`. It computes SI as pointer offset
plus three times the palette index, with 16-bit wrapping. At `$0d9b`, `$0d9d`,
and `$0d9f`, source bytes are accepted per bounded step; `$0d9c`, `$0d9e`, and
`$0da0` record the corresponding writes to port `$03c9`. The authenticated
transfer span `[$0d99,$0da3)` (10 bytes, SHA-256
`46b49bd4fcc7c6e76905a9e9ac35ee4af22d0419f698e5094e475b1a9054c014`) contains
three source-byte/OUT pairs per CX iteration; the model currently records the
three pairs per CX iteration. The `$0da1` LOOP records the CX decrement and
returns to `$0d9b` or reaches `$0da3` when the descriptor count is exhausted.
At `$0da3/$0da4`, the SI/DS POP words are explicit SS:SP observations. The
word at restored DS:`SI+4` is accepted at `$0da5`, incremented, and recorded at
DS:`SI+8`; the outer CX POP at `$0dac` is also explicit. `$0dad` decrements
DS:`SI+8`, advances SI by `$0c`, and decrements CX, reaching `$0d4e` for another
descriptor or `$0db5` when CX is zero. The authenticated restore span
`[$0da3,$0db5)` (18 bytes, SHA-256
`56a3162a4f2fa14b92c84e13bac182325373e8bade15a998f5dc82f2ed660e45`) does not
include the register pops beginning at `$0db5`. This does not claim a
relationship between the explicit stack words and the earlier `$0d3b` register
save. The nine POPs at `[$0db5,$0dbe)` (9 bytes, SHA-256
`d07d0c9e1774ee9e4716a0fcc0419979823a28305d91a8fa873b549dd395f076`) accept
ordered SS:SP words for BP, BX, AX, CX, DX, SI, DI, ES, and DS. The following
hash-bound span `[$0dbe,$0dca)` (12 bytes, SHA-256
`e418fe4a6546f6a404ab3307dcb7440f50df2d24be4db85ca5db5f3fb0957e0c`) clears
CS:`$01e4` and CS:`$01e5`, then reaches RET `$0dca`. The hash-bound MCGA
dispatcher prefix `[$0000,$0025)` (37 bytes, SHA-256
`e61647601d433d528ab51403c7a73371d58bdbfe0bd25789e936489844f3630f`) contains
`CALL $0d22` at `$0021`, whose sequential return address is `$0024`. The model
therefore reaches the callback-path IRET boundary at `$0024` after RET, and
accepts IRET there. This static return path does not establish dynamic
reachability or the scenario's SS:SP values as captured runtime state. These
are scenario inputs, not captured title-runtime observations. The caller
frame's IP must be `$0129`; its
CS and FLAGS remain explicit inputs and are returned verbatim on the IRET path.
The outcome records only direct local register effects and
supplied port reads. The standalone session does not authenticate an IVT vector, assert
which profile was installed, or establish that title execution reached this
handler or a real handler return.

The same hash-identified `MILL.COM` contains a distinct sound-effect choice
routine at loaded `$0511..$0574` (file `+$0411`, 100 bytes, SHA-256
`f9e63fc4c7c590fc57abef4a0154a2399f714951c787f98d2f7d64eee86a7434`). Its
literal prompt admits only input values `$00`, `$01`, and `$02`; after a
nonzero value it adds `$02` before indexing the original word table at `$066e`.
Thus the source table slots are `$00` `sibm.drv`, `$03` `ssbl.drv`, and `$04`
`scvx.drv`. The six-name byte table `$062a..$065f` (54 bytes, SHA-256
`a5a3260fdf7a7018df0f34b0e9ba6f74a03e157f6d97cfb8f2f70407d8791185`) and
the seven-word table `$066e..$067b` (14 bytes, SHA-256
`c49071bf0db7a712437ca74d2e9effe9222665f2ab154db1f5d748f540e10ef8`) are
both parser-validated. `srol.drv` remains the literal table slot `$02`, but
is absent from this supplied archive; it is recorded as missing rather than
being aliased to another driver.

The supplied `SIBM.DRV` (2,871 bytes, SHA-256
`f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1`),
`SSBL.DRV` (9,194 bytes, SHA-256
`be5a00e0b71d893a3aeaaa1127b1e5b870fe734dc876e636c6a933b6444f1b72`) and
`SCVX.DRV` (4,053 bytes, SHA-256
`99e110b91534206a6b83680a3e11cceadd0e5ddf863560aed53dcbd2c49df7c4`) are
admitted as selectable external sound-driver leaves, by full content identity
only. This admission does not parse or execute their private ABI, perform
sound playback, invent hardware routing, or admit an `SROL.DRV`/matching-name
substitute.

Project Eon has a corresponding narrow, test-covered sound-selection session.
It accepts only character bytes `0`, `1`, and `2`, exactly once, and exposes
only the proven original filename/table-slot pairs `sibm.drv`/`0`,
`ssbl.drv`/`3`, and `scvx.drv`/`4`. The runtime carries a tiny immutable
descriptor (original filename, byte count, SHA-256, and admitted kind) for the
three independently hash-identified supplied leaves. Literal choice `0` can
now enter the same bounded `MILL.COM` file-loader model as choices `1` and `2`;
it derives the original filename address `$062a`, slot `$00`, and exact SIBM
leaf length before accepting a complete read. The loader checkpoint stops at
the unresolved driver-initialisation boundary after the source-derived parent
stack and literal child EXEC request. It does not mean SIBM was initialized
and supplies no sound playback or hardware result. This is deliberately not
an audio-device selector: no host hardware is inspected, and no selection is
presented as a completed driver initialization.

For the three hash-admitted driver choices, the normal launcher route
now creates one explicitly **Eon-owned compatibility process** at DOS code
segment `$e000`. This segment is labelled `eon_compatibility_process` in the
runtime checkpoint; it is neither an observed original process allocation nor
parity evidence. Its only purpose is to let the native engine begin the
already proven deterministic loader route after the user's literal original
selection. The parent stack value at `$032f/$05f7` is now derived for Eon's
compatibility process from the exact English `MILL.COM` source. This is
labelled `eon_source_derived_compatibility`, not an external DOS observation.
Later DOS/BIOS/vector, private-interrupt, rendering, audio, and gameplay
results remain separate boundaries.

For reproducible native-boundary diagnosis, `--native-step-diagnostics-json`
may be paired with `--native-startup-input 0|1|2`. The option accepts exactly
one literal chooser byte and exits after the first bounded native pass; it is
not a general input, capture, replay, emulator, or observation-injection
interface. With exact English DOS media, choice `1` now follows the
source-derived parent stack through the literal `TITLES.EXE` request and stops
at the first unresolved private INT `$91` result in title initialization.

The Eon virtual-VGA count-one path already creates a separately provenance-
tagged result for that first INT `$91` and commits its hash-bound driver and
caller stores atomically. `record_eon_virtual_vga_private_int91_return` now
continues only the Eon-native title session to the selected, hash-bound local
mode call. It leaves the observer-only result fields untouched; the following
mode-specific INT `$91` remains an explicit boundary. This does not claim an
original BIOS result or a playable title.

The selected external-driver continuation is now a separate hash-admitted
native recomp session. `MillenniumDosSoundDriverLoadSession` requires the
complete English `MILL.COM` identity and either exact `SSBL.DRV` or
`SCVX.DRV` identity; character `1` may bind only SSBL and character `2` only
SCVX. It records the caller's instruction-defined byte write at `$068a`
(`3` or `4`) and derives the original filename address `$0645` or `$064e`.
It then admits only this ordered DOS loader path: open result at `$02d2`,
seek-to-end at `$02eb` with the same observed handle and exact leaf length,
paragraph allocation at `$02fa`, rewind at `$0309`, complete read at `$0313`
with the same handle, and close at `$0319`. Carry set, a changed handle,
nonzero rewind position, a short read, or a length different from the
hash-identified leaf is rejected. In production,
`MillenniumDosCompatibilityRunner` services only the deterministic file
operations against that already authenticated immutable leaf. Its private
handle is native engine state, not captured DOS evidence. Its bounded native
paragraph arena allocates the exact rounded-up leaf size without overlap and
labels the resulting segment as compatibility provenance; the segment is an
Eon address-space key, never a claimed DOS capture. One tick performs open,
exact-length discovery, arena allocation, rewind, complete read, atomic byte
commit, close, process-local INT 95h vector installation, then applies the
hash-bound source-derived parent SP. Arena exhaustion,
zero/overflowing requests, and detached sequences fail without partial state.
The vector installation is a native compatibility operation: hash-verified
`MILL.COM:$02fe` leaves DS at the driver allocation, `$0234` zeros DX, and
`$0236..$023a` selects `AX=$2595; INT $21`. The tick requires the destination
segment to belong to its arena and atomically installs offset zero and that
segment at Eon's segmented `0000:$0254..$0257`. This is not an observed DOS
vector or a call to the driver. Repeated ticks after the source-derived stack
step leave sequence and memory unchanged. Parent EXEC success and child entry still
require their respective compatibility contracts.

The source profile locks the complete 1,445-byte `MILL.COM` by SHA-256
`4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e`, confirms
`MOV SP,$0100` at COM entry `$0100`, and confirms the near `CALL $031c` at
`$0240`. That active call contributes one return word at the helper's
`MOV [$05f7],SP` at `$032f`, deriving `$00fe` for Eon's compatibility process.
Earlier helper calls return and the inspected push/pop pairs balance. The
profile makes no claim about DOS's initial PSP stack, actual DOS memory layout,
or a captured runtime SP.
Reset destroys the generation-owned arena, and revocation
prevents its state or allocator from being reached.

Only after the exact read result does the session expose byte effects for the
original leaf at observed allocation segment offset zero. These are transient
runtime-memory effects, never writes to the archive or game-data directory.
The following vector installation is exactly `$0239`, `AX=$2595`,
`DX=0`; it follows the source-level INT 95h vector request but does not claim
DOS accepted it or execute driver code. The common EXEC helper applies the
source-derived parent SP at `$032f/$05f7`, records the three original
parameter-block segment words `$067e/$0682/$0686` from explicit CS, and stops
at the literal title request `$0336`, `AX=$4b00`, `DX=$068f`, parameter block
`$067a` (`TITLES.EXE`). Reaching `title_exec_requested` remains the stop point
for the observation-only request/tick path. The separately documented Eon
COM compatibility path is entered only by the active session driver. This
request is not an EXEC return, title frame, driver initialization callback,
audio capability, or later game handoff.

The native tick records only the literal parent-side EXEC request. It does
not produce an observed child-process result. The 28 original bytes at file
`+$021c..+$0237` (runtime `$031c..$0337`) have SHA-256
`9cc0adcb9586fa4913bdd6ced15d67e807245b4d4bf88d67c88b49e72857c9a3`.
In particular `$032f` is `MOV [$05f7],SP`, storing the source-derived
compatibility register, not a read of a previously saved stack word. The
exact CS parameter words,
`BX=$067a`, caller DX `$068f`, and literal AX `$4b00` define the request.
No child allocation or title session is published at this boundary.

`MillenniumDosTitleExecEntrySession` revalidates the complete supplied
`MILL.COM` and `TITLES.EXE` identities. It accepts only an explicitly
observed child-process-entry record carrying the parent request tuple,
child `IP=$0100`, a nonzero child code segment, the observed initial
`SS:SP`, and a monotonic sequence later than the parent EXEC request.
Merely requesting EXEC does not create this record and is never reported as
EXEC success. Once the actual child entry is observed, the production
coordinator loads only the exact hash-verified 7,022-byte child at observed
`CS:$0100`, applies the prefix's `PUSH CS` word at `SS:(SP-2)`, and executes
the hash-bound prefix and local `$1b80` startup through its first private
`INT $91` request. Child bytes and stack write are one atomic memory batch;
an overlap, stale sequence, or rejected batch leaves the boundary and memory
unchanged. The observation and transition do not infer DOS's parent return,
PSP, environment, allocation extent, or private interrupt result.

The seven hash-bound bytes at `TITLES.EXE+$0000..+$0006` are
`0e 1f 0e 07 e9 79 1a` (SHA-256
`f68952a9bbb82fa876f35aa293b010e2fb0be9f2814c77d2f8604391716ccd07`):
`PUSH CS; POP DS; PUSH CS; POP ES; JMP $1b80`. This remains a bounded local
instruction model, admitted only after an observed process entry with its
stack tuple. The hash-bound title-initialization session continues through
later private-interrupt, BIOS, DOS-memory and file boundaries only when their
results are separately supplied; those scenario inputs do not establish a
reachable DOS child or authorize crossing any unobserved boundary.

#### Explicit Eon-owned COM compatibility path

The active native session driver has a separately typed Eon compatibility
path from the exact English `$0336` title EXEC request to the first private
`INT $91` boundary. It admits only the complete 7,022-byte `TITLES.EXE` leaf
with SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`; it
does not construct or expose a `MillenniumDosTitleExecProcessEntry`, an
observed child checkpoint, or a DOS EXEC return.

Its explicit Eon process contract allocates one 4,096-paragraph (64-KiB)
process segment and a separate two-paragraph environment block from the title
compatibility arena. The first allocation begins at Eon segment `$3000`; the
environment begins at `$4000`. Eon initializes a minimal PSP at process
offset `$0000..$00ff`: an `INT 20h` stub at `$0000`, end-segment word at `$0002`,
environment segment at `$002c`, and empty command tail at `$0080..$0081`;
other PSP bytes are zero by this contract, not recovered DOS values. The empty
environment is two NUL bytes. The exact leaf is mapped at `$0100`. Entry
registers are `CS=DS=ES=SS=process segment`, `IP=$0100`, `SP=$fffe`, with a
zero return word at `SS:$fffe`. The exact seven-byte prefix then pushes CS at
`SS:$fffc`, sets DS/ES to CS, and jumps to `$1b80`.

These are Eon-owned compatibility semantics, not an inference that a historical
DOS allocator chose segment `$3000`, that the original PSP/environment had
these bytes, or that DOS accepted EXEC. The path intentionally does not model
inherited handles, DOS vectors, PSP termination/parent state, a parent EXEC
return, or the private handler's `INT $91` result. Generation-owned state is
revoked/reset with the runtime. The distinct
`MillenniumDosTitleCompatibilityRuntimeCheckpoint` reports this provenance;
`millennium_dos_title_exec_entry_checkpoint()` remains the observation-only
path. Driving the native session can reach the first request at wrapper
`$0122`, interrupt instruction `$0127`, function `$0000`, record
`CS:$1ac4`, and stops there without inventing a return. This boundary does not
implement the private result or create a playable title.

The public Millennium DOS session driver owns only the selected sound-driver
compatibility service and separately admitted local sessions. It reports `external_observation`,
`step_limit`, `failed`, or `inactive` rather than fabricating a private ABI or
BIOS return. The standalone mode-1 title-initialization model copies its
complete original palette and stops at the distinct BIOS request `$0fd8`; it
does not imply that production reached the title or that the post-library
vector setup or BIOS operation executed.

The next deterministic native continuation is documented in
[Millennium DOS native title initialization](MILLENNIUM_DOS_TITLE_INITIALIZATION.md).
The second descriptor's typed `$13e9` byte continuation now reuses the
hash-bound nine-byte `$13e9..$13f1` span (file `TITLES.EXE+$12e9`, SHA-256
`ed46676eb54a03e725cbb96371e4fd13852a350ba5b027e5c59dda07c78b8ecf`).
An explicitly supplied byte is incremented modulo 256 and stored at
`CS:$1389`; the native session stops before the next read at `$13f2`.
On the corrected second-descriptor test route that read names `$32a1:$000a`.
The input remains a raw typed observation, with no inferred OS result or
graphics meaning; arithmetic test values are not capture evidence.
The subsequent second-record payload route is invocation-specific through
the existing decoder. Its exact `$13f2..$1427` setup (54 bytes at file
`TITLES.EXE+$12f2`, SHA-256
`49b3ef2683a584b6239f382c4dcefd93171d0839f706f9eb79aac1b64b896f61`)
loads the destination from `$010c/$010e` and record pointer from `$138c/$138e`.
Lookup BX is the normalized source offset plus five, not a constant eight;
this also corrects the admitted `$32a1:$0006` record to lookup base `$000b`.
Second-record decoding stops before `$1488` postprocessing, and its nonpayload
branch stops before `RET $1405`. No third iteration or first-record caller
return is assumed. See the title-initialization document for provenance and
the distinction between genuine code and synthetic arithmetic observations.
The standalone initialization entry model executes the exact `$1b80..$1b95`
register setup and collapses the byte-verified `$0122` preservation wrapper
into its known function-$00 `INT $91` request. Its checkpoint stops before
the private interrupt returns and explicitly leaves the original stack
storage unmodelled. The production runtime currently stops earlier, at DOS
EXEC.
An exact typed return at `$0129` can continue through the 29-byte
`$1b98..$1bb4` local path. Raw AX/FLAGS are retained; the instruction-defined
word/byte writes commit atomically to scenario memory, and AH selects
the `$1bad->$1ac6` or `$1bb2->$1ada` call boundary. Neither callee executes
without separate evidence.
Both selected callees then have exact native prefixes: `$1ac6..$1ad0` and
`$1ada..$1ae4` load function `$0004` with record `CS:$1ac5` through the same
private wrapper. Eon automatically reaches that second `INT $91` boundary and
stops before its result; the following `$044c`/`$0487` calls remain unknown.
An exact second result can now enter those calls: `$044c` writes `$0107 := 1`
and prepares the first RGB-triplet BIOS request at `$046d`, while `$0487`
prepares the first indexed-palette BIOS request at `$0497`. Both code spans
and their original lookup tables are hash-bound. Only known register bits are
published, and execution stops before the first `INT $10` result rather than
assuming a BIOS palette effect or completing either loop.
The typed BIOS continuation now admits all 16 ordered results per selected
route. It rereads each next table element from the exact verified title image,
retains every raw AX/FLAGS pair, and commits only the final proven `$0107`
byte or mode-two `$010a := $b800` word. Both paths then join at the exact
`$1bb8 -> $1b1f` DOS allocation call. The native continuation now observes
the exact ordered `INT $21` services `$4a`, `$48`, `$49`, `$48`, and `$48`,
retaining raw AX/BX/FLAGS/carry results. It commits only the original writes
to child words `$1aa2`, `$010e`, and `$0112`. Either buffer-allocation carry
follows the proven error return and caller write before stopping at `$1c6a`;
two carry-clear results continue through DS/DX setup and stop at the next DOS
file-open request `$1af9`. The `$1b1f..$1b61` span hash is
`62bb857bf927ca3392900f9a8f26b9ab23f0780cd84c0ccf248f084e17c02ba7`.
No DOS allocator, file result, PSP, or memory-control block is inferred.
The next typed continuation verifies the original NUL-terminated `title.lib`
name at `$0e4e`, observes open `$3d00`, seek-to-end `$4202`, and close `$3e00`
results, and retains every raw AX/BX/CX/DX/FLAGS/carry value. Open or seek carry
stops at the proven `$05a3` error target. On success the exact helper computes
`(seek_AX + $0f) >> 4` with 16-bit arithmetic, ignores the close result as the
original does, and reaches the sized allocation request at `$1b64`. The helper
hash is `4fd3a9694c9ea36d7baf33607ed0b70ac764bb1f27bb6b686c3401bce5ef6b3d`.
No host file operation, file bytes, DOS handle, read call, or allocation return
is synthesized.
The sized-allocation result now connects to the exact `$1b62..$1b7f` tail.
Only its carry-clear segment is admitted as the `TITLE.LIB` buffer; the
following one-paragraph and temporary allocate/free results remain raw typed
observations because the original does not test their carry flags. The loader
then observes its own `$3d02` open, nine bounded `$3f` reads and `$3e` close.
Carry-clear reads copy only the corresponding bytes from the independently
manifest-verified 18,907-byte English `TITLE.LIB`; returned length is bounded
by request, remaining source, and observed paragraph capacity. No bytes are
invented for carry-set or zero-byte reads. After a loaded six-byte header, the
exact relocation stores count `$0026` and the normalized directory pointer
`base+$0481:$0003`. The loader/relocation code hash is
`63d5b5a645879a0a79ed0a7c880051e98ddf62b91f07616c0a72d035ee9581cf`.
Mode one additionally stores the proven `$0e59` pointer and clears
`$014c..$044b`. The original `$0f9e` LDS restores library-base:$0006;
the header word at file `+$0020` is `$25d7`, so `$0fc6` copies the bounded
768-byte range `[$25f9,$28f9)` into that child range. The earlier `$4865`
overread claim came from retaining the directory pointer across LDS and is
incorrect. The source palette SHA-256 is
`b6dd34314102e429fdd98390b1fda27d3ea94d16bfcefa2983e3e319a2a20eae`.
The palette path at TITLES.EXE file `+$0e6b`, 115 bytes, hashes to
`ae8442b1bbef14712cd11183209f523f1d37b861d0d01ee2c60df7eabfbbef86`;
file `+$0ec8`, 22 bytes, hashes to
`82a8f977cb2d26c2699e362afb25e7472edc50abc5359152327a765d54322215`.
The complete 116-byte `$0f6b..$0fde` span, including RET, has SHA-256
`06323277c5dc901ffa5fa711f7e85ba1f4b27c71552f84440c5f4ba1f285b91e`
and is required by the native session constructor.
The native path stops at BIOS INT $10/$0fd8 with AX=$1012, BX=0, CX=$00ff,
ES=child CS and DX=$014c. Only an external typed result at `$0fda` permits
the original return to `$1bef`; no visible palette or BIOS success is claimed.
The later mode-one selector `$1bfb..$1c09` (file `+$1afb`, 15 bytes,
SHA-256 `b4c5b260c0b7061bc5c179aafb00bdf53a6be8252985cea8d305ed389724d663`)
calls `$1ac6` at `$1c07`. Its repeated BIOS palette loop uses the current
owned child palette copied above, not the initial TITLES.EXE RGB bytes.
Mode-one descriptor translation `$149f..$14dc` (file `+$139f`, 62 bytes,
SHA-256 `42a404d94066eaf9e459169575427bb04a594c88fc1b683db6e3574e32b39e5a`)
maps the 368 decoded bytes of each of the 37 genuine records in place using
its record-specific library table. The native finite-step driver validates
loaded-prefix bounds, exact segmented ownership and initialized source bytes;
its successful final return is `$1967`. The preceding BIOS/private returns
remain explicit inputs. Regression inputs exercise those contracts without
claiming captured driver execution or a displayed frame.
For non-mode-1, the separately hash-bound epilogue returns to its proven
`$1bec` caller and reaches call `$1bef -> $1aac`. Eon stops before that setup
callee; mode one reaches that caller only after its separate palette BIOS result.
The non-mode-1 setup prefix is now hash-bound through DOS get-vector request
`AX=$3500` at `$10f4`. Its returned ES:BX and all later vector/BIOS effects
remain external typed boundaries.
The typed get-vector result now atomically preserves returned ES:BX in
`$10e6:$10e4` and reaches set-vector service `$2500` with `DS:DX=CS:$1124`
at `$1106`. On that exact result boundary, the owned DOS memory now records
the installed pointer at IVT cell `$0000:$0000`; it does not substitute the
earlier observed vector-zero value.
That set result is retained raw but otherwise ignored exactly; execution
continues only to the next get-vector request `AX=$3504` at `$110b`.
Its typed ES:BX result is atomically preserved at `$10ea:$10e8`; the native
path then stops at the matching `$2504` set-vector request at `$111d`. Its
exact result boundary records `CS:$1124` at IVT cell `$0000:$0010`.
The ignored `$2504` result returns through the owned `$1ab0->$10ec` call and
the observer-only route reaches the first BIOS `$15` request with
`AX=$011b`, `BL=$46`. This observation boundary remains separate from the
explicit Eon no-cassette compatibility path documented below.

The exact 20-byte local span `$1ab0..$1ac3` (file `+$19b0`, SHA-256
`d906f5ea65c61e2088536806bed607c85fc3937341b5e6b90d6d95e9f8c0b91c`)
contains two sequential `INT $15` instructions: `$1ab9` with
`AH=$01`, `AL=$1b`, `BL=$46`, then `$1ac1` with `AH=$01`, `AL=$1c`,
`BL=$46`; the routine returns at `$1ac3`. Its local continuation reads no
result register or FLAGS value before returning. This bounds the caller's
data/control dependency only. The separately hash-bound Eon no-cassette
policy supplies its documented absent-hardware result for these exact calls
and advances to `$1bf2`; that policy is not an original BIOS observation or a
claim of BIOS equivalence, and it does not establish a visible title.
The first BIOS return is now retained as raw AX/BX/FLAGS with explicit full
known masks on both requests. Only literal AH/AL/BL replacement is executed;
the path stops at the second BIOS request `AX=$011c` at `$1ac1`.
Its raw result is now retained and the owned call returns to `$1bf2`, stopping
before the next opaque setup callee `$11a7`; no callee effect is inferred.
The hash-bound `$11a7` callee is now local: it atomically establishes the four
cells `$118d/$1181/$1183/$1185` from proven literals and original image words,
returns to `$1bf5`, and stops before the still-opaque `$114e` call.
The `$114e` prefix now reaches a typed far-read boundary at `$115d`: two words
from `$0000:$0070` would be copied to `CS:$10dc`. No IVT contents, vector
replacement, or handler installation is invented.

#### Title timer and keyboard handler code map

The exact English DOS `TITLES.EXE` also admits the installed timer handler
`$11d8..$1241` (106 bytes, exclusive end `$1242`, SHA-256
`4823038dbdaa1fa5db9792968882757807766e982dcccb2757c5c58290e7211e`). It
updates owned title words `$1181`, `$1189`, and `$118b`, and byte `$10da`,
using `$1183` as a threshold and `$118d` as a branch flag. The standalone
`MillenniumDosTitleTimerEonCompatibilityService` now translates these local
effects only for the full hash-locked English executable and exact handler and
RET spans. It requires owned state, matching generation/segment and sequential
tick ids, then applies each tick atomically. It does not own cadence, an IVT,
BIOS state, or an SDL schedule. At rollover with
`$118d=0`, it calls the word at `$1185`; the exact `$11a7` setup initializes
that word to `$1178`, whose one-byte body is `RET` (SHA-256
`ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e`). The
handler returns through its own `IRET` epilogue and does not chain through the
saved timer vector at `$10dc/$10de`. The standalone
`MillenniumDosTitleTimerEonCompatibilityService` now translates these local
effects only for the full hash-locked English executable and exact handler and
RET spans. It requires owned state, matching generation/segment and sequential
tick ids, then applies each tick atomically. It does not own cadence, an IVT,
BIOS state, or an SDL schedule. This does not establish a visible transition
frame or original DOS timing.

The keyboard handler `$126a..$129d` (52 bytes, exclusive end `$129e`, SHA-256
`ddffb23923176ab10e635128aa0f8e876c71df299689c77d9d28e0a5807e563d`) reads
an 8042 scan byte, sets or clears `CS:$1a1c+scan`, stores the low seven-bit
scan at `CS:$10d9`, and far-jumps through the saved old INT 9 pointer at
`CS:$1266`. The local table writes are recoverable, but a direct SDL-to-table
adapter would be an Eon scan-code policy and would bypass that old-handler
chain. The body does not decode ASCII or extended-prefix sequences. No such
adapter or original IRQ invocation is currently admitted.

The Eon deterministic runtime now has a separate timer-vector policy at the
exact `$115d` boundary. It requires the admitted full title/hash spans, owned
timer setup words, exact loaded timer-handler/RET bytes, uninitialized IVT
`$70` cells, and pristine saved-vector bytes matching the loaded title image.
It declares a null prior handler as Eon policy, atomically writes that pointer to `CS:$10dc/$10de`, installs
`CS:$11d8` at `$0000:$0070`, sets `$112c`, and advances without appending an
original far-word observation. At `$12ad`, a second Eon policy requires the
exact loaded INT 9 handler bytes, uninitialized INT 9 IVT cells, and
hash-matching saved-vector bytes, records a
null prior handler as Eon policy, and installs the exact `CS:$126a` title
handler without invoking its IRQ chain. The selected video-mode call reaches
private INT `$91` at `$0127`. No policy value is recorded as an original
observation. The timer service still has no host-tick cadence or visible SDL
transition; the private interrupt result is unresolved.
That call now reaches its independent two-word far-read boundary at `$12ad`,
source `$0000:$0024`, destination `CS:$1266`. No vector words or replacement
are synthesized.
Once those words are explicitly observed, the exact `$12ad..$12bf` suffix
(file `TITLES.EXE+$11ad`, 19 bytes, SHA-256
`5f72f7b8f67574d774c5ba8e480cd8257accfab90651d94836d356edbe738861`)
copies them into `CS:$1266/$1268` and atomically replaces IVT cell
`$0000:$0024` with `CS:$126a`. The exact non-mode-1 caller prefix
`$1bfb..$1c04` (file `+$1afb`, SHA-256
`a111bf870ff60815e5d9f6a8c5d3a765335dcc8d77e1b0034b185b0872a3ec4d`)
then selects call `$1c02->$1ada`. The call is entered using the already
hash-bound `$1ada` contract. A fresh typed INT `$91` result and sixteen fresh
typed BIOS INT `$10` results are required; earlier observations cannot be
replayed as a second invocation. The deterministic return preserves the
mode-2 `$b800` write when applicable, takes `$1c05->$1c0a`, restores DS/ES,
and stops before `$1c0e->$135e`. That callee is the next opaque boundary.
Mode 1 has a separate palette BIOS boundary at `$0fd8` before this setup.
The `$135e..$1387` callee is now hash-bound as 42 bytes (file `+$125e`,
SHA-256 `c35f93db0d58443d76374684ed2c54ce78ddb7fc8e01ffa809026382450b4868`).
For the caller-connected non-mode-1 route it reads only the already-owned
second allocation cell, atomically writes the selected far pointer to
`CS:$1341/$1343` and CS to `$134b`, restores DS, and returns. The next exact
call `$1c11->$0ff3` is now entered. Its exact 16-byte prefix (file `+$0ef3`,
SHA-256 `d17cc200504c832c3062e1c6951c753a8819c0fd1255b7273c28b3fcf1f3e363`)
writes CS into request record `CS:$0fe9`, loads function `$0019`, and calls
the common private wrapper. The next exact boundary is the typed INT `$91`
result at `$0127`; neither its raw return nor service semantics are invented.
An explicit raw AX/FLAGS observation now completes both wrapper returns. It is
stored separately from the startup INT `$91` result, and the deterministic
caller loads AX zero before the next exact opaque call `$1c17->$1725`.
That call now follows its 27-byte hash-bound prefix (SHA-256
`646ada76ab8f0b370cd3e1f3001cf2e21a5105bbcf650cf6239bf801853754dd`)
into `$1390`. Its 26-byte prefix (SHA-256
`f6be40d902e1d36bd640df417e6a3b8e813b4fce0c7bbf7801a33ae44d60a897`)
uses only the verified entry count and owned relocated directory/allocation
pointers. Execution stops before the two `LODSW` source words at `$13aa`;
the precise far source is exposed as a typed boundary and no descriptor bytes
are invented.
The admitted `TITLE.LIB` resolves the `$13aa` source to file `+$4813`, words
`$0006/$0000`; contradictions fail before mutation. The 35-byte suffix
through `$13cc` hashes to
`e8b21803c3739aac65b59a9919f03c97d0d55daf7fd2a35e7567973765724921`,
atomically stores normalized pointer `$3000:$0006`, and stops before external
word read `$3000:$001e` at `$13cd`.
The typed single-word facade admits that source only when it equals genuine
`TITLE.LIB+$001e` word `$0140`; contradictory provenance leaves state
unchanged. The retained observation advances to the next exact external read
at `$13d0`, source `$3000:$001c`, whose media word is `$00c8`.
The second typed word is provenance-checked before the exact `$13d0..$13e1`
span (SHA-256
`787613791d00d3ae372e3ec9b7b02d56a0704b9e14b44e2d6874b125927befe6`)
atomically stores the dimensions and their `$fa00` product. The next boundary
is external word `$3000:$001a` at `$13e2`; no subtraction result is inferred.
The word is now admitted as genuine `$0000`. Exact bytes `$13e2..$13e8`
(SHA-256 `0653c7fb33f8d3c60d973b7c038f4c724ffd194abd7f21990762340477246ed4`)
atomically store adjusted product `$fa00` at `CS:$138a`. The new typed external
byte boundary is `$13e9`, source `$3000:$0007`; no byte value is inferred.
The new byte-observation facade provenance-checks genuine value `$23` before
the 9-byte span (SHA-256
`ed46676eb54a03e725cbb96371e4fd13852a350ba5b027e5c59dda07c78b8ecf`)
increments and atomically stores `$24` at `CS:$1389`. The next exact boundary
is external byte `$3000:$000a` at `$13f2`.
The second byte is admitted as genuine `$00`. Its 20-byte branch suffix
(SHA-256 `172d30853354efec879699618dd36f3fbda28ddd07d8ea66bc2a23ace6ee6753`)
returns locally; the 39-byte caller suffix (SHA-256
`d095399b2a968131f10112f1895b1449f6d1572052c032e48289218e5d07355b`)
atomically builds the dimension request and reaches typed private INT `$91`
function `$0006` at `$0127`. No result is inferred.
The raw result is now accepted only as a fresh typed `$0127 -> $0129`
observation and retained without interpretation. The verified wrapper
epilogue and `$1767` helper return resume the caller at `$1c1a`; its three-byte
call span hashes to
`4d867f121cb96c5445f22218aa4b145e27c1ac41838994c348133aeba4c0d925`.
The exact `$1004..$1013` callee prefix (file `+$0f04`, SHA-256
`23f2112307ea2992920c08508de31bd2e689247c3444791c443823cab3c6438e`)
atomically writes CS to request word `CS:$0fe7`, selects record `CS:$0fdf`
and function `$001a`, and reaches the common private INT `$91` at `$0127`.
The next raw result is not inferred.
That function-`$001a` result is now a strict typed input containing raw AX,
FLAGS, and all ten bytes observed at `CS:$0fdf..$0fe8`. The coordinator
applies those bytes atomically; no field or service meaning is assigned. The
hash-bound wrapper epilogue `$0129..$012e` has SHA-256
`a6e3a351304f487a18bc22e460403bfcdb5e702831b037aa0a90a56bf3cf7baf`,
and the caller's first `$1941..$1962` loop prefix has SHA-256
`8ae5339224f631de9dbf852ab43c5553849b37ef00289e0a34055e73a760357a`.
That loop atomically advances both original zero output offsets to `$0170`,
selects descriptor index one, and re-enters the already verified `$1390`
decoder prefix. The largest static continuation ends at `$13aa` before two
external words at `$3481:$000f`, mapped to `TITLE.LIB+$481f`. This is a typed preservation
boundary, not a rendering or descriptor-value claim.
The corrected directory provenance is $3481:$000f -> TITLE.LIB+$481f,
not file +$000f. The first normalized record is $3294:$0001 (file +$2941);
the second is $32a1:$0006 (file +$2a16). Earlier $5050 and $3c80 source
admissions came from confusing file offsets with relocated offsets and have
been removed. Their arithmetic regressions now use correctly normalized
contexts with explicitly synthetic values.

An external, hash-checked linear-disassembly audit of the English DOS
`TITLES.EXE` (7,022 bytes, SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`)
revisited the other-value branch's `$3c80:$0001` read. Capstone 5.0.7
identified candidate allocation call `$1b64` (`INT $21`, AH=$48), whose
carry-clear return stores AX at `CS:$0e48`; the candidate loader path at
`$0e80` calls helper `$0570` at `$0e88`. The helper executes AH=$3f at
`$057a`, with `INT $21` at `$057c`; it resumes at `$057e`, returns through
`$05a2`, and reaches caller `$0e8b`. The `$0e88` call is the first read path
only when the preceding open succeeds.
A separate one-paragraph allocation at `$1b74` stores AX at `CS:$1a9e` and
could own `$3c80:$0001` if its genuine return were `$3c80`. Neither the
allocation return nor initialization or file provenance for that block is
established. These are linear candidates, not a complete control-flow or
runtime trace.
The static audit found no literal `$3c80` or `$c800` reference in
`TITLES.EXE`. A `$3c80` relation to that allocation would require the actual
allocation base and later pointer derivation; neither is established by the
static candidates. Even if the base were `$3000`, `$3c80:$0001` lies `$c801`
bytes from it, beyond the admitted 18,907-byte `TITLE.LIB` and its rounded
`$49e`-paragraph allocation. Therefore no byte at that address is admitted
from `TITLE.LIB`; the `$13e9` source remains typed external input unless a
separate allocation's ownership and write history are observed.

The audit metadata and raw listing are retained only in the external cache
`dos-title-provenance-20261001/`; candidate JSON SHA-256
`e960865aa6077abc7f8c82da1272547fa6d6f8174d9a668974021ffc2d8f2554`,
focused listing SHA-256
`4b58e849c53d453c8ceec044781c889519509dc26a11e1afaf87034908da6a9d`.
The concise allocation/source report SHA-256 is
`4fb3cf061befb473234aac14848c2cd4d2e3a8886bcdd0a85230f5067a0f9082`.
On 2026-10-01, trv2's read-only locator first checked 789 executable
candidates for the pinned Millennium DOS v13 and v21 protocols and found no
match. A subsequent scan of the same external cache checked 1,000 executable
candidates (999 hashes; one size rejection) and again found no match. The
existing DOSBox-X prototype hashes to
`776a02c687951fdc88a65834719ba7cf0124c879c371b278f8117f203cd4375f`, not the
v21 pin; no matching v21 source patch or build record was found in that cache.
Neither protocol records the `$1b64` or `$1b74` allocation returns or the
`$057c` DOS read interrupt and `$057e` result. A future observation must bind
the exact loaded image and instruction preimage. A pre-fetch hook can capture
the register context at `$13e9`, bound to `TITLES.EXE+$12e9..+$12f1` (runtime
`$13e9..$13f1`, nine bytes, SHA-256
`ed46676eb54a03e725cbb96371e4fd13852a350ba5b027e5c59dda07c78b8ecf`), but
the operand byte is read later by the instruction. Reading it in the pre-fetch
hook would add a guest-memory read and is not admissible. A possible next
design is to passively record the value returned by the instruction's existing
operand read, linked to the pre-instruction DS:SI context; this would be an
execution-time operand observation, not a pre-fetch sample, and needs separate
hook and event-order review. If such a record reports `$3c80:$0001`, that byte
may be admitted only as typed runtime observation; its allocation owner and
source remain unknown.
Establishing file provenance requires separate raw AX/FLAGS/carry
at both allocations and the relevant DOS reads, the `$0e88` caller and
`$0e8b` continuation linked to helper INT `$21` at `$057c` and result `$057e`,
plus handle, file position, allocation extent and destination-write evidence.
No capture or new runtime admission is implied by this static audit.

The owned mode-two loop now reads all 37 entries at +$4813+12*i, i=1..37,
from the exact 18,907-byte leaf, reusing the recovered typed decoder.
Its complete $1941..$1967 code span (39 bytes at TITLES.EXE+$1841) hashes to
f22c9595e6b1c590877b354721e6102d8107c5d6c7336b2d3491cfcaf3f8a627.
All record headers, payload reads and bounded lookup ranges are within the
hash-admitted library. Each record produces 368 payload bytes and 184 later
mode-two output bytes, with the exact doubled 92-word destination clear.
The latter count is conditional on the explicitly supplied global mode two
used by the arithmetic regression. The records' own selector two is a
different field: successful MCGA/EGA640 function-zero results select global
title modes one/four. The complete 37-record regression therefore does not
establish either supplied driver's full title execution or postprocessing.
The source audit uses external metadata only; no original-derived table or
output buffer is committed.

Each quantum consumes at most 256 typed observations and atomically commits
session plus owned memory. Entry must be the exact first directory boundary;
later external replacement observations are rejected. Subsequent calls retain
the same normalized segment provenance and revalidate the leaf. Payload writes
use $010c/$010e and later mode-two output uses $0110/$0112. No BIOS, DOS or
private result is created by this drive.

Every $1960 invocation returns to $1963, restoring its proven local frame in
the standalone scenario.
There is no function-six request between loop iterations: the earlier $1740
connection belonged to another caller and was removed. After record 37,
LOOP decrements the saved count to zero and exposes RET $1967. A separate
owned continuation follows the proven return to $1c20 and reads both bytes
of CS:$1896 from scenario memory. The exact leaf contains this word at
TITLES.EXE+$1796, but production child memory has not been admitted and no
constant replaces current memory. The caller's logical shift and $1931 prefix lead
to the actual private INT $91 at $0127, through CALL $1937 with AX=$0013.
Missing input or detached state commits nothing. The private result and
$1917 patch helper remain unexecuted. This is native instruction recovery,
not title rendering, input acceptance, a private ABI or gameplay parity. Details and current
boundaries are in [the title initialization document](MILLENNIUM_DOS_TITLE_INITIALIZATION.md).

The caller continuation is independently bound to TITLES.EXE file `+$1b20`,
runtime `$1c20..$1c27` (8 bytes, SHA-256
`941449ea637d026bfe0a0f813b5da7ce8848291f05ef524889cb8b09df0830a6`),
and file `+$1831`, runtime `$1931..$1939` (9 bytes, SHA-256
`93d8217ed5b2fbb49ff65b6591d99dae23e84d40ae262e8e5060c18421eafc75`).
The initial word at file `+$1796` has two-byte SHA-256
`102b51b9765a56a3e899f7cf0ee38e5251f9c503b357b330a49183eb7b155604`.
A later writer at `$18f3`, reached through `$1c35->$1898`, can replace this
word; the caller therefore reads owned runtime memory rather than the original
file again. That later path remains outside this continuation.

The visible choice prompt is also recovered as an ephemeral, original byte
span only: loaded `$0407..$04a1` (file `+$0307`, including its DOS `$`
terminator) is 155 bytes with SHA-256
`d84297ee58abeaa4ca09d60a533fe0b05ea4b805af46629d32c031b11700cad0`.
The runtime checks the whole `MILL.COM` identity and this span before rendering
the supplied bytes. It strips only the DOS output terminator, does not put the
text in a localisation catalog, and retains no original byte buffers after
parsing. The current renderer is text-only presentation of
that original prompt—not a claim that its DOS font, mode, or surrounding
screen pixels are recovered.

The `$1f` query's low byte is also not a fixed profile constant. EGA function
`$00` writes its derived allocation count to local `$008a` at `$022f`, and
function `$1e` can write a clamped caller byte there at `$0259`; MCGA function
`$00` writes its derived allocation count to `$00ac` at `$0246`, and function
`$1e` writes a recomputed count at `$02d0`. Both supplied file bytes are zero,
but these are conditional driver-internal writes. The recovered `2200AD.EXE`
startup requests `$1f` only and has no confirmed installed driver segment or
successful state-establishing title path. `TITLES.EXE` does contain a separate
candidate: its `$1b80..$1ba7` prefix (file `+$1a80`, 40 bytes, SHA-256
`e6e014d7c03f9efbd7e9bde67686c281cf66acca809b306cc29dfb45d614b535`) prepares
AX `$0000`, ES=CS and BX `$1ac4`, then calls the shared `$0122` wrapper, whose
`$0127` is `INT $91`; the two-byte record at `$1ac4` is `01 00` (SHA-256
`47dc540c94ceb704a23875c11273e16bb0b8a87aed84de911f2133568115f254`). For
the supplied MCGA driver this can select function `$00`; that function reaches
only the `INT $10` boundaries described below, not `INT $92`. `INT $92` occurs
in other MCGA dispatch functions and is not reached by this record. BIOS mode
results, title exit, DOS return, driver lifetime and the later `2200AD` call
remain unobserved. Project Eon therefore never substitutes
the on-disk zero or any calculated value for the unknown runtime AL result.

The parent-side ordering is separately hash-locked as one startup model.
`MILL.COM` calls a common helper first for `TITLES.EXE`, then conditionally for
`2200ad.exe`; its caller `$023d..$0252` is 22 bytes with SHA-256
`829b3d096d593d1ff4f1028eb05af1ccf8ca0b8ead98a5edcb523dba4cd725cf`.
The helper `$031c..$034b` (48 bytes, SHA-256
`62cee56837e015eecc218906046c1e1c19a7ad9ba87e6580f99674eac0976b58`) fills
the three segment fields of immutable parameter block `$067a..$0687` (14 bytes,
SHA-256 `e2b2aa089d2c6a23b14055f3721c6b53836268070c2a727d2d7fa1a75461869b`),
saves parent SP at `$05f7`, invokes DOS EXEC `AX=$4b00` at `$0337`, restores
the parent context, then branches on carry. Only the noncarry route asks DOS
for child termination status at `$0348` before returning. Thus ordering, ABI
operands, and restoration are evidence; child completion, AL, title exit,
vector survival, and `2200AD` execution are deliberately unknown.
Function `$00` resolves to `$01c8` (EGA) or `$01e6` (MCGA). The supplied MCGA
function-$00 body `$01e6..$0209` (36 bytes, SHA-256
`fb21e417ebf59d096edf515db6258423a2e304ce513b125a075e15f0a23723e8`) first
reads `ES:[BX]` into CL and clears CH, but its complete verified local body
does not branch on that caller byte. It compares code-local `$00ae` with
`$ff`: only that sentinel path requests BIOS current-mode information at
`$01f5` and stores the externally returned AL back to `$00ae`; either path
then requests mode `$13` at `$01fc`, requests current-mode information again
at `$0201`, compares its external AL result with `$13`, and returns that
unmodified external register state at `$020a` on equality or a locally zeroed
AX at `$0208` on mismatch. The `JNE` cache bypass lands at `$01fa`. EGA has
the same instruction layout at `$01c8`: local `$008c`, query `$01d7`, bypass
`$01dc`, set mode `$0e` at `$01de`, verify `$01e3`, match return `$01ec`, and
mismatch return `$01ea`. These are only static BIOS boundaries: Project Eon
does not assign either BIOS result, assert that the on-disk `$ff` is the
runtime cache state, or use the caller's title record to select a mode.
Function `$04`
resolves to `$0c17` / `$0815`, reads the input byte at `ES:BX`, masks it with
`$03`, and updates only its code-local byte (`$008d` / `$00af`) before `RET`.
Function `$1f`, which the `2200AD.EXE` startup wrapper requests at `$d2c5`,
resolves to `$0235` (EGA) / `$024c` (MCGA). Its exact six-byte prefixes load
AL from driver-local `$008a` / `$00ac`, set AH to `$04` / `$01`, and return;
neither reads the caller's `ES:BX`. The supplied on-disk bytes are zero, but
their launcher/title-runtime values and the original installed-driver choice
are not established. Standalone sessions now hash-bind EGA's
`[$0235,$023b)` (SHA-256
`94333f834cb173cd0d147abb963ac8363d3cc8a1420317660eb75024b04abda2`) and
MCGA's `[$024c,$0252)` (SHA-256
`2fb9fb052bcfb36d2dd2becda30bc6537ae31b6d1631493fbf290d39bbb85e93`). Each
requires an explicit runtime DS:offset byte observation, forms AX from that
value and the exact profile AH, and stops at the RET opcode. Neither the
on-disk zero nor a calculated runtime value is substituted, and no caller
return or driver installation is claimed. This is a driver-specific,
read-only ABI fact, not permission to select a driver, fix `$da05`, or execute
the startup/GX path. A bounded evaluator now validates the exact `$001f`
dispatch: EGA's table word at file `+$005e` selects `$0235`; MCGA's word at
`+$0070` selects `$024c`. It executes only the six-byte `MOV AL,[state]; MOV
AH,constant; RET` effect when given an owning runtime's live state byte. The
state byte is not loaded from the original file as a runtime value, and the
evaluator is not yet connected to the title-to-game coordinator. No other
driver body, BIOS call, or path-dependent initial presentation executes; the
unknown title-created driver state remains the next integration boundary.

The release coordinator now exposes a read-only function-$1f capability
checkpoint after the video-driver loader has admitted every driver byte, DOS
SetVect returned success, the observed INT `$91` IVT segment matches the
allocated driver segment, and the driver's state byte exists in owned
segmented runtime memory. It rehashes the selected source and runs only the
six-byte function-$1f prefix. For the tested MCGA path this reports the
loaded image's current `$00ac` byte and derived AX at the RET boundary
`$0251`. A failed vector install, mismatched vector, absent memory byte, or
missing exact driver source yields no checkpoint. This does not claim that
either title or game called function `$1f`; function-$00 state mutations are
still not carried across calls, so the initial loaded byte is not evidence of
the later gameplay value.

#### Eon-owned 2200AD.EXE function-$1f return (2026-12-07)

The Eon DOS child-process route now connects the first exact startup caller
`$d2c5 -> $0124` to the six-byte EGA640/MCGA function-$31 evaluator when the
child entry is explicitly marked `eon_dos_compatibility_service`. It reads
the driver's live `$008a` (EGA640) or `$00ac` (MCGA) byte from the admitted
driver segment, runs the hash-bound `MOV AL,[state]; MOV AH,constant; RET`
prefix, and supplies that AX only to the Eon native-process policy. It never
uses the source image's initial state byte and does not record an original
interrupt observation. This integration applies only after a caller has
created an Eon-owned child-process entry; the interactive title path still
does not create that entry or reach the next private call automatically.

The caller sites that request private functions `$02` and `$04` leave the
pointed `ES:BX` records inside the original executable image, but the supplied
bytes do not yet establish those records' complete layout, ownership, or the
functions' return contract. In particular, the observed AX=`$04` input-mask
operation is not evidence that the caller's adjacent record is a host video
configuration. Project Eon preserves the addresses as control-flow evidence
and deliberately does not build an SDL adapter or mutable substitute for
either call until a real caller-to-driver ABI has been recovered.

The old-vector preservation chain is also raw-byte-validated. `$0167` loads
`AX=$3591`, makes its external call, then stores `BX` and `ES` at adjacent
cells `$05e7/$05e9`. On the terminal cleanup path `$0269`, `LDS DX,[$05e7]`
feeds the same pair to another literal `AX=$2591` call. This connects the
caller-side save and restore operands only; it does not assert that either
external call reads, writes, installs, or restores any particular vector.

The English DOS archive's `SFX1.VOC` is decoded directly as a Creative Voice
File: its verified SHA-256 is
`5f796a7fe8bcf5113a65087f76853061f8d96065f9a3cbe66b6c61303b677a88`.
Its original type-1 PCM block has time constant `$9c`, unsigned 8-bit mono
rate 10,000 Hz, and 738 samples whose SHA-256 is
`811de4108fe6551e09da1865f3ff2e18a8313aad30a6916210c4d5d49b1e1c06`.
The native decoder accepts the original uncompressed sound and continuation
blocks, preserves the source PCM bytes, and rejects encodings not yet proven
by game media rather than replacing effects.

`2200AD.EXE` also contains the exact contiguous 126-byte DOS name sequence
`SFX1.VOC` through `SFXE.VOC` at loaded address `$cfdd` (file `+$cedd`,
SHA-256 `5bc252a34057b25239c81ce4ead178c294456e9af233bdd98d2d6f0f3cb4d008`).
The parser validates this bank against the whole executable identity and
reports all fourteen original names. This establishes the original resource
family, but it is not a playback trace: no direct code reference from a
startup or UI path to that table, nor a verified sound-driver call with a
selected entry, has yet been recovered. Project Eon therefore does not attach
any VOC file to a host event, title transition, or timer. The existing decoder
is retained as a source-byte parser only until a real caller and trigger are
established.

### Eon virtual VGA palette continuation

After the separate Eon function-$0004 continuation reaches the selected
mode-one helper, `MillenniumDosVirtualVgaEonPaletteService` admits only the
exact English title and selected driver generation. Its 48-byte source is
TITLES.EXE file offset `$004c`, runtime `CS:$014c`, with SHA-256
`9d1fdeadf710e7f0a6736f172415e15d7db87480588ec771327f30128afb43e9`.
It also verifies the loaded Eon memory copy, the selected `$046d` INT `$10`
AH=`$10`/AL=`$10` boundary, and hash-bound local loop, caller-tail, and
allocation-path spans.

The Eon service records sixteen RGB6 triplets for Eon's palette indices 0
through 15, with fifteen iterations remaining after the prepared first call.
It advances through the exact loop tail and reports the next external request
at `$1b26`: DOS INT `$21`, AH=`$4a`, AL=`$01`, BX=`$1000`, ES=the Eon title
segment. Carry and return registers remain unknown; no DOS allocation is
performed. This does not use or advance the observation-only BIOS session,
does not mutate original media, and does not apply the palette to SDL.

### Eon function-$0004 continuation

The Eon-only continuation consumes the exact prepared `TITLES.EXE` request at
`$0127` after the selected `$1ac6` return. For both admitted English drivers,
the function-zero result has `AL=$01`, so the title compare selects `$1ac6`;
the alternative `$1ada` / `$0487` route is not selected. The selected caller
requests function `$0004` with `ES:BX=CS:$1ac5` and returns at `$1ad1`.

The function-$0004 targets remain hash-locked to EGA640 `$0c17` and MCGA
`$0815`. The EGA leaf reads `ES:[BX]`, masks to two bits, shifts left three,
swaps with driver state `$008d`, shifts the old value right three, and returns.
MCGA reads and masks the same request byte, swaps it with state `$00af`, and
returns the old byte. The exact title record byte and both admitted driver
state bytes are zero in the prepared Eon memory image, so this bounded leaf
returns `AX=$0000` and writes zero to the selected driver state byte.

The hash-bound selected caller then reaches its first unsupported service in
the common helper at `$046d` (`INT $10`, `AH=$10`, `AL=$10`). Eon records the
request registers derived from the helper and stops before the BIOS call. It
does not follow the alternative `$0487` palette path, synthesize a BIOS
result, advance the observation-only API, or claim a rendered frame. The
service is tied to the exact `TITLES.EXE` hash
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`, the
English EGA640 and MCGA driver hashes
`ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a` and
`bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228`, and
the function-$0004 driver leaves at file offsets `$0c17` and `$0815`. Their
leaf hashes are respectively
`3a3e253f24e1c61228b34c57a25d22892dfc62e204a041d8085bc92026ff9c49` and
`7fbb6ca31a1a08015162f5cb6278b0feb2be77e40c98b685d7fbeeb09aaaf842`.

`--inspect` additionally resolves every one of those fourteen executable-named
assets through the authenticated archive inventory and decodes them in memory.
The supplied English bank contains 37,100 unsigned PCM samples across the
original 10,000 Hz and 6,024 Hz rates. This is a read-only completeness check
of the resource family, not an audio subsystem: no sound is scheduled or sent
to SDL without a recovered event-to-index and driver-ABI chain.

The admitted English native session now carries the same fourteen-entry voice
bank catalogue (original filename/hash, decoded sample rate and sample count)
after revalidating each leaf through its already verified media snapshot. PCM
bytes are discarded after this validation and the catalogue has no playback,
event-selection, mixer, SDL-device or save-write API. Spanish DOS has no such
catalogue because the matching executable/resource chain has not been
recovered for that release.

`2200AD.EXE`, `2200GX.EXE`, and `TITLES.EXE` are flat 16-bit binaries despite
their suffix. `MILL.COM` provides a private runtime through interrupts 91h,
92h, and 95h. `2200AD.EXE` jumps from file offset `0x0004` to `0xd1b0`, then
uses DOS services and loads original libraries. Reproducible raw DOS listings
remain in the external analysis cache; Git retains the hashes, ranges and
conclusions recorded here.

The English DOS `2200AD.EXE` does have a separately bounded caller-connected
overlay load for the original `2200GX.EXE` (SHA-256
`093f8416de6d23837d2faf82360ef79777c2c2bf146619aafad87626c61ab6fb`). The
literal NUL-terminated name is at `$11c2`; loader `$11ce..$11f6` (file
`+$10ce`, 41 bytes, SHA-256
`a8972b74ad9d1dfabe508c42b7fcda0fb45e0d449613449ab8a2763ca8ecff45`) reads
the original segment cell `$0118` and has static calls `$11d1 → $053a`,
`$11e4 → $0574`, and `$11ec → $0596`. The caller at `$d335` reaches `$11ce`.
The independently locked adapter `$6c52..$6c72` (file `+$6b52`, SHA-256
`b34e5abf8ecd790fce3e7a032d7a7fcacc073d03909e98fd33f9503113e3ad87`) reads
the same cell, pushes overlay offset zero, executes `RETF` at `$6c68`, and
has local continuation `$6c69`/return `$6c72`. These are raw loader and
transfer facts only: Project Eon does not choose a segment value, invoke a
DOS/private call, run overlay code, or infer a screen/resource order.

The overlay's actual entry dispatcher is separately locked at `2200GX.EXE`
`+$0000..+$0013` (20 bytes, SHA-256
`f4d657fcbdda23d7f0fdf2bbf48405d0a04e8b8149df064607f49042525fbd55`). It
clears AH, uses AL to index the original 21-word table at `+$0015..+$003e`
(SHA-256 `4d04568e05378787921012654fe9c157419ce7c07f9943b51135258f32a06df3`),
and near-returns to the `RETF` at `+$0014`. The caller-connected observed
selectors `$0e/$0f/$12/$14` map to original overlay offsets
`$0090/$009f/$0097/$00a7`. No selector policy, handler return, overlay state,
resource, or display effect is inferred or executed.

There is a caller-connected selector prefix immediately before the adapter:
`2200AD.EXE` `$d343..$d375` (file `+$d243`, 51 bytes, SHA-256
`571626e83b0787401f89c8586c12dfb4d4221c44e0a9786727d2314b09327091`) reads
the still-unmodelled byte `$da05`. Values `$03/$04/$02` select AX
`$000e/$0012/$0014`; every other value selects `$000f`. The corresponding
literal DX values are stored at `$4b6e`, then `$d373` calls the adapter at
`$6c52`. The four overlay entries converge in a 94-byte local prefix at
`+$0090` (SHA-256
`8d412472415d513482b5c70198bb1aa04fa0d25798dd5f4b40b262151c489736`) that
only copies in-overlay record words and returns. No selector value, record,
return, asset reference, video instruction, resource, or display effect is
provided, inferred, or executed.

The English `2200AD.EXE` COM entry preserves the original segment setup before
the recovered main loop: loaded `$d2b0` first establishes `DS=CS` and `ES=CS`;
the following `$d2b4` block establishes `SS=CS`, `SP=$da00`, and makes its
first direct call to `$0124` (the raw near-call arithmetic crosses `$ffff`,
then wraps in 16-bit IP). It stores the native result in original cells,
compares its `AL` byte with `$01`, and selects direct call `$d1a1` or `$d1b5`.
After another original call it tests `DX`; the nonzero static edge is `$d44b`.
Project Eon validates these bytes, addresses, and branch targets, but does not
assume any call returns or make this into a host-side startup sequence.

The wrapped `$0124` target itself saves `DS`, `SI`, `DI`, `BP`, and `ES`,
executes the launcher's private `INT $91`, restores those registers, and has
its `RET` opcode at `$0130`. This is a bounded instruction-level fact only:
the private interrupt's result and actual return behaviour are not emulated.

If that wrapper returns, its caller's next raw block is independently fixed:
at `$d2c8` it stores `AX` at `$d128`, moves `AH` to `$4368` and `$da05`, and
stores `SP` at `$d12c` before comparing `AL` with one at `$d2d9`. The parser
records these destination operands and the following static branch edges only;
it does not assume a return, assign values to the cells, or execute either
branch.

The two selected static paths are independently byte-validated as well. The
`AL == $01` call target `$d1a1` and the other target `$d1b5` each set
`AX=$0004`, `ES=CS`, and `BX=$d19f` before directly calling the same `$0124`
private-`INT $91` wrapper again, from `$d1a9` and `$d1bd` respectively. Only
if those calls return do their next direct calls reach `$044e` or `$0466`.
These are control-flow operands only: Project Eon neither assumes either
wrapper return nor interprets the register setup, follow-up calls, or their
results.

`MillenniumDosEnglishGameStartupCallees` now keeps those two English selector
targets as their own hash-addressed preservation boundary rather than relying
on the wider main-loop profile. The 20-byte equal block at `$d1a1` hashes to
`6f59df77c567324b41dd6159a6fbac7d8970626fc40e8b908f9f58746a993a3e`; its
private wrapper call is `$d1a9 → $0124`, its conditional local successor is
`$d1ac → $044e`, and only after both encoded calls does it write literal `$01`
to `$da05` and return at `$d1b4`. The 28-byte other block at `$d1b5` hashes to
`2f61098eb45bb48ea7a38ab2fcc2e065ae0d0b2ad08ea9973e3fe464943fba9b`; it
has `$d1bd → $0124` and `$d1c0 → $0466`, then reads native `$da05`, compares
it with `$02`, and conditionally encodes the `$b800` store at `$0107` before
its `$d1d0` return. These are bytes and operands, not a claim that the
private interrupt returns, that either branch is chosen, or that the native
comparison has a particular value.

The immediate local successors are independently preserved by
`MillenniumDosEnglishGameStartupFollowups`. `$044e` is the eight-byte literal
store/RET sequence (SHA-256
`38889279a8b89e0e600bb25298015ccd8aadc09ea3858a1790097b3f7ff4ea8f`).
`$0466` through `$047c`, together with its table at `$0456`, is a 23-byte
in-image BIOS palette-request prefix and a 16-byte table, SHA-256
`b17db26fa4fa8b7307fb767ff98351bd6dcca202829dd2d9348ff4991942d779` and
`ce46bce999708ea5109a857b0b6ecc02ece34eaf431cd148ef1aa1c0e80aed0a`.
It loads initial `CX=$0010`, reads that table, encodes `AX=$1000`, and first
reaches `INT $10` at `$0476`. The BIOS interrupt, any register effects, and
any number of loop executions are explicitly outside this recovery.

The later English startup continuation is independently hash-locked as well.
If either selected private-wrapper path returns, `$d2e5` preserves DX,
restores DS from CS, and calls `$d1fa` at `$d2e8`. The callee's first nine
bytes end at its `INT $21` site `$d201`, with literal AH `$4a`; this is an
external DOS boundary, so Project Eon neither invokes it nor supplies AX, DX,
carry, or a return. Only if that call returns do the following bytes store AX
at `$d128`, test DX at `$d2ee`, branch on zero to `$d2f5` (whose first local
call is `$d2f5 → $1161`), or jump on nonzero from `$d2f2` to `$d44b`. These
are raw static control-flow operands, not an allocation result, startup
decision, or executable path. The 20-byte continuation and 9-byte callee
prefix are both SHA-256-validated by
`MillenniumDosStartupAllocationBoundary` against the full original English
`2200AD.EXE`; mutations are rejected before the facts are exposed.

The DX-zero successor is now independently bounded as a separate static
chain. `$d2f5` calls `$1161`, which reads the native byte `$da05`; literal
comparisons `$01/$03/$02` select the in-image name addresses
`$1131/$113d/$1155`, respectively, while the default sets `$1149`. Those four
NUL-padded names are `VGATXT.BIN`, `EG3TXT.BIN`, `EG6TXT.BIN`, and
`TDYTXT.BIN`, in raw storage order `$1131/$113d/$1149/$1155` (48 bytes,
SHA-256 `153a0b62bdec1702cdd36ff6e7dc33ec4ed6673ad5d3f5f8bc07b748f7e06d76`).
The selector then has direct call `$117c → $053a`. That callee's fixed prefix
replaces DX with the in-image `A:\\2200AD\\SECURITY.HID` name at `$2f6a`
(23 bytes, SHA-256 `1a95edb6109f3db1af0c0389f1aa5d597a184f26725e095f771b6622f654ec6a`)
before first reaching `INT $21` at `$0550` with `AH=$3d`, `AL=$02`.
`MillenniumDosStartupZeroPathBoundary` locks the three-byte zero successor
(SHA-256 `798bd5318e00348848f0ca4b876d687fec5c606abe88236ff4e922a77fe08b65`),
30-byte selector (SHA-256
`fffa1b0e03e9abf90bfde3bfb86bf1125ae579ede767eea68223e098d641992f`), and
24-byte callee prefix (SHA-256
`328e11edf0653b0e0f21db3b61cf9ff95795ec9431f07c0198a700358f75ed74`) against
the full original executable. This does not choose `$da05`, infer a selected
name's use, invoke DOS, provide carry/AX, or claim the code path executes.

There is a further caller-connected static continuation after that selector,
but only if the selector and its DOS-facing loader both return. The 23 bytes
at `$d2f8..$d30e` hash to
`9c7b13c4e0b99e8529e78063b91ae92d967b9fc6de66ebeeaacec01563e4a9d9`.
They load the encoded source address `$0082` through `CS:SI`, subtract literal
`$30` from the resulting `AL`, store it at `$0122`, and call `$d305 → $d07a`.
The subsequent literal `BX=$fa00`, `AH=$48`, `INT $21` reaches its next
external DOS boundary at `$d30d`. `MillenniumDosStartupZeroContinuationBoundary`
locks that exact span and near-call arithmetic against the complete English
executable. It does not assert any byte read, local-call return, DOS result,
or allocation; this is conditional instruction provenance only.

There is one further conditional post-allocation boundary, anchored separately
without interpreting the allocation call. Only if the preceding local helper
and `INT $21/AH=$48` both return, `$d30f..$d318` encodes `CS:MOV [$d130],BX`,
`MOV ES,AX`, `AH=$49`, and `INT $21`. Its ten bytes hash to
`f583faad7bddba301c431adb94fa9d53d5b197dcba2f447b0b654df6f1b452ce`.
`MillenniumDosStartupPostAllocationBoundary` records the encoded `$d130` store,
the `$d314` register-transfer instruction, and the next DOS boundary at
`$d318`; it does not treat AX or BX as a result, infer a segment, invoke DOS,
or claim a return from this new boundary.

There is a caller-connected continuation after that second DOS boundary, but
only on the unproven condition that `INT $21/AH=$49` returns. The 30 bytes at
`$d31a..$d337` hash to
`4d94bf904471cf96a03ce6dd111c0720f396e08ebf2f4603469377db0dc669ef`.
They restore DS from CS, pop the earlier saved DX, use `LDS` twice with the
same encoded far-cell address `$1042` (first into DX, then into SI), and make
three direct near calls: `$d32f → $6bf2`, `$d332 → $101a`, and
`$d335 → $11ce`. The latter two targets are the separately preserved
`2200AD4.BIN` and `2200GX.EXE` loaders; that relationship is raw static
caller evidence only. `MillenniumDosStartupPostReleaseContinuation` validates
the entire original English executable, this exact span, and all three
16-bit wrapped call calculations. It does not assert that AH=$49 returns,
that `$1042` holds a valid pointer, that any local call returns, or that DOS
frees, loads, or transfers any host resource.

The immediate encoded successor of the GX-loader call is separately bounded
as well. Only if `$d335 → $11ce` returns, `$d338..$d342` restores ES from CS,
loads literal `BX=$d1a0` and `AX=$0022`, then calls the existing private
`INT $91` wrapper at `$d340 → $0124`. Those 11 bytes (file `+$d238`) hash to
`64e7dddae2ca6942cddaa4c564d61203b26c469fc898bb923b2ba227d93876ab`.
`MillenniumDosStartupPostGxLoaderBoundary` validates the full 54,391-byte
English `2200AD.EXE`, the raw span, and its 16-bit wrapped call calculation.
The literals are encoded operands, not a reconstructed private-runtime ABI:
Project Eon does not assert that the loader or wrapper returns, interpret the
arguments, invoke `INT $91`, or supply a result.

The call target itself is now retained separately as
`MillenniumDosPrivateInt91Wrapper`. In the same hash-identified English
`2200AD.EXE`, its 13 bytes at `$0124..$0130` hash to
`5d17daad68e9062dc6852ae76740db4afdcb81555ba9fb7d15d4e4aa8d088175`.
The complete raw instruction sequence is `PUSH DS`, `PUSH SI`, `PUSH DI`,
`PUSH BP`, `PUSH ES`, `INT $91`, `POP ES`, `POP BP`, `POP DI`, `POP SI`,
`POP DS`, `RET`. The parser also validates the three caller bytes at `$d340`
and their wrapped near-call target `$0124`; this ties the wrapper to the
post-GX route without claiming that the loader returns. It deliberately does
not infer a stack result, register preservation convention, private interrupt
ABI, interrupt effect, or return from either the interrupt or the wrapper.

The caller's immediate encoded return site is separately retained as
`MillenniumDosPostInt91CallerSelector`, without treating that return as a
runtime fact. In the same 54,391-byte English `2200AD.EXE`, the 51 bytes at
`$d343..$d375` hash to
`571626e83b0787401f89c8586c12dfb4d4221c44e0a9786727d2314b09327091`.
They load the original byte at `$da05`, compare it with literals `$03`, `$04`,
and `$02` at `$d34d`, `$d358`, and `$d363`, respectively, select among four
encoded DX/AX pairs, store DX through a CS override to `$4b6e` at `$d36e`, and
make the first direct local call `$d373 -> $6c52`. The parser validates the
complete executable, the exact span/hash, and the wrapped near-call target.
It does not assert that the private wrapper returns, read or assign a value to
`$da05`, interpret the register pairs/store, run the callee, or infer any
interrupt behavior.

`MillenniumDosPostGxStartupPrefix` connects those two byte-locked spans only
when a reference run has explicitly observed return from the `$d340` private
wrapper and the original byte read at `$da05`. It preserves that returned AX
word as provenance, then executes the selector's local literal pair and its
one CS-store: mode bytes `$03`, `$04`, `$02`, and all other values select,
respectively, AX:DX `$0012:$0050`, `$0014:$00a0`, `$000f:$0140`, and
`$000e:$0028`, before original `DX` is stored to `$4b6e`. It stops at
`$d373 -> $6c52`, the existing overlay adapter transfer. It does not invoke
INT `$91`, manufacture a return, read an on-disk byte as runtime state,
execute the adapter, load an overlay, or make the post-adapter continuation
reachable. Missing or out-of-order observations are rejected.

The encoded caller continuation after that adapter call is independently
preserved as `MillenniumDosPostOverlayAdapterContinuation`. It is explicitly
conditional: the adapter's `RETF` transfer need not return. If it does, the
39 bytes at `$d376..$d39c` (file `+$d276`) hash to
`1df4b30f14434eae3a44463402710bcd1b162200a923c0b9cc1f827faf3763ac`.
They make six direct near calls, in order, to `$d152`, `$4f08`, `$4111`,
`$40af`, `$42b2`, and `$107a`. The prefix then compares the original byte at
`$da05` with `$01`: its encoded equal branch reaches `$d394 → $d1a1`; the
other route calls `$d38f → $d1b5`, short-jumps to `$d397`, and the two paths
converge on raw `PUSH CS`/`POP DS` and two `PUSH CS`/`POP ES` pairs. The parser
validates the whole original executable, span hash, and every near-call target.
It does not claim any call returns, choose the byte value or branch, assign a
meaning to the segment setup, execute a target, or provide native state.

`MillenniumDosPostOverlayContinuationEvaluation` makes this conditional chain
available to a trace-backed runtime without widening that contract. It first
requires an explicit observation that the overlay `RETF` returned. It then
requires six separately ordered observations for the returns from `$d152`,
`$4f08`, `$4111`, `$40af`, `$42b2`, and `$107a`; without the next observation
it stops at that original CALL. Only after all six does it accept an explicitly
observed `$da05` byte. `$01` selects `$d1a1 → $d1a9 → $0124/INT $91`; every
other byte selects `$d1b5 → $d1bd → $0124/INT $91`. The evaluator stops at
the interrupt instruction `$0129`, makes no local writes, and does not claim
the six calls' effects, the private ABI, or a return from the interrupt.

The following 69-byte encoded caller span is separately preserved as
`MillenniumDosPostOverlayAdapterLoop`. It begins at `$d39d`, directly after
the prior segment-setup span, and hashes to
`1bbb4fcc18668021306de1e0014a9baab1f526af1514fa7ce9d1a61780972cf0` in the
same English 54,391-byte `2200AD.EXE`. It has fifteen direct near CALL
encodings to `$446a`, `$5b1f`, `$6178`, `$799c`, `$52f9`, `$7b7f`, `$09e4`,
`$11a4`, `$0b0c`, `$0ea4`, `$0b5b`, `$0ebb`, `$7601`, `$7bcb`, and `$0f05`.
It contains AL tests at `$d3ba` and `$d3de`; the first encoded nonzero route
goes from `$d3bc` to `$d3c6`, while the final encoded zero route goes from
`$d3e0` to `$d3d2` before the existing dispatcher at `$d3e2`. Between them,
the raw instructions load, XOR `$01`, and store the original byte at `$07f9`
at `$d3be/$d3c1/$d3c3`. The parser validates the full executable, complete
span hash, and every direct near target. It neither assumes the adapter or
any call returns, reads the runtime byte, chooses either branch, interprets
the encoded instructions, nor gives any target a host-side effect.

The loop's fall-through target is separately fixed as
`MillenniumDosPostOverlayDispatchPrefix`. The 49 bytes at `$d3e2..$d412`
(file `+$d2e2`, SHA-256
`7abec93ec23f7ca3c4b400e16b9e746da7b0b9a1dd4bec88ba891ef04b322065`) first
compare AL with `$0b` and branch to `$d40e → $11a4`; otherwise they read and
test native byte `$da3a`, compare AL with `$0c`, and encode `$d3f4 → $d570`.
The remaining route subtracts `$3b`, bounds against `$0a`, loads table base
`$2fbf`, and has direct calls `$d40a → $76f1` and `$d40e → $11a4`, each with
an encoded jump back to `$d3d2`. This parser validates the full English
executable, raw span and wrapped CALL targets. It does not supply AL or the
guard byte, select a table item, dereference native state, assume any branch
or call return, or attach an action to a host effect.

`MillenniumDosPostOverlayLoopSession` manually recompiles only these two
hash-locked spans. The active release coordinator may construct it solely
from `MILLENNIUM DOS GX STARTUP BOUNDARY`, after receiving an explicit return
observation for that boundary's second `INT 91h` at `$0129`. Its selected mode
byte is the separately recorded `$d388` observation retained by the admitted
GX trace; AX is retained only in the new return observation and is not given
host meaning. The loop then accepts address-bound call returns, AL values at
the exact encoded tests, and runtime bytes at the exact encoded loads. It
publishes a copy-only checkpoint containing its current typed boundary,
counts, observed action byte, optional table index, and deterministic local
byte effects.

This successor is the no-capability runtime state `MILLENNIUM DOS
POST-OVERLAY LOOP`. It has no SDL input mapping, renderer, audio, device ABI,
handler execution, or automatic advancement. Wrong-state, wrong-address, and
out-of-order observations fail without creating the successor. Its span is
backed by the coordinator-owned, hash-verified English executable admission;
the loop is destroyed before that owner on reset or source revocation. The
current public launch path still cannot reach the preceding GX state until
the driver/title handoff and genuine GX trace exist, so this code is not a
claim that `$d39d` is presently reachable.

The terminal scaled-dispatch boundary now has one narrower typed successor.
`MILLENNIUM DOS TENTH-FUNCTION HANDLER` can be created only while the live
loop is stopped at `$d40a → $76f1`, its recovered index is exactly `9`, and a
separate observation binds that same call address, dispatcher address and
index to handler entry `$7384`. The coordinator does not read the static
table on the observer's behalf, auto-resolve an index, or infer that the call
returned. The successor accepts only address-bound runtime-word,
runtime-byte, call-return, zero-flag and BL observations already defined by
`MillenniumDosTenthFunctionSession`; its checkpoint copies only state,
boundary, loop counts and reconstructed byte effects.

This successor also has no presentation, audio or input capability. Its
span is constructed by the same exact-English-media admission that owns the
post-overlay loop, and member/reset order destroys both borrowers before the
verified backing bytes. Runtime-host source revocation rejects every typed
observation and hides the checkpoint. Because the normal launch path still
cannot genuinely reach the GX predecessor, no test or runtime code fabricates
a positive active transition; exact-media tests independently cover the
owned `$7384` session and wrong-state/revocation gates cover the public path.

The same terminal dispatcher has an independently typed seventh-function
successor. It requires a separate observation binding `$d40a → $76f1`, table
index `6`, and handler `$7521` while the live post-overlay checkpoint already
reports that exact scaled-call boundary and index. The runtime never derives
or fills in the handler address for the observer. The coordinator constructs
`MillenniumDosSeventhFunctionSession` only through the existing exact-English
media owner and accepts only its address-bound runtime-word, runtime-byte,
call-return, and returned-BX observations. Its copy-only checkpoint contains
the typed boundary, terminal/guard facts and reconstructed word effects.

`MILLENNIUM DOS SEVENTH-FUNCTION HANDLER` is a no-capability state: no SDL
input, frame, audio, device ABI, dispatch return, or gameplay meaning is
granted. Reset order destroys the span borrower before its verified
executable owner, and host revocation rejects observations and hides the
checkpoint. The genuine active predecessor is still unavailable, so only the
owned exact-media construction and negative public gates are tested; no
positive active reachability is synthesized.

The complementary DX-nonzero successor is independently bounded before its
first mouse boundary. The static target `$d44b` loads `AL=$08` and its short
jump at `$d44d` lands at `$d41b`, deliberately skipping the adjacent `$d419`
`XOR AX,AX`. The target's 11-byte prefix stores AL through a CS override to
`$2fb2`, restores SP from `$d12c`, then calls `$d423 → $09e4`. That callee
starts with `MOV AX,$0000` and reaches `INT $33` at `$09e7`. The five-byte
four-byte nonzero entry, 11-byte continuation, and five-byte callee prefix have SHA-256
values `92252049901ece1d56c7b17fdd7450ce8ade576650b4f7b032f61dd1e4e59522`,
`7fb9d6276e557976c68a02e9900531347fd95ecbfbd6fc3fa60cd0c176ca5c5d`, and
`d84b931c90a3b7e1baf2a0a6caf2c67fc5834ed6a160750ba6991b77fdb11909`,
respectively. `MillenniumDosStartupNonzeroPathBoundary` validates all three
against the original English executable and rejects mutations. It does not
decide DX, infer AH on entry, call the local routine, supply a return, or
emulate any mouse-interrupt state or result.

The direct follow-up targets are also bounded by original bytes. `$044e`
loads literal `$01`, writes it to `$da05`, and returns. `$0466` sets `DS=CS`,
points `SI` at the verified 16-byte in-image sequence `$00..$07`, `$38..$3f`
at `$0456`,
sets `CX=$0010` and `BL=0`, then reaches `INT $10` at `$0476`; its local loop
back-edge is raw code only. The BIOS interrupt is the first external boundary
for this route. No BIOS behavior, loop iteration, or runtime state is
emulated.

The register setup at that boundary is exact: each iteration moves a byte from
the `$0456` table into `BH`, sets `AX=$1000` (`AH=$10`, `AL=$00`), and invokes
`INT $10` with incrementing `BL` from zero through fifteen. This is the
documented BIOS "set single palette register" operation: `BL` is the palette
register and `BH` its raw color value. Project Eon's narrowly typed SDL-facing
adapter payload therefore exposes the 16 verified `(register, value)` pairs,
but nothing calls it automatically: reaching this routine still depends on
the preceding private-interrupt paths returning, and no BIOS or SDL palette
effect is presumed.

#### Typed Millennium DOS native-process boundary

`MillenniumDosNativeProcess` is the first shared, manually recompiled process
boundary for the supplied English `2200AD.EXE`. It is not an x86 interpreter:
it composes only the existing hash-validated startup and GX evaluators, records
their deterministic little-endian writes in private maps, and yields a typed
boundary before every unresolved interrupt, runtime-byte read, overlay call,
or local call. Every observation names the exact instruction or interrupt
address at which it was obtained. An out-of-order observation, a mismatched
address, an altered executable, or an altered GX overlay fails closed.

The process has two deliberately independent construction points. `startup()`
begins at the verified flat-image entry `$d2b0`, stops first at `INT 91h` site
`$0129`, and can advance through the selector-specific second `INT 91h` only
when both AX returns are supplied explicitly. The selector-one path then stops
at the local return `$0455`; the other recovered path stops at BIOS `INT 10h`
site `$0476`. Only literal writes emitted by the authenticated evaluator become
private runtime bytes.

`post_gx_loader()` separately begins at the already documented post-loader
`$0129` boundary. It can accept the explicit private-INT return, `$da05` read at
`$d349`, GX adapter return `$d373 -> $d376`, six individually ordered near-call
returns at `$d376..$d385`, and the second `$da05` read at `$d388`. It then stops
again at `$0129`. The call-free GX writes are retained only in a private overlay
map. This second factory is a recovery entry, not a transition from `startup()`:
no title handoff, DOS EXEC result, GX load result, call return, input, frame,
audio, or gameplay reachability is inferred.

The process itself holds non-owning read-only spans. The registered
`MillenniumDosNativeProcessAdmission` owner closes that lifetime boundary by
independently hashing the exact English release leaves, retaining private
in-memory backing, destroying the process before that backing, and exposing
only a copy-only static recovery checkpoint plus typed observations. Move and
reset lifetimes and altered GX bytes are tested against genuine supplied
media. The release coordinator prepares only the `startup()` owner while
admitting the exact English DOS archive. A typed runtime entry can connect
that owner to the accepted `2200AD.EXE` child entry only while the
title-to-game session is at its exact post-entry `$0124` call boundary. It
then accepts ordered raw AX values only for the active `$0129` private-
interrupt boundary and exposes the updated process state through copy-only
diagnostics. The child-entry provenance remains available separately on the
title-to-game checkpoint; an Eon DOS compatibility-service entry is not
capture evidence. These APIs do not supply either AX value, advance the
missing title/driver transition, broaden the capability manifest, or claim
original-game reachability. Reset/source revocation destroys the owner before
the verified media owner.

#### Main-loop action dispatch

The supplied English `2200AD.EXE` (54,391 bytes, SHA-256
`427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`) has
its flat-image entry at loaded `$d2b0`. After the startup calls, the verified
loop at `$d3d2` reaches the wrapped `$0f05` action poll at `$d3db` and tests its returned `AL`: zero repeats the
loop; `$0b` and `$0c` branch to separate native paths; otherwise it subtracts
`$3b`, rejects values `>= $0a`, and passes a zero-based index through an
eight-byte table at `$2fbf` to `$76f0`. This proves an actionable ten-entry
range `$3b..$44` (the PC F1–F10 scan-code range), but does **not** prove what
the handlers mean or how they alter state.

`MillenniumDosGameFlow` validates the exact entry and loop bytes before
exposing those values to preservation tests and inspection. The SDL launcher
does not map F1–F10 into this loop: the title input boundary proves neither the
DOS return nor `2200AD.EXE` startup. No host action invokes a handler, mutates
`2200SAVE.I`, or claims menu/action names. The special `$0b`/`$0c` paths remain
documented but are not host-bound until their input production and state
prerequisites are recovered.

The declarative function map separately names the ten table handler entries
(`$6f9a`, `$71ca`, `$6faa`, `$72f9`, `$7597`, `$7415`, `$7521`, `$7306`,
`$7339`, `$7384`) with the same authenticated `2200AD.EXE` span. These are
verified-static diagnostic records, not function labels, gameplay actions,
hooks, or a claim that any entry is reachable. F8 retains its narrower
trace-gated prefix record alongside its handler identity because only that
local prefix has an evidence-limited consumption model.
Before either CLI or F10 can expose the static dispatch DTO, the native
coordinator resolves all ten IDs through the compiled map and compares their
runtime coordinates to the independently parsed `MillenniumDosGameFlow`
addresses. Missing IDs, malformed rows, image-relative coordinates, or any
address drift suppress the DTO. The comparison still does not establish
reachability or authorize a call; it prevents two preservation descriptions
of the same authenticated bytes from silently diverging.

Project Eon's **host** F10 is explicitly consumed before the title availability
poll and is not an original F10 action. In Original it exposes only output
resolution and aspect ratio; these centre and scale the same recovered frame
without changing source pixels, game logic, runtime state, timing, or saves.
Modern additionally exposes smooth scaling, scanline, renderer-frame and other
explicit renderer-only toggles. Neither panel maps F10 into the original
action-dispatch range.

For the live, hash-admitted English DOS title session only, the Modern F10
diagnostics readout and `--runtime-diagnostics-json` may additionally report
the immutable F1–F10 table address, stride, dispatcher address and handler
entry addresses. The JSON object is named `millennium_dos_static_dispatch`;
its ordered `handlers` records join each raw `$3b..$44` action to the stable
declarative function-map ID and verified handler address while retaining the
flat `handler_addresses` list for schema-v1 consumers. The object declares
`static_only: true`. It is coordinator-owned, revoked with the
title adapter, and has no input observer, handler invocation, runtime-cell,
save, media-byte, or guest-execution surface. It is a preservation navigation
aid for the verified code table—not a control map or evidence that the title
has handed control to `2200AD.EXE`.

`MillenniumDosGameSession` can now retain a non-owning view of the authenticated
English `2200AD.EXE` specifically for offline/runtime-trace observation of the
two special actions. It does not make this path reachable from SDL: the title
return, action poll and native prerequisites are still unrecovered. Every
action observation is bound to the recovered action poll `$0f05`, and every
special-byte observation is address-bound (`$07f9` for raw `$0b`, `$da3a` for raw `$0c`),
so a byte recorded from one native cell cannot be reused as the other action's
prerequisite. Given an explicitly observed native byte, raw `$0b` is revalidated against the exact
dispatcher and `$11a4` handler before recording the one unconditional prefix
write `$07f9 := observed XOR $01`; it stops at its first native helper `$0666`.
The supplied observation, rather than a prior Project Eon trace, is retained as
the pre-write value. Raw `$0c` similarly revalidates its dispatcher and `$d570`
handler, reports whether explicitly observed `$da3a` blocks it or reaches
helper `$6c52`, and records no write. The session owns no game bytes, copies no
media, performs no native call, and never maps these raw action values to SDL
keys. Any altered executable or session without the original byte view is
rejected before an action trace is exposed.

The first table record (raw F1 / `$3b`) is now traced further without assigning
it a game-menu name. Its eight original bytes are
`00 06 09 1b 30 00 9a 6f`, so its handler entry is `$6f9a`. That handler clears
`AX`, calls the common display selector at `$d0c9`, and only then calls
`$771d`. The latter's byte-validated prefix writes runtime selector
`$da1f = 0`, retains `$12cc` at `$da20`, obtains word zero from the embedded
pointer table at `$27c4`, and therefore selects original in-image record
`$12cc`; the observed word is indeed `$12cc`. It selects mode `$07` at
`$75a8`, descriptor `$300f` at `$75a6`, and reaches its first further native
call at `$5b1f`. The selected record begins
`03 00 11 00 00 00 00 00` (notably byte `+02 = $11` and byte `+24 = $00`).
All these F1 setup stores occur after the native `$d0c9` call, whose return and
side effects are not yet emulated. `MillenniumDosGameSession` therefore keeps
an observed `$3b` poll separate from the later setup profile: it exposes the
profile only after an explicit trace observation that this exact `$d0c9` call
returned, and revalidates the complete executable then. Project Eon still
neither creates a host overlay for F1 nor names the handler nor writes any
original executable, archive, or save byte.

The second table record (raw F2 / `$3c`) is `06 0c 09 1b 31 01 ca 71`, with
handler entry `$71ca`. This handler reads its runtime byte at `$da26` and
compares it with `$02`. If the byte is lower, it repeatedly calls `$09fa` and
returns; Project Eon neither fabricates that runtime byte nor pretends the
gate was admitted. Its admitted path at `$71de` writes callback `$7221` to
`$6f98`, records the one-byte selector `$01` at `$6e98`, and makes a word list
at `$6e99`: it begins at original in-image `$1384` and advances by `$00c0` for
each unit calculated from `$da26 - 1`. The code then writes `$08` to `$da1e`
and calls `$0b76`. These are strictly address/value observations, not inferred
names for a menu, records, or action. Project Eon surfaces this gate after F2
in the SDL evidence panel while leaving original media and its unknown runtime
state immutable.

The third table record (raw F3 / `$3d`) is `0c 12 09 1b 32 02 aa 6f`, with
handler entry `$6faa`. It returns if runtime word `$a19e` is nonzero. Only
with that word zero does it inspect runtime word `$da27`; while that word is
zero it calls `$09fa` in the original wait loop. Its admitted setup at `$6fc6`
installs callback `$712a` in `$6f98`, writes mode `$00` to `$6e98`, and begins
its list at `$6e99` from the original far pointer stored at `$0112`. Project
Eon presents these two gates and setup addresses after F3, but does not invent
the runtime values, dereference a host-side replacement list, or assign the
handler a game meaning.

The fourth table record (raw F4 / `$3e`) is `12 18 09 1b 33 03 f9 72`, with
handler entry `$72f9`. It first reads runtime word `$a19e`; a nonzero value
returns immediately. Only when that word is zero does it place `$02` in `AL`
and transfer to `$ba5e`. The recovered common bytes first load `AX=$0005` and
call `$4d2c`, then at `$ba64` write `$07` to `$da13`, call `$9dd5`, at `$ba6c`
write `$09` to `$da1e`, clear `$75a9`, and return at `$ba76`. There is no
pre-call literal write. The first write is reached only when `$4d2c` returns;
the final two are reached only when `$9dd5` returns. These are code-validated
addresses and literal writes only: the calls' effects, their return behavior
for live runtime state, and the cells' meaning are not inferred. Consequently
F4 contributes no private-overlay effect, unlike F8's pre-call store. The
guard is not save-backed: original code at `$a557` contains
`mov cx,[$a19e]; mov word [$a19e],$0000`, but the preceding path branches on
native runtime values. This proves the guard's real producer without proving
that a fresh key event passes it. Project Eon exposes the clear site and the
conditional common-path writes as evidence, but never supplies the guard,
applies F4's writes to its overlay, invokes native code, or mutates
executable/archive/save media.

The fifth table record (raw F5 / `$3f`) is `18 1e 09 1b 34 04 97 75`, with
handler entry `$7597`. It loads `AL=$02`, has **no memory store**, then makes
16-bit near calls to `$be28`, `$0b9d`, `$4bf7`, and `$0b76` before returning.
The original handler's first call target begins `call $52f9`; therefore no
F5-owned pre-call state change exists and the first safe post-call boundary is
the return of an unexecuted native call chain. `$0b9d` begins by comparing
native byte `$07f9` to `$01` and can enter a native input/hardware wait;
`$4bf7` itself immediately calls `$0bd7`; `$0b76` begins with the same
`[$07f9] == $01` comparison. These operand and control-flow facts are not
gameplay semantics and do not justify a host-side overlay effect. Project Eon
displays this immutable evidence after F5 but never executes native calls,
supplies state, or writes the original executable, archive, or save media.

The sixth table record (raw F6 / `$40`) is `1e 24 09 1b 35 05 15 74`, with
handler entry `$7415`. It first returns when runtime word `$a19e` is nonzero.
On the admitted path it clears `AX`, calls `$d0c9`, then calls `$4d2c` with
`AX=$0022` and `$c980`. Only after those native calls return, the handler
snapshots bytes `$75a8` and `$75ae` into its own `$7412` and `$740f` scratch
cells and snapshots word `$75ac` into `$7410`; it then writes literal `$0c`
to `$75a8`, `$00` to `$75ae`, and `$3207` to `$75a6` before calling `$09fa`.
The immediately following `SHR BL,1`/carry branch can repeat that poll.

The immediately adjacent but separately entered `$7455` routine proves the
paired cleanup sequence: it copies `$740f` back to `$75ae`, `$7410` back to
`$75ac`, and `$7412` back to `$75a8`, then makes its first native call to
`$0b0c`. The actual dispatcher/callback edge that reaches `$7455` is not yet
proved; in particular `$3207` is recorded only as a literal word written at
`$75a6`, not dereferenced as a host callback. Therefore neither the temporary
stores nor the cleanup are a safe private-overlay effect. Project Eon exposes
this byte-validated, strict no-overlay boundary and never supplies the
guard/carry, invokes native code, applies the writes, or alters original
executable, archive, or save media.

The seventh table record (raw F7 / `$41`) is `24 2a 09 1b 36 06 21 75`, with
handler entry `$7521`. It returns when runtime word `$a19e` is nonzero. On its
admitted path it loads `AL=$1d`, calls `$4d2c`, calls `$073c` with
`AX=$0612`, then calls `$0666` with `AX=$012a`. The recovered bytes read native
runtime words `$da17`, `$da18`, `$da27`, `$da26`, `$da35`, and `$da37`, route
them through repeated helpers `$06dc` and `$05ce`, use helper `$077e` with
literal `AL=$2e` and later `AL=$25`, and end with calls `$0b9d` and `$4bf7`.
These are code-verified operands and control-flow targets, not assigned game
semantics. Project Eon surfaces the immutable F7 gate in its SDL evidence
panel; it never supplies the guard/runtime words, executes the helpers, or
writes original game media or saves.

The English DOS main-loop's first special action is separately bounded. Its
action `$0b` comparison/dispatch slice at `$d3e2` (43 bytes at file
`+$d2e2`, SHA-256
`1e4e43aad1a2507aa7f85189022063db0f0cb481d267ef79789a447c3e184d62`)
branches to `CALL $11a4` at `$d40e`. The handler prefix `$11a4..$11b9` (22
bytes at `+$10a4`, SHA-256
`2cd76e49776b940065ecb01418394984a9e03a6d6a6fc161c218f450faac1ed5`)
reads explicitly observed native byte `$07f9`, chooses AX `$018f` only when
that byte is zero (otherwise `$018e`), XORs the byte with one, and reaches
opaque `CALL $0666`. The evaluator reports that prefix only: it does not
invent an initial byte, invoke `$0666`, assume its return, or persist the
toggle to original executable/save media. The supplied Spanish executable
shares the handler prefix but has no proven matching action dispatch, so this
English-only route deliberately rejects it.

The shared English helper at `$0666..$0681` is separately bounded at file
`+$0566`: 28 bytes, `1e 56 50 2e 8e 1e 16 01 2e c6 06 c8 05 00 d1 e0 8b f0
ad 8b f0 e8 79 ff 58 5e 1f c3`, SHA-256
`8dc7586f3809a14f3ed6acd601cd42486841adb9d9cb09d3e9b1ed727329e485`.
It preserves `DS`, `SI`, and `AX`; loads `DS` through native `CS:$0116`;
writes literal zero to `CS:$05c8`; doubles caller-provided `AX`; reaches
`LODSW` at `$0678`; and stops at `CALL $05f7` at `$067b`.
`MillenniumDosSharedHelperPrefix` accepts only the supplied English executable
(full SHA-256 `427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`).
It does not invent the segment, dereference the selected table word, invoke
`$05f7`, assume a return, or commit any instruction's provenance to host or
original game state.

`MillenniumDosGameSession` can advance this helper only after its exact
observed `$0b` prefix, using that handler's proven selected AX value. The
advance is one-shot, rehashes the executable through the evaluator, and stops
at the same `$05f7` boundary. It cannot be entered before `$0b`, repeated, or
reached from an SDL key; it supplies neither the original segment/table word
nor any helper result or game-state effect.

An additional typed native session now owns the exact `$0666` helper itself
without weakening that game-session gate. It begins with the caller-supplied
`AX`, records literal `CS:$05c8 := 0`, explicitly observes the segment word at
`$0669` / `CS:$0116`, and requires a far word observation at `$0678` using
that exact segment and the instruction-defined offset `(AX << 1) & $ffff`.
The selected word is retained as the resulting `SI`; it is never sourced from
host or synthetic memory. The session then requires the exact `$067b -> $05f7`
call-return pair (`$067e`) before reaching RET `$0681`. Effects of `$05f7`,
the table contents, and all gameplay meaning remain external observations.

Active runtime ownership is deliberately narrower than the helper's many
static callers. It admits the helper only while the owned F7 session is at its
exact `$7537 -> $0666` call boundary with known `AX=$012a`, and requires a
nonzero ordered entry observation. Runtime word, far-word, and internal
`$067b -> $05f7` return observations then advance the typed child session.
Only after RET `$0681` may a later explicit return to the statically proven
F7 destination `$753a` complete that parent call. The child checkpoint retains
entry, selected offset, effects, and optional return by value. Reset and source
revocation destroy or hide both child ownership and checkpoint. The separate
`$11b7` special-action caller remains static evidence until its parent action
has an active runtime session; it is not silently substituted for F7.

That parent is now admitted only from the active post-overlay loop's exact
raw-`$0b` dispatch boundary `$d40e -> $11a4`. A single typed entry observation
supplies the original `$07f9` byte, explicit caller `AX`, exact helper edge
`$11b7 -> $0666`, and a nonzero sequence. The coordinator replays the existing
hash-bound game-session prefix and rejects `AX` unless it equals the prefix's
instruction-selected `$018f` or `$018e`. The helper RET must explicitly name
`$0681 -> $11ba`; the following call-free decrement loop is retained only as
the proven parent RET `$11c1`, whose later explicit return must be `$d411`.
Only then does the post-overlay owner resume its four-call poll tail. Reset and
source revocation discard the parent, child, sequences, and checkpoints.

The next English-only special action `$0c` is likewise bounded. Its admission
prefix `$d3e8..$d3f6` (15 bytes at `+$d2e8`, SHA-256
`e59faad9b95521837b340ff56ef032cb140327bfabb0b39be32d01bb9c05bda3`)
reads explicitly observed byte `$da3a`: nonzero returns to `$d3d2`; zero
matches action `$0c` and calls `$d570`. The seven bytes at `$d570` (file
`+$d470`, SHA-256
`f266d52e554a2e85147994b34eb69e7678cd9339fda1b99206c18fc05361232b`)
load `AX=$000d` and stop at `CALL $6c52`. No native byte is written before
that call; the evaluator neither invokes it nor assumes its return.

The action-`$0c` route can now own the independently authenticated GX adapter
without manufacturing the missing runtime values. Admission requires the live
post-overlay dispatch boundary `$d3f4 -> $d570`, an explicit zero observation
at `$da3a`, the exact `$d573 -> $6c52` call, explicit `AX=$000d`, an explicit
nonzero code segment, and monotonically increasing observation sequence. The
typed adapter then observes the word read at `$6c60` from `$0118`, the exact
far transfer at `$6c68` to that observed segment and offset zero, and the
overlay's actual `RETF` at offset `$0014` back to `CS:$6c69`. It finally
requires `$6c72 -> $d576` and the handler's `$d576 -> $d3f7` return before the
post-overlay poll owner resumes. The adapter span remains the already recorded
33 bytes at file `+$6b52`, SHA-256
`b34e5abf8ecd790fce3e7a032d7a7fcacc073d03909e98fd33f9503113e3ad87`;
construction is additionally gated by the complete English `2200AD.EXE`
identity. Checkpoints contain only addresses, observed scalar values, state,
and sequence records. They contain no original bytes or inferred overlay
result. Reset, source revocation, and replacement admission destroy the parent
and adapter sessions together. The runtime still cannot enter this route from
SDL until the existing title-to-post-overlay evidence boundary is closed.

The ninth table record (raw F9 / `$43`) is `30 36 09 1b 38 08 39 73`, with
handler entry `$7339`. It returns when native runtime word `$a19e` is nonzero.
Its admitted path clears AX and calls `$d0c9`, clears `$da30`, loads `AL=$02`,
sets code-local byte `$6e2f` to `$01`, and clears `$dad7`. If `$da39` is
nonzero it calls `$7b47`. It then loops through verified F8 preflight `$731a`
while `$da06` is below `$09`; otherwise it clears `$6e2f`, conditionally calls
`$7a9e` when `$da09` is zero, then calls flat-image target `$14124`. These are
strict code operands and branch facts, not inferred gameplay semantics.
Project Eon exposes the F9 evidence immutably; it does not supply native
runtime bytes, invoke native calls, execute the loop, or write archives, saves,
or other original media.

The eighth table record (raw F8 / `$42`) is `2a 30 09 1b 37 07 06 73`, with
handler entry `$7306`. It clears native runtime byte `$da30`, loads `AL=$02`,
and calls local preflight `$731a`. That preflight reads `$da39`: its nonzero
path calls `$7b47`; its other path reads `$da0a`, returns if it is zero, or
decrements it, applies `XLAT` through `BX=$db4b`, and jumps to `$7948`. Back
in the handler, `$09fa` is called and the following `SHR BL,1` carry branch
can repeat that call. F8's `C6 06 30 DA 00` write is the first F-key effect
that Project Eon reconstructs, because its byte-level semantics are fully
established and it executes before any runtime-dependent branch or call: its
private runtime overlay changes `$da30` to zero. The overlay begins with
`$da30` **unknown**, rather than deriving an initial value from `2200SAVE.I`;
a second F8 therefore records `0 -> 0`. It is not a mutable view of the
original COM image or a save serializer, and is never exported. The later
preflight/call path has no inferred initial state: `$da39`, `$da0a`, and `BL`
must remain explicit external observations and native helper semantics remain
unimplemented.
The preceding `$731a..$7338` preflight is independently hash-locked (31 bytes
at file `+0x721a`, SHA-256
`71c2c4189e66104aea08d4f7040e9d6bc873eb6717607eed30cf61ce27f5ac2e`).
Its two runtime bytes are explicit evaluator inputs: nonzero `$da39` reaches
opaque helper `$7b47`; zero `$da39` with zero `$da0a` returns; otherwise it
decrements `$da0a`, uses the decremented `AL` as an `XLAT` index through
native-memory table `$db4b`, then jumps to `$7948`. The table lies beyond the
COM image, so Project Eon records only its original address and index—never a
fabricated table byte or jump effect.
When a caller has independently observed that external XLAT result, the exact
local `$7948..$7967` prefix is now also hash-locked (32 bytes at file
`+0x7848`, SHA-256
`c52d83152fef75a81d8956b76e7c6931ced4de6a579f4233faf8a28c3cdc72c9`).
It clears `$da09`, writes the explicit translated `AL` to `$da06`, and uses it
as a bounded index into the ten-word in-image selector table at `$78f4`
(20 bytes at `+0x77f4`, SHA-256
`c42e986a183a46d7b4cdf7787766e5f81446b444180e0cf34d9fa5f4b8d50a0d`).
The resulting original pointer and the `$6e2f` zero/nonzero gate are exposed
as facts only. No XLAT result is invented, no selected pointer is executed,
and the following pointer-controlled interpreter remains a boundary.
The first local branch in that interpreter is now separately hash-locked
without crossing a native call. Its `$7948..$799b` bytes (84 bytes at file
`+0x7848`, SHA-256
`99267e09fea1f7d3227b49b3c80a2eacf6673df542bb063da7c54ce87df8a666`),
the ten-word selector at `$78f4` (the hash above), and the selected-record
bank `$77f8..$788f` (152 bytes at `+0x76f8`, SHA-256
`53315644dbe9478d9e8b919d3958cf64cac95260fd3f89b600d92275f97e089c`)
show the following bounded control flow. An explicitly observed nonzero byte
at `$6e2f` branches to `$799a`, restores DS, and returns at `$799b` before any
selected record byte is read. An explicitly observed zero byte selects one of
the ten original pointers, reads its first byte and following word as local
register facts, then reads the record's byte `+3` as a first-list count. All
ten supplied records have a nonzero count; their first list byte reaches the
opaque `CALL $7924` at `$797f`. For example, selected index `$02` identifies
pointer `$7815` and raw prefix `04 73 28 01 84`, reaching that boundary with
the first list byte `$84`. The byte/word fields are not assigned gameplay
semantics, `$7924` is never invoked, no return from it is assumed, and no
later record bytes, calls, runtime writes, saves, or original media are
executed or changed. The same three hashes are present in the supplied
Spanish FAT12 `2200AD.EXE`; this proves only the narrow shared byte path, not
the unrecovered Spanish executable ABI.
After a preflight return, the eight original bytes at `$7312` (file
`+0x7212`, SHA-256
`2bf85a49d14034fb5562af6188745810721fd42e495877464d04f69783525a0a`) are
also modeled as a bounded local trace: `CALL $09fa`, `SHR BL,1`, `JC $7312`,
`RET`. The evaluator requires explicit low-byte `BL` returns from the opaque
`$09fa` helper, records each shift, repeats only when the shifted-out bit is
one, and rejects an unterminated sequence. It does not call `$09fa`, invent a
preflight result, or write original runtime/save media.

`MillenniumDosGameSession` can retain one ordered, evidence-only F8 prefix
when a capture has already supplied the action at poll `$0f05`, bytes
`$da39`/`$da0a`, and—only after the external XLAT boundary—the translated
`AL` plus `$6e2f` gate byte. It records the proven local writes in order:
the handler's `$da30 := 0`, the conditional `$da0a` decrement, then
`$da09 := 0` and `$da06 := AL`. Each stage rejects detached or out-of-order
observations and stops at `$7b47`, local return, XLAT, or `$7924`; no current
launcher route constructs this session, maps an SDL key to F8, or uses these
facts to enter `2200AD.EXE`. This is a capture-consumption boundary for a
future fully admitted game trace, not a game-input implementation.

For the distinct local-return arm of `$731a` (`$da39 = 0`, `$da0a = 0`), that
same session may additionally consume one ordered sequence of observed `$09fa`
BL returns and execute only the hash-validated `$7312` `SHR`/`JC` tail. It is
one-shot and rejects a table-jump/opaque-helper preflight or an unterminated
sequence; neither `$09fa` nor BL is emulated or synthesized.

The tenth table record (raw F10 / `$44`) is `36 3c 09 1b 39 09 84 73`, with
handler entry `$7384`. It returns when native runtime word `$a19e` is nonzero.
Its admitted path clears AX and calls `$d0c9`, clears `$da30`, loads `AL=$02`,
clears `$dad7`, and sets code-local byte `$6e2f` to `$01`. If `$da39` is
nonzero it calls `$7b47`. It loops through the verified F8 preflight `$731a`
while `$da06` is below `$02`; it then clears `$6e2f`, conditionally calls
`$7a9d` when `$da09` is zero, and reaches direct calls `$4140`, `$7bcb`, and
`$a2a0`. A final poll at `$09fa` depends on `$da41` and can repeat according
to `SHR BL,1`/carry before call `$4111`. These are exact code operands and
control-flow targets only. Project Eon presents this immutable F10 trace; it
does not provide native guard bytes, execute calls, run the polling loop, or
write original archives, saves, or executable media.

### Millennium DOS GX startup-record boundary

The original English `2200GX.EXE` contains a further bounded continuation of
the already validated `2200AD.EXE` startup selector. The four genuine overlay
entries `+$0090`, `+$0097`, `+$009f`, and `+$00a7` select source records at
`+$0070`, `+$0080`, `+$0078`, and `+$0088`, respectively. The exact 94-byte
entry span `+$0090..+$00ed` has SHA-256
`8d412472415d513482b5c70198bb1aa04fa0d25798dd5f4b40b262151c489736`; its
four contiguous eight-byte source records have SHA-256
`1b92e08f514f6b6dee4683550e2d9363d39e6ed0375ac9c9e2b652754326965f`.

All four paths converge at `+$00b2`. The original code copies four words from
the selected source to `+$0065`, stores the low byte of the final copied word
at `+$006d`, then updates words at `+$00f4`, `+$00f0`, and `+$00f2` through
the encoded wrap masks before storing literal `$47ea` at `+$005c` and
returning. `MillenniumDosGxOverlayStartupRecordEvidence` accepts only the
full supplied GX executable and the independently hash-identified caller
selector. `MillenniumDosGxOverlayStartupEvaluation` executes this exact,
call-free suffix in a transient overlay only after explicit observations
establish both the preceding private-wrapper return and the adapter's `RETF`
return. It preserves the selected source record, every little-endian word
copy, the final-byte store, and the three masked-state results
`+$00f4=$00f4`, `+$00f0=$00f2`, and `+$00f2=$00f6`; the `$000f` entry's prior
`+$005a=$b800` write is recorded too. The encoded `RET`/`RETF` chain reaches
caller return site `$d376`. No missing return is fabricated, and all writes
remain offsets in a disposable host overlay: no original executable, archive,
save, screen, layout, resource, or display state is modified or inferred.

`MillenniumDosGxStartupSession` exposes the same suffix to runtime code only
through ordered trace observations: a private-return AX word, the original
`$da05` byte, then a separately observed adapter return. It begins at boundary
`$0129`, stops at adapter call `$d373`, and reaches `$d376` only after the
last observation. From there it composes the independently hash-locked caller
continuation: six individually observed local-call returns advance to its
second `$da05` read at `$d388`, and a separately observed byte selects the
existing `$d1a1` or `$d1b5` private-INT boundary at `$0129`. The second byte
is never inferred from the earlier selector because the original rereads it
after opaque calls. The public overlay view retains only bytes written by the
verified evaluator. Its admission object privately owns exact in-memory copies
of both verified leaves for the lifetime of the span-based session; these are
never exposed, installed, written, or persisted. Out-of-order or repeated
observations are rejected, and the session neither starts from the launcher
nor emulates DOS, private calls, overlay loading, or a title handoff.

An external capture can now document exactly this boundary with adapter
`millennium-dos-en-gx-startup-v2`. Its event stream is restricted to ten
ordered records: the `$0129` private-return observation (including, but not
interpreting, AX), the `$d349` `$da05` read, the GX `+$00ed` `RETF` to
`$d376`, returns from each of the six call sites `$d376` through `$d385`, and
the independently observed `$d388` `$da05` read. Both observed byte values
are opaque lowercase hexadecimal provenance. The trace parser requires the
exact clean English DOS outer-release hash and reports recovery-map
boundaries. A separate admission helper accepts *only* that complete grammar
after its caller has independently passed `validate_reference_trace` (which
pins the manifest, event-file size/hash, and source release). It then creates
a fresh transient session and feeds the three already-validated raw values in
their recorded order. It rejects partial, reordered, malformed, altered-media,
or out-of-order input. This is not emulator replay: it executes no original
instruction, DOS service, private interrupt, or opaque local callee, and it
stops at the second `$0129` private-INT boundary without drawing a frame or
starting a title/game session.

The generic trace validator and the GX runtime gate are deliberately separate
checks. The gate rehashes the event file after validation, reopens the pinned
outer archive through `VerifiedReleaseMedia`, and extracts only the two
hash-addressed executable leaves required by the call-free suffix. Private,
destruction-ordered backing buffers close the session-span lifetime inside the
admission result; no original bytes or capture path cross its public API. The
standalone gate does not acquire or replace the coordinator's active release
and cannot publish a runtime session, input route, frame, audio route, title
handoff, or game state. A changed event file, archive, adapter, or release
identity fails closed at this second boundary.

The release coordinator also defines an engine-owned successor state,
`MILLENNIUM DOS GX STARTUP BOUNDARY`. It can be entered only when this strict
trace names the exact active English DOS release and the live session has
already reached `MILLENNIUM DOS TITLE HANDOFF BOUNDARY`. Publication is
atomic: failure preserves the handoff state; success owns the complete trace
admission and exposes only its terminal state, six observed local returns,
the `$d376`/`$0129` boundaries, and reconstructed sparse overlay writes.
Reset and source revocation destroy it before another release is admitted.
The state admits no host input, presentation, or audio. The current English
path still stops at the independently unresolved sound-driver ABI, so this
successor cannot yet be reached honestly from CLI or SDL; the trace is never
preloaded and never substitutes for that missing handoff.

### Millennium DOS GX dispatcher slot 13 boundary

The already hash-identified `2200GX.EXE` dispatcher table maps raw selector
slot 13 to `+$08d0`. Its exact 148-byte handler span, `+$08d0..+$0963`, has
SHA-256 `afd0e53d6588f8576da75c48155d63b8f1b2380f02c9d2adfc65a27e78e25ee0`.
It saves ES/DI/DS/SI, contains direct near calls at `+$08d4`, `+$08d7`,
`+$08fd`, `+$093d`, `+$0940`, `+$094f`, and `+$0952`, and encodes zero stores
to words `+$00f0`, `+$00f2`, and `+$00f4`. A literal `CMP AL,$20` branches to
`+$090b`; an independently native word flag branches at `+$0909` to `+$0910`,
while its fall-through is the local return. The
other literal route advances/wraps encoded state offsets, makes more direct
calls, and uses a short back edge at `+$0962` to `+$08fc`.

`MillenniumDosGxOverlayDispatch13Evidence` accepts only the full known GX
SHA-256 and the independently verified dispatcher table. It exposes these
instruction operands and bounds as a conditional static trace; it does not
choose dispatcher input, supply call returns or branch values, interpret the
stored words, or execute/write any original media. The evidence is available
to both Original and Modern presentation modes without altering Original
semantics.

### Millennium Spanish DOS floppy evidence

The original-media selector is separate from Project Eon's launcher locale:
`--release-language es` with `--game millennium --platform dos` selects only
this FAT12 edition. It never maps a Spanish UI locale onto English media or
falls back to English if the Spanish hash is absent. When both DOS editions
are installed and no original language is selected, English is the documented
default only when it identifies one outer release for that already selected
DOS platform; Spanish remains an explicit hash-bound `--release-language es`
choice. If one language identifies multiple outer containers,
`--release-sha256` is required.

### Launcher platform-card admission

Platform cards are driven only by the scanner's hash-verified
`ReleaseArchive` identities. A platform with no such identity is visibly
unavailable and cannot advance or launch. English is an automatic choice only
when it resolves to one exact outer SHA-256. Otherwise each verified outer
container receives its own release card, labelled with language and a short
identity hash; direct CLI launch requires `--release-sha256`. This keeps an
unrecognised, incomplete, or ambiguous real-media candidate from becoming an
implicit Atari ST (or other platform) fallback or a scan-order selection.

After CLI or card resolution, the launcher first constructs one immutable
`LaunchRequest` whose game, platform, language, and outer SHA-256 have all
been copied from the same resolved `ReleaseArchive`. Every runtime loader then
receives that resolved archive object directly as part of the same session
admission result. It does not search the incrementally scanned release list a
second time by language, platform, or hash. Modern-pack admission and F10
diagnostics use the same resolver. The identity therefore stays fixed from
card selection through Original/Modern resource reads, bootstrap/opening
construction, and provenance display.

Mouse and touch cards share this exact admission route. On iPadOS an
`SDL_EVENT_FINGER_DOWN` normalized coordinate is converted through the active
letterboxed renderer before the same game/platform/release/profile handler is
called. SDL's compatibility touch-mouse events are ignored, so one physical
tap cannot advance two card pages. Touch never bypasses media hashing, release
selection, or the Original/Modern profile choice.

Every verified card displays its explicit recovery coverage: **Recovered
startup**, **Recovered opening**, or **Bootstrap only**, rather than implying
full runtime parity. The label preserves exact-media admission while making the
next unsupported native-API/callback boundary visible before a user enters the
profile flow; it does not disable, replace, or emulate the documented bounded
session.

The same selector is strict for read-only provenance inspection: `--inspect
--game millennium --platform dos --release-language es` reports only the
Spanish hash-verified release. If that exact identity is absent, inspection
returns no verified release rather than listing a sibling language as fallback.

The first Modern pack profile is explicitly English-only. Combining
`--modern-pack` with `--release-language es` is rejected before scanner, SDL,
or external-pack I/O. This prevents an enhanced English title image from
being used as a fallback for Spanish pixels; a Spanish pack needs its own
source-release and renderer mapping evidence.

The verified Spanish outer archive contains one 737,280-byte FAT12 image
(SHA-256 `1cb7d399ab22110317b1c7486a575c00895f12a17268d0c984ac264a5695961d`).
Its 39 root entries include distinct `TITLE.LIB` (18,998 bytes, SHA-256
`30d6ccb95e7f501d59e72fc2e34583302116bd88f6eceaae989f6ad986ef7f19`) and
`2200AD4.BIN` (13,254 bytes, SHA-256
`8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31`).

The same native LIB reader finds 38 resources at directory `$486e`. `P00`
starts at `$000006`, has 10,555 bytes, and decodes to a 320×200 indexed frame.
Its index bytes match the supplied English release (`85ec…f4ee`), while the
Spanish palette/translation produces its own RGBA SHA-256
`667e297e1cd2860fa5dd6b10749d3af7859dad0844408a32a4d04a682153bc92`.
The reader therefore retains the release's actual palette rather than
substituting an English one.

Spanish `2200AD4.BIN` has its 41 NUL-terminated celestial labels at `$03db`,
not the English `$03d2`; Project Eon reads the media bytes at the observed
layout and preserves labels such as `Tierra ` and `Asteroides ` unchanged.
The live FAT12 `MILL.BAT` is the only standalone launcher documentation in the
recognised corpus: 437 bytes at first disk offset `$2c400`, SHA-256
`1fbb8246d496a6b3a35759a917ef7ae7ba36487de73104f2df81f5a1f8d9f474`. Its
verbatim original text describes `IBM`, `IBM e`, `IBM m`, `TANDY`, and `EGA320`
launch choices, corroborating the byte-validated driver request chain but not
any gameplay control. Two apparent `README` directory-like records at raw
`$38240` and `$3bc40` are allocation slack, not live FAT12 entries, and are
explicitly excluded. The actual Spanish launcher evidence is `IBM.COM` (1,587 bytes, SHA-256
`84b7d158c770117aeaa07cb5ea2e7ed4a6bcc288d6b352d82569ff4d97b2fda9`). Its
hash-locked caller `$023d..$0252` first loads literal `TITLES.EXE` from
`$071d`, calls local `$0339`, then conditionally reaches the second literal
`2200ad.exe` at `$0728` and calls that same local callee. The 48-byte callee
`$0339..$0368` has SHA-256
`c2f5b915a0fbbc7a25d8a3f4c0e5fcc97eb197d44048eaff53e2046eb6e7c32c`; the
Spanish FAT12 targets are independently hash-identified as `TITLES.EXE`
`02082c35e18cee330f7d1b88098f502e68011f7e47a3a649961f6f03d1d14fe7` and
`2200AD.EXE` `9f7d6f28f71eb7f2f6bb48cb3977efbf45049fc74083f8cbc865ec25396330c6`.
The local callee has now been decoded through its complete 48-byte span. It
inherits the caller's `DS:DX` filename, establishes `ES:BX = CS:$0708`, then
issues `INT 21h` with `AX=$4b00`; after restoring its segment/stack setup, its
carry branch at `$0362` targets `$0369`, skipping the local `AH=$4d` child
status request and `RET` at `$0368`. These are register and control-flow
facts anchored in the original COM bytes, not an emulation contract: Project
Eon does not invoke either DOS service, supply a carry or AL result, assume a
child return, or run either target's unrecovered ABI.

The three exact Spanish FAT12 programs (`IBM.COM`, `TITLES.EXE`, and
`2200AD.EXE`) now have a joint byte-complete linear candidate report. Its
external report SHA-256 is
`9d9834ecf9acc62877e4d757d1c0ba1b87d9045fa7f918238f7d8d00171bfd61` (29,513
lines). Each entry uses the COM-style `$0100` candidate origin, but the report
does not choose DOS/private/BIOS return values, child status, code/data
classification, input semantics, or a game state.

Spanish `TITLES.EXE` is separately accepted only at its own SHA-256 above. Its
own bytes retain entry `$1b80`, private wrapper `$0122`, and post-title
`$1968 -> $1931`: five AX=`$0013` private calls followed by helper `$1917`.
The exact Spanish binary also contains one unique `INT $21/AH=$06/DL=$ff`
console-availability poll at `$0d0a`; its `AND AL,AL` / `JNZ` path enters the
same local exit at `$1c54`. Eon therefore permits a host key event to record
this strictly availability-only Spanish title hand-off. It neither assigns a
DOS character nor executes the following private driver, DOS return, IBM.COM
child status, or `2200AD.EXE`. This locks a real local input/control path
without substituting English resources, drivers, ABI effects, or frames.

`MillenniumDosSpanishTitlePresentationEvidence` separately binds the visible
Spanish title to this same executable identity rather than merely finding a
similarly named library entry. The exact `$1c14..$1c1f` selection bytes set
AX to zero, call `$1725`, then call the local codec path `$1004` and title
transition `$1941`. They are bound to the full Spanish `TITLE.LIB` SHA-256
`30d6ccb95e7f501d59e72fc2e34583302116bd88f6eceaae989f6ad986ef7f19` and its
`P00` resource at `+$000006`, 10,555 bytes, SHA-256
`91c315133e58634d7327c7d3a3e95ecaa035580200f609f161db6b044261b43b`.
This proves the source provenance of the already-rendered original Spanish
title only; it does not execute codec/transition calls, assign cadence, or
cross any private-driver boundary.

Spanish `2200AD.EXE` has a separately recovered COM startup prefix, not an
English substitute. Its entry preserves `DS=CS` and `ES=CS`, then jumps to
`$d2cd`. The next 70 original bytes are SHA-256
`acbfcacc4cfac948944e42181f2fe0dfec11b9ab2c9b79b8aff79d958c5469c6`: they
set `SS=CS`, `SP=$da00`, prepare `AX=$001f` and `ES:BX=CS:$d1bb`, then call
the wrapped private entry `$0124`. If that original call returns, its AL is
compared with `$01`: the equal route calls `$d1be`, while the other route
calls `$d1d2`. The original word store at `$d14a` is recorded as a code
operand only. Project Eon supplies neither the private return nor AL, takes
neither branch, and creates no Spanish game state or English fallback.

Both resulting local callees are now bounded in the Spanish executable. The
AL-equal target `$d1be..$d1d1` is 20 bytes, SHA-256
`fdfc8f02550ee226dea27b1ac0204d1ead083c9d5585e18103bfe67435f0a5bb`: it
prepares `AX=$0004`, `ES:BX=CS:$d1bc`, calls private `$0124`, then local
`$044e`, and only after both returns stores literal `$01` at `$da05`. The
other target `$d1d2..$d1ed` is 28 bytes, SHA-256
`6b8180c8f3b01e1f8810b2132756486dc761aee980949643129eeb53f6e86472`: it
prepares the same AX/ES:BX pair, calls `$0124` and `$0466`, then reads `$da05`
and compares it with `$02`; only its equal route stores `$b800` at `$0107`.
The two follow-up routines, private return values, and predicates are still
unrecovered. Thus neither branch becomes a presentation or simulation path.

The follow-ups are distinct Spanish byte evidence. `$044e..$0455` is eight
bytes, SHA-256 `38889279a8b89e0e600bb25298015ccd8aadc09ea3858a1790097b3f7ff4ea8f`:
it writes literal `$01` to `$da05` then returns. `$0466..$047c` is 23 bytes,
SHA-256 `b17db26fa4fa8b7307fb767ff98351bd6dcca202829dd2d9348ff4991942d779`.
It initializes `CX` to 16 before a local `LOOP` back edge over the in-image
table `$0456..$0465`
(`00 01 02 03 04 05 06 07 38 39 3a 3b 3c 3d 3e 3f`, SHA-256
`ce46bce999708ea5109a857b0b6ecc02ece34eaf431cd148ef1aa1c0e80aed0a`), makes
`INT $10` request with `AX=$1000`, increments `BL`, and returns. The external
interrupt's register effects are unrecovered, so the initial `CX` value does
not establish a runtime request count. This is a static palette-request trace,
not proof of the startup branch or authorization for a host palette mutation
or screen.

The Spanish FAT12 image also supplies its own `EGA640.BIN` (4,630 bytes,
SHA-256 `ef031b0b6e720ab2dafc1eb6373ddb76e0ff15f7b59ac785265c5136be153daf`)
and `MCGA.BIN` (4,346 bytes, SHA-256
`3fb76b2ccccffc304b0525cd410b940bbb61e3d1a7a90340d72e5683d7f0211d`).
Both are parsed only after these Spanish identities and retain their own
function-$06 and function-$13 dispatch targets. Matching offsets are evidence
of local code structure, not permission to load an English driver or execute
the private ABI.

The English DOS `TITLE.LIB` (18,907 bytes, SHA-256
`6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678`)
and `GX.LIB` (312,748 bytes, SHA-256
`4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f`)
share a verified banked container. Its six-byte header stores a little-endian
entry count, 16-bit directory offset, and 64-KiB bank byte. Each 12-byte entry
stores a 16-bit asset offset, bank byte, reserved zero byte, and NUL-padded
eight-character name. `TITLE.LIB` has 38 entries at directory `$4813`;
`GX.LIB` has 180 at `$4bd3c`. Native parsing rejects duplicate names,
non-monotonic resources, invalid padding/flags, and any range outside the
directory boundary. The English DOS gameplay-canvas reader additionally
requires the full `GX.LIB` leaf hash before it reads IMG00/IMG01, so matching
resource names or image prefixes alone cannot substitute a different bank.
The catalogue reader now visits all 180 resources only after that full-leaf
check. It retains each original name, range, leaf hash and—where the bounded
codec-2 decoder accepts it—dimensions, compressed-span length and decoded
pixel hash. A decoder rejection is recorded as an explicit per-resource format
boundary; it does not select an alternate codec, fabricate pixels, or infer a
screen role. In the verified English leaf the sole current boundary is `IMG19`
(resource 25, library `+$1b8dd`, 1,398 bytes, SHA-256
`e86a92133716dc7a54cc4d113a72af25d307c0e338bf77491205d19493403838`): its
codec-2 run would overrun the strict output extent by one pixel. Static
disassembly of the original reader `$1390..$14dc` confirms that the `$e` run
path adds two to `CX`, subtracts `CX` from remaining `DX`, then executes
`REP STOSB` without an underflow guard. Thus this record reaches an original
destination-buffer-overflow boundary rather than proving a safe clipped image
or an alternate format. The resulting inventory is diagnostics-only and
discards decoded pixel buffers after hashing them.
The single-entry English `LAST.LIB` is likewise hash-locked before its `last`
bitmap and palette are decoded. Its directory shape and bitmap profile are
additional bounded-format checks, never a substitute for original leaf identity.

The English `2200AD4.BIN` static-data file (12,494 bytes, SHA-256
`1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d`)
contains a NUL-terminated celestial-label table at file `$03d2`. The native
reader preserves all 41 labels and their exact byte offsets, from `Inner
System` through `Asteroids `. It does not trim the original trailing spaces or
invent a mapping from those labels to mutable simulation records: the loaded
file proves this immutable display table, not the full game-state layout.

`2200AD.EXE` also contains a hash-locked static request for this exact file:
CALL `$d332 → $101a`, source name `$100d` (`2200AD4.BIN`, 12 bytes,
SHA-256 `91032791cbe9e4cfaa88d2f3d9d4882e58dd66ccfbc8a0c457af21dfcefd63ae`).
The 39-byte loader `$101a..$1040` (SHA-256
`d81719b0293c15ad5edbc5c816feb0c44e78abdde749473e5b5795848e4c86cb`)
uses original DOS open/read/close wrappers. DOS results, the destination
segment/buffer, and all returns remain unmodelled preservation boundaries.

The same data file begins with a verified 435-entry, 16-bit static-text
pointer table ending at `$0365`. It maps to 434 distinct raw records in the
English release (one target is intentionally shared) and is not target-sorted.
Project Eon preserves pointer order and raw record boundaries without assigning
meaning to the native control bytes. Each boundary is retained as an original
offset, length and SHA-256 rather than a copied byte vector; the supplied
`2200AD4.BIN` remains the only byte source. The exact cross-edition evidence
is in [the static-text report](generated/millennium-dos-static-text.md).

`MillenniumDosStaticDataEvidence` now admits this diagnostic only for the two
complete, hash-recognised `2200AD4.BIN` leaves: English (12,494 bytes,
SHA-256 `1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d`)
and Spanish (13,254 bytes, SHA-256
`8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31`). Both
have 435 pointers and 434 raw record extents; their real celestial-table
sources remain separately located at `$03d2` and `$03db`. Inspection reports
the exact per-edition topology anchors plus the five
hash-locked original control-text records for each edition as provenance only.
It neither binds their printable literals to SDL input nor reads a catalog as
mutable state, UI layout, or a DOS runtime result.

Five parallel English/Spanish pointer records preserve genuine control-related
**text** without proving a host binding: indices 271 (`left button / space` /
`boton / espacio`), 350 (`press space bar to continue...` / `pulsa espacio para
continuar..`), 390 (`press left button to continue...` / `pulsa el boton
izquierdo para seguir`), 398 (`MOUSE MODE` / `MODO RATON`), and 399
(`KEYBOARD MODE` / `MODO TECLADO`). The English source spans are `$12a7`,
`$1d88`, `$2aef`, `$2bcd`, and `$2be3`; their Spanish counterparts come from
the independently validated FAT12 `2200AD4.BIN`. These literals are available
to inspection as original data only. No caller-connected code proves which
input selects a mode or continues a prompt, so Project Eon does not convert
them into SDL mappings or a reconstructed keyboard reference.

`MillenniumDosControlTextEvidence` accepts the two separately hash-identified
original static-data files, never a translation fallback. For English, indices
271, 350, 390, 398, and 399 select records at `$12a7`, `$1d88`, `$2aef`,
`$2bcd`, and `$2be3`; their raw-record SHA-256 values are
`4ff26c46bfaba03c12a1a29271499c81d044ce2cccc8db06ad3e07535ad5445c`,
`ab5a128110d288c166213ef0e64b8593d1945ab8e9624363c573fe8ef942f818`,
`b0676d538a2ef6b07cdf467bb10a4dbea34af96fccafc90180a01825935c1d4f`,
`220c3cd2cb86c2353f8f9320e6ec7c469007e4bd31e11dce52c847f8c510c5cc`, and
`0951952248daef3634e418d0bed0cfa2ea8cd58f7975ee5e77880c54ad731f2d`.

For the supplied Spanish FAT12 `2200AD4.BIN` (13,254 bytes, SHA-256
`8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31`), the
same pointer indices select that edition's raw records at `$1351`, `$1f41`,
`$2d99`, `$2e98`, and `$2eae`. Their SHA-256 values are
`1644bb8d9ecb1e41a50804e6966a9f91e99433968d6ce690aa1e8aaad79e00c1`,
`5d3b18d963f840dce41371210411578f218add619a52c39e49b382db2bb7f0b6`,
`6af12fa55735c3a6a6a986af3242472e47c01480d2b3e180c21e1996df04cdfd`,
`cc2cbde218ba9d86e805bf2247d6acf13a15019d28a840fdb67345be5efb28c2`, and
`e9d50a0d17dd4d11a008b88ccedb3f8b60dd6bdb3ec126ef8e28199b96f143d0`.
The parser returns only those exact supplied printable substrings while
retaining each raw record's native prefix and boundary as provenance. The
original static-data loader establishes that the file is requested, but its
runtime destination and any input-dispatch caller remain unrecovered; these
texts are therefore not host controls.

### Millennium DOS GX canvas

The first two `GX.LIB` entries establish a separate authentic bitmap path.
`IMG00` is a codec-2 240×33 resource containing a 256-entry RGB6 DAC after
its stream; `IMG01` is a codec-2 320×167 indexed canvas. Its 68-byte
post-stream index table selects entries from the `IMG00` DAC. The bounded DOS
LIB reader now returns borrowed ranges into the hash-verified supplied library
rather than retaining a whole-LIB or per-entry copy; callers retain the source
for the lifetime of each view. Project Eon decodes this pair in memory and
records the remaining resource-table tails only as original-library offset,
length and SHA-256 rather than retaining opaque source-byte copies or
inventing UI/state meaning. Exact offsets, sizes and pixel hashes are in [the
GX canvas evidence](generated/millennium-dos-gx-canvas.md).
GX and `2200SAVE.I` are inspection-only preservation evidence. The verified
`TITLES.EXE` poll establishes neither a process exit nor a DOS return to
`MILL.COM`, let alone `2200ad.exe` startup, GX selection, or save-state
initialization. The SDL launcher therefore keeps the original P00 title frame
at this boundary and neither draws the GX canvas nor opens a save panel.

`TITLE.LIB` entry `P00` is the first genuine title image: extent `$000006` to
`$002941`, 10,555 bytes. Its codec-2 record declares 320×200 indexed pixels,
maximum index 35, and a `$25d7`-byte stream. The decoder consumes low nibble
then high nibble; controls `$0`–`$d` add one of 14 verified deltas modulo 36,
`$f` supplies an absolute index, and `$e` repeats the previous index. The
64,000 row-major indices hash to
`85ec11c9f943672df2ba2a4e2837ce1f3158d61648ec07bcdc84b381bd24f4ee` with
7,386 nonzero pixels.

The remaining `$348` bytes of P00 are verified VGA colour data. Relative to
the P00 record, the `$300` bytes at `$25f3..$28f2` are 256 consecutive RGB6
triples (DAC index 0 first, component order R/G/B); their SHA-256 is
`b6dd34314102e429fdd98390b1fda27d3ea94d16bfcefa2983e3e319a2a20eae`.
The 36-byte table at `$28f3..$2916` (SHA-256
`652ea21cfa18c27470daaee4521d863a3d377f803a5f80ba0132af49b24083d4`) is
retained as an original-record offset, length, and SHA-256 but neutrally
named: this path does not prove its purpose. Project Eon deliberately does not
make a second byte copy of this opaque table; the supplied record remains its
only byte source.
The final 36 bytes at `$2917..$293a` translate the decoded logical indices
`0..35` to VGA DAC indices; their SHA-256 is
`cd7a7f81dd75249a8669e0f4c1792d99b37f3ea28c54319a3f2e84b4a86ff3e2`.
`TITLES.EXE` selects this exact latter address for its mode-1 `XLAT` path:
`record + $1c + word[record+$1a] + $300 + byte[record+$01] + 1`
(file `$139f..$13d6`, loaded `$149f..$14d6`). Its `P00` values resolve to
`$2917`. The verified display drivers write their supplied triples unchanged:
`VGA.BIN` `$104e..$105d` writes DAC index to `$3c8`, then three `LODSB` values
to `$3c9`; `TITLES.EXE` `$1226..$1232` uses the same order for animated DAC
entry 9. The hardware values are 6-bit, `$00..$3f`; Project Eon expands them
for SDL with `(v << 2) | (v >> 4)`, an explicit host-presentation adaptation,
not an invented original conversion. The resulting 320×200 RGBA title hashes
to `500a1451ab435a9c8ffaf1dbfaacee52cca0e32b375c883a45dd8f879a952888`.

`MillenniumDosTitlePresentationAssets` makes the full recovered data boundary
available to an SDL renderer in one hash-locked object. It admits only the
English `TITLE.LIB` SHA-256 above and the independently byte-validated
`TITLES.EXE`/`MILL.COM` profile: P00 is retained with its original record
extent (`+$000006`, 10,555 bytes), decoded indexed pixels, RGB6 DAC tables,
logical-to-DAC translation, and in-memory RGBA expansion. The same object
contains the complete contiguous P01–P25 bank, its 37 decoded 368-pixel
records, their original order, offsets, per-record identities, and the
mode-two logical-to-DAC byte ranges already established by the static title
code. This is a renderer-ready asset index, not a reconstructed title movie:
it neither composites a patch onto P00, invents a destination buffer or
palette mode, assigns a delay, nor maps a host key to title input. No media is
written, unpacked, copied, or included in the executable; all derived buffers
exist only while the caller holds the in-memory read of the original archive.
The English DOS runtime admission uses that same complete object before it
publishes P00 to SDL, so an independent P00-only decoder cannot admit a title
whose linked transition bank or title-flow profile has failed validation.

## Automation integrity

GitHub Actions runs Gitleaks over complete history plus native build/test jobs
on Linux, macOS, and Windows. The manually dispatched release workflow creates
GitHub release packages only when explicitly invoked by a maintainer; ordinary
pushes to `main` do not publish releases. Build verification uploads remain
non-published artifacts for CI inspection only.

All action invocations are pinned to full Git object IDs, with the reviewed
release label preserved in a comment; the same immutable-reference rule already
applies to SDL3, zlib, and libpng source fetches. Each platform upload also
contains an adjacent schema-1 JSON integrity manifest. The manifest is generated
after that platform's artifact validation and records the source commit, artifact
basename, byte length, and SHA-256. It is a transport-verification ledger only:
it neither signs nor publishes a release, includes no workspace path, and never
opens or embeds user-supplied game media.

Before upload, CI validates each generated ledger independently with
`packaging/verify-artifact-manifest.py`. The verifier accepts only the exact
schema, a full lower-case source revision, uniquely sorted safe basenames,
non-symlink regular artifacts, exact byte lengths, and SHA-256 values. Its CI
mode also rejects unrecorded entries in the upload directory. This makes
the ledger a checked boundary rather than a write-only claim; the same command
can verify a downloaded artifact directory without unpacking it.

## Evidence levels

- **Verified bytes:** hashes, sizes, checksums, geometry, and fields asserted by
  automated tests.
- **Verified code path:** opcodes and operands checked before constants are
  accepted.
- **Observed behaviour:** reference execution with platform, version, inputs,
  timestamps, and capture hash recorded.
- **Inference:** a testable interpretation supported but not proven end to end.
- **Unknown:** undecoded material; no compatibility claim is made.

Plausibility alone never promotes an inference to verified behaviour.

### Deuteros Amiga title-display trace ownership

The native runtime has a fail-closed successor to the exact Deuteros Amiga
title-stage boundary for the strict v4 and v5 title-display trace contracts.
Admission is possible only after the live clean English release has reached
that boundary. At consumption time the engine reopens and rehashes the event
file, reruns the complete ordered title-bridge/display grammar, and, for v5,
reopens and rehashes all seven declared artifacts. It publishes the successor
atomically only after every check succeeds; a failure leaves the existing
title-stage boundary unchanged.

The owned checkpoint contains hashes, formats, sizes and observation counts
only. It retains no capture path, event or artifact bytes, emulator state,
original-media span, pixel buffer, sample buffer, callback value or input
event. Its runtime declaration therefore remains a bootstrap boundary with
`decoded_presentation`, `audio_observations` and `admitted_input` all false.
Reset and source revocation remove the checkpoint. This is evidence lifecycle
infrastructure, not title execution or parity: a genuine complete capture and
a separately reviewed compatibility/presentation bridge are still required
before any observed frame, audio or input semantics can become runtime
capabilities.

## Reproduction

Keep source data outside the repository:

```sh
cmake -S . -B build -G Ninja \
  -DEON_REAL_DATA_DIR="/path/to/complete-archive-corpus" \
  -DEON_DIRECT_DATA_DIR="/path/to/installed-direct-media"
cmake --build build
ctest --test-dir build --output-on-failure
python3 -m unittest discover -s tests -v
./build/project-eon --data "/path/to/original-data" --verify-data millennium
./build/project-eon --data "/path/to/original-data" --verify-data deuteros
```

`EON_REAL_DATA_DIR` is a strict six-release archive-corpus test input and
cannot be satisfied by a partial collection or an installed directory set.
`EON_DIRECT_DATA_DIR` separately exercises recognised direct media in place.
The distinction keeps the all-platform/cross-language guard strong while
allowing an installation such as `~/.projecteon` to be verified without being
misrepresented as a full archive corpus.

Static reports can be regenerated from separately extracted, hash-verified
inputs with `tools/analyze_dos.py` and `tools/analyze_m68k.py`. Capstone output
is evidence navigation; structures must still be connected to callers, ranges,
and tests.

`tools/extract_static_control_flow.py` is the companion for compact external
control-flow sidecars. It admits only exact archive members and hash-locked
ranges, emits direct decoder candidates as `static-candidate-unclassified`,
and does not retain game bytes or a full listing in Git. Candidate edges are
not reachability, ABI, input, timing, or gameplay evidence. The committed
sidecar identities in `disassembly-inventory.json` can be checked with
`tools/verify_static_control_flow.py` while keeping the actual sidecars under
the maintainer's external cache.

## Adding evidence

1. Record SHA-256, byte length, language, platform, and known dump provenance;
   never normalize the original file.
2. Keep acquisition paths, personal information, and commercial bytes out of
   Git.
3. Add a minimal parser with explicit endian and range rules.
4. Assert results against genuine data and test malformed boundary conditions.
5. Record both disk/file offsets and relocated runtime addresses.
6. Preserve cross-platform disagreements instead of prematurely merging them.
7. Label generated launcher/menu artwork so it cannot be mistaken for original
   preserved art.

Git history records interpretation changes. Corrections must explain their new
evidence instead of rewriting earlier uncertainty away.

## Reference trace admission

A genuine execution trace is admitted only as external, hash-addressed
preservation evidence. It must bind a manifest and event stream to one exact
scanner-recognised outer release, including game, platform, language, byte
size and SHA-256; a similarly named archive or another platform is rejected.
Project Eon validates that provenance and event ordering only, then reports it
without replaying an event or creating a platform return value. The full
bounded grammar, required capture hashes and rejection rules are in
[REFERENCE_TRACE_FORMAT.md](REFERENCE_TRACE_FORMAT.md). Trace artefacts,
emulator snapshots, ROMs and all game media remain user-owned and excluded
from Git and packages.

The `deuteros-amiga-en-title-stage-v1` v2 adapter additionally pins the clean
system ADF SHA-256 and the `$13000` title-stage image SHA-256 before accepting
only raw observations at the already documented Exec, OpenLibrary,
graphics-vector, custom-register and callback boundaries. Its raw result
fields are retained as external provenance only: the adapter does not emulate,
replay, shim, call, write, invoke, or make a title-stage runtime input from
them. This preserves evidence beyond the present hard ABI boundary without
claiming that the original title stage has started.

## Current boundary

### Release runtime capability admission

`src/engine/release_runtime_capability.cpp` is the compiled, declarative
runtime-capability map for every recognised outer archive. Each row binds the
outer SHA-256 together with game, platform and language to one adapter,
initial session kind, visible recovery coverage and allowed presentation/input
observations. Runtime admission requires all four identity fields to match
before opening original media; a missing or forged row fails closed. This
prevents a release from inheriting a sibling platform or language's recovery
claim. For example, Spanish Millennium DOS is admitted only to its documented
title-presentation boundary and reports `BOOTSTRAP ONLY`; it does not inherit
the English executable-startup evidence. The native tests assert a one-to-one
mapping between the capability rows and the release manifest.

### Deuteros recorder restored on trv2 (2026-09-29)

An independently reviewed x86_64 FS-UAE recorder is now available on trv2:
62,014,696 bytes, SHA-256
`c6422037df6cadeb50ffaee3bb1c1b56d21722a7c687287d6058d4802943f54b`.
The historical aarch64 pin remains admitted. Build, external patch, independent
review and module-test provenance are recorded in
[`CAPTURE_RECORDER_RESTORATION.md`](CAPTURE_RECORDER_RESTORATION.md).

The first fresh visible 15-second realtime diagnostic used the supplied
standalone disk ZIPs and existing exact Kickstart ZIP through read-only FUSE
views, with no host input. Receipt v23 passed the normal verifier. Its bounded
raw-PC file is 41,876 bytes, SHA-256
`092c131201446b3b9f9540d25208d63cbc4f24733b177b86df3cf31b34d63063`,
with 256 records: 128 at `$1fe84` and 128 at `$1fe96`. The console was empty;
host-input and title-display receipts were absent. Both disk archives and
Kickstart retained their exact pre-run hashes, and all mounts were removed.
External evidence remains at
`~/.cache/project-eon-tools/deuteros-amiga-trv2-preflight-20260929-01/` on trv2.

This advances recorder restoration through `RECEIPT_VERIFIED` for a no-input
diagnostic. It does not admit a game-input result, title display, ABI, reference
trace or native gameplay continuation. The physical-input capture findings
are recorded below; the standalone receipt's documented replay-fixture
limitation remains.

### Deuteros physical-input capture on trv2 (2026-10-03)

The reviewed trv2 FS-UAE binary above was located by its exact pinned hash and
used through the VNC desktop with the ordered standalone disk pair and exact
Kickstart ZIP. The version-23 capture at
`~/.cache/project-eon-tools/deuteros-amiga-capture-20261003-vnc/` passed the
normal receipt verifier. Disk 1, disk 2, Kickstart archive, and recorder
identities matched their reviewed SHA-256 values; both disk views were
write-protected, and the run completed through its bounded timeout.

The host-input receipt is 501 bytes with SHA-256
`9d4543abf2883a93b8ed5d715b3ca9ba5389497d449490c3170262a19d7953fe` and has
ten validated delivery records. A separate operator timeline records the
visible VNC click/Space and click/Return interactions by receipt ordinal and
emulated frame; raw action/state values are not interpreted. The 62,868-byte
raw-PC file hashes to
`3f4f1e1b126785338a05907a66f4398bba0c54781671c08bc6d2affaf85d09f8`; it
reaches its 128-record caps at `$210d4`, `$1fe84`, and `$1fe96` before any
host-input delivery (`raw_pc_input_links=0`). The title-display receipt is
absent, so the `$1eda6` observer did not arm. This is frontend delivery only:
there is no guest-poll link, input-acceptance fact, title-display frame, or
gameplay transition. See
[`DEUTEROS_AMIGA_TITLE_CAPTURE_STATUS.md`](DEUTEROS_AMIGA_TITLE_CAPTURE_STATUS.md)
for the full receipt identities and next capture boundary.

The v11 recorder was then built from the existing trv2 recovery checkout and
matched SHA-256
`18378aacf2a4bbe4fe3a84c295a1f53a3edd08c1cd4f5dca90f2c4af87c2181d`
(62,015,024 bytes). It adds separate bounded pre-input and post-input site
counters while preserving the global 4,096-record cap and historical v10
receipt admission. A fresh 180-second realtime VNC capture with a 30-second
focus-settle period used visible manual clicks and Space/Return keystrokes; the
v23 receipt passed the updated verifier. The 1,007-byte host-input receipt
contains 20 records (SHA-256
`be8c379af28f600a743b7f40656ec4534ae1516fa77a75e3f23074511463f3d4`). The
84,372-byte raw-PC v9 file contains 512 records (SHA-256
`a18e739f38702dd53dbd977dc1d2fe24461ff0a90bf11fc0d5e2287f6bbdf89c`): 128
at each of `$210d4`, `$1fe84`, and `$1fe96` before delivery, plus 128 at
`$210d4` after delivery. The input chronology linked 128 raw observations to
delivered frontend input. The visible title did not transition, and no
`$1eda6` title-display receipt appeared. Thus the phase budget works and
preserves the distinction between frontend delivery and guest input polling,
acceptance, display, or gameplay. Capture and operator timeline remain in the
external trv2 cache at
`~/.cache/project-eon-tools/deuteros-amiga-capture-20261003-vnc4/`.

A second capture used the same media and pinned recorder, with its Space and
Return actions delivered earlier. Its eight-record host-input receipt hashes
to `f6cca69ecbf9ee751c82ace664866ec5da87d946bbb85836aaadaa9c1ac837e0`; the
63,124-byte raw-PC file hashes to
`aac6cec0766edcfa104e11db86c43310aaee24bdf4615cc64bca2d68866d8b2f`. Of the 384
bounded raw-PC records, 128 have an integrity-verified chronology link to one
of the first four delivered-input ordinals (`raw_pc_input_links=128`). The title
display receipt remains absent. This still does not identify an original-game
input poll, input acceptance, display frame, or gameplay transition.

A third VNC capture used the same standalone read-only media route with a
30-second focus-settle period and 180-second realtime observation window. The
version-23 receipt passed the independent verifier. Its 901-byte host-input
receipt contains 18 records (SHA-256
`d569063bbc6b069e7d3ddb04d2ad4d53087590695c9520da5ba0cf1afce18eca`); the
operator timeline is retained with the external capture. The 62,868-byte
raw-PC file repeats SHA-256
`3f4f1e1b126785338a05907a66f4398bba0c54781671c08bc6d2affaf85d09f8` exactly,
with 128 records at each of `$210d4`, `$1fe84`, and `$1fe96`; it has zero
host-input links and no `$1eda6` title-display receipt. The original logo was
visible and animated in FS-UAE, but the repeated inputs did not take this
bounded observer past the bootstrap sites. This reinforces the need for
post-delivery probe capacity; it is not evidence of guest input acceptance or
gameplay.

The v12 recorder adds the hash-bound `$21822` input-read route to the raw-PC
allowlist and raises its site array capacity from 15 to 16, retaining the
per-phase/site and global record caps. The 62,015,024-byte FS-UAE 3.2.35 build
has SHA-256
`7b3779771dd705aeb313f71c355e06fe6d4f77b836ea95f7b9748baba4eb4f64`; the
modified restoration source remains in the external trv2 cache. A 60-second
realtime VNC capture with read-only standalone media passed the independent
v23 receipt verifier. Its host-input receipt is 603 bytes, 12 records, SHA-256
`9efaa60350b01d61ad396586b7761b2eb13a79dc61e859a0603ea28dd6a5c1b6`. The
84,387-byte raw-PC v9 receipt hashes to
`0a24446b24df40ea5c22adc01a66e93f78ee78f778cd4e8860b127bb60fd98de` and has
512 records: 128 each at `$1fe84` and `$1fe96` before input, followed by 128
each at `$210d4` and `$21822`. The `$21822` pair is `0839/0839`; 256 raw
observations link to delivered inputs, ending at ordinal 6. This demonstrates
post-input reachability of the input-read route. It does not establish the
downstream branch, accepted input state, a gameplay transition or playability;
the `$1eda6` title-display receipt is absent. The capture remains external at
`~/.cache/project-eon-tools/deuteros-amiga-capture-20261003-vnc6/`; see
[`DEUTEROS_AMIGA_TITLE_CAPTURE_STATUS.md`](DEUTEROS_AMIGA_TITLE_CAPTURE_STATUS.md)
for the full receipt context.

The rebuilt trv2 v13 recorder is separately pinned at SHA-256
`e32f337dafdfb30e655f0aa8eb06e37a5dc445a225ec8473da92cad23cf5eb24` and
adds the statically reviewed `$2182a/$2182c/$21834/$21850/$2185e/$21892`
sites. Its independent v23 receipt verifies 1,280 bounded raw-PC v9 records,
including 128 input-linked samples at `$21822` and `$21834`; there are no
samples at `$2182a` or `$2182c`, and the `$1eda6` title-display receipt remains
absent. The route-site sample does not by itself authenticate the preceding
branch or the value read from `$dff016`. The raw-PC file and opaque host-input
receipt remain outside the repository under
`~/.cache/project-eon-tools/deuteros-amiga-capture-20261003-vnc7/`; see
`DEUTEROS_AMIGA_TITLE_CAPTURE_STATUS.md` for hashes and limits.

### External capture recorder availability (2026-09-28)

On the provisioned `trv2` host, the external-cache locator was run with
`--diagnose` for both the Millennium DOS `v21-int93-installation` recorder and
the reviewed Deuteros Amiga FS-UAE recorder. Each search reported one root,
35 executable hashes checked, zero size-rejected files, and zero pinned
matches. A metadata-only search of the Eon workspace and scoped cache found no
Eon capture directories or receipts. This was an availability check on that date,
not runtime evidence; neither game's pending capture boundary advances. The
exact recorder digests and restoration requirements remain in
[`CAPTURE_RECORDER_RESTORATION.md`](CAPTURE_RECORDER_RESTORATION.md).

Release recognition, archive traversal, selected FAT12 content, Deuteros ADF
geometry/checksums, its first two load stages, two resource headers, and the
first verified palette bank and both bitmap layouts are implemented and tested. Audio
mapping, full resource semantics, simulation, AI, saves, and timing remain incomplete. The SDL app
must report those areas honestly rather than presenting fabricated gameplay.

The SDL Deuteros launch view performs the complete verified chain at runtime:
outer archive SHA-256 → nested clean system ADF SHA-256 → boot/load plan →
bundle 0 → channel VM / original VBL source → indexed bitmap → palette → RGBA
texture. `DeuterosAmigaOpening` independently rechecks the complete clean ADF
identity before it constructs any VM or renderer state, so callers cannot use
a matching boot or bundle prefix as a substitute. The session advances on a 20 ms scheduler cadence and supplies only a
recovered held input signal to the VM; the VM controls whether that signal is
accepted.
Thus the displayed pixels remain derived from user-supplied original data and
are not packaged in the executable or repository. Archives and ADFs are read
in place: no game file is unpacked, copied, installed, or written by runtime.

For a recognised installed direct-media set, runtime admission now verifies
every declared member and retains only its immutable hash, expected size and
direct-child path. It deliberately discards the verification buffers. A later
hash-addressed parser read reopens its one member as a regular non-symlink
file, checks the expected size and rehashes the returned transient bytes before
they are parsed. This keeps direct installs out of a second all-media cache
and closes the admission-to-parser replacement interval without constructing a
replacement archive or writing any game data.

An explicit CLI platform is never a request to substitute another release's
runtime. Therefore `--game deuteros --platform amiga` may run this ADF-backed
opening, while `--platform atari-st` remains a verified protected-media boot
report boundary. The latter has no recovered presentation/runtime chain, so the
SDL view deliberately does not load Amiga art, audio, or generated Atari state.
The runtime also does not create its default data directory; it reports a
missing path until the user supplies original media there or passes `--data`.
Linux package CI proves this against the extracted installed executable with
an isolated `HOME`: `--inspect` must report the absent
`~/.projecteon` location and must leave it absent. This supplements the
payload-media rejection check, so package metadata alone is never treated as
proof of the runtime's read-only boundary.
The Windows Inno Setup installer follows the same rule: it installs only
Project Eon and its own runtime resources, and does not pre-create
`<install-directory>\\data`.
The Linux AppImage is built from the same CMake install tree, with a reviewed
AppImage runtime and builder verified by SHA-256 before use. It is extracted
only into an external cache directory for CI validation; the verifier checks
the launcher, the complete dynamic-loader graph (private SDL3, SDL_image and
SDL_ttf must resolve from the AppDir with no unresolved or `/usr/local`
build-host fallback), cards, branding, fonts, localization catalogues, absent
default `~/.projecteon` path, and rejected media extensions.
The artifact therefore neither embeds nor initializes original game data.
Before Inno runs, CI also applies an explicit allowlist to the complete staging
tree. This is stricter than rejecting game-media extensions: an unexpected
non-media file inside recursively packaged `assets` or `po` is rejected rather
than becoming an unreviewed installer payload.
The unsigned iPadOS IPA is equally media-free: its Files-enabled default is
`Documents/ProjectEon`, an app Documents location reached without copying or
unpacking a selected archive. The runtime does not create that directory; it
only reads user-supplied media in place after the user provides it. Before an
IPA is uploaded, the archive verifier applies a closed payload allowlist: the
only regular members allowed in `ProjectEon.app` are the arm64 executable,
Info.plist, reviewed launcher cards and branding, reviewed font/licence files,
and the 20 PO catalogues. This is stronger than a disk-image suffix denylist:
an unknown file or directory cannot be smuggled into the sideload artifact as
unreviewed data.

At the exact opening event `$0f,$00000b38` (observed at scheduler tick 82 for
the recovered held input route), the live Amiga session now terminates its
opening VM. It preserves the final original-backed compositor frame and opens
only the existing SHA-validated title-stage boundary (ADF `+0x6e000`, length
`0x6ca00`, RAM `$13000`, entry `$40426`). Later host ticks cannot advance the
opening VM, VBL random source, compositor, or PCM mixer; SDL clears queued
preview audio at that edge. The title stage's Exec, graphics-library and custom
hardware requirements remain unexecuted, so this is not a fabricated title
screen or a claim that title-stage timing has begun.

`DeuterosAmigaOpeningRunner` is the SDL-free host scheduler for this already
admitted opening only. It is owned by `NativeSessionController`, which starts
it only for the matching active session and revokes it before a replacement
launch or return to the menu. SDL supplies a monotonic timestamp and receives
the original VM events unchanged through the controller; it cannot retain or
advance a scheduler after the source-bound native session is gone. The runner
uses a narrow tick callback rather than a media or coordinator borrow, advances
at a fixed 20 ms cadence, and permits at most four catch-up ticks before
resynchronising the host clock. Native tests exercise an under-period advance,
one tick, four-tick catch-up, resynchronisation, the terminal handoff and
return-state rejection. The runner does not own a path, archive bytes, save,
SDL device, frame interpolation, or game rule. Once the `$0f` event is
returned it stops permanently; later host time cannot manufacture opening
ticks, PCM, title execution, or bypass the lifecycle controller.

While that opening state is active, `DeuterosAmigaOpeningCheckpoint` exposes
only a read-only native self-consistency record: scheduler tick, VBL counter,
the recovered input-gate fact, and SHA-256 values for the already composed
indexed and RGBA frames. It is absent before a first frame and after the title
handoff, cannot tick the VM or retain media, and is not an emulator trace,
capture receipt, title-display comparison, or parity claim. Its purpose is to
provide exact future capture-matching checkpoints without crossing the Exec or
graphics ABI boundary.

The terminal handoff also executes only the title entry's proven profile-one
prefix in memory. Bootstrap `$12b0e` (ADF `+0x2f0e`, 14 bytes SHA-256
`858d0a08e8d6fe8200fb71a0866731feabffcadc232bfdeff5be669446bae0fd`)
reloads D0 from `$12a34`, which is profile one on the exact `$0b38` route.
The title code then writes `$4040e=1` and `$19d52=1`; its `$40426..$40437`
and `$40448..$4044f` byte spans hash to
`833374022042225f1bfeeedd56c05d7011168531fa121494cef04174453e5387` and
`8d15b73f389c05fc214b9440c0a0b77df33782c6400d455cef96f338aa5f1211`.
The preceding `A1 -> $206a0` transfer remains deliberately unmaterialized:
its controller pointer is unknown. The next instruction is nevertheless
wholly local and now executes as a register fact only: `MOVEA.L #$00040b62,A7`
at `$40450` (ADF `+$9b450`, six bytes, SHA-256
`5751cf8005bff79d636488a9e0292ecb5821879b1cb2c432e7a5332a0f7b5e3a`).
`DeuterosAmigaTitleExecPrelude` exposes that literal A7 value and stops at
`$40456`, before `MOVEA.L $4.W,A6` reads the unknown Exec base. It does not
allocate stack memory, invoke Exec, or cross into graphics/custom hardware.
The following 16-byte Exec boundary hash is
`f0c847a4d443e26fc08f6c6864afeca3b33da514f8708f76f2f05314a4c88067`.

That stop is now engine-owned rather than implied by a boolean. After the
local prefix executes, `DeuterosAmigaTitleExecBoundarySession` advances once
to `awaiting_exec_base_read` and records `$40456` as its terminal program
counter. It independently validates the complete 28-byte hard-ABI span and
retains the calls at `$4045a/-$96` and `$40468/-$9c` as deferred requirements;
the latter also retains the intervening literal `D0=$7fff0`. Without a
separately admitted observation, the session cannot supply address `$4`,
advance either call, or invent either return. Thus this typed continuation
improves lifecycle and diagnostics while executing exactly zero instructions
beyond the last value proved by the original bytes.

The same boundary now has a narrow ingestion API for a future independently
admitted genuine trace. Each value-only return must name source address `$4`,
the exact next call PC/vector/return PC, and a strictly increasing trace
sequence. The first accepted record advances only to the second Exec-base read
at `$40464`; the second advances to `$4046c`, immediately before the unresolved
`$1ed80` setup/library route. D0 and SR are retained verbatim without labels or
side effects. Missing, duplicate, reversed or address-mismatched records leave
the boundary incomplete. This API does not itself validate a capture, supply
an Exec base, call either vector, interpret privilege state, or admit display,
audio, input or gameplay behavior.

The wider hard-ABI span `$40450..$4046b` is 28 bytes at ADF `+0x9b450`
(SHA-256 `24f5fb4f5019bf450f8b6931fe1c77747461704b139bbe14ec079b1008af1f49`).
It installs stack `$40b62`, reads the unknown Exec base from address `$4`,
and calls the conventional `SuperState` and `UserState` vectors at `-$96` and
`-$9c`; no Kickstart image, vector implementation, return value, condition
code, privilege transition, or stack state is present in the supplied disk
media. If both vectors and the following internal calls returned, the static
span `$4046c..$404d7` (108 bytes, SHA-256
`69b1aaefdd169565901ae166f15c1a17487f9bd63b7303748869bc7955c7380f`) would
reach custom-register literal `$dff000` and setup offsets `$40`, `$42`, `$9a`
and `$96`. That conditional post-boundary code is recorded solely as raw
preservation evidence; Project Eon does not cross the Exec ABI or claim a
visual hardware effect.

The supplied Kickstart 1.3 archive was separately read in place and hash-bound:
archive SHA-256 `c9521c114900633c09317ca6ff979db7b9df34d3cb537de062f5d51811c42c04`,
ROM member SHA-256 `ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53`
(262,144 bytes). The Exec vector table at ROM offset `$1a7c` contains the
`-$96` entry at `$1aac` (`f708`, table-relative target ROM `+$1184`) and the
`-$9c` entry at `$1aae` (`f734`, target ROM `+$11b0`). The 44-byte SuperState
body at ROM `+$1184` hashes to
`93ac3f036396eaaa80b4d09dcc025e345990d46a0b79cb058c222e7546e30094`; the
26-byte UserState body at ROM `+$11b0` hashes to
`20e1d0a1403bb3b7cb0bbd9ef1bcc87a47d1d2907de17bd765d5e2c3ccc8e8e8`.
Both use Exec's `Supervisor` vector (`-$1e`) with a callback. Their code
branches on the saved supervisor bit and changes the active user/system stack;
UserState consumes D0 as a supervisor-stack value. In this title sequence the
first call's D0 is overwritten by literal `$7fff0` before UserState, but the
return registers, USP/SSP values, ExecBase contents, and resulting PC/stack
state are not available from the retained v23 captures. The ROM listing itself
remains outside the repository. Therefore these hashes explain the OS boundary
but do not authorize a synthetic return or an Eon runtime transition.

Both retained, receipt-verified physical-input captures record SR `$0010` at
`$40450`, before the literal A7 setup and both Exec calls. The supervisor bit
is clear on that route. In the hash-locked SuperState body, the callback sets
the saved supervisor bit, restores the updated SR, then executes `MOVE USP,A7`
before its RTS. Thus the first return is in supervisor mode but has active A7
equal to USP, not ISP. UserState likewise returns in user mode with active A7
equal to USP. The admission contract checks this stack relation for both calls
while still requiring the observed USP/ISP/A7 tuple and ordered return records;
it does not derive their values from the ROM or earlier call-site snapshot.

The conditional static continuation extends through `$40573` / ADF `+0x9b46c`
for 264 bytes (SHA-256
`f96f93da561b1758dd559a93e2fe97b7b6cc11d482dc5de6460c709b8190bc56`) and
stops before `$40574`. It contains direct-call operands for `$1ed80`,
`$1f172`, `$1f182`, `$1ef74`, `$206d4`, `$206be`, `$403e6`, `$403f4`,
`$204c8`, `$389e2`, `$1fb9a`, `$38912`, `$2022a`, `$41bb4`, `$20e18`,
`$20ba8`, and `$37180`, plus an indirect `JSR (A0)` after `LEA $20cfe,A0`.
The original mode-cell comparison at `$4040e` statically selects `$36a8c` for
low word `$0005` and `$1fb9a` otherwise. Calls, returns, cell values, target
semantics, and display effects are unmodelled; this records no executable
title-stage path.

Within that continuation, the first direct wholly local callee that has a
complete, caller-connected byte path is `$403e6`. Its call site is
`$404c2..$404cd` / ADF `+0x9b4c2`, which loads D1 with literal `$00013000`
then executes `JSR $403e6`; its twelve bytes hash to
`a617235dd94a6c0b3f5fb9f9e078652ed8f1e45213e85c80b10ec165a6b7216f`.
The callee prefix `$403e6..$403f1` / ADF `+0x9b3e6` hashes to
`1e1ccdae97d5849873d3d2e785f5a8be585ffa0e104b5c550ecade6bc37a33a2` and
contains `MOVE.L #$1c482,D0` and `MOVE.L D0,$1f97c`; the separately validated
following word at `$403f2` is RTS.
`DeuterosAmigaTitlePostExecPointerSeedProfile` hash-locks both spans and
reports their literal operands. Reaching the call still requires the two Exec
vectors and all earlier original calls to have returned, so Project Eon does
not execute it, materialize D0/D1, write `$1f97c`, or claim startup progress.

The immediately following call at `$404ce..$404d3` / ADF `+0x9b4ce` is a
separate six-byte static edge to `$403f4` (SHA-256
`555513267ef304f2a5cec2303f8565db8e4ed9ecb2abd7bc87b73dbe5d6c0976`). Its
26-byte callee `$403f4..$4040d` / ADF `+0x9b3f4` hashes to
`5353ab8b18d63a51e12ef2f586a68d872981fa491ca13531198f18a2a38edf07` and is
exactly four direct `JSR` operands followed by `RTS`: `$403c8`, `$20510`,
`$1f37a`, and `$40698`. `DeuterosAmigaTitlePostExecServiceBatchProfile`
validates the caller, complete callee, and return address `$4040e`. This does
not establish that any nested call returns, or assign effects to their code;
the profile records only the caller-connected static call batch after the
unexecuted Exec boundary.

The first nested call of that batch is independently bounded at
`$403f4..$403f9` / ADF `+0x9b3f4` (6 bytes, SHA-256
`2a90f1020af64bd1a6f7f6e7e7503bea4133a2a569bba55987f6edb23442cec3`). Its
complete callee `$403c8..$403e5` / ADF `+0x9b3c8` is 30 bytes, SHA-256
`3f9cf2302a4078faddd0796fc05268386d46c4be64f294b8082ba085b9609f5f`:
it assigns `$1ed24` to A1, `$12e12` to A0, literal D0 `$14`, and A6 from
`$12fec`, then executes `JSR -$c0(A6)` and RTS. `DeuterosAmigaTitlePostExecGraphicsVectorProfile`
hash-locks the caller and routine, including return `$403e6`. The graphics
LVO table maps `-$c0` to `LoadRGB4(ViewPort*, UWORD *colors, count)` with
A0/A1/D0 arguments; the exact call therefore supplies A0=`$12e12`, A1=`$1ed24`,
and count 20. The RGB4 source is hash-bound, but the object at `$12e12` has no
validated ViewPort/ColorMap/Copper layout in the Eon memory model. Eon's
graphics-library token and display allocation are not that object. The
service is not invoked, no palette/graphics side effect or return is
modeled, and no title pixels are inferred.

The next batch edge at `$403fa..$403ff` / ADF `+0x9b3fa` hashes to
`f31dc5923e4b39eb1726fc9b05ac7f56c0209f5d60c9499b979ebfc7c08a58a2` and
targets `$20510`. Its complete 38-byte local routine `$20510..$20535` /
ADF `+0x7c510` hashes to
`60ee2fcb4a18f62cd2066aba2429e760a64f14cd3f07f3cfe8467972030008bc`. It is
four straight-line operands followed by RTS: word literals `$0000` and
`$f690` target `$202c4` and `$2027e`, long literal `$00000001` targets
`$20280`, then the word at `$20276` is copied to `$2027c`; the return is
`$20536`. `DeuterosAmigaTitlePostExecStateInitProfile` records this exact
byte provenance. It does not perform those writes or infer their meanings:
reaching this second batch call still requires the preceding graphics vector
and every earlier unresolved original call to return.

The third batch edge at `$40400..$40405` / ADF `+0x9b400` hashes to
`901b0ad5740a3e6aea3eba28b6aadf5ac5c187e961cc848f6f1a882b3592f464` and
targets `$1f37a`. Its primary 18-byte entry `$1f37a..$1f38b` / ADF
`+0x7a37a` hashes to
`58e85705bc821d42834936342b242162c749889b9d9c23c3d5896f7bcf06e4ff`: it
first calls local `$20094`, then—only if that call returns—loads A6 with
literal `$1f372` and tail-jumps to `$201d2`. The independently bounded
`$20094..$200f9` routine / ADF `+0x7b094` is 102 bytes and hashes to
`7427cdaa0f716496e21c5ef0f6a8d0850a9606a9b4ffe6e56df599109b0ca947`.
It clears D0 and calls graphics-library vectors `-$19e`, `-$198`, and
`-$1a4` through A6 loaded from `$12fec`; it records the first result byte at
`$20092`, literal pointer `$1ffe6` at `$2008e`, and three literal words
`$000a/$000a/$000c` at offsets `$0006/$0008/$0004` from `$1ffda`, before RTS
at `$200f8`. `DeuterosAmigaTitlePostExecThirdServiceProfile` hash-locks all
three spans and these operands. It does not call any vector, supply a vector
result, or execute the tail jump. When the corresponding typed observations are
admitted, Eon writes only the listed instruction-defined local cells to its
private native-memory image atomically; it never writes original media or
infers a graphics-library side effect. Reaching this
third edge requires the earlier graphics vector, state-init routine, and all
prior original calls to return.

The vector identities in this nested setup are also fixed by the graphics
LVO table: `-$19e` is `FreeSprite`, `-$198` is `GetSprite`, and `-$1a4` is
`ChangeSprite`. Their caller-connected routine at `$20094..$200f9` is ADF
`+$7b094`, 102 bytes, SHA-256
`7427cdaa0f716496e21c5ef0f6a8d0850a9606a9b4ffe6e56df599109b0ca947`.
The local profile records vector order, status byte `$20092`, descriptor
`$1ffda`, and the literal stored values; it does not establish the live
ViewPort, SimpleSprite, sprite-number, or sprite-image state passed through the
graphics ABI. `GetSprite`'s D0 result and all three vector effects remain
unresolved. The enclosing batch's other targets are the local state initializer
`$20510` (ADF `+$7c510`, 38 bytes, SHA-256
`60ee2fcb4a18f62cd2066aba2429e760a64f14cd3f07f3cfe8467972030008bc`) and the
two-byte RTS at `$40698` (ADF `+$9b698`, SHA-256
`1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad`). The
the observation-only route remains stopped before `$403f4`. The Eon route has
a separate, hash-bound subset for the first two batch targets, recorded below;
it does not alter this observer boundary or claim original graphics effects.

### 2026-12-06 Deuteros sprite-object provenance audit

Static references were rechecked against the exact title-stage image (ADF
offset `$6e000`, length `$6ca00`, SHA-256
`48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03`). The
12-byte region at runtime `$1ffda` maps to ADF offset `$7afda` and is initially
all zero (SHA-256
`15ec7bf0b50732b49f8228e07d24365338f9e3ab994b00af08e5a3bffe55fd8b`). The
local caller later writes `$000a` at descriptor offsets `+6` and `+8`, and
`$000c` at `+4`, before passing this address as A0 to `GetSprite` at `$200b0`
and A1 to `ChangeSprite` at `$200f4`. These bytes prove the local descriptor
contents, not the graphics.library interpretation of them.

The adjacent 32-byte evidence window at `$1ffe6` maps to ADF offset `$7afe6`
(SHA-256
`32248bbf2d5649195b68dcd3832a84c974d2d656d20dfba25394a2f7aacbeaca`). Code
stores this address at `$2008e` from `$200ba` and again at `$20242`; `$4073e`
later supplies it as A2. No image dimensions, sprite encoding, or hardware
palette mapping is inferred from this window.

The `$12e12` target is outside the loaded title-stage interval from `$13000`
through, but excluding, `$7fa00`, so its initial object bytes are not contained
in that image.
The stage first passes it as A0 at `$1305c` (ADF `$6e05c`) and then stores it
at `$12e00` at `$13072`. The hash-bound windows examined for these references
are `$1305c` for 338 bytes (ADF `$6e05c`, SHA-256
`89f9ccf69a8080bab57a1b0be80c9b7f8c9f6955928524992e4a72f03e6f57aa`),
`$20094` for 294 bytes (ADF `$7b094`, SHA-256
`cdf8ff972bbb469e2ec1197d59e0aa5aed58ab77764e8d6bc19b5a4eb1873306`),
`$20242` for 10 bytes (ADF `$7b242`, SHA-256
`bf5ee2b28fc37fb10da3a5f5a021eafec03032700089ad2a53a7ddb7a957318d`), and
`$406ce` for 146 bytes (ADF `$9b6ce`, SHA-256
`1bd216f12bb5d3d188d907190b129388dc535ee2eb5bc4f8d2884f9b2bb8ac03`). The
operand xrefs for `$1ffda` are at `$200a4/$200c4/$200e2/$20100/$20196/
$406ec/$40738`; for `$1ffe6` at `$200ba/$20242/$4073e`; and for `$12e12` at
`$1305c/$13072/$13078/$130ce/$1310c/$1317c/$1318c/$1339c/$200dc/$200fa/
$20190/$20334/$20c56/$212fa/$214f8/$21a1a/$222e4/$241f0/$403ce/$406ce/
$406e6/$40732/$4075c/$4119e` (addresses are title-stage runtime offsets).
The reproducible audit script and generated xref output remain in the scoped
external cache at
`/Volumes/Extern-disk/cache-relocation-20261025/project-eon-tools/deuteros-sprite-ref-audit-20261206/`.

This establishes initial bytes, exact local writes, and caller references. It
does not establish the `FreeSprite` inputs, `GetSprite` allocation/result and
mutations, `ChangeSprite` effects, the live ViewPort object, or the relation
between these calls and a displayed native frame. No Eon sprite operation is
admitted from this audit alone.

Eon's native continuation admits the first batch target only for the exact
hash-locked profile above. The graphics LVO `-$c0` is `LoadRGB4`, whose ABI is
`(ViewPort *, UWORD *, count)` and whose return is void. The Eon service treats
literal A0 `$12e12` solely as an opaque palette-target token; it does not read
or write that address and does not claim an Amiga `ViewPort` layout. It reads
the twenty big-endian RGB4 words at owned `$1ed24` only when their SHA-256 is
`5903a1c83619d7667c04ac1f3c923dfaa3a1ce0d090d6fd95109616a9b506a55`, then
retains those words as Eon palette state. No display memory copy is inferred.

Because `LoadRGB4` is void, the Eon-only continuation advances to `$20510`
without a fabricated D0 result. It applies only the first three immediate
stores proven by the hash-locked `$20510..$20535` body: word zero to `$202c4`,
word `$f690` to `$2027e`, and longword one to `$20280`. It stops before
instruction address `$2052a`, which reads the dynamic source word at `$20276`;
no value is read or guessed. The runtime checkpoint labels this as an Eon
compatibility policy and reports `viewport_layout_claimed=false`,
`display_copy_claimed=false`, and `observation_api_mutated=false`.

The active title session now accepts the third typed, same-library return only
at `$200f4`, vector `-$1a4`, returning to `$200f8`, and only after the first
two graphics returns. It retains D0 and SR as value-only evidence. The exact
local continuation executes the RTS, resumes at `$1f380`, loads literal A6
`$1f372`, tail-jumps at `$1f386` to `$201d2`, and enters the first BSR target
`$200fa`. That wrapper supplies literal A0 `$12e12` and A1 `$1ffda`, reads A2
only from pointer cell `$2008e`, and reloads the same graphics-library base
from `$12fec`. Execution stops before its next graphics.library vector
`-$1a4` at `$20112`; Eon records neither pointer-cell contents nor a graphics
effect or rendered output.

The next session edge accepts a typed return from that exact `$20112`
`-$1a4` call only when it uses the same observed library base and follows the
preceding return sequence. D0 and SR remain value-only evidence. The wrapper
RTS resumes at `$201da`, restoring the instruction-saved A6 value `$1f372`.
The following code derives destination A0 `$1ffc8`, but its four source words
are runtime memory reads at `$1f372..$1f379`; Eon therefore requires a second
typed observation at the first copy instruction `$201e4`. It then records only the literal
copy layout to `$1ffca/$1ffcc/$1ffd0/$1ffd2` and the two encoded `$ffff`
writes to `$1ee12/$1ee10`. Once the four observed source words are admitted,
these six instruction-defined words are atomically committed to Eon's private
native-memory image; neither original media nor an external graphics result is
written. The next BSR at `$201fe` enters `$20118`, whose
first instruction reads runtime word `$1ffc8`; execution stops there without
inventing that value, choosing its branches, or invoking the later `-$1aa`
graphics vector.

At the `$20118` re-entry, the session requires all eight words used by the two
mirrored selection blocks, with exact source addresses
`$1ffc8/$1ee10/$1ffca/$1ffcc` and
`$1ffce/$1ee12/$1ffd0/$1ffd2`. It applies the original 16-bit wrapping add,
signed tests and unsigned bound comparisons, then records the selected words
back to `$1ffc8` and `$1ffce`. Each admitted selection atomically commits only
those two words to Eon's private native-memory image. The graphics arguments are derived exactly as
`D0 = (selected_first - $10) >> 1` and
`D1 = selected_second - 6`, with word-width wrapping. Literal A0 `$12e12`
and A1 `$1ffda` precede the same-library `-$1aa` call at `$201b6`.

An exact typed return from that call advances through the register restore and
RTS to caller `$20202`, records literal word one at `$1ee12` and `$1ee10`, and
follows BSR `$20212` back to `$20118`. The repeated first read from `$1ffc8`
is the next genuine runtime boundary; Eon does not reuse the previous value,
choose a new branch, or infer any graphics result.

That repeated `$20118` entry is now a distinct lifecycle step. It requires a
fresh observation of the same eight addressed words and re-evaluates both
selection blocks; no result from the first pass is silently reused. A fresh
same-library return is then required for its `-$1aa` call at `$201b6`. The
exact local return restores registers, executes RTS, and resumes at `$20216`,
whose BSR enters the separately hash-locked wrapper `$200dc`. The wrapper
again supplies A0 `$12e12`, A1 `$1ffda`, pointer cell `$2008e`, and library
base cell `$12fec`, then reaches `-$1a4` at `$200f4`. The session stops there:
the repeated call has its own return observation and cannot borrow the earlier
`$200f4` result.

The repeated wrapper return is generation two of the `$200f4` boundary. It is
accepted only after the second `$201b6` return and with a strictly newer trace
sequence, so neither `$200f4` observation from the earlier service path can be
reused. After retaining D0 and SR as value-only evidence, the session follows
RTS `$200f8` to `$2021a`, restores the saved A0 without assigning its value,
and executes tail RTS `$2021c`. The original call stack returns to batch edge
`$40406`, whose exact local target `$40698` immediately returns to batch RTS
`$4040c`; that RTS resumes at `$404d4`. The continuation loads source-table
address `$12ff4`, then stops before the first runtime longword read at
`$404da`. No table contents, Exec result, or later service effect is supplied.

The `$404da` boundary now accepts exactly two ordered longword observations
from `$12ff4` and `$12ff8`. It records their instruction-defined copies to
`$37ef2` and `$37ef6`, and atomically commits them to
Eon's private native-memory image. It then follows JSR `$404ea` to the hash-locked `$204c8`
wrapper. That local code writes byte `$02`/`$c4` at descriptor `$204aa`
offsets 8/9, longwords `$204c0`/`$202ca` at offsets `$0e`/`$12`, and sets D0
to five. Those four descriptor writes join the two table copies in the same
atomic private-memory transaction. It reads Exec base from address `$4` and stops before vector `-$a8`
at `$204f4`.

A separate typed Exec observation must provide a nonzero base, exact call and
return addresses, vector, monotonically newer sequence, and the returned D0
and SR values. Those results remain value-only evidence. The local RTS at
`$204f8` resumes the caller at `$404f0`, where the next direct call targets
`$389e2`; the session stops before entering it because its result and effects
are not established by this boundary.

The Exec LVO at `$204f4` is `AddIntServer` (`-$a8`), whose documented inputs
are the Paula interrupt number in D0 and an `Interrupt` structure in A1. The
Exec Autodocs describe priority-ordered registration on a system interrupt
server chain and dispatch of registered handlers when that interrupt fires.
This identifies the API from the hash-bound vector operand; it does not prove
the observed D0/A1 contents, successful registration, which handler runs, or
its cadence. It is therefore not a no-op library return: runtime continuation
must preserve the registered server and its interrupt effects before the
following caller can be treated as executable.
Source: [Exec Autodocs, AddIntServer](https://www.theflatnet.de/pub/cbm/amiga/amigadev.elowar.com/read/ADCD_2.1/Includes_and_Autodocs_2._guide/node059D.html).

The next call site `$404f0..$404f5` hashes to
`1385698c6c854ab133e3e7cd75417c90025916dd0a1dd303347dce0636114bea`
and targets `$389e2`. The complete 78-byte local routine through RTS `$38a2e`
hashes to
`4400342704c0c26b934dec5db314e8853b0963d6757432f3aad275cab965811d`.
The disassembly maps this routine to ADF `+$939e2` / runtime `$389e2`; its
linear candidate listing is 32 lines with SHA-256
`196c8e103490e8ece60f5d5ccdf9e1c7acf6ae518f95f7f12887a75aaed5cd7e` and is
kept only in the scoped external cache. Its prefix computes D7 as
`$000e * $1600 = $14000`, supplies D1 `$26cc0` and D0 `$5800`, then calls
`$208c0` at `$389f4`. The active session requires an explicit typed
return from that exact local edge and retains returned D0/SR without assigning
semantics. It then requires the runtime word at `$12fd8` read by `$389fa`.

Only the low byte selects the proven tail. Zero reaches the retry/display
boundary at `$389aa`; one executes RTS `$38a04`, returns to `$404f6`, and
stops before call `$404f8`; two selects copy source `$26cc0`; all other byte
values select `$29540`. Both copy variants target `$1c482` for `$0a20`
longwords and stop before the first runtime source read at `$38a28`. Eon does
not fabricate the 10,368 source bytes, execute the copy, or infer what the
selector or copied region represents.

The `$389f4 -> $208c0` read is hash-bound separately from its caller. The
42-byte request loop at ADF `+$7b8c0` hashes to
`6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d`; its
100-byte vector helper at `+$7b902` hashes to
`0e1972c887f8c8f010c37f16ca77926e92a839d36f0b7fc741e43832158262a3`. The
helper calls Exec vector `-$1c8` at `$20934`, loading the dynamic IORequest
pointer from controller cell `$206a0`; it prepares command `$8002`, a maximum
`$1600`-byte request, and reads `io_Error` at request offset `$1f` on return.
The hash-bound caller at `$389e2` sets the data buffer base to `$26cc0`, total
length `$5800`, and disk offset `14 * $1600 = $14000`. The bounded loop requires four ordered typed
returns at the same call/return/vector (`$20934/$20938/-$1c8`): four `$1600`
requests with disk offsets `$14000/$15600/$16c00/$18200` and buffer addresses
`$26cc0/$282c0/$298c0/$2aec0`.
Each typed return must be followed by an observed zero error byte at `$2093e`
before another request or the outer local return is admitted. D0/SR remain
value-only. The active disk identity and bytes returned by the device are not
inferred; the later `$38a28` copy still requires explicit genuine runtime
longword observations before any data reaches the private native-memory image.

The active copy boundary accepts those 10,368 bytes only as ordered chunks of
at most 256 longwords. Every chunk must name instruction `$38a28`, the exact
next longword index, monotonically newer sequence, source address and
destination address; gaps, overlap, replay, empty chunks and overrun fail
closed. Selector two fixes the source base at `$26cc0`; every other copy-path
selector fixes it at `$29540`; destination is always `$1c482`. Each admitted
plan contains only that chunk's observed values and instruction-defined
destination addresses. The shared bounded-memory-transfer owner retains the
admitted effects for checkpoint/diagnostic replay, never source bytes that
were not explicitly observed.
After exactly `$a20` longwords, DBRA falls through to RTS `$38a2e`, returning
to `$404f6`. Selector one reaches that same address without the copy. The
shared continuation `$404f6..$404fd` (SHA-256
`596e3b08acbe94bbe512d87ca7aeb9e8eb686af82c891c5a0e4dd1c4fcdbe3c3`)
loads literal D0=1 and calls `$1fb9a`.

The complete 24-byte dispatcher `$1fb9a..$1fbb1` hashes to
`173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb`.
It reads a runtime table base from `$1f97c`, selects the signed word at
`base+2`, adds that offset to the base and calls `$1fa00` with the resulting
command-stream pointer in A4. The active session requires both reads as
separate typed, monotonically ordered observations; it neither invents the
base nor the table word. The nested parser's exact ten-byte prefix hashes to
`2605ca4af737e72accc1c6dc91bf640aac370f6037da3ec284ba440377a6b4cf`,
clears byte `$1f98c`, executes NOP and clears D0. Eon exposes that one literal
byte effect and stops before the first runtime command-byte read at `$1fa0a`.
It does not interpret the command stream, infer presentation, or claim the
outer call returned.

The byte-complete command dispatcher `$1fa00..$1faeb` hashes to
`9f3ee558ee309d4f8b5f73ee11ac085fa9d11510c7536180ee515f40b01546ef`.
Its active state machine admits every opcode only at the exact next A4 source
address through instruction `$1fa0a`, with a strictly newer sequence. It does
not assign semantic command names. The first four recovered paths are local:
zero returns through `$1fa26`, `$1fbae` and `$1fbb0` to caller `$404fe`; byte
`$07` copies an explicitly observed longword from `$1f974` to `$1f978`; and
bytes `$10`/`$11` consume one explicit operand byte and store the address
`$1f8ec + ((operand & $0f) * 8)` in `$1f96c`/`$1f970`. The two complete
26-byte helpers hash respectively to
`d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5`
and
`f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3`.
After each admitted nonterminal local path the next opcode must come from the
advanced command pointer; pending operands prevent opcode re-entry.

Opcode `$08` is also recovered without assigning a meaning. It requires the
longword at `$1f978` and byte at `$1f98e` as separately sequenced
observations. A zero byte adds literal `$140`; a nonzero byte additionally
requires the longword at `$1f994`, applies the original `LSL.W #3` to only
its low word, and adds the resulting longword. Both exact branches write the
result to `$1f978` and `$1f974` before returning to the next stream byte;
32-bit arithmetic wraps exactly as the 68000 instructions do. The otherwise
unmatched below-`$20` opcodes enter `$1fde4`, whose entire body is the
hash-proven `RTS` (`1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad`),
so those paths also return to the loop without an invented effect.

All remaining byte values stop fail-closed at their first unresolved fact:
the local calls `$1fde6`, `$402ac` or `$1fbe6`,
the fixed-table byte reads used by values at least `$90`. Their addresses and branch selection are retained as
raw instruction facts only. No call return, display effect, command meaning,
or further stream advancement is fabricated.

For direct call boundaries that occur before any further command-stream read
(`$1fde6`, `$402ac`, and `$1fbe6`), the session may continue only
after a typed observation names the exact call address, target, return
address, newer sequence, returned A4, D0 and SR. The observed A4 becomes the
next stream address; Eon does not assume a callee preserved or advanced it.
Returned registers remain value-only evidence and no unobserved callee memory
or presentation effect is synthesized.

Opcode `$16` now continues through its complete 104-byte target
`$1fb00..$1fb67`, SHA-256
`a431f810a110c1640f0f99460a7685054406b0312260cdc400a52e62ee4da2ac`.
The session first requires the branch byte at `$1f98e`, then the two ordered
stream bytes read at `$1fb0c` and `$1fb10`. On the zero branch it additionally
requires the longword at `$1f168`, clamps the second byte to `$30`, applies
the literal word/unsigned-multiply sequence and writes the exact resulting
longword to `$1f974`. On the nonzero branch it requires `$1f994`, performs
the original low-word shift/multiply and low-word addition, adds literal
`$256c0`, and writes that result to `$1f974`. Both branches consume exactly
two stream bytes and return to `$1fa0a`. Every runtime value is explicit;
word operations discard carries exactly as the 68000 does, and no command
meaning is assigned.

The complete-disassembly ledger currently reports zero discovered-unmapped
scanner candidates for both recognized Deuteros releases. This continuation
therefore closes a previously unimplemented caller-connected function inside
the already mapped Amiga clean title-stage image; it does not manufacture a
new code image or change the byte-complete inventory.

Those target bodies, including the now engine-owned `$1fe3c` wrapper, are
bound to the clean title stage rather than trusted merely because a caller
names them. Their exact spans and
SHA-256 values are: `$1fde6..$1fe0d` (40 bytes,
`3b063fa7f0f401beabd986787d4eb36e828b6eea37f474f0a4d04f70374ba2d3`),
`$1fe3c..$1fe53` (24 bytes,
`59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e`),
`$402ac..$40355` (170 bytes,
`7cfbdbe94faf764157dbe22bc9003fc4362a5657a7d7b7c34b0413d4391783be`),
and `$1fbe6..$1fde3` (510 bytes,
`66dd6a4297fdfd52c1b81b7bd00f3f54611597bf31551939cf0f40bf9fd8d13e`).
These hashes prove the local dispatch/call topology and return instructions;
they do not turn nested calls, runtime reads, or writes inside those spans
into engine-owned effects. A fresh explicit outer return remains mandatory
for every still-opaque invocation, preventing stale return reuse across
command bytes.

Opcode `$12` now owns the complete `$1fe3c..$1fe53` repeat wrapper rather
than accepting one opaque outer return. It observes the count byte at
`$1fe40` and the following repeated byte at `$1fe44`, preserving the latter
stream address across every call. The original `SUBQ.B` plus `DBRA` sequence
produces 1–256 calls to the already hash-bound `$1fbe6` target: count zero
means 256, otherwise the byte value is the count. Each iteration requires a
fresh typed `$1fe46 -> $1fbe6 -> $1fe4a` return with monotonically newer
sequence, value-only D0/SR, and returned A4 equal to the repeated-byte
address. Only after the exact final return does `$1fe4e` advance A4 once and
the command interpreter admit the next opcode. Replays, early completion,
wrong A4, and out-of-order returns fail closed; no graphics effect is inferred
from the observed calls.

Opcodes `$90..$ff` now own their complete two-call table dispatch
`$1faca..$1fae8`. The low nibble selects one of 16 two-byte entries at
`$1c47a + nibble*2`; the immutable original 32-byte table hashes to
`876532af8a5aec1ac7f230c6ffaeec1d82ba3dec23feaa570ba2784924530149`,
but active execution still requires each byte as an ordered typed memory
observation. The first byte is read by `$1fada` and admitted to
`$1fadc -> $1fbe6 -> $1fae0`; only that exact fresh return unlocks the second
read at `$1fae0` and call `$1fae2 -> $1fbe6 -> $1fae6`. Both returns must
report A4 at the second table byte, matching the original postincrement and
nonincrementing reads. The saved command-stream A4 is restored only after the
second return, then execution resumes at `$1fa0a` with exactly one opcode byte
consumed. D0/SR remain value-only evidence and the service's graphics effects
remain outside this state machine.

For direct opcode bytes `$20..$8f`, the zero/zero mode route through the
hash-bound `$1fbe6` service is now engine-owned rather than admitted as one
opaque return. The exact zero-route span `$1fc22..$1fc9b` has SHA-256
`14bad66df34c5d4200afe7ba9cef8ac114afaf31d9be133d428c1af727c0fe89`.
Typed observations must prove zero at `$1f98c` and `$1f98e`,
then supply the five longword cells `$1f99c`, `$1f974`, `$1f96c`, `$1f970`
and `$1f9a0`. The opcode selects eight glyph bytes from
`[$1f99c] + (opcode-$20)*8`. For each glyph row, the original loop rereads
four words from each of the two mask pointers; all 64 word reads and their
repeated source addresses must be supplied in instruction order.

The recovered byte effect is exact: for each of eight rows and four planes,
`(low_byte([$1f970+plane*2]) & ~glyph) |
(low_byte([$1f96c+plane*2]) & glyph)` is written at
`[$1f974] + row*$28 + plane*$1f40`. Thus one admitted invocation exposes 32
concrete original bitplane byte writes, preserving the 68000 byte-width
operations and the four `$1f40` plane strides. After the loop, the observed
`$1f9a0` longword is added to the original destination pointer and written
back to `$1f974`; the service returns through `$1fc9a` and `$1fac6` to the
next command byte. The generic call-return API rejects this opcode family,
so a register-only return cannot bypass the recovered writes. Nonzero mode
routes remain explicit evidence boundaries. No host renderer, glyph meaning,
colour assignment, or unseen memory effect is inferred from these writes.

The other three non-negative dispatch variants are now owned by the same
typed command state machine instead of being collapsed into a register-only
return. Their complete routines are independently locked to the clean ADF:

- positive/clear `$1fca6..$1fd09`, ADF `+$7aca6`, 100 bytes, SHA-256
  `806ad8916bbcdd2b6e01806f56cde2905cd8f9d2af63c877c2242371e2659141`;
- zero/set `$1fd0a..$1fd79`, ADF `+$7ad0a`, 104 bytes, SHA-256
  `13e86b16e732da32a9cbdcd1b0b387c042b6a6bedd9b46cb5664d0a4a121318a`;
- positive/set `$1fd7a..$1fde3`, ADF `+$7ad7a`, 102 bytes, SHA-256
  `bd6bfbd42d3b6471a8166e14228fe177f5afe3a7ff3c8372cf291b0c37c44f82`.

Positive means the signed byte at `$1f98c` is `$01..$7f`; `$80..$ff` remains
the separately documented negative service/timing path. Set means the byte at
`$1f98e` is nonzero. All three variants select the same eight glyph bytes by
`[$1f99c] + (opcode-$20)*8`. Positive variants use each current destination
byte as the first blend input; zero/set uses the low byte of the word at
`[$1f970] + plane*2`. The second input is always the low byte of the word at
`[$1f96c] + plane*2`, and the exact written expression remains
`(first & ~glyph) | (second & glyph)`. The clear variant uses literal row and
plane strides `$28`/`$1f40`; set variants read longword strides from `$1f994`
and `$1f998`. Each advances `$1f974` by one after its 32 writes.

Admission retains the width distinction: positive destination reads must be
bytes, while table inputs retain their observed 16-bit words. If an already
owned native-memory byte contradicts a positive-route destination
observation, the whole command is rejected without changing command, memory,
or surface state. Dynamic-stride effects remain valid sparse native memory;
they enter the 320x200 renderer surface only when the observed strides are
exactly `$28` and `$1f40` and every derived address passes the surface's own
bounds/order check. No mode value, pointer, glyph, existing destination byte,
or source word is synthesized.

The signed-negative dispatch is now a separately owned command completion,
not a planar write. Its exact `$1fbe6..$1fc21` span is 60 bytes (ADF
`+$7abe6`, SHA-256
`cbddd93eb43c498079e7e2175f8f7d6178c357aa6b5241631e717f9037cff414`).
A typed observation must prove the read at `$1fbe6` from `$1f98c` is
`$80..$ff`. Character `$20` suppresses the nested service. Every other
character must additionally prove the exact `$1fc08 -> $3fbf8 -> $1fc0e`
call/return with literal D0/D1 inputs `$13`/`$0c`. Both paths execute the
literal `$4e20` (20,000 iteration) decrement delay and return through
`$1fc20` and caller continuation `$1fac6`; Eon advances the command stream
without claiming a graphics write.

The `$3fbf8` service's internal reads, writes and meaning remain opaque. Eon
therefore requires its observed return but does not emulate or invent its
effects. A mismatched signed mode, suppression claim, call address, target,
return address or literal input rejects the complete transition without
advancing live command state. The delay is retained as an original timing
fact in the native plan; it is not implemented as a host busy-wait.

An isolated static model now records one narrowly bounded implementation
candidate for `$3fbf8` in `engine/deuteros_amiga_title_descriptor_model.*`.
Its source profile is the recognised English Amiga release
`f4dc8dd1c27c5d389837783becd9b95ab09b78baf40e94e39e2b7e590e470e04`, routine
`$3fbf8..$3fcaf` (184 bytes), SHA-256
`a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2`, called
from `$1fbe6` with D0/D1 `$13`/`$0c`. For that exact route, and only when the
caller supplies explicit runtime gate, row address/bytes and flags preimage,
the model returns ordered writes to `$3f7be`, `$3f7de`, and `$3f7ec`. The row
bytes are copied verbatim; the flag word ORs `$000c`. This model is not
capture-backed, is not connected to release runtime, and establishes neither
the runtime preimages nor action, title, display, or frame semantics. Static
disk bytes cannot stand in for the required runtime observations. Its focused
test uses explicit fixture bytes solely to verify this deterministic model.

After opcode zero returns to `$404fe`, the native state machine now follows
the next two caller-connected services to the first post-command state
effect. A typed observation must prove the opaque `$404fe -> $38912 ->
$40504` return, the following `$40504 -> $2022a` call, and the byte test at
`$20238` from `$1ffd8`. The `$2022a..$20275` routine remains independently
bound to ADF `+$7b22a`, SHA-256
`a7f7c0c3efa60284b3d292249b3560da4d832ff0c5dfa34711b72604760b39a9`.

For a nonzero observed flag the local subroutine returns immediately, after
which the caller clears byte `$1ffd9` and returns to `$4050a`; Eon applies
that one byte atomically. For zero, the proven pre-call effects set longword
`$2008e` to literal `$1ffe6` and byte `$1ffd8` to `$01`, then stop before the
still-opaque graphics wrapper at `$200dc`. That branch does not yet clear
`$1ffd9` or claim that `$2022a` returned. Contradictory call, flag or address
evidence changes neither command nor runtime memory. No game text is exposed
or altered by this transition; future localized user-facing text remains a
separate presentation concern while original media text stays immutable.

The zero-flag branch now continues across its same-library graphics return.
The wrapper `$200dc..$200f9` is independently fixed to the genuine clean ADF
at `+$7b0dc` (30 bytes, SHA-256
`6e36c860c280c651947ad0ea6ef868759fbc7bfac67d89af219135e4751e6e6f`).
Its typed observation requires the session's already observed graphics base
from `$12fec`, call `$200f4`, vector `-$1a4`, and return `$200f8`. The local
RTS then unwinds to `$2022e`, which clears byte `$1ffd9`, returns through
`$20236` to `$4050a`, loads D0 literal `$004d`, and stops before the next
opaque call `$4050e -> $41bb4`.

The clear is committed to owned runtime memory only after previewing the full
transition, so a wrong base, vector, call, return, sequence, or revoked title
session leaves both memory and lifecycle state unchanged. The graphics
vector's internal effect is not reproduced or inferred, and `$41bb4` is not
entered. This transition presents no text and does not modify the localized
presentation contract or original in-media strings.

The first `$41bb4` dispatch for literal D0 `$004d` is now executed through
its complete deterministic prefix. The dispatcher code remains bound by its
existing `$41bb4..$41c31` hash
`fba4dff4da954290d970f5ec129220c179a2ef73f010def6512401380b8640cc`.
Three genuine title-stage table leaves are independently locked before use:
the 14-byte `$416d0` entry hashes to
`dd1ef0e747524f3b48c3cca3e81f9601b7f19587cfdb841064e4072324e8c3d7`,
the 12-byte `$4128e` descriptor to
`f1e6aa704e116355d7475b93167fb52fb8b9ae8310db046c230e74cf83aa5da5`,
and the four-byte `$422ae` pointer cell to
`08512d1c9cc7d8b5d700c917e2b750cddc6816bd7946ef45cc44c486ec2919ff`.

`$004d * $000e` selects `$416d0`; its `$00c1` high-bit descriptor redirects
through nested index `$00c1`. Pointer offset `$000367ae` plus base `$422fa`
yields compressed source `$00078aa8`. The fixed descriptor selects
destination `$000256dc`, wrap address `$0002bfc0`, wrap subtraction
`$000068fe`, and row advance `$0038`. Native execution stops at `$41c72`
before reading the first source width word. No byte at `$78aa8`, decoded
dimension, decompression write, or visual meaning is fabricated. Repeating
the local advance or invoking it after session revocation fails closed.

The first two external reads are now a narrow typed header observation. They
must occur in order at `$41c72` and `$41c7e`, from `$78aa8` and `$78aaa`, as
big-endian words. The original stores them unchanged at `$410c8` (width) and
`$410ca` (height); Eon applies both word writes atomically. It also retains
the exact 16-bit `width-1` counter behavior, including wrap for a zero width.
Height below `$00c8` selects the low-height packet decoder at `$41c98` with
next source `$78aac`; height `$00c8` or above selects `$41d44`. These are
control-flow and width facts, not assertions that either observed dimension
is safe or visually meaningful.

The genuine header is `$0044/$8010`, so this release selects `$41d44`. The
seven-byte source prefix `$78aa8..$78aae` is inside the immutable loaded title
stage (ADF `+$d3aa8`) and hashes to
`96c277c906c4179741d1de3383fa161bc415b93771dad9b8377f9d9190491ce9`.
The high decoder derives 17 two-byte column groups and 16 rows, stores those
values at `$410cc/$410ce`, and reads first control byte `$01`. That literal
packet copies genuine bytes `$0f,$ff` to `$256dc,$256dd`, leaving source
`$78aaf`, destination `$256de`, 16 column groups, 16 rows and four planes at
the next packet dispatch `$41d60`. All four writes—the two decoder geometry
words and two literal bytes—commit atomically, and replay is rejected.

The following four command families are
statically visible—literal pairs, repeated duplicated bytes, repeated
byte-swapped pairs, and extended-count byte-swapped pairs—but their counts,
payloads, destination writes, and completion after `$78aaf` remain unowned.
The runtime does not allocate or render an inferred surface; the two admitted
destination bytes are sparse original memory effects only.

The remainder of this first high-path decode is now complete. The exact
453-byte compressed span `$78aac..$78c70` (ADF `+$d3aac`) hashes to
`684e83c90a64bd8829ad01f3b7615b5d686d4d054e25c7483d29b7b50046fb1d`.
It contains 130 packets: 65 literal-pair packets, 64 duplicated-byte fill
packets, one extended-count swapped-pair packet, and no short swapped-pair
packet. The original loops produce 1,088 pairs / 2,176 bytes across four
planes, 16 rows and 17 two-byte groups. The final extended packet terminates
through the plane counter at `$41e40`; no unused repetitions are emitted.

Eon decodes the immutable span with explicit source exhaustion, output-count,
32-bit address-overflow, row, column and plane bounds. The already committed
first pair is excluded from the follow-up effect batch, so the remaining
2,174 byte writes commit exactly once and atomically. Completion leaves the
original routine at RTS `$41e40`. These bytes remain sparse recovered runtime
memory: no width-to-pixel interpretation, palette, planar layout, complete
frame, or renderer surface is claimed merely because decompression finished.

After RTS `$41e40`, the nested `$41c32` call resumes at `$41be6`. The outer
`$004d` entry supplies X word `$0003` and Y word `$00b8`; the caller derives
destination `$27f06`, mask base `$256dc`, three outer iterations and 184
words per iteration. Its four first mask reads are already-owned decoded
words at `$256dc`, `$2711c`, `$28b5c` and `$2a59c`. Eon validates their
presence in the sparse decode and computes the exact combined mask, then
stops at `$41ed8` before reading the first pre-existing destination word at
`$27f06`.

No merge write is admitted at this boundary because the destination word is
not yet owned. The caller-tail advance is replay-proof and session-scoped;
revocation discards it with the title state. This preserves the precise
read-before-write dependency of `$41eb0..$41f30` without treating zero-filled
host storage as original display memory.

The complete merge loop is admitted through narrowly typed observations of
the 960 unique pre-existing destination words and the 352 unique mask words
that lie in the decoder's `$38`-byte row gaps, each in exact first-read order.
The first such external mask is `$256fe`; decoded mask words remain owned and
are never redundantly observed. The original performs 2,208 word writes: three outer iterations,
184 words per iteration, and four planes. Later writes to overlapping
addresses consume the value computed by the preceding write rather than the
initial observation. For each word, the four decoded plane masks are ORed and
the selected plane is merged as `(old | combined) & (plane | ~combined)`.
All 960 final big-endian word effects commit as one bounded atomic batch; an
owned byte or observation ordering mismatch rejects the entire transition.
Replay and source revocation likewise leave memory unchanged. The routine
returns at `$41f30` through caller `$40514`, loads D0 `$004e`, and stops before
the next opaque call `$40518 -> $41bb4`. The resulting sparse bytes remain
runtime memory only: no complete framebuffer, palette, or renderer surface is
claimed.

The immediately following `$004e` call at `$40518 -> $41bb4` is now complete
through the same return. Its outer-table entry at `$416de` is hash-bound and
contains descriptor `$00c2`. Although the dispatcher initially loads outer
table base `$4129a`, the high-bit branch resets A5 to the fixed descriptor at
`$4128e`; `$4129a` is never reused as that descriptor. Index `$00c2` selects
pointer cell `$422b2` (`$00036978`), whose `$422fa` base resolves the source
header at `$78c72`. The entry, pointer cell, seven-byte `$0014/$8010` prefix,
and 229-byte payload `$78c76..$78d5a` are independently SHA-256 bound.

The high decoder exhausts that payload in 66 packets (33 literal, 32 fill,
one extended swapped, no short swapped) and produces exactly 320 pairs at
base `$256dc`, with wrap `$2bfc0` and row stride `$38`. The merge resumes with
A0 `$256de` and A1 `$256dc` for 16 rows, five words and four planes. Only the
last word of each row/plane is not already owned by the decode, so a typed
observation supplies exactly 64 words at `$256e6 + row*$38 + plane*$1a40`.
All 320 unique big-endian word writes commit atomically; contradictory owned
bytes, malformed address order, replay, and revocation reject without partial
effects. Execution returns through `$41f30` to `$4051e` and stops before the
next caller effect. These sparse words still do not establish a framebuffer,
palette, or parity claim.

The next caller effect at `$4051e` is now owned through the first opaque call
inside `$20e18`. The caller atomically writes longword `$0002151a` to
`$222ae`, clears D0, and enters the hash-bound service. With D0 exactly zero,
the deterministic prefix writes word zero to `$13006`, pointer literals
`$13050/$13008/$13024` to `$13052/$1301a/$13036`, reads the genuine static
word at `$19646` (zero for this hash-addressed release) into `$13126`, and
writes pointer `$1303a` to `$1304c`. All seven effects commit in one atomic,
replay-proof batch. The prefix then loads D0 `$00f9` and stops before JSR
`$20e6a -> $1fb9a`; that callee's result and side effects remain opaque.
An exact typed return observation now retains its D0 and SR without assigning
meaning to either. It must identify call `$20e6a`, target `$1fb9a`, return
`$20e70`, and a strictly later sequence. The deterministic continuation then
reloads word zero from owned `$13006`, adds literal `$00a0`, and reaches D0
`$00a0` at the next stop-before boundary `$20e7a -> $1ff08`. The opaque
callee's observed registers do not leak into this overwritten D0. An exact
typed return from that second call now preserves its D0/SR at `$20e80`.
The continuation again reloads owned `$13006` (zero), scales it by four, and
selects genuine immutable longword `$127a3980` from table `$13792`. That value
commits atomically to `$1378e`. An exact typed `$20e96 -> $22bca` return at
`$20e9c` retains its opaque D0/SR, then enters local `$20ba8`. Two ordered word
observations cover the genuinely mutable sources selected through owned
pointer `$1301a`: `(A0)` at `$13008` and counter `$202bc`. The first loop
iteration shifts the low byte of D7 and decrements the low byte of D5. Its
carry and zero outcomes are recorded exactly; when the clear-carry decrement
reaches zero, the resulting word is atomically written back to `$202bc` and
execution stops before `$20bd6 -> $41a68` with D0 `$0048`, D1 `$0010`.
The carry/zero skip instead reaches branch `$20bea` without a call. A bounded
loop state machine now accepts an exact `$41a68` return whenever the selected
iteration calls it, restores D7, performs the literal DBRA, and repeats using
the next immutable pair in `$20a14..$20a33`. Carry/zero iterations skip the
call locally; clear-carry zero decrements atomically update `$202bc`. After
exactly eight iterations D6 becomes `$ffff`, `$20bf0` returns to `$20ea0`, and
the local branch reaches `$20bf2`. An exact typed `$20bf4 -> $1f9b8` return
at `$20bfa` retains opaque D0/SR. The following pointer chain begins from
owned `$222ae == $2151a`; ordered typed reads supply the two genuinely mutable
longword links and final word. Their addresses must form the exact chain used
by `$20c00/$20c02/$20c04`. The final low byte selects descriptor `$00b0` only
when nonzero with bit 6 clear, otherwise `$00bd`; it commits atomically to
`$417a2`. D0 `$005c` selects that exact outer entry. Because `$00b0/$00bd`
have no high bit, `$41bb4` takes the direct `$41c32` route; their immutable
resource pointer cells are `$4226a/$4229e`, offsets `$0003227c/$00034b2a`,
and source headers `$74576/$76e24`. The remaining descriptor fields are X
zero, Y `$00b8`, destination zero, wrap `$1f3e`, and row stride `$0028`.
Destination zero explicitly falls back to mutable cell `$1f168`, so one typed
nonzero pointer observation is required at `$41c48`. Execution then stops
before the selected header read at `$41c72`; no earlier high-path payload is
silently substituted. Replay and revocation reject the boundary. No service,
object, display, or gameplay meaning is inferred.

That selected-header boundary is now crossed from original bytes. Descriptor
`$00b0` binds header `$74576` (`000c 0010`, SHA-256
`5b5f874b3e3dcaf3ab874493a0483ce5be66dbf1ce24f1a3b850594eaa93d61d`)
and payload `$7457a..$74aa1` (1,320 bytes, SHA-256
`67251004cede98024d69fff3b1bac02f7df956aca5422086f00a88825ad1366c`),
which yields 768 pairs across 12 words, 16 rows, and four planes. Descriptor
`$00bd` binds header `$76e24` (`000c 8010`, SHA-256
`3c388d6dfefe53e270955f50b2cfe452bb072e0c0025c2bfef2cb4518d97f054`)
and payload `$76e28..$76e2b` (four bytes, SHA-256
`8dca78516efa8b24c5a195cd4427fe196b4e15759c00882aa1a229ae99edd173`),
which yields 192 zero pairs across three words, 16 rows, and four planes.
Both use row stride `$28`, plane stride `$1a40`, and the already observed
destination pointer. Since every byte is overwritten, no destination-state
observation is needed; the writes commit as one atomic effect batch. `$41be6`
returns to `$20c2c`, loads D5 from the descriptor and D6=`$000b`, and stops
before the first reachable opaque `$20c4c->$41ad2` graphics helper (immediate
for `$00b0`, after one carry skip for `$00bd`).

The following caller loop is now bounded by the immutable 24-word table at
`$20a3c..$20a6b`. It shifts the selected descriptor once per iteration and
uses DBRA D6 from `$000b` through zero; D6 values four and five are explicit
no-call cases. `$00b0` therefore admits eight typed `$20c4c->$41ad2` returns
(D6 11, 10, 9, 8, 3, 2, 1, 0), while `$00bd` admits five (10, 3, 2, 1, 0).
Opaque D0/SR are retained at every return but never used to invent helper
effects. Loop completion deterministically stores `$00bd` at `$416b4` as one
atomic word and stops before mutable byte read `$20c6c` from `$20a10`.

The `$20c6c` read is now an exact typed byte observation. The caller performs
the admitted `add.b` against base descriptor `$00bd`, retaining only the low
byte, and atomically replaces word `$416b4` with the adjusted descriptor. D0
is then overwritten with selector `$004b`; execution stops before
`$20c7a->$41bb4`. This does not assume that a nonzero adjustment preserves
the `$00bd` resource route.

The adjusted route is now recovered for the genuine observed byte `$03`.
It produces descriptor `$00c0`; Eon preserves the separately hash-bound
12-byte suffix at runtime `$416b6` (SHA-256
`d36e52f85876496cb0123b9c5d4c0ad2bce2b7ecfad168c1c1fe247507060c2d`)
and never substitutes the `$00bd` descriptor or stream. The `$00c0` pointer
table entry selects runtime header `$770a0`, whose `0044 00a8` dimensions
(68 pairs by 168 rows) hash to
`fbaaa7db8117a83718be8cea03749e455893d2e0feb5e72c74d1158749bc7095`.
Its exact 6,659-byte compressed payload at `$770a4..$78aa6` hashes to
`8b535aadc3aaa48055ffaf3ce03339455ebcee3951e737ddedfb62d8b690b840`.
The bounded decoder consumes 1,271 packets (families 576/484/2/209) and
produces 22,848 bytes at 22,848 unique destinations using the descriptor's
X `$0000`, Y `$0088`, row advance `$0028`, and wrap `$1f3e` geometry.
Only the dynamic zero-pointer fallback read at `$41c48` is externally typed;
the complete decode commits atomically and returns to `$20c80`. These sparse
runtime writes are recovered execution state, not a renderer-surface or
visual-parity claim.

At `$20c80`, the caller's exact eight-byte pointer-load and zero-branch prefix
hashes to
`457462f38e994a97b0d37b21cbead532d6bfdb685fc3a8c8784cea654422357d`.
A typed longword observation at mutable cell `$19d1e` is committed atomically.
Zero reaches the local RTS at `$20cb8`; nonzero becomes A0 and stops before
the byte comparison at `$20c8a`.
On the qualifying nonzero route, one atomic typed observation supplies only
object bytes A0+`$ee` and A0+`$f0`. Values at least 8 and 1..2 respectively
cross the exact 30-byte compare/branch/table-load path at `$20c8a..$20ca7`,
SHA-256
`ee46bb6621a91b5c5055ed0c93b775b7015f12807b939d6f78a8203f558b3195`.
The immutable table prefix `$20a6c..$20a73` hashes to
`f366ff0abe5ea96505ad1c30bf834e5da3753159f02fc6892bc39d0f5c1dbc3c`
and supplies D0 `$0009`, D1 `$0398`. Execution stops before the first
`$20ca8->$41ad2` helper. A typed external return now retains its raw D0/SR
without assigning effects. The exact four-byte continuation at
`$20cae..$20cb1` hashes to
`405d4903b7cc8571505f6ed5c89f6f2a7d5fc9ed28d249f73d314932a8758db8`;
it loads the next immutable pair D0 `$0017`, D1 `$03a8` and stops before the
second `$20cb2->$41ad2` call. Eon does not infer either helper effect, the
second return, object meaning, or any visual meaning from sparse output.
A typed second return now retains its raw D0/SR without assigning helper
effects. The exact second-call-plus-local-RTS span `$20cb2..$20cb9` hashes to
`889c758fbfd514bc3633787bc2736b39a95aa712af79d4dc8f119eee6bbb65ab`.
Execution stops at RTS `$20cb8`: its stack-supplied destination and caller
continuation are not inferred, and the sparse descriptor bytes remain only
recovered runtime state.
A typed stack-frame observation now admits exactly the longword return
address `$40530` and commits it atomically at the observed A7 frame. This is
the instruction following the already hash-bound `$4052a->$20e18` call; no
arbitrary caller destination is accepted. The exact six-byte caller prefix at
`$40530` hashes to
`8a7c8b9593ae8d101806072aafa8cc8aa91a34dd4802e67af4fd16f3dc56c362`
and stops before its repeated `$40530->$20ba8` local service call. Its return,
effects, and any display meaning remain external boundaries.
That repeated call is now native through its complete hash-bound local body.
The six-byte caller instruction supplies return address `$40536`; no second
stack destination is inferred. The service reuses the exact 74-byte
`$20ba8..$20bf1` span (SHA-256
`25dcfad3d1b9298771e33cab73a4de86cd8ff9c27d7fdef787be5ef750f7035b`).
One ordered typed observation reads words `$13008/$202bc` at
`$20bae/$20bb6`. The original low-byte shifts, decrements, carry tests,
counter write, immutable D0/D1 table operands, and D6=`$0007` DBF geometry
then drive exactly eight iterations. Each reached `$20bd6` or `$20be4` call
requires its own typed `$41a68` return; raw D0/SR are retained without helper
effects. Counter changes at `$202bc` are applied atomically before session
commit. After the eighth iteration, local RTS `$20bf0` returns to the
caller-owned `$40536`. No service, counter, table, or display semantics are
assigned. From `$40536`, the exact 28-byte span through `$40551` hashes to
`58b17754e42e00bee2c320083fbe09c0fe79b0bda626b71f98fc043598033752`.
It loads A0 with literal `$20cfe` and calls it indirectly at `$4053c`. Only a
typed return to `$4053e` may continue. A typed long read from `$12fe4` is then
shifted right three bits and its low word is atomically stored at `$1f42a`.
Execution stops before external call `$4054c->$37180`; D0/SR from `$20cfe`
remain opaque and no rendering or gameplay meaning is assigned.
After a typed `$4054c->$37180` return to `$40552`, the exact 20-byte caller
span `$40552..$40565` / ADF `$9b552..$9b565` hashes to
`a208f64d43c08c1363f67586f924a5a7ae8143a8b40e691097ef3c29503666c3`.
A typed longword at `$1378e` is copied atomically to `$1c26c`; a typed word at
`$4040e` then follows the exact comparison and branch. Value five stops at
external `$40566->$36a8c`; every other word stops at `$4056e->$1fb9a`.
The service result and both selected callees remain opaque, and neither route
is assigned rendering or gameplay semantics.

The native runtime validates the two possible selected-call returns through
the coordinator/controller/host/menu facades. For typed mode five it
requires `$40566->$36a8c` to return at `$4056c`, then follows the exact
two-byte branch to the join. For every other typed mode it requires
`$4056e->$1fb9a` to return directly at `$40574`. Both paths converge only at
`$40574` and stop before external `$40574->$222c0` (return `$4057a`). D0 and
SR from the selected callees remain opaque. The next exact 82-byte span at ADF
`$9b574` / runtime `$40574` hashes to
`8050e7583fcee0b88783cfc53ad35b934145507c59ba23d746c598e4645ed98d`.
Typed returns are required for `$40574->$222c0` and `$4057a->$23e4e`. The
caller then compares typed words at `$1ffc8` and `$40414`; a change atomically
writes the new word to `$40414` and clears longword `$40410`. Otherwise the
typed `$40410` value is compared with `$ea60`; values below it join at
`$405c6`, as does typed inhibit word `$11` at `$22d34`. The remaining due path
requires a typed external `$405b6->$4069a` return at `$405bc`, then atomically
clears `$40410` and joins the not-due routes at `$405c6`. The 128-byte span at
ADF `$9b5b6` hashes to
`eee034f14ab5d9af283984b4d7f7f3c32763150cf1abcefb0dace2292e38cb9f`.
At the join, a typed byte from `$1bf36` follows the exact zero branch to
`$40638`. A nonzero byte enters external `$405d0->$1f9a4`. The exact 32-byte
caller span at ADF `$9b5d0` hashes to
`c40858408c0ce8e2754dd87f827e60bbcaf1dfa685cd2c8a418d25d17dcec5ce`.
That helper removes the stacked return PC and interprets the embedded bytes
at `$405d6..$405dd`, so its typed return must be `$405de`, not the ordinary
JSR fall-through `$405d6`. The caller then reads typed word `$22a0` and
requires `$405e4->$1fe88` to return at `$405ea`. The following 72-byte caller
span at ADF `$9b5ea` hashes to
`520c189626cdbcca3d175837cc8e5a3ee95887ef002d75d0d371aef8ae9f41e7`.
It requires typed returns for `$405f0->$1fe6c`, `$405fc->$1fe6c`, and
`$40608->$1fe7a`, paired with typed words `$1ffc8`, `$1ffce`, and `$22d34`.
The final gate reads `$1ffc8`; only zero reads `$1ffce`, and only a low byte
at least `$b4` reads `$1ffd4`. A nonzero first word, a smaller second byte, or
an even third byte joins at `$40638`; an odd third byte reaches the external
tail jump `$4062c->$37f56`. Helper effects and word meanings remain opaque;
this bounded caller block has no memory writes.

The joined `$40638` path begins with external `$1f238`, typed to return at
`$4063e`. Its exact 42-byte prefix at ADF `$9b638` hashes to
`3346989d04ad8b866f13f74c083f43976ba44ec83aab04ce0ef47fd66662fac4`.
A return whose D0 low byte is not `$43` follows the exact branch back to
`$40574`. For `$43`, a typed word at `$1bf36` is XORed with `$0101` and stored
atomically; zero selects literal `$00f0`, nonzero selects `$0f00`. The path
then stops before repeated external `$40662->$1f238` at return `$40668`.
The helper result beyond its typed D0/SR and the hardware colour meaning are
not inferred; no custom-chip write is committed at this boundary.

After that boundary, the exact 28-byte loop span at ADF `$9b656` hashes to
`f2f0719628f34964ec9c8554b08950a3c12e399aede501411898c3a07036f0c2`.
Each iteration writes the already selected `$00f0` or `$0f00` word to
`$dff180`, calls `$40662->$1f238`, and requires a typed return at `$40668`.
A D0 low byte other than `$43` repeats at `$40656`; `$43` exits through
`$40670` and the exact branch to `$40574`. The number of iterations and all
helper effects remain observation-driven. Each hardware word is committed as
one atomic native-memory effect, without assigning a renderer or gameplay
meaning to it.

The selected `$4062c->$37f56` tail is admitted separately. Its exact 40-byte
prefix at ADF `$92f56` hashes to
`51b8d6875ea6d0c35557c358d4fe22e4cac6cff79ead9df604d213cab1adfe1c`.
Typed returns are required for `$37f56->$3880a` and `$37f5c->$204fa`. The
caller then performs its literal DBF copy of exactly `$9392` bytes from
runtime `$13006` to `$66000`; the coordinator sources the bytes from the
hash-bound original title-stage span overlaid with every later byte tracked at
the runtime source, then publishes the destination as one atomic effect batch.
The sparse runtime-memory ledger need not materialize untouched load bytes
merely to prove this copy, while earlier admitted mutations remain observable.
Execution now continues through local `$37f7a->$37f9a`. The complete 152-byte
routine is independently fixed by SHA-256
`b076611efd33354e311dc9f64b57454e31cddd69c0749a05034f0d828a5b36c1`.
Its `$37fac->$208c0` service return is typed; only after that return does one
atomic batch write word `$000a` to `$1ef16` and long `$0001ef48` to `$1ef22`.
All Exec boundaries remain explicit and ordered. The common prefix calls
vectors `-$1ce`, `-$1c2`, and `-$168` with A1 `$1eefa`, `$1eefa`, and
`$1eed8`. Typed longs at `$20698/$2069c` select whether calls for `$2063e`
and `$20676` are skipped; both routes then call `-$1c2` with `$205e4` and
`-$168` with `$2061c`, returning locally at `$38030`. No Exec result is given
invented semantics.

After the proven RTS to `$37f7e`, a typed runtime read at `$206a0` supplies
the controller longword. A final atomic batch copies it to `$12ff8` and writes
profile longword `2` to `$12ffc`, exactly matching the hash-bound 28-byte
caller tail. The resulting `JMP $12800` is reported as the next bootstrap
boundary; it is not silently executed by this title-tail API. Wrong order,
address, vector, argument, comparison source, or replay rejects without
memory effects, and reset revokes the entire chain. The copied `$9392` region
is not classified as pixels, game state, or any other inferred semantic.
Helper registers, status registers, compared-long meaning and Exec effects
remain opaque.

The profile-two handoff is now connected to the recovered bootstrap rather
than ending at its reported jump. Advancement first requires the session-owned
longwords at `$12ff8/$12ffc` to equal the typed controller and profile `2`.
The clean ADF's `$12800` reset, `$12a4e` dispatcher, table `$12a36`, profile
routine `$12b44`, and its `BRA.B $12b1c` are revalidated through the complete
hash-locked title-stage profile. Profile zero supplies decoded-disk source
`+$5800`, destination `$20000`, byte count `$4200`, and entry `$21734`.
The exact 16,896 source bytes hash to
`a82c0d6a12e156e0832d632a6c40dd58713a00b611dbcba7289aa16b0969a0a6`
and are installed as one atomic native-memory batch. No caller may supply or
replace those bytes. Failure, an altered owned profile/controller cell, or a
replay leaves the previous title memory unchanged. The resulting state stops
at the genuine main-stage entry: entry registers, its first service calls and
the meaning of the selected title exit remain separate boundaries.

The renderer-facing consequence remains bounded by known pixels rather than
claiming a complete title frame. After the existing v4/v5 trace independently
admits four contiguous 320x200 planes (`$b5f0`, `$d530`, `$f470`, `$113b0`),
`$28` bytes per row and the palette at `$1ed24`, Eon can still expose the most
recent 32-byte command result as one immutable 8x8 Original patch. Every index
is reconstructed from its four plane bytes, most-significant bit first, and
every RGBA value comes from the original RGB4 palette.

The native runtime now also owns a session-scoped sparse planar surface. Each
accepted `$20..$8f` command is applied atomically only after a second check of
all 32 addresses against the recovered row/plane order. Successive commands
therefore accumulate into the proven 320x200 geometry, including legitimate
overwrites, instead of discarding every patch except the newest one. The
surface reports its last command generation, patch count, unique initialized
plane-byte count, decoded-pixel count and the matching runtime-memory
checksum. A pixel becomes valid only when all four of its plane bytes came
from admitted command effects. Unwritten pixels retain a zero validity byte
and zero alpha; their zero-filled storage is not asserted to be original
black. Both the 64,000-byte validity map and RGBA buffer are revoked with the
source session. Before display-trace admission, after revocation, or without
one complete command, no surface is published.

SDL consumes that snapshot through a dedicated streaming texture rather than
reusing the opening texture. The texture uses alpha blending: valid pixels
have alpha `$ff`, while every uninitialized pixel has alpha zero and reveals
the launcher's ordinary background. In particular, Eon does not composite a
sparse title patch over the last opening frame, clear unknown pixels to an
assumed Amiga colour, or pass the partial surface to Modern reconstruction.
The SDL cache key is the command generation plus native-memory checksum; the
texture is destroyed before the source-owning runtime is revoked. The visible
counter states the exact decoded-pixel coverage out of 64,000, so this
presentation cannot be mistaken for a complete recovered title screen.

The fourth and final batch edge `$40406..$4040b` / ADF `+0x9b406` is a direct
call to `$40698` and hashes to
`b214a93028755289cb8dcefb5e4013d307dc2e8a4bb27ae2e798a7bf10298606`. Its
complete target is exactly the two-byte `RTS` at `$40698..$40699` / ADF
`+0x9b698`, SHA-256
`1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad`.
`DeuterosAmigaTitlePostExecFourthServiceProfile` also validates the enclosing
batch `RTS` at `$4040c`, preserving caller return `$4040c` and batch return
`$4040e` as byte facts. It does not assert that earlier calls return, cross
the preceding Exec boundary, or execute either return.

The third-service dispatcher only reaches its absolute `JMP $201d2` after the
three graphics-library vectors in `$20094` return. The target `$201d2..$2021d`
is a complete 76-byte local dispatch at ADF `+0x7b1d2`, SHA-256
`6947fb7ffcbfaadd0ce420648741b46539f5dce188e4c26ba7fd18351852c658`. It
saves A0/A6, has static BSR operands to `$200fa`, `$20118` (twice), and
`$200dc`, then restores A0 and RTSes at `$2021c`. Those destinations contain
further graphics ABI boundaries, so `DeuterosAmigaTitlePostExecTailDispatchProfile`
records only the exact control-flow bytes and return `$2021e`; it neither
executes a BSR, supplies a vector result, nor infers any title or display
effect.

The first of those BSRs is `$201d6..$201d9` / ADF `+0x7b1d6`, targeting
`$200fa`. Its four-byte operand hashes to
`fd55349ce2476b466426a5addfa7eedae100cddaac5a480512c6eff31a06a450`. The
complete callee `$200fa..$20117` / ADF `+0x7b0fa` is 30 bytes and hashes to
`6e36c860c280c651947ad0ea6ef868759fbc7bfac67d89af219135e4751e6e6f`. It
loads A0/A1 from literals `$12e12`/`$1ffda`, A2 from pointer cell `$2008e`,
and A6 from graphics-library base cell `$12fec`, then calls vector `-$1a4`.
`DeuterosAmigaTitlePostExecTailFirstCalleeProfile` binds those exact bytes,
the vector return `$20116`, local RTS boundary `$20118`, and caller
continuation `$201da`. It does not call the vector, read the pointed-to A2
value, assume a vector return, or infer any graphics effect.

The following BSR in the same dispatcher is `$201fe..$20201` / ADF
`+0x7b1fe`, which hashes to
`8919a0658d9b7a79bca49d3ca3f38227e3ee6a043491ebac0dbb395504b33fd9` and
targets `$20118`. Its complete 168-byte local routine `$20118..$201bf` / ADF
`+0x7b118` hashes to
`9b16e7cdc97495a1b52656d49c7a3612e7e1617ce88996e2c5e7138e3f183ec3`.
It contains two mirrored bounded selection blocks over literal cells
`$1ffc8/$1ffca/$1ffcc` and `$1ffce/$1ffd0/$1ffd2`, then loads A0/A1 from
`$12e12/$1ffda`, applies literal opcodes `$0440 #$0010`, `$5d41`, and
`$e248`, loads A6 from `$12fec`, and calls graphics-library vector `-$1aa`.
`DeuterosAmigaTitlePostExecTailSecondCalleeProfile` records these byte facts,
the vector return `$201ba`, RTS `$201c0`, and caller continuation `$20202`.
It neither supplies input cells, invokes the vector, assumes any ABI return,
nor labels the selection or graphics effect.

The third BSR in that same dispatch is a separate, later call site at
`$20212..$20215` / ADF `+0x7b212`. Its four-byte operand is
`61 00 ff 04` (SHA-256
`a760d59c7213517e7d3427b30915f9c586be5448e40a0a3980f9dded55f9f994`) and
re-enters `$20118`; its caller continuation is `$20216`. The re-entered
168-byte routine is the same hash-locked span already recorded above, ending
at RTS `$201c0`; it must not be mistaken for the earlier call at `$201fe`.
`DeuterosAmigaTitlePostExecTailThirdCalleeProfile` therefore binds this
distinct caller edge to that existing local routine hash. It does not infer
that any preceding graphics vector returns, execute the re-entry, or ascribe
selection/display semantics to the code.

The fourth and final BSR in `$201d2` is `$20216..$20219` / ADF `+0x7b216`:
bytes `61 00 fe c4`, SHA-256
`6b8c80452bd43c82d8ce91fa551b3067dfc33bb85e553d555aaec65ea6a8ce26`, target
`$200dc`, continuation `$2021a`. Its target `$200dc..$200f9` / ADF `+0x7b0dc`
is a separate 30-byte entry with SHA-256
`6e36c860c280c651947ad0ea6ef868759fbc7bfac67d89af219135e4751e6e6f` (the
same bytes as the independently reached `$200fa` wrapper). It loads literal
A0/A1 `$12e12/$1ffda`, A2 from pointer cell `$2008e`, A6 from `$12fec`, calls
graphics-library vector `-$1a4`, then has vector-return `$200f8` and local
RTS boundary `$200fa`. `DeuterosAmigaTitlePostExecTailFourthCalleeProfile`
binds the distinct caller and target spans without collapsing duplicate bytes
into one edge. It does not read pointer cells, invoke the vector, assume that
any BSR/vector returns, or infer a graphics/title effect.

If—and only if—all four tail BSRs and their unresolved vector calls return,
the enclosing `$403f4` batch returns to `$404d4`. The 28-byte continuation
`$404d4..$404ef` / ADF `+0x9b4d4` hashes to
`32a750150f115f5c012e99811313916078a8657c6100b50e92acadca0708965d`.
It sets A0 to literal `$12ff4`, transfers two successive longwords into
`$37ef2` and `$37ef6`, then calls local `$204c8`. The complete local span
`$204c8..$204f9` / ADF `+0x7b4c8` is 50 bytes and hashes to
`76f4163c15e6761168f1d267e3feae94f0430975efa75b1c3576d7b88947e596`.
It loads A1 with `$204aa`, writes literals `$0002`/`$00c4` at offsets
`$0008`/`$0009`, writes long literals `$204c0`/`$202ca` at `$000e`/`$0012`,
loads D0 `$00000005`, then obtains the unknown Exec base from `$4` and calls
vector `-$a8(A6)`. The vector-return instruction is `$204f8`; the local RTS
ends at `$204fa`. `DeuterosAmigaTitlePostExecTailReturnProfile` records only
these caller-connected byte facts. It does not read the table, perform the
writes, invoke or identify the Exec vector, presume any return, or infer a
display/title effect.

Only if that final `-$a8(A6)` vector returns and the wrapper RTS at `$204f8`
unwinds to `$204fa` does its caller continue at `$404f0`. The following
296-byte span `$404f0..$40617` / ADF `+0x9b4f0` has SHA-256
`10a96a2c80f83b32530ed9355cb2988bcac233c49f66d93484b31d0c0e3667c6`.
It has direct absolute-long operands (in instruction order) to `$389e2`,
`$1fb9a`, `$38912`, `$2022a`, `$41bb4` twice, `$20e18`, `$20ba8`, `$37180`,
the `$4040e == 5` alternatives `$36a8c`/`$1fb9a`, `$222c0`, and `$23e4e`.
Its one indirect `JSR (A0)` follows literal A0 `$20cfe`, which is not
dereferenced. The same bounded span has raw timer operands `$40410`/`$ea60`,
inhibit comparison `$22d34 == $11`, and local call `$4069a`; it ends before
the next flag-gated instruction's operand at `$40618` (`$1bf36` is merely
recorded as a cell operand). `DeuterosAmigaTitlePostExecTailReturnContinuationProfile`
binds those bytes without entering calls, providing ABI results, or assigning
game/display semantics.

The fourth direct operand in that continuation has an independently bound
caller edge: `$40504..$40509` / ADF `+$9b504` encodes `JSR $2022a` and has
SHA-256 `ce9c44a0a83e370fdf54b5ec8ef0ffd72c170b007419176403293d2a54f91188`.
Its 76-byte local region `$2022a..$20275` / ADF `+$7b22a` has SHA-256
`a7f7c0c3efa60284b3d292249b3560da4d832ff0c5dfa34711b72604760b39a9`.
The entry records a local BSR to `$20238`, a raw clear of `$1ffd9`, and RTS
`$20236`. Its first local subroute tests `$1ffd8`, retains raw literal
`$1ffe6` for pointer cell `$2008e`, stores raw byte `$01` at `$1ffd8`, and
branches to `$200dc`; adjacent entry `$20258` records the complementary raw
test/clear of `$1ffd8`, literal `$2001e` for the same cell, branch `$200fa`,
and RTS `$20274`. `DeuterosAmigaTitlePostExecPointerRouteProfile` hash-locks
the caller and this whole region. It does not read either flag, choose a
subroute, write the pointer cell or flags, enter either graphics wrapper, or
assign a title/display meaning to the literals.

The immediately following paired callers are independently bounded. `$4050a`
loads D0 `$004d` then calls `$41bb4` at `$4050e`; `$40514` loads `$004e` then
repeats the call at `$40518`. The respective four-byte literal spans hash to
`ff1173e9ce1a06c3bc789122e2ee27b0a2b74aaeb8a832269f3e6a0a0475ec8a` and the
identical six-byte calls hash to
`d24863f099c973ddfd0f1567378d2a5e15b9753567fb3e6f71f75f19b10471c6`.
The local dispatcher `$41bb4..$41c31`, low block `$41c32..$41e41`, and high
continuation `$41eb0..$41f31` hash respectively to
`fba4dff4da954290d970f5ec129220c179a2ef73f010def6512401380b8640cc`,
`765489ec36d727a326bfae44e34918cb85070d4ed3ef959cdcba9c41a102dd7e`, and
`96e344839df3e0fc7b2106541b7fea45de269e0c14e5d592a4ad3debbfe7448f`.
It records table literal `$4129a`, bit 15, local target `$41c32`, continuation
`$41eb0`, low-block return sites `$41d42`/`$41e40`, and RTS `$41f30`.
`DeuterosAmigaTitlePostExecPairedLocalRouteProfile` never reads the table or
cells, takes a branch, performs a copy/write, or assigns visual semantics.

The following caller `$4051e..$40531` has SHA-256
`98306b421ce3f0216642ad091dc72ffb63ab1325b68c839b8814d4e4fc25dac6` and
reaches local `$20e18..$20ea3` (140 bytes,
`037c48dd824e064d3734fb4b72b6e649bfda6b9a7a764147a76690f4ce9506e0`). Its
first `JSR` is at `$4052a` after `MOVEQ #0,D0`. Its three absolute call operands
are `$1fb9a`, `$1ff08`, and `$22bca`; a local
BSR enters `$20ba8..$20bf1` (74 bytes,
`25dcfad3d1b9298771e33cab73a4de86cd8ff9c27d7fdef787be5ef750f7035b`), whose
DBF loop has RTS `$20bf0`. After its return the parent branches `$20bf2`.
`DeuterosAmigaTitlePostExecServiceRouteProfile` hash-locks these spans without
entering any external call, reading source cells, selecting loop branches, or
writing original state.

The verified BSR return joins a caller-owned continuation at `$20bf2`. Its
200-byte span `$20bf2..$20cb9` / ADF `+0x7bbf2` hashes to
`98f43a011e13678af312563611740122ee9eb4fc163d1290a2c5e3dc66315385`.
It calls `$1f9b8`, then conditionally calls `$41bb4` twice and `$41ad2` up to
three times before RTS `$20cb8`. Raw table operands are `$20a3c` and `$20a6c`;
the two display-word destinations are `$417a2` and `$416b4`; the later object
pointer cell is `$19d1e`. `DeuterosAmigaTitlePostExecServiceContinuationProfile`
records these literal boundaries only. It does not take predicates, dereference
the pointer/table cells, enter an external service, dispatch graphics, write
display words, or infer a title/display result.

The next complete instruction starts at `$40616`, so
`DeuterosAmigaTitlePostExecTailFlagGateProfile` deliberately overlaps the
preceding span's final opcode word. Its 94-byte span `$40616..$40673` / ADF
`+0x9b616` hashes to
`fcf7c15552302b6b902352380a5b5d454eba190be2a7e89af9701822eac1f80e`.
It records raw word operands `$1ffce`/`$1ffd4`, comparisons `$00b4`/`$0043`,
the two branches to `$4063a`, absolute jump `$37f56`, calls `$1f3f8` and
`$1f238` (twice), comparison `$1bf36 == $0101`, literals `$00f0`/`$0f00`,
and the word destination `$dff000 + $0180`. Its local loop is `$40658`; the
exit branch has raw target `$40576`. The profile stops before padding at
`$40674`. It never reads cells, takes branches, follows calls/jumps, writes
the custom-chip address, or attributes hardware/game semantics to these
bytes.

The flag gate's first direct call is independently caller-connected at
`$40632..$40637` / ADF `+$9b632`: `JSR $1f3f8`, SHA-256
`c3998d07f8e89408b9332ae19f449256087b1eb8843256751c03e52700cbbec4`.
Its complete local target `$1f3f8..$1f419` / ADF `+$7a3f8` is 34 bytes with
SHA-256 `101f4026b51a3c0bef3758f4244fffd3fe12c93d76e37b44d0728295b5e27aa6`.
It tests byte `$1ee16`; the zero branch reaches RTS `$1f400`. Otherwise it
reads word `$1ffd4`, applies raw immediate byte mask `$03`, and has a BNE
backedge to `$1f402`; a second `$1ffd4` read, one-bit word shift, and BCC
backedge reach terminal RTS `$1f418`. The caller continuation is `$40638`.
`DeuterosAmigaTitlePostExecTailFlagGateFirstCalleeProfile` hash-locks the
caller and every byte of that routine. Project Eon supplies no cell values,
does not enter either polling loop, and does not assume a return.

Static adjacency does not establish that this caller executes. The preceding
flag-gate path contains an unconditional jump at `$4062c` to `$37f56`, before
the JSR at `$40632`; no current runtime receipt connects that alternate entry
to SDL input. The Eon input adapter can update `$1ffd4` from mouse qualifiers,
but it does not resume `$40632` or run the polling callee. If a caller entry is
later established, the callee can be modeled as a bounded event-driven wait:
with a nonzero `$1ee16` it returns at `$1f400`; otherwise it waits for the
masked button state to clear and then waits for bit zero to become set before
returning at `$1f418`. It must not be run as a blocking synchronous loop.

The flag gate's two response-queue calls are separately caller-connected.
Both `$40638..$4063d` and `$40662..$40667` / ADF `+$9b638` and `+$9b662`
encode the identical `JSR $1f238` and each six-byte caller hashes to
`88e2b3531aa5cb582d1ed1a672f9a524c89cbdf572c7a7d77c8cc7f4e6db695d`.
Their continuations are `$4063e` and `$40668`. The complete local target
`$1f238..$1f259` / ADF `+$7a238` is 34 bytes and hashes to
`9c0ffcff9d88feedca2b8079b14f5a32fb51dac94bee60e1c477c746e7c6c4f0`.
It reads word `$1eed6`; when zero, its branch reaches the RTS at `$1f258` and
returns low byte zero without changing memory. Otherwise it loads the first
queue byte into D0, sets A0 to `$1eec1` and A1 to `$1eec0`, copies twenty
bytes with the `$13` DBRA counter, decrements `$1eed6` at `$1f252`, and returns
at `$1f258`. The caller-specific
`DeuterosAmigaTitlePostExecTailFlagGateResponseQueueProfile` records this
same queue helper body for the two flag-gate callers; it does not supply
runtime queue state or claim original execution.

# Millennium DOS sixth-function runtime boundary

# Millennium DOS second-function runtime boundary

The exact English `2200AD.EXE` F2 handler `$71ca..$7220` is owned only after
the authenticated post-overlay dispatcher admits table index 1 and handler
`$71ca`. The native session observes byte `$da26`; values below two enter the
original `$09fa`/BL wait boundary. The admitted path records the literal
callback/list-mode stores, observes calls `$4d2c` and `$4d36`, and only then
reconstructs the original `(availability-1)` word list at `$6e99`, starting at
`$1384` with stride `$00c0`. Calls `$72b5` and `$0b76` remain externally
observed boundaries. The callback beginning at `$7221` is excluded: Eon does
not invent its runtime table values, call returns, selection, or game meaning.

The callback itself is now independently modeled as a hash-gated continuation
from `$7221` through the tail jump at `$7253`. It requires observations for
`$6e93`, the computed word cell `$27c4 + 2*(selection+1)`, each native call
return, and the `$09fa` BL loop. The `$ff` wrap route stops at jump `$702c`;
the normal route stops at jump `$0bdf`. Merely storing `$7221` in `$6f98` does
not prove invocation. Runtime ownership requires both the retained completion
checkpoint for F2 index 1 (`$71ca`, terminal RET `$7220`, dispatcher return
`$d40d`) and a separate exact entry-IP observation at `$7221`. Wrong,
premature, stale, and source-revoking observations are rejected. No record
content, menu selection meaning, callee result, input, rendering, or
destination-jump behavior is manufactured.

The callback's `$ff` wrap branch advances only after an explicit observation
of jump `$7228 -> $702c`. The exact `$702c..$7040` continuation observes
returns from calls `$0bd7`, `$4bf7`, `$0b76`, `$0bdf`, and `$0b0c`, then
records the literal byte write `$da1e = 0` before its local `RET`. No callee is
executed or assigned a result. The normal tail jump `$7253 -> $0bdf` remains
an external handoff: `$0bdf` is a shared runtime-branched routine and its
eventual return target belongs to the unobserved callback caller. Eon does not
claim that it returns to the post-overlay loop.

The normal F2 callback tail admits the shared `$0bdf` routine only after a
sequence-bearing external-transfer observation exactly matching `$7253 ->
$0bdf`. The exact-identity service observes `$07d8`; its nonzero path stops at
RET `$0be6`. The zero path observes words `$0107` and `$07d6`, plus a second
unchanged `$07d8` read, records only the literal XOR toggle, then stops at call
`$09fa`. Its explicit return observation must supply CX/DX before the literal
stores to `$07da`/`$07dc` are recorded and the next `$da05` read becomes
visible. ES memory, poll results, mode, rendering, and the callback caller's
return address remain evidence boundaries.

From `$0c19`, the service retains the observed poll CX and reproduces only the
literal shift selection encoded for raw `$da05` values 3 and 4 before exposing
call `$04ef` at `$0c34` with its exact AX input. After an explicit return and a
second `$da05` observation, value 2 stops at jump `$11f7`, values other than 1
stop at jump `$0caa`, and value 1 observes `$07d8` before stopping at either
far-memory boundary `$0c6d` or `$0c8b`. Eon does not dereference ES:DI, infer
the `$04ef` result, identify the modes, or enter either jump target.

The exact English `2200AD.EXE` sixth-table handler `$7415..$7454` is available
through the native runtime only after the active post-overlay state machine has
reached the authenticated `$d40a -> $76f1` dispatch boundary with scaled index
5 and handler `$7415`. Typed observations and value-only checkpoints propagate
through the coordinator, native controller, host, and launcher layers. Source
revocation destroys the span-backed session before its admitted media owner and
rejects subsequent observations. See `MILLENNIUM_DOS_SIXTH_FUNCTION.md` for the
instruction-level evidence and excluded `$7455` restoration routine.

The caller-connected F6 helper is hash-owned through `$ce44` (file
`+$cb4e`, 503 bytes, SHA-256
`210807455be0bf5e1309da289444c19a1146d287b5ac4fe4803875f3a71fb9d1`).
After the observed `$cd60 -> $cbc0` return it records the literal 39-byte clear
at `$cb1e`, then consumes explicit AL results from repeated `$cd72 -> $cc23`
calls. Only the encoded mask/fold, excluded `$03..$08` range, duplicate check,
and 18 accepted byte writes are owned. Rejections are atomic and retry without
an effect. The next boundary is the second `$cd9a -> $cbc0` call; neither
callee is assigned a random-number or timing meaning.

After the second `$cbc0` return, the owned caller walks all 38 remaining bytes
of the table it just built. Those bytes alone select `$ce83` or `$cea1`; exact
returns are mandatory and their effects remain external. Seven encoded loop
positions require `$cde9 -> $cbc0`. The terminal caller block records nine and
28 one-byte zero stores at stride 12, rooted at `$5dda` and `$6047`, and stops
at `$ce0b -> $4f08`. Detached returns are rejected before loop state or effects
advance.

The exact `$ce0b -> $4f08` return restores the three values observed by the
original F6 handler, then advances across `$0b0c`, `$7b47` (`AX=$002e`), and
`$6baa`, plus the literal `$cb9a` clear. The direct local call at `$ce42`
enters the owned `$cf57` body without a false callee-return observation. Wrong
external returns commit none of the restoration effects.

The first `$cf57` iteration is locally owned through `$cf7c`: its 38 bytes at
file `+$ce57` hash to
`03c26d611fc6e6df65a20e483d304ed0179234640b8964dae324c895568bddae`.
The genuine 18-byte pointer table at file `+$5e9a` hashes to
`041c6a544bd1fcdd5823cb6aac8dac8010a43b344d8997d21c3385287ba44e7d`
and supplies first pointer `$5dd2`. Runtime words `$5dd2` and `$cb88`, then byte
`$5dd4`, are explicit typed inputs. The exact compare, optional `+2`/`$cb9a`
write, `$03fe` mask, and `$5dd2` write are reproduced. The `$7908` return is
typed before stopping at `$cf7a -> $3f6a`. Detached input or return is atomic;
later iterations are not inferred.
### Millennium DOS `$0c6d` / `$0c8b` far-memory copy continuations

The hash-bound `$0bdf` service now owns both mode-1 copy branches through their
local returns.  For the non-zero `$07d8` branch, `$0c6d` reads exactly 15 rows
of eight bytes from the observed `ES:DI`; `$0c70` records each byte at
`CS:$07fa..$0871`, `$0c74` observes the corresponding `CS:$08ea..$0961` byte,
and `$0c7b` records the selected byte written back to `ES:DI`.  A zero source
byte selects the observed far-memory byte; a non-zero source byte selects
itself.  `DI` advances eight bytes and then `$0138` per row, ending at the
proven RET `$0c8a`.

For the zero `$07d8` branch, `$0c8b` loads the previously observed segment from
`$0107`; `$0c9b` observes 60 consecutive words from `CS:$07fa..$0871` and
records four far-memory word writes per row at the observed mapping-return
`DI`, with the same `$0138` row stride, ending at RET `$0ca9`.  Segment, offset,
width, value, and instruction address are retained in typed checkpoint effects.
No framebuffer meaning, display mode, or pixel semantics is inferred.  The
admitted executable remains SHA-256
`427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`.
### Millennium DOS BDF mode-two `$11f7` zero branch

After the existing one-way `$0c4b -> $11f7` transfer is explicitly admitted,
the runtime now requires the caller-observed entry `DI`; it never supplies a
default video offset. The exact executable hash
`427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`
binds the continuation. At `$11f7` it observes `CS:$07d8`. For the zero branch,
`$129d` observes the segment word at `CS:$0107`, then `$12af` consumes exactly
64 consecutive words from `CS:$07fa..$0879` and records the corresponding
`ES:DI` word effects. Four words form each of 16 rows. The next row applies the
literal `+0x2000`; when bit 15 becomes set it applies
`(value & 0x7fff) + 0x00a0`. The state ends at the proven RET `$12cb`.
For the nonzero branch, `$1203` explicitly observes the same segment cell and
the runtime then accepts exactly 64 `DS:SI` word observations at `$1218`.
Their segment, offset and value are retained, while the instruction-defined
copies are recorded consecutively at `CS:$07fa..$0879`. Source offsets use the
same four-word rows and plane/wrap calculation as the zero path. At `$123a`
the runtime explicitly observes `CS:$07da` and retains only its instruction-
defined low bit. For each of 16 rows, `$1251` and `$1256` observe the words at
`CS:$0982+2*row` and `CS:$0962+2*row`; their byte swaps and the conditional
single-bit rotates are reproduced exactly. Eight explicit `ES:DI` byte reads
per row are then transformed only by the four proven shift/carry mask steps at
`$1266..$127c`, and their `$127e` writes are retained as typed byte effects.
`DI` advances eight bytes and applies the same plane/wrap calculation before
the next row. The state ends at the proven RET `$129c`. No framebuffer, plane,
pixel, colour, or display meaning is inferred from these addresses.

Both mode-two exits are now caller-connected only as observed external-return
events. The transfer admitted at `$0c4b -> $11f7` accepts `$12cb` for the zero
path or `$129c` for the transformed path only after the corresponding native
session has reached that exact RET. The return event must have a sequence
strictly later than its entry and a non-zero, explicitly supplied destination.
The destination is retained in the transfer checkpoint. No static evidence
currently proves which caller instruction receives these RETs, so accepting
the event does not resume or synthesize any caller state. Revocation clears
the session and transfer together, making late return observations invalid.

### Millennium DOS BDF other-mode `$0caa` zero branch

The independently admitted `$0c4e -> $0caa` terminal edge now creates a
hash-bound session from explicit entry `DL` and `DI` observations. Entry
`DL == 4` is retained as the exact `$0caf -> $0d68` boundary and is not
followed here. Other values observe `CS:$07d8` at `$0cb2`. Its zero branch
observes the segment at `$0d3e` / `CS:$0107`, then consumes exactly 64 words
from `CS:$07fa..$0879` at `$0d56`. The four instruction-defined output-port
writes to `$03c5` retain values 1, 2, 4, and 8. Each group of 16 words records
far writes to the explicit segment at entry `DI + row * $28`; `DI` is restored
between groups exactly as the push/pop sequence specifies. The session ends
at RET `$0d67`, whose external-return contract requires a later sequence and
explicit destination. The `$0cbe` nonzero branch remains an explicit boundary;
no display-plane meaning is inferred from the ports or addresses.

The `DL == 4` continuation is now advanced through its stronger zero-toggle
path. It observes `CS:$07d8` at `$0d68`; nonzero stops explicitly at `$0d74`.
Zero observes the segment at `$0e29` and then consumes 64 three-byte records
from `CS:$07fa..$08b9`: a word at `$0e41` followed by a byte at `$0e42`.
The exact writes use entry `DI + row * $50` and the following byte, with `DI`
restored for each of four groups. Port `$03c5` again receives 1, 2, 4, and 8.
The local path terminates at RET `$0e53`; return ownership uses the original
`$0c4e -> $0caa` transfer and does not invent a caller destination.

The `DL == 4`, nonzero-toggle path is also owned through RET `$0e28`. `$0d74`
observes the segment at `$0107`; `$0d8e/$0d8f` then consume four groups of 16
three-byte far-memory records and retain their exact copies to
`CS:$07fa..$08b9`. The four `$03cf` writes are recorded. `$0da5` explicitly
observes `CS:$07da & 3`. For every one of four output groups and 16 rows,
`$0dd1` observes the mask word at `CS:$09c2+2*row`; the literal two-step
carry rotations are applied that many times before explicit far word/byte
observations are ANDed at `$0dec/$0def`. `$0df3` observes the merge word at
`CS:$09a2+2*row`, applies the corresponding shifts/carry rotations, and
records the OR results at `$0e0a/$0e0d`. Far offsets advance by `$50` per row
and reset per group. Exact `$03c5/$03cf` selection effects are retained. No
meaning is assigned to these buffers, ports, masks, or output groups.

The remaining non-`DL == 4`, nonzero-toggle branch is owned through RET
`$0d3d`. `$0cbe` observes the segment, and `$0cd8` consumes four groups of 16
far words into `CS:$07fa..$0879`, retaining the four `$03cf` selector writes.
After explicit `$0cee` observation of `CS:$07da & 7`, each of four groups and
16 rows observes its mask word at `CS:$0982+2*row`, rotates it by the proven
count, observes and ANDs the far word at `$0d1e`, then observes, rotates, and
ORs the pattern word from `CS:$0962+2*row` at `$0d21/$0d24`. Far offsets use
the exact `$28` row stride and reset per group; `$03c5/$03cf` effects are
retained. No memory or port semantics are inferred.

### Deuteros configured bootstrap request and profile dispatch

The clean Amiga bootstrap's `$12a7e -> $12932` continuation now executes
native request writes using owned `$12822`: longword one at offset `$24`,
word nine at `$1c`, and byte zero at `$1e`. Its typed `$12950/-$1c8` return
continues through local RTS `$12954` to `$12a82`, replacing the command word
with `$8005` and clearing the status byte before the next service boundary.
The private transaction records final bytes, not a bus trace; the intermediate
command-nine write is not evidence that a device performed the operation.

After the distinct `$12a92/-$1c8` return, native code loads the profile word
from `$12a34`, shifts it left two with 16-bit truncation, sign-extends that
word for the indexed longword read at `$12a36`, and stops at indirect call
`$12aa8` (return `$12aaa`). D0's upper word retains the service return's upper
word. Neither a profile body nor an operating-system side effect is inferred.
Request pointers and indirect targets must be aligned and within owned
24-bit memory; absent reads reject the transaction. Ordered session sequence
validation remains in force.

Source gates (bootstrap file offset = runtime address minus `$fc00`):

- ADF `$2d32`, 36 bytes, SHA-256
  `8e5d99959ad6c75d2bcb9d154d5cc3136b39d4809c726a15f3e3d88bfdc9fae7`.
- ADF `$2e7e`, 44 bytes, SHA-256
  `b9f2a9537c12e0dacfead2062aac59507a98ab58f0e243dd2e607f6ded92acce`.

Controlled native tests continue the existing re-entry profile matrix through
both service boundaries, check request fields and table targets, preserve
D0 upper bits, and reject a mismatched service vector. These are not captures.

Opening acquisition now retains `$12a36..$12a4d` in native owned memory from
the exact original ADF bytes at `$2e36`, SHA-256
`eb2233fd43e521b4881eb69c3ae28e81bb1ca6e33cd011e5f16e188d03fdfd4f`.
The clean-media hash and parsed boot-block track read bind these bytes to
the original load destination. Acquisition is already downstream of that
boot read; this is static resident data, not a replay of boot-device effects.
The source interval is checked against the parsed loader bounds before the
acquisition-local memory transaction is published. Only the six pointers are
retained: mutable bootstrap cells must not be reset to on-disk initial values
after the opening has executed. The table is not reloaded on later dispatch,
so future native writes remain authoritative and absent bytes still reject.
Tests now compare the table in the production checkpoint with original media
and use those owned bytes for the existing request/profile matrix; the earlier
private test-table injection has been removed. Full boot execution and selected
profile bodies are not claims established by this static transfer alone.

The subsequent native dispatch now executes source-gated targets `$12b1c`
and `$12b30`, plus `$12b44`'s branch to `$12b1c`. Profiles 0, 2, 3 and 4
select length `$4200`, destination `$20000`, and track 4; profile 1 selects
length `$6ca00`, destination `$13000`, and track `$50`. Their local returns
reach `$12aaa`: the owned `$12822` request receives word `$8002` at `$1c`,
length at `$24`, destination at `$28`, track times `$1600` at `$2c`, and
zero status at `$1e`. Execution stops before `$12ad2/-$1c8`, with the pending
ExecBase read at `$12ace`. No payload transfer, device return, or final stack
handoff is claimed. The selected destination is retained in native D1; a
later implementation must preserve the caller's pushed destination through
the remaining services before the final RTS. Other table targets, including
profile 5, remain explicit indirect-call boundaries rather than substitutes.

Additional source gates:

- ADF `$2eaa`, 44 bytes, SHA-256
  `92fa4087e08faff81e01cd44c04defc783c5efbb3a343446d250f93ee7a2bd9a`.
- ADF `$2f1c`, 42 bytes, SHA-256
  `8770c93957436fe924ad9bd39a567b4c9e5ad16e8021031b9884e6475242f5ae`.

Profile five now has a separate whole-body source gate. Runtime
`$12b46..$12c11` maps to bootstrap ADF `$2f46..$3011`: 204 bytes, SHA-256
`68df4e7e4c9450e11fb7a386f13785be63e433f4f8d594cb2fe2cf8478622475`.
The parser records all four service calls inside that interval
(`$12b60`, `$12b98`, `$12bce`, and `$12c0a`, each through Exec vector
`-$1c8`) separately from the helper call at `$12950`. It also records the
literal two-read layout: `$b000` bytes from ADF offset `$6e000` to `$13000`,
then `$55400` bytes from `$79000` to `$1e000`. Between those reads the code
copies exactly `$9392` current runtime bytes from `$66000` to `$13006`; this
is mutable-memory preservation, not permission to restore pristine disk
bytes. The final branch enters the already identified common load tail at
`$12ada`. These are opcode- and hash-bound mechanics only. The parser does
not infer names for either payload or claim that an Exec call succeeded.

The native session separately executes that proven body as five explicit
phases after profile-table selection. It admits the helper plus the four
service returns in sequence, requires zero from both read calls, and stages
each hash-locked ADF span in private runtime memory before committing the
observation. The intervening `$9392`-byte copy reads only already-owned
mutable `$66000` bytes. Missing source bytes, changed request fields, a stale
sequence, a wrong vector, or a failed read discards the entire pending memory
batch. The second read joins the existing `$12aee/$12afc/$12b0a` cleanup;
its final RTS retains destination `$13000` and profile word 5. No emulator
memory, extracted file, or synthetic replacement enters this transaction.

That `$13000` address is now an explicit image-sensitive program-entry
boundary. The restored title image has a six-byte absolute jump there (ADF
`+$6e000`, target `$40426`, SHA-256
`410c25318444feb62dc9df59396b5940ff4631c153984f7d908fc3366e280cfe`);
they must not be confused with the earlier bootstrap graphics routine loaded
at the same address. Both the initial profile-one load and the later
profile-five split reload publish the same no-capability typed boundary with
the selected profile, owned controller pointer, and runtime-memory checksum.
A separate deterministic advance revalidates that checksum, jump structure,
target and hash, then applies the profile-selected controller/mode stores and
installs stack `$40b62`. Profile one writes `$4040e.w=1` and `$19d52.b=1`;
profile five writes `$4040e.w=5`, `$3717e.b=5`, and `$38092.w=$0101` and never
performs profile one's normal-mode store. Both start a fresh title-stage
receipt at the shared `$40456` Exec boundary. Preparation happens against
cloned memory and a temporary session; stale title callbacks and cached
display receipts are cleared only when the complete transaction commits.
The JMP/checksum gate and ordered write-batch construction live in the
dedicated title program-entry transaction component; native tests exercise
that component independently, while the genuine-media coordinator path
supplies both hash-addressed profile paths. The initial handoff atomically
copies the exact admitted title span into owned native memory before publishing
profile one; a failed load or entry validation leaves the opening live.

The profile-two main-stage startup now also exposes an explicit coarse native
state machine from the committed `$20000` load through the `$20994` entry,
all three typed Exec returns, CIA-A update, initial resource load, and first
graphics/request cycle. The `$209f0` result is represented as a proved branch:
nonzero reaches the original `$209fa` spin, while zero continues toward the
CIA boundary. The first request-service return hands off to an explicitly
active recurring-loop state; it is not described as a terminal game state.
Each accepted boundary advances exactly one state;
malformed, stale, repeated, or out-of-order calls retain the prior state and
memory. Instruction-level plan records remain the authority for addresses and
effects, while the lifecycle checkpoint prevents callers from treating the
startup helpers as an unordered collection of operations.

The production-checkpoint profile matrix now checks these request fields,
both disk offsets, the mutable copy, all eight ordered returns including the
shared cleanup, and the resulting `$13000` continuation.

### Deuteros native bootstrap payload read and return chain

The `$12ad2` successful-read boundary now binds its owned request to one of
the two exact parsed load stages. The native media reader returns a span
over the admitted in-memory original ADF: no host extraction, media mutation,
or generated payload occurs. A differing offset, length or destination is
rejected. The coordinator stages the complete payload in unpublished memory
before its caller continuation, and publishes it together with the request
writes only after sequence and service validation succeed. A nonzero read
result is rejected; partial reads and device-error effects are not implemented
by assuming they left either a complete or empty destination.

Native `$12ad6` reads the request length into D0, clears that longword,
writes command 9 and zero status, then pauses at `$12aee/-$1c8`. Its return
reloads A1 from `$12822` and reaches `$12afc/-$1c2`. The latter return sets
A1 to `$1285e` and reaches `$12b0a/-$168`. Finally `$12b0e` reloads A1 and
replaces D0's low word with the owned profile word. The RTS target is the
destination retained from the original `$12abe` push, not a service result
or the currently selected profile. This stack relationship is native control
metadata; no fabricated captured stack or bus trace is implied. The final
boundary is `$20000` or `$13000`, before executing the newly loaded program.
The intervening operating-system cleanup effects remain externally supplied
returns, not effects inferred from their result values.

The continuation source at ADF `$2ed6`, 70 bytes (runtime `$12ad6..$12b1b`),
is gated by SHA-256
`e4826a60a00a9c9ed6797e5636ca0e99f038e10cea9d732ebe53452ca659a658`.
Controlled profile tests cover both destinations, request cleanup, all four
ordered returns, failed-read rejection and final MOVE.W upper-bit preservation.
Separate genuine-media tests compare both payload spans against their exact
ADF ranges and reject shortened requests. These tests do not constitute a
full emulator capture or end-to-end playable-program validation.

### Deuteros loaded main-program native re-entry

The retained `$20000` destination now follows its owned absolute jump to
`$21734`. Native code verifies that jump, writes incoming A1 to `$20976`,
writes D0's low word to `$21704`, and records stack top `$22296` as control
metadata. Fresh typed returns at `$2174a/-$96` and `$21758/-$9c` are required;
the intervening D0 constant is `$7fff0`. This route does not re-admit old
one-shot startup receipts or reset the global observation sequence.

The local `$20068` prefix sets A1 to `$20006` and D0 to zero before the
`$20074/-$228` library call. A zero return reaches the original `$2011a`
spin. A nonzero return writes `$12fec` and increments `$20054` as a word.
Its local return continues through `$21762 -> $2013a -> $2008e`: owned
`$12ff4` and `$12ff0` are copied to `$20128` and `$20124`, respectively,
then A1 becomes `$12e00`. The next service is `$200b2/-$de`, whose base
must match owned `$12fec` (the packet's historically named `exec_base`
field carries that graphics-library base here, not the value at address 4).

After this graphics return, both local RTS continuations are followed:
`$2012c` is cleared as a word and the owned `$20128` pointer is copied to
`$20510` and `$20c20`. Native execution stops at `$2177c -> $22a5a`, before
the subsequent two `$22bea` calls. No display hardware effect or audible
output follows merely from these pointer stores. All native writes and
state transitions remain private until the service admission succeeds.

Additional source gates (ADF offset, byte length, SHA-256):

- `$5800`, 6: `1c3c420f68950a319e336a84f65a55bf597afbfd867ad3e2340dfc428c916e11`.
- `$6f34`, 52: `912d3ca9b43b99a847ede8bf8ed5e5035d3969deef3e46c21b86500d8fb28001`.
- `$5868`, 36: `2ff9cff593d65f9e3fecfc289cd8d675f7e6309b1e5bb2a27d74605cfecff8ba`.
- `$588e`, 42: `a501cdbd64433ac21fd1f6f5c04567637ed879757e7073b9dd59f441b1ff11b7`.
- `$593a`, 16: `178dc6f8e66805b92438b1c049121151d44fb9b6ebb1461f50f7979c488d9aa2`.
- `$6f68`, 26: `a2e25f24e451a343215982580cb4c81ba8f40628d936cba4575d10383671ea49`.

Controlled continuation tests now exercise all main-program profiles through
these four service returns, zero/nonzero library results, the controller and
profile stores, the two buffer roots, the word reset and both final pointer
copies. They use a private map from the genuine checkpoint and do not claim
full device emulation or capture-derived gameplay parity.

### Deuteros native four-channel audio consumer

`consume_deuteros_amiga_owned_audio` implements the unrolled `$22bea..$23022`
routine as four native descriptor operations, not a CPU interpreter. It emits
the raw `$dff096` writes in order: owned `$22a6c`, then that word XOR `$800f`.
Both intents are returned separately from the final memory value. Native
initialization at `$2177c` now runs `$22a5a` and both following consumers,
retains `{15, $8000, 0, $800f}` for that reset path, and reaches `$2178e`.
The two results also retain every ordered AUD0–AUD3 pointer, length, period
and volume write. The coordinator publishes a metadata-only generation after
the whole native transaction commits, including owned-range hashes and the
originating observation sequence. The recovered sound-zero pair has zero
volume, publishes no PCM and renders no host samples. This is not a hardware
DMA model.

Each 14-byte descriptor at `$22a6e + 14*channel` supplies pointer, word length,
period, volume, control and parameter to AUD0–AUD3. The original ordering is
preserved: normal pointer/length/period/volume writes precede control updates,
so a changed period generally reaches hardware on the next call. Bit 10 with
a nonzero low-byte count instead decrements that byte and emits the fixed
silent pointer `$22a6a`, length one and volume zero. A count reaching zero
clears the full control word.

Normal control priority is bit 8 (signed-byte period addition with the exact
unsigned carry/comparison clamps), bit 9 (word countdown), bit 11 (random
period), then bit 12 or the fallback (random volume), otherwise bit 13
(tail selection gated by the corresponding original DMA-mask bit). Countdown
tests the pre-decrement low byte and restores the raw silent descriptor
pointer/length when it is zero. Tail selection performs word-sized shifts
and subtraction before adding the unsigned 16-bit displacement to the sample
pointer. The random-period shifts are **5, 5, 4, 3**, not one shared constant.

The native audio sink accepts only an explicitly returned consumer receipt.
For a future audible receipt it requires the final ordered DMA intent to name
the channel, a nonzero period and volume no greater than 64, and a complete
owned `length_words * 2` memory range. It privately copies that exact bounded
range for one-shot signed-byte rendering and exposes only its SHA-256 and
register metadata. It does not schedule `$224cc`, replay `$22bea`, interpret
control words as looping, synthesize completion interrupts, pad a terminal
buffer, or treat the private sound-zero descriptor as game PCM. Reset and
source revocation discard the receipt, generation and private voice together;
SDL clears a queued generation before accepting another one.

The `$22a34` random helper reads the owned word seed at `$22a32`, masks its
index to `$7fff`, reads one byte from original ROM at `$ff0000+index`, adds
the owned `$2079e` longword counter and updates the seed as a word. There is
no host PRNG, fabricated ROM fallback or inferred ROM byte. Missing bytes
reject the caller's unpublished transaction. The initialization descriptors
have zero control and therefore do not require this ROM path.

Source gates (ADF offset, byte count, SHA-256):

- `$83ea`, 1082: `6f4ad399c05cf86ca968ca4dbfd8009c1219dc44eabd67bde05de17369ba19f7`.
- `$8234`, 38: `3912a3943e0cf7654daabbcd611746d3df0dcda45be4361061a953fb2c8ca2b0`.
- `$825a`, 16: `ec2f836b1613a0aaf24099396c38c467d04c937cafaaeb5d529494491700ecf9`.

Controlled arithmetic tests exercise ten mode cases on each of four channels,
including the differing shifts, delayed silence, countdown and tail pointer
updates. The random-helper unit fixture supplies one explicit test byte only
to its isolated map; it is not installed as game media or runtime ROM and is
not capture evidence. Removing it verifies the missing-ROM rejection. The
genuine-checkpoint re-entry tests cover both reset consumers and all four
zero-volume outputs. DMA set/clear interpretation, sample ownership and SDL
playback remain separate work.

### Deuteros post-audio register and request initialization

The native `$2178e` continuation writes raw words `$7fff`, `$7fff`, `$c000`
and `$87ff` to `$dff040`, `$dff042`, `$dff09a` and `$dff096`. These are write
values, not reconstructed hardware readback. For each root `$12e00/$12f00`,
the code reads its longword at offset 4, follows that pointer's longword at
offset 4, adds four, and stores the resulting pointer at `$2197a/$2197e`.
Both pointer levels must exist in owned aligned 24-bit memory. The earlier
graphics setup still has to establish those roots; observed final pointers
from the legacy setup interface are not substituted for the missing chain.

The reached `$20994` task/port/device initializer now has native prefixes and
three separately ordered Exec returns: `$2099e/-$126`, `$209ca/-$162`, and
`$209f0/-$1bc`. The first return creates the `$20954` structure, including
its raw task-result pointer at `$20964`. The second selects request `$2091c`,
stores it at `$20976`, links `$20954` at request offset `$e`, and clears D0/D1.
A nonzero third return reaches the original `$209fa` spin. Success reloads
the owned request, stores `$ffffffff` at offset `$30`, clears byte `$1e`,
returns locally to `$217de`, and sets D1 to `$20000`. Execution stops before
the CIA read/modify/write at `$217e4`, not after an invented hardware sample.
The private runtime transaction still commits source reads, writes and phase
changes together; invalid pointers or service observations discard the work.

Source gates (ADF offset, bytes, SHA-256):

- `$6f8e`, 80: `baa9d531e015bf1199340078fbb3ac620280e07969563a5c563ff38cf83bddc9`.
- `$6194`, 126: `31683affd3d3eb8f78fe4cf76def0970e3485109151d798aa6bc07fee579f163`.
- `$6fde`, 6: `fbc9c1ba21621c89768d83a85be9297e32cfae64590f91eb3e89ea2d60cb8d29`.

Controlled native tests provide two explicit pointer chains in their private
map, reject an odd root, verify each raw register and request field, and test
both device-return branches. They do not seed production graphics structures
or claim emulator evidence. A regression test also corrects the preceding
`$22a5c` reset to **MOVE.B**, preserving the neighboring byte at `$22a31`;
the earlier new re-entry implementation incorrectly cleared a word there.

### Deuteros re-entry CIA operation and resource caller return

The typed outer-input interface now accepts the reached `$217e4` operation
only with source `$bfe001`, bit 1, and a fresh sequence. Its byte is the raw
pre-operation sample; native BSET writes `sample | 2` and preserves every
other bit. `$217ec` then loads the owned word at `$21704` into D0's low word,
preserving D0's upper word. The local BSR at `$217f2` reaches `$21926` with
the exact return `$217f6`. The evidence-observation route does not synthesize
a physical sample. Separately, the interactive SDL route supplies an
explicit Eon host-input byte at this same boundary: held fire clears active-
low CIAA bit 6, while released fire sets it. Its `bit` field remains 1 because
that field identifies the original BSET destination, not the fire pin. This
host policy is not a recorded hardware sample or an original-execution claim.

The coordinator now executes the hash-gated native prefix `$217e4..$217f1`
with the bounded 68000 interpreter and stops at `$217f2` before BSR. The
supplied CIA byte is exposed only through a one-byte scratch MMIO range; the
owned `$21704` word is separately mapped read-only. Only after the interpreter
reaches that exact stop with the expected bit-set result does the coordinator
verify the `MOVE.W` condition-code result from the loaded word, including
preservation of X and the upper status-register bits. It then commits the
byte write and admits the `$21926` call route. The interactive host byte
comes from the SDL fire-held state; it does not emulate CIA hardware or claim
captured physical input or gameplay parity.

The existing bounded resource-0/1 transfer now recognizes `$217f6` as well
as the already supported `$21854` caller. On a successful transfer it follows
the original NOP and sound/flag reset into `$21816 -> $21276`. The same
private runtime transaction performs original-byte transfer and reset; the
owner clears loop-local preparation, scheduler and graphics-return receipts
while retaining the global sequence and media identity. A caller other than
these two does not gain this return path and still stops at `$21978`.
Selectors beyond the two proven resource formats remain rejected rather than
being replaced with resource zero.

Source: ADF `$6fe4`, 20 bytes (runtime `$217e4..$217f7`), SHA-256
`4136558f36e9cd0c89cd1828353a95ac05fa79d58e11bd30b8063b7d15e96c50`.
Controlled tests cover every raw input byte, preservation of D0's upper word,
both supported resource selections, rejection of selectors 2 and `$ffff`,
and the distinction between proven `$217f6` and unproven `$217f4` returns.
These component tests supplement the existing genuine-media transfer tests;
they are not a full hardware-driven restart capture or gameplay-parity claim.

### Deuteros bootstrap graphics memory-selection prefix

The caller-connected `$12a76 -> $13000` path now executes native prefixes
through `$1306c`. This admission requires that local call and its `$12a7a`
return, not a bare program entry at `$13000`; the loaded title has a different
image at that same address and is deliberately not admitted as this routine.

The `$1300c/-$228` return is stored at `$12fec`. Native code sets the default
buffer base `$12ff4` to `$ab00`, D0 to `$ab00` and D1 to 4 before the
`$13028/-$d8` query. Its following BNE has **no intervening TST instruction**:
the observation now carries an optional raw result status register, mandatory
at this site, and the native branch uses its Z bit. A missing status register
is rejected; a zero/nonzero D0 does not manufacture the condition code.

Z set continues to the second query `$13034/-$d8` with D1 equal to 2. The
following CMP.L/BLT is evaluated natively as a signed 32-bit comparison
against `$80000`. A sufficiently large nonnegative result selects `$8ab00`;
negative results and values below the threshold retain `$ab00`. Z clear on
the first query bypasses the second query without this replacement.

Both routes prepare A1 `$12e00` for `$13058/-$168`, using owned `$12fec` as
the library base. Its return prepares A0 `$12e12` for `$13068/-$cc`; that
return reaches the `$1306c` structure-building boundary. These typed returns
do not invent the libraries' writes to view or viewport structures. The next
native structure stores and graphics-generated pointer chains remain work.

Source gate: ADF `$3400`, 108 bytes (runtime `$13000..$1306b`), SHA-256
`ca2490219557649ff335d47ccc9d15fcbaa34da2ab9c723feb6bcea147970c0f`.
Controlled tests distinguish returned flags from D0, reject missing flags,
exercise six signed memory-size boundary values, follow both graphics returns,
and reject conflation with the loaded title entry. No capture or full graphics
initialization parity is claimed.

### Deuteros paired bootstrap view and viewport layouts

The `$1306c..$1330c` caller code now constructs both native layouts and follows
all eleven ordered graphics returns to the bootstrap's `$12a7a -> $1330e`
call. Each view (`$12e00`, `$12f00`) links its viewport at offset `$12`.
The viewport gets word 12 at `$1e`, width 320 at `$18`, height 200 at `$1a`,
mode `$4000` at `$20`, and its raster-info pointer at `$24`. The bitmap
arguments are depth 4, width 320 and height 200. After that library return,
the caller writes bitmap byte `$0f` at offset 4, links raster-info and
raster-port to the bitmap, and clears only the explicitly written raster-info
fields. This is not wholesale zero-initialization of unknown library state.

The shared palette structure `$12ec4` has count 20 and pointer `$12ecc`;
each layout clears exactly 20 words and links this structure into its viewport.
The first bitmap's four plane pointers use owned `$12ff4` plus 0, 8000, 16000
and 24000 bytes. The second uses fixed base `$14000`, also stored at `$12ff0`.
Pointers are checked for alignment and a bounded 32000-byte plane interval.
These stores describe buffers; they do not themselves fill or display pixels.

The caller pushes its View pointer twice before each viewport-build call.
The next merge's A1 is the popped View, not the immediately overwritten
viewport LEA. The first merge is followed by the `$131a6/-$de` load call;
the second merge at `$13306/-$d2` is followed by a local RTS and **no second
load call**. Native continuation metadata preserves these exact arguments and
returns without manufacturing a captured stack. It stops at `$1330e`'s local
call boundary, before the auxiliary loading routine executes.

Source gate: ADF `$346c`, 674 bytes (runtime `$1306c..$1330d`), SHA-256
`171b18ac0a6796d1edf2fd693113b706fcf809bccdc29db0aa99f14a5372a9b5`.
Controlled tests run the full return chain for all six prior memory-size cases,
verify both layouts, all eight plane pointers, 20 palette clears and the
View-versus-viewport arguments. Graphics-library-generated list pointers and
other unobserved library writes are still not invented from result D0; the
corresponding native service implementation remains separate work. This is
not a full display capture or a claim that the game is already playable.

### Deuteros bootstrap auxiliary-media request

The reached `$1330e` routine now continues through both ordered AmigaDOS
service returns and the exact auxiliary read request. Its first call reuses
the owned request pointer at `$12822`, writes length 1 at offset `$24`,
command `$8005` at `$1c`, and clears byte `$1e`. After `$13322/-$1c8`
returns, native code replaces the request with command `$8002`, length
`$1800`, destination `$1fe00`, disk offset `$b000`, and a cleared byte
`$1e`. The `$13354/-$1c8` return must report D0 zero and the request must
still contain every one of those values.

`$8005` is the extended trackdisk `ETD_CLEAR` command and `$8002` is
`ETD_READ`; the latter returns decoded sector bytes and is not an MFM/raw-read
or a device-side codec. The runtime reads the exact `$b000..$c7ff` span
directly from the admitted system ADF and stages it in the same private
transaction as the validated service return. It neither extracts nor modifies
the source medium. The source payload SHA-256 is
`fd522e929a0ff377db0bcf42ea5ba3204fd52091b1f58b00731c4399751fd0d1`.
The transaction is discarded if the return, request, source hash, bounds, or
session sequence differs. Tests also reject a nonzero read result and an
off-by-one requested length.

The transferred bytes are directly executable. `$1fe00` saves D0-D7/A0-A2,
calls `$1fe24`, restores those registers, and returns to `$1335e`. `$1fe24`
is a bounded backwards ByteKiller decruncher. Its header at payload `+$10c`
contains packed length `$1600`, output length `$8400`, and XOR seed
`$35b9f7dd`. It consumes all 1,408 big-endian packed longwords backwards from
payload `+$1718` to `+$118`, XORs each into D5, produces exactly
`$20000..$283ff`, and accepts only a final D5 of zero. Native translation has
explicit source, destination, literal-run, and back-reference bounds and is
locked to output SHA-256
`656ec2f7599a143b5bb6c9a935a9868fe1ebdfaa8d8d5a0e52b3a4391aa7d57d`.
The first 32 output bytes are the 16 RGB4 words
`000, aa8, 886, 664, 442, a60, 840, 620, 080, ee0, 004, 008, 02e, 0ce, eee,
c00`.

After the local return, `$1336a..$13394` deinterleaves exactly 4,000 groups
of four big-endian words from `$20020`: one word per plane per group. The four
destinations are owned `$12ff4` plus `$0000`, `$1f40`, `$3e80`, and `$5dc0`,
forming four 8,000-byte 320x200 bitplanes. The plane base is the owned value
selected by the preceding graphics path; it must be aligned and the complete
32,000-byte interval must be bounded. `$13396..$133ae` then
prepares A1 `$20000`, A0 `$12e12`, D0 16 and A6 from `$12fec` for
graphics.library `LoadRGB4` at vector `-$c0`. Its typed return follows the
original RTS to `$12a7e -> $12932`, reconnecting the existing bootstrap
dispatch. The remaining decompressed `$27d20..$283ff` bytes are retained but
not assigned a meaning because this caller does not consume them.

The runtime now exposes this state as an immutable Original-mode 320x200
frame, but only after the typed `$133aa` `LoadRGB4` return is accepted by the
owning session. Merely reaching the call boundary does not publish pixels.
The renderer reads all four dynamic planes selected by owned cell `$12ff4`
and the 16 RGB4 words at `$20000`; every source byte must be initialized.
Indexed pixels are SHA-256
`a55891e61536aa9d154720f08858b66ca7754b5b72d0bd94578df16ad5fd7e39`.
RGB4 nibbles expand exactly by multiplication with 17 and opaque alpha,
producing RGBA SHA-256
`9d3a40c805ada5111f9253ef1a06e5f6d0f6a523b8920485b22ea8864e852f65`.
The snapshot is generation- and memory-checksum-addressed, is cleared with
the release lifecycle, and is withheld while host revocation is pending.
SDL gives it precedence over the earlier cached opening frame; a later
admitted title surface still takes precedence. No filter, generated asset or
Modern replacement participates in this Original pixel path.

Caller source gate: ADF `$370e`, 160 bytes, SHA-256
`c2b321aa5d287fb5328c36556d9bfdd9b730bdb1e0e3afc54889d5cbe1f8cef2`.
Independent decoding with Ancient 2.3.0 identifies the same ByteKiller stream
and produces the same length and output hash. Component tests verify every
decoded byte and every destination plane word, reject changed source data and
an invalid plane base, and cross the typed palette return. This is still not a
full graphics-library side-effect implementation or gameplay-parity claim.

### Deuteros recurring main-stage frame publication

The caller-connected main loop now has an immutable Original-mode presentation
bridge for its recurring 320x200, four-plane buffers. The bridge does not run
68k code and is not an emulator: it decodes only the engine-owned memory that
the admitted native caller path has already produced. Each plane is exactly
8,000 bytes, rows are 40 bytes, bits are MSB-first, and plane zero supplies the
least-significant colour-index bit. All 32,000 bytes must be initialized at the
even, bounded plane base before a snapshot can be staged.

Palette ownership follows the original `LoadRGB4` call sites. The initial
main-loop palette is copied from the A1 pointer retained across the accepted
`$21310 -> $21314` and `$2132a -> $2132e` pair. Command palette changes are
committed only after the second `$2152a` return, and fade palette changes only
after the second `$22312` return from source `$12ecc`. Every colour must be a
12-bit RGB4 word; high-nibble data is rejected rather than masked. This keeps
the rendered colours tied to the same accepted native service boundary as the
game state.

An accepted palette change recolours both the pending indexed buffer and any
already published indexed buffer without rereading or changing its bitplanes.
The visible recolour receives a new presentation generation immediately; it
does not wait for another pixel-composition pass. The planar and indexed hashes
therefore remain stable while the RGBA hash records the new accepted palette.

Completing the caller's frame-buffer effects stages, but does not publish, a
snapshot. Publication occurs only after the accepted `$216ee/-$de` `LoadView`
return and a following `$216f2` observation with custom-register bit 5 set.
A clear-bit wait retains the pending snapshot. This distinction prevents SDL
from presenting a buffer that the recovered original control flow has not yet
made visible. Published snapshots carry a monotonically increasing generation,
the frame counter, plane base, engine-memory effect revision and SHA-256 values
for the planar, indexed and RGBA representations. The decoder performs one
bounded, contiguous 32,000-byte read directly from owned memory; it neither
materializes nor hashes unrelated runtime memory on the recurring frame path.
Reset and host revocation withhold the snapshot.

The genuine controlled route currently proves these planar hashes:

- all-zero frame: `0c92bddb4e96f3ea9ec9f0f64a668255a6c15527ac09f6f119cafde60c7c4a39`;
- ordinary `$90000` frame: `f80cb36153a70203f4d42d6abb286f0f83038f4b6f7ed83e489915b2f03e91f1`;
- masked `$80000` frame: `4fb915381f0db119da828286b42ed06dadf29486310df04cae2b249e40849f23`.

SDL gives the published recurring frame precedence over the bootstrap and
opening previews, while the separately admitted title surface remains the
higher-priority title artifact. Modern asset packs cannot replace this native
Original pixel source. The immutable snapshot is shared through the runtime,
host and launcher façades so the SDL loop does not copy its indexed and RGBA
planes every render tick. In Modern mode the existing renderer-only pixel
reconstruction and smooth-scaling controls may consume that snapshot; their
cache key includes the presentation generation and they never write back to
the snapshot or original media. Raw disassembly, dumps and trace material used
to derive the boundaries remain external analysis artifacts and are never
committed.

### 2026-10-05 Deuteros Amiga input-to-display capture

The reviewed v16 FS-UAE binary (SHA-256
`aa4c797fc2e580c887ab6be88a57abe93f6b442ac822870e4840c514898518b4`;
62,015,016 bytes) completed a 240-second visible, realtime, physical-input
capture using schema 26. The independent verifier accepts the receipt; runner
exit status 124 is the capture-window timeout. The source archives were Disk 1
`7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533`, Disk 2
`b98ee3c36141773485c5e03dd8bb4aa59784eaf08a1363fa6a2951a5eb5fdc0a`, and
Kickstart
`c9521c114900633c09317ca6ff979db7b9df34d3cb537de062f5d51811c42c04`.
Generated read-only ADF views and all receipts remain outside the repository
at `/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261005-vnc-codex06/`.

The 1,856-byte host-input receipt has SHA-256
`e2f9f4a770474245cb4b5df0bb63f08e3fccbe8a953baa2a53c8d4f8b3ad6497` and
contains 36 events. The raw-PC stream has SHA-256
`f126a55dd45c46de22267b80d232b5a5c48b8e382a13d051022d563af815acc3`, 195,115
bytes and 1,173 records; 917 records are chronology-linked to host input. The
single `$218cc` record links to input ordinal 17/frame 2035. Later `$1ed80`,
`$1eda6`, `$1edac`, and `$1ef74` records link to ordinal 26/frame 2040. The
separate title-display stream is 269,747 bytes / 2,049 records (2,048 writes
plus the arm record), SHA-256
`7fae52c646a76e6b57b34232c347f66aa66316e25c9346444f8e3d28922e1979`; all
records link to ordinal 26. The bounded v16 cap contract admits at most 128
records per site per phase and 256 combined, without changing the global
4,096-record ceiling or historical schema 24/v15 rules.

This trace proves recorder-observed chronology from delivered input to
`$218cc` and subsequent title-display register writes. It does not prove input
action semantics, complete bitplane/palette contents, an audio checkpoint, an
actionable game state, or pixel parity. The visible operator followed the
English and Disk 2 prompts; a more developed interface appeared later, but no
image artifact was retained and no guest action from that view was validated.
Keep the interface's game-state classification unresolved.

The same independently reverified schema-26 raw-PC stream records a later
selector pass at input ordinal 36/frame 11329: `$1fe7a` enters with D0
`$00330064`; its hash-identified local calls at `$1fe84->$1fea8` and
`$1fe92->$1fea8` return at `$1fe88` with D0 `$00310000` and `$1fe96` with D0
`$00300000`. Raw record sequences 1161–1173 contain 13 samples across two
selector entries and the ordered calls/returns. IR and memory opcodes agree
at each sample. The exact raw stream SHA-256 is
`f126a55dd45c46de22267b80d232b5a5c48b8e382a13d051022d563af815acc3`; its
capture receipt and physical-input provenance are described in
`DEUTEROS_AMIGA_TITLE_CAPTURE_STATUS.md`. The observations confirm this local
title-stage route ran after delivered input. They do not reveal the external
helper ABI, the `$1fbe6` dispatch data, an input meaning, or a handoff to the
separately loaded main stage.
The native title-stage API now accepts this exact two-return receipt as a
separate selector-passage checkpoint through the release/runtime facades. It
retains incoming and returned D0/SR verbatim and stops before `$1fbe6`; this
does not admit dispatch-cell values, assign a control meaning, or advance the
game session.

### 2026-10-05 Deuteros v17 selector-dispatch capture attempt

The reviewed v17 FS-UAE binary (SHA-256
`8d7255b20a6f9867a9329541cdf5e0a590d2d507f639da313dd8964c7f02fd5e`;
62,016,168 bytes) was launched visibly on trv2 with a 30-second focus settle
and a 300-second realtime physical-input window. The external directory is
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261005-vnc-codex08/`.
The capture produced raw-PC output but no host-input receipt. The runner exited
with `physical-input capture requires an observed non-empty host-input
receipt` before writing `run-status.txt`; consequently no capture receipt can
be admitted. This attempt provides no input-linked selector dispatch or
selector-cell observation. Repeat only with manual input delivered through
the visible VNC window and require complete receipt verification before using
any resulting state.

The follow-up codex09 attempt used the same pinned recorder with a 120-second
focus settle and 600-second capture window. It ran FS-UAE visibly through the
full window but again produced no host-input receipt; the runner rejected it
before writing `run-status.txt`. Its external output is
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261005-vnc-codex09/`.
The repeated no-input result adds no selector or gameplay observation.

### Static selector-cell writer route (not a runtime observation)

A separate hash-locked static audit of the same clean Disk 1 ADF maps these
title-stage spans with the verified relation `ADF offset = runtime address +
0x5b000`. The 30-byte range at ADF `+0x7a9ec` (runtime `$1f9ec..$1fa09`, SHA-256
`0ea13a7c94bffa8ceb24247f5f6f91b67ddd2abc927a5ee7f1593bec4469914f`) contains
the local writes `$1f98c=$ff` at `$1f9ec`, `$1f98c=$01` at `$1f9f6`, and
`CLR.B $1f98c` at `$1fa00`. Three 24–26-byte table helpers at ADF `+$7ab9a`,
`+$7abb2`, and `+$7abce` (runtime `$1fb9a`, `$1fbb2`, and `$1fbce`; respective
SHA-256 `173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb`,
`5384b8243b43ac18d3c7934bf9ba57872fb9cb507896f88b5f1a937921263860`, and
`2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9`) read a
runtime table base/entry and call the clear, `$ff`, and `$01` writers
respectively. The 32-byte caller at ADF `+$7adf0` (runtime `$1fdf0..$1fe0f`,
SHA-256 `7abcba12c4363f777c1a7c5d2611cb5212491fa2373b32c66a6552242c9f9ae3`)
tests the signed cell and routes negative, positive, and zero values to those
three helpers.

This proves a static writer and routing topology only. The signed table entry,
which helper is taken in a particular run, `$1f98e`, and any resulting title
action remain unknown. The existing v16 raw-PC stream proves execution reaches
`$1fbe6` after input, but contains no selector-cell observation; v17/codex08
and codex09 produced no admissible host-input receipt. Therefore this audit
does not unlock runtime dispatch or a gameplay claim. The source listing and
audit remain in the external analysis cache, not in the repository.

The hash-gated title parser now computes and checks the 68000 word-branch
targets from each signed extension word: `$1fbee + 2 + $00ac = $1fc9c`,
`$1fc28 + 2 + $00e0 = $1fd0a`, and `$1fca2 + 2 + $00d6 = $1fd7a`. Its focused
`deuteros-amiga-title-selector-branch-targets-real-media` CTest runs against
the exact English release and confirms the expected profile addresses; it
also confirms a changed byte in each displacement causes the parser to reject
the altered image. The test is parser integrity coverage, not an execution or
input observation.

The title-stage session now accepts an input-linked selector-passage checkpoint
followed by ordered raw reads of `$1f98c` at `$1fbe6` and, on nonnegative
routes, `$1f98e` at `$1fc22` or `$1fc9c`. It returns only the exact next local
PC (`$1fc24`, `$1fc2c`, `$1fd0a`, `$1fca6`, or `$1fd7a`) and the corresponding
branch-topology enum. A negative primary byte stops before any secondary read;
zero and positive routes require the secondary read at the correct instruction
and in increasing trace order. Native tests cover all five routes and reject a
missing or wrongly placed secondary read. Their fixture values exercise the
mechanics only; they are not recovered values or evidence that any route was
taken in a game run. The session stops before the negative `$3fbf8` service and
before any byte-combine loop, so this does not yet produce a title display or
advance playability. At the runtime facade, admitted read values enter owned
linear guest memory as an ordered observation batch; any already-known byte
that disagrees rejects the batch before the stage session commits. The returned
plan carries the next local PC for a later recovered executor. The runtime
capture still needs visible physical input and admitted selector-cell receipts.

### 2026-10-05 Deuteros v18 input-branch recorder

The reviewed trv2 v18 FS-UAE candidate is x86_64, 62,016,152 bytes, SHA-256
`44477a0f41025a6e3f68098eb093fb7a32aebf3b2d1577fb294337a617154a54`; it
reports version `3.2.35`. Its incremental source patch SHA-256 is
`7c1f253bc05e5aac81769d44905af01459769d771ccfdf37dd17bb092499439c`. Compared
with the exact v17 baseline, only `newcpu.o` changed among 175 `libuae.a`
members. An independent source review confirmed the change adds only bounded
raw-PC site `$21866` and updates its fixed allowlist counters/sentinel; no
guest state or input path changes. The existing FS-UAE hook reads pre-
instruction SR and the two current instruction bytes from mapped chip RAM.

Capture receipt schema 28 binds this binary and site set, checks that the
memory opcode at `$21866` is `0x6608`, and retains v17 selector-dispatch
chronology. The site follows `$2185e: BTST.B #6,$bfe001`; SR.Z=1 is consistent
with bit 6 clear and BNE not taken, while SR.Z=0 is consistent with bit 6 set
and BNE taken, assuming execution reached the branch through that predecessor.
This is still only a port-bit/branch observation, not proof of which device
asserted the bit or of a visible gameplay change. No emulator capture was run;
visible manual input and a linked state/frame observation remain necessary.
The parser additionally requires the `$2185e` bit-test row to be immediately
followed by `$21866`, with both rows linked to the same host-input ordinal and
frame. This rejects captures where another sampled instruction or a new input
event breaks that local execution association.
The binary, patch, and build outputs remain in the scoped external trv2 cache.

The later visible trv2 run at
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261005-vnc-codex-live-20261005T202450Z/`
did not produce an admitted receipt. The raw-PC file has 1,024 records and
SHA-256 `91a05a69ce723695da661f1c9c0c8eb5fd4b71e7e5bffa4ad5e23256ae3904b9`;
all records have `input_ordinal=0` and `input_frame=0`. They include the title
return `$1fe84` and end at the input poll branch `$21866`. There is no host-input
receipt or `run-status.json`. FS-UAE's console reports `glx: failed to create
dri3 screen` and `failed to load driver: virtio_gpu`. This run establishes
neither delivered input nor a game response. Preserve its raw data and
distinguish the graphics warning from the missing manual-input evidence on the
follow-up below.

A follow-up run used effective group `render` for the recorder process only;
no account-group or system configuration changed. FS-UAE ran for the full
capture interval and reported the same DRI3/`virtio_gpu` failure followed by
the software renderer `llvmpipe (LLVM 21.1.8, 256 bits)`. Its raw-PC file is
byte-identical to the preceding run (1,024 records, same SHA-256); there is
still no host-input receipt or `run-status.json`. This shows the fallback can
keep the emulator process running, but provides no new input-linked state or
game response. The exact external output is
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261005-vnc-rendergrp-20261005/`.

### 2026-10-05 Deuteros title disk-read return gate

The clean English Disk 1 archive SHA-256 is
`7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533`; its
ADF SHA-256 is
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`. For
this title-stage load, runtime address = ADF offset minus `$5b000`. The exact
66-byte read-loop span at ADF `+$7b8c0` (runtime `$208c0`) hashes to
`6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d`; the
100-byte Exec-vector helper at ADF `+$7b902` (runtime `$20902`) hashes to
`0e1972c887f8c8f010c37f16ca77926e92a839d36f0b7fc741e43832158262a3`.
The bounded profile identifies four `DoIO` requests through Exec vector
`-$1c8` at `$20934`, returning at `$20938`. It observes ExecBase from address
`$4`, the IORequest pointer loaded through controller cell `$206a0`, command
`$8002`, and disk offsets `$14000`, `$15600`, `$16c00`, and `$18200`. Its
`io_Data` buffer addresses are `$26cc0`, `$282c0`, `$298c0`, and `$2aec0`.
The requests are four `$1600`-byte chunks, totaling `$5800` bytes. Each typed vector return must
be followed by the exact `$2093e` read of `io_Error` at `IORequest+$1f` with
value zero before another request or the title-load selector is admitted. ExecBase
must match the predecessor observation across all four calls.

A newly observed request/status mismatch consumes its sequence and makes the
read gate terminal. In particular, a nonzero `io_Error` cannot be replayed at
the same or a later sequence with value zero to relabel the failed request as
successful; the pending request is discarded and the title-load selector
remains unavailable. Stale duplicate sequence numbers are rejected separately.

This gate establishes request order and successful service status only. It
does not synthesize DoIO, choose the active disk, assert bytes transferred,
or provide the read buffer's payload. Those bytes remain separate typed
observations. The selector's two copy routes start at the beginning of this
`io_Data` range or at `$26cc0+$2880`; both copy `$2880` bytes and remain within
the completed `$5800`-byte buffer. The session checks that containment before
admitting the copy loop. This is address provenance only and does not supply
the copied longwords. The focused direct-media CTest
`deuteros-amiga-title-selector-branch-targets-real-media` passed with this
profile. The gate does not supply selector-table values, an input meaning, a
canonical game-state change, or a complete frame.

The Eon-native compatibility path now has a separate, deliberately narrow
read-only trackdisk adapter for the same selected English Disk 1 ADF. Its
constructor admits only the DOS ADF whose full image SHA-256 is
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`.
It admits `OpenDevice` only at `$20732/-$1bc -> $20736`, with the recovered
`trackdisk.device` string at `$206ac`, IORequest `$205e4`, unit 0 and flags 0.
After that Eon-owned open, it serves only the four hash-profiled `$8002`
requests above, in order, and returns immutable spans directly from that ADF.
The hash-bound caller chain carries the opened IORequest `$205e4` through
controller cell `$206a0`; the adapter requires that same request address on
each of the four reads. Wrong media, unit, flags, request pointer, command,
offset, length, buffer, order, or any fifth read is rejected. The adapter does not
write the source image, does not alter the separate observation-only DoIO
gate, and stops at the first unprofiled request. This establishes only the media service needed
by the recovered title startup path; it is not evidence that the game is
playable or that later requests are supported.

### 2026-10-05 Deuteros Amiga selector capture recheck

The v18 physical-input capture at
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261005-vnc-f10-01/`
was accepted by the receipt verifier. Its source release SHA-256 remains
`f4dc8dd1c27c5d389837783becd9b95ab09b78baf40e94e39e2b7e590e470e04`; the
recorder SHA-256 is
`44477a0f41025a6e3f68098eb093fb7a32aebf3b2d1577fb294337a617154a54`. The
v28 receipt binds 30 host-input records, 1,241 raw-PC records (SHA-256
`4fe26db68f1066312cc770f6d171ca88d5450b7d514fb6fa6ef04d1882286978`), 31
selector-dispatch records at `$1fbe6` (SHA-256
`b53d287f78369de9851d66076616a1154cd3ead1ed486a1564e32fef2b12f831`), and
2,049 title-display register observations (SHA-256
`d73180e170a3e43d88c13e5f2a8c26a94e1bcbb731caab0e527cb71766e95010`). The
selector reads are linked to the final host-input ordinal, but the ordered
`$1fe84 → $1fea8 → $1fe88` / `$1fe92 → $1fea8 → $1fe96` passage required by
native dispatch admission is absent. The visible state remained at the
language selector; no Disk 2 prompt, main-stage transition, or complete display
artifact was captured. This adds selector-cell observations only and does not
admit a route or establish gameplay.

A separate verified v18 retry at
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261005-vnc-f10-02/`
used a fresh configuration (SHA-256
`39db0c48a7a384127bd0b071d7ccee035109c36a2c9ce7031e16f79509dc65e2`) and
produced 14 host-input records plus 1,792 raw-PC records (SHA-256
`5badc1341213c041545894665154e4d44f0ac53fa89118eb3767a5ec3f76316b`). The
bounded sample includes 768 input links and only the `$1fe84`/`$1fe96` helper
sites; it produced no selector-dispatch or title-display artifact. The visible
state remained at the title logo. This confirms delivered host events only,
not accepted game input or progression. Both captures, generated configs, and
raw observations remain in the external cache; original media remained on
read-only mounts.

### 2026-10-06 guided v18 Deuteros capture

Receipt v28 for
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261006-vnc-guided-01/`
passed the current Deuteros capture verifier. The write-protected media route
used the reviewed recorder SHA-256
`44477a0f41025a6e3f68098eb093fb7a32aebf3b2d1577fb294337a617154a54` and
configuration SHA-256
`9032b07f13230d1ac4fdb154e4cb5bf8b51d4c244f2661d4fc7c3af4bb3f85f9`. The
600-second realtime run produced 18 host-input records (SHA-256
`2826fa196da2cefaeda213f13be480306ab471f3cf84f19cbe0457c8febed45b`) and
1,024 raw-PC records (SHA-256
`457ab41ccc1dea35506723a87b6ab645b12b1ced37776907ac9505ca7d33aeb4`). All
eight raw-PC sites reached the 128-record cap; 768 records link to host input
through ordinal 8. Selector-dispatch and title-display artifacts are absent,
and the visible screen remained at the animated logo. This records no accepted
game action or progress beyond the title. Original media remained read-only
and all raw output stays external.

### 2026-10-06 Deuteros v19 late-input recorder review

The v19 observer source patch on trv2 has SHA-256
`f36706a6a4ce8e1c2ffa011392407c9418359052ccac3106a81ea02343eb8b9c`; the
x86_64 executable is 62,020,024 bytes with SHA-256
`7b46501fc3cf774938fc8ca4e02788586ba22ef440462ea7ecd00396311b73a2` and
reports FS-UAE 3.2.35. The retained `libuae.a` member lists match v17 and the
archive comparison identifies only `newcpu.o` as changed. The patch, build
log, and executable remain under
`/home/trv2/.cache/project-eon-tools/v19-late-window-20261006/`. Receipt
schema 29 adds bounded, separately hashed sidecars for late-input PC samples
and selector-cell reads, linked to distinct host-input ordinals from 9 onward.
The 69 focused runner/verifier tests pass. A later visible schema-29 run at
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261006-vnc-v19-codex01/`
passed receipt verification. Its receipt SHA-256 is
`b7043d86c36af48534b16214b65aa31b8208071c0c85624d7b43e0c7e3dcd99b`; the
bounded raw-PC file SHA-256 is
`daac727fc25e6e28271e1712df354f922f2cc13f2d7b35a489b8e85590106302` (1,364
records). The host-input receipt contains six records; 768 PC samples link to
input through ordinal 2. Late-input and selector-dispatch sidecars are absent.
The visible game remained at the animated title logo after one Space and one
Return. This is verified host-input delivery only, not guest acceptance or
game progress. The configuration SHA-256 is
`5820aba1e45784c22c9f3ac6d5be128d445102c3e1b842ff742c7bf463cc9f31`; all
original media remained read-only and all raw capture output remains external.

### Deuteros v19 language-confirm capture, 2026-10-06

The external run
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261006-vnc-v19-language-confirm01/`
passes schema-29 receipt verification. The host-input receipt SHA-256 is
`2bfc55ffa8b65f82d6bffa9d90321e9f7afb2f366d0e4a5a384507fb3fc5554e`; it has
30 events, including key `1` down/up at ordinals 29/30. Raw-PC SHA-256 is
`8cd605f68def7b531d12596e40f2d12cba71cf1655ebc67eeca2ebc9f116e735` (1,063
records), late-PC SHA-256 is
`d2e5debe02484d33221c9fea0fa3b651ab5fffd5f67a6eb991c10037e55e9f83` (24
records), and selector-dispatch SHA-256 is
`6b2973baa492336d0753695ba70269fcd01eae35a226321c6c5117f3e276e6b3` (two
records). After the visibly reached language selector, the key event is
followed by an ordinal-30 selector sample with D0 low byte `$20` and A0
`$1eed5`; selector cells `$1f98c` and `$1f98e` remain `$00`. A later
source-span check maps A0 to a zero-filled region, so the earlier static
disk-prompt label is withdrawn. The bounded
title-display sidecar contains 2,048 writes and hashes to
`1ffb81a951b004a3192f5227583225feb91245d42f3da64157dae6d99606b6ae`; the
visible VNC view later appeared black. A pointer into prompt text is not
evidence that those characters reached the display, and no visible prompt,
disk swap, language acceptance, or game state was established. Original media
was mounted read-only and remained unchanged. Keep the receipt and raw sidecars
external. The next trace must bound the selector helper returns and link the
prompt-producing code to admitted display writes before native execution is
extended.

### Deuteros zero-route disassembly follow-up, 2026-10-06

The hash-locked linear listing covers 256 bytes from Disk 1 ADF offset
`$7ac22` / runtime `$1fc22`; the range SHA-256 is
`9f1ecf6524f3e88e4124cde39fed5a01fb9008a44871ea7907aa78c029f0ecd3` and the
external listing SHA-256 is
`acb1b80bb9465fdbf89ee61c0561ec4cd64152b6ec3aedca73feba3c4048a580`. Raw
output is retained at
`/home/trv2/.cache/project-eon-tools/deuteros-branch-static-20261006-01/zero-route-1fc22-100.md`,
outside both Git and original media. The bytes confirm a test of `$1f98e`, a
zero-route loop that subtracts `$20` from D0's low byte and indexes eight
pattern bytes at `$1f99c`, then combines mask words from `$1f970/$1f96c` into
four-plane byte writes at the `$1f974` destination. The 2026-10-06 v19
ordinal-30 sample at `$1fbe6` observed both selector cells as zero, D0 low byte
`$20`, and A0 `$1eed5`. The statically predicted zero/zero route depends on
those cell values persisting until the later reads. The capture does not
observe `$1fc22`, the pattern or mask reads, destination bytes, or resulting
display output. The pointer and register values are not a visible prompt or an
input interpretation.

A bounded continuation listing extends the source inspection from `$1fc22`
through `$20021`: disk offset `$7ac22`, 1,024 bytes, range SHA-256
`1a1caa4fec8a489a6657359ec5a334f5a2861670b7086bdff11cc5b5f652c640`, and
listing SHA-256
`52719340721be897b5893ce8cde98c3c613402fb7ce8f8a6e58c1e3cc32d647b` (344
lines). A separate 136-byte listing covers `$1fb9a..$1fc21` (disk offset
`$7ab9a`, range SHA-256
`1f7823b30a6a351c5bedf4e0bce076421fbe9d1305290fdeb6fa8a784ec18140`, listing
SHA-256
`a5be6a8dfb23a64ef0b6fe1cf07247728de09b347db4f691d908b7f55c41bd58`, 59
lines). A further 802-byte span covers `$1f900..$1fc21` (disk offset
`$7a900`, range SHA-256
`dac5c1a46308dfdacf7c5bc82e281fb811397edae665ad273893a726b99a9f57`, listing
SHA-256
`f7fe05ff53e1ade8f9a3a9bfef279f41dc6121305991e6c6d951e82279b90b70`, 267
lines). These are linear candidate disassemblies; raw listings remain outside
the repository under
`~/.cache/project-eon-tools/deuteros-continuation-20261007/`.

The adjacent caller statically tests `$1f98c`: zero selects `$1fc22`, positive
selects `$1fc9c`, and negative values enter a separate path. For D0 `$20`, the
zero route selects glyph index zero; the helper's later compare would skip its
`$3fbf8` call if that invocation returns. This describes instruction flow,
not a captured return or device effect. The command interpreter reads its byte
stream through A4 at `$1fa0a`; it handles control bytes before dispatching
ordinary character values through `$1fbe6`.

The full linear candidate report for the hash-bound title-stage load is
external at
`/home/trv2/.cache/project-eon-tools/deuteros-main-stage-report-20261007/full-linear.md`
(SHA-256
`6c3390c40d8c5127fe5644845d6de2f50245b36c50c4de95abbd5e1f61f3bf9e`, 162,970
lines). It identifies a static pointer initializer at runtime `$403e6`
(Disk 1 offset `$9b3e6`, 14 bytes, SHA-256
`bfa54c61c237838c51db59c1c9599d9079f562ddcfec33953d9b56cdde7d951e`) that
stores `$1c482` in `$1f97c`. Static code at `$404c8` calls that initializer;
`$404f6` later calls `$1fb9a` with D0=`1`, whose dispatcher uses the table
pointer. The first 128 bytes at the table target `$1c482` map to Disk 1 offset
`$77482` under the first-read profile and hash to
`9b5d34ec75f135daf221d8b82f44772b2756b55ffc5c02b2498b147feb66a2c4`. A
bounded 64-entry offset/data report is external at
`~/.cache/project-eon-tools/deuteros-continuation-20261007/command-stream-table-1c482.txt`
(SHA-256
`e60a00ba782d13df6ef666c377df5ec9091c2e964a7f4d9762c95a9b2b588983`, 67
lines). These are static source and call relationships; no admitted capture
shows the initializer or this script dispatch executing.

The earlier static label for captured A0 `$1eed5` as disk-prompt text is
withdrawn. Under the hash-bound main-stage second-read profile, it maps to
Disk 1 offset `$79ed5`, where the exact 159-byte source span
`$79ed5..$79f73` is zero-filled (SHA-256
`d78a9acbd087470155708a7ad21aa0d1c26dc949c6fd688697de9f81e9698334`), followed
by byte `$20` at `$79f74`. The `$1fbe6` glyph helper preserves A0 but does not
dereference it. Separately, 128 bytes at Disk 1 offset `$78c82` contain the
hash-bound disk-request message data window (SHA-256
`9824c7005d0fc09576b307d91604a5154440e0340f07f2ed9c45f1c445699bb0`); under
the title-stage full-load map this data is at runtime `$31c82`, not `$1eed5`.
No caller or capture links that message to the black post-selector display.
The next useful trace must bind the A4 stream address and bytes at `$1fa0a` to
later glyph calls and visible display output.

### Deuteros v20 selector-target recorder pin, 2026-10-06

The external v20 FS-UAE patch is 3,357 bytes with SHA-256
`cc55f243c54421719ed5b954df47a855d8e5c146a59f315806c1c3cdecfd91de`; the
x86_64 binary is 62,020,224 bytes with SHA-256
`071f1c949409be9ff3faa128d0acc98fcde9136c0aa09ab6a6edb058e7fbc397` and
reports FS-UAE `3.2.35`. Both remain under
`/home/trv2/.cache/project-eon-tools/v20-selector-targets-20261006/`.
The v19 baseline observer header and CPU source hashes were
`675972bb134dba2d6a05641492aea8c72d7d5af86f228073b3026ccb80f9538a` and
`475b728a50db55653f9ebf3dab2a26a4a476d57443fbe56749e8ff9b06e4b30c`.
Comparing all 180 `libuae.a` members with the retained v19 archive found only
`newcpu.o` changed. The patch adds `$1fc22/$1fc9c` solely to the late-input
sidecar; the established raw-PC and selector-cell streams remain unchanged.
Receipt schema 30 binds this exact binary and permits only these two extra
late-input sites, increasing the sidecar cap from 2,496 to 2,688 while keeping
the per-site limit at 96. Schema 29 and earlier retain their previous site
grammars. No emulator capture was run. The new probes record reachability
only; they do not establish branch inputs, pattern/mask reads, destination
bytes, visible pixels, or gameplay.

### Deuteros v20 physical-input follow-up, 2026-10-06

A visible physical-input run used the pinned v20 binary above with read-only
Disk 1, Disk 2 and Kickstart mounts. After the language selector and Disk 2
prompt, the VNC display showed the main game interface. The schema-30 capture
receipt was verified on trv2. Its status summary reported three input-linked
selector samples at `$1fbe6` (input ordinals 22, 24 and 28), with both
`$1f98c` and `$1f98e` zero in each sample. The late-input PC sidecar summary
reported three hits at `$1fc22` and no hits at `$1fc9c`; the late selector
dispatch sidecar had three linked records. These observations establish
post-input reachability of the zero route only. They do not record its
subsequent pattern and mask reads, planar destination bytes, or resulting
display writes, and the visible main interface alone does not prove playable
game behavior. The external capture directory was removed after receipt
verification to free cache space, so its raw records and input receipt are no
longer available for reanalysis. Repeat this run before relying on any detail
beyond the summary above, and retain the complete external receipt and
sidecars for the next disassembly step. No original media was modified.

### Deuteros v20 preserved zero-route follow-up, 2026-10-06

A repeated visible physical-input run with the same pinned v20 recorder was
retained at
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261006-v20-selector-preserved01/`.
The schema-30 receipt verifies against FS-UAE SHA-256
`071f1c949409be9ff3faa128d0acc98fcde9136c0aa09ab6a6edb058e7fbc397`; its
read-only source archive hashes are recorded in the external `run-status.txt`.
The input receipt SHA-256 is
`19e5f2836321bb8f8a448f54699cb490686886154fc5adf29e59c8092e381608` (32
records). After visible English selection and the Disk 2 prompt, the VNC
display showed the main interface at “THE SUN”; a later click in the visible
playfield did not establish a game action. The late selector sidecar again
observed `$1fbe6` with `$1f98c=$00` and `$1f98e=$00` at input ordinals 18, 20
and 24. At the following `$1fc22` instruction, the late PC sidecar captured
D0/A0 as `$31/$20634`, `$20/$1eed5`, and `$20/$1303a`, respectively. No
`$1fc9c` execution was recorded. This confirms that `$1fc22` is reached after
the selector sample, but the changing register values and delay between
records do not prove that the selector cells remain unchanged at its test.
The sidecar does not capture the pattern, mask, destination-pointer or stride
operands, nor any of the 32 bitplane byte writes. Consequently this capture
still does not admit the zero-route planner to runtime.

Receipt-bound output hashes are: raw PC
`6c1fe69b15c48ac215c79966337d4b49f4dd81668fadfb997705ce751406e9ce` (1,307
records); title display
`0b9e3d4b650de37aa23dd2935ca083d1124c1ebcc3fabe4b4954c0ef5c291768` (2,049
records); late-input PC
`0b4654f0c5aa721b494e0cd76994763d166b4191f7414fea0163eef4a1c42432` (44
records); late selector dispatch
`1e5787adbc8a9fce2a1a66571e18d33428d26533e9d153fd5ca5dd747dae7` (3
records). The full raw sidecars and input chronology remain external; only
hashes, counts, addresses and evidence limits are recorded here.

### Deuteros v21 zero-route observer candidate, 2026-10-06

A separate FS-UAE v21 observer was built in trv2's external cache at
`/home/trv2/.cache/project-eon-tools/v21-zero-route-observer-20261006/`.
Its executable SHA-256 is
`2fc7f47425d0fa005bb59bf41eaeccf32d1cba284dee4f227e7e723b853e1b35`
(62,030,288 bytes). The source patch is retained externally with SHA-256
`18cfb4f12c076d3c2102c7cf53507541e12c4fa82fe83807e0554a8116615572`
(20,539 bytes). V20 was restored and its executable hash rechecked after the
build. The new observer is diagnostic-only: it samples the zero branch,
pattern and mask reads, intended destination writes and readbacks, and the
route return through a bounded external sidecar. No write is applied by the
observer.

The local schema-31 parser binds that sidecar to the pinned v21 executable,
host-input chronology, exact PC sequence and memory shapes. It requires all
147 rows of an invocation and caps sidecar size, rows and invocation count.
Focused parser and receipt-verifier tests passed. A visible physical-input run
was then captured at
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261006-v21-physical04/`.
Its receipt passed the normal Deuteros verifier without an
experimental-observer flag; that switch is not an admission gate for this
schema. The capture is still diagnostic for gameplay, not a state/action
admission. The
host-input receipt has 26 events, three late selector dispatch records, and
the complete 147-row sidecar has SHA-256
`1290bcb23017c86d4f115b281a4cb0a8315efb42c9757803a09635e3379891ff`
(54,723 bytes). The sample begins at `$1fc22`, includes the `$1fc28` branch
sample and `$1fc2c` entry, and returns through `$1fc9a`. The parser verifies
32 intended byte writes at `$1fc74` against their `$1fc76` readbacks and binds
all samples to host-input chronology. The sidecar demonstrates one complete
zero/zero planar invocation in this run; it does not establish accepted game
controls or a playable state. The VNC display showed the main interface
labelled “THE SUN”, which is a title/game screen checkpoint only. The run
ended at its 120-second capture limit (`exit_status=124`); the verified
receipt and all raw sidecars remain external.

The captured planar invocation also narrows what this route represents. At
entry D0 is `$31`; at the reviewed glyph-pointer load `$1fc42`, D0 is `$88`
and the observed glyph address is `$1f4f6`. This matches the hash-bound
interpreter calculation `glyph_base + (opcode - $20) * 8` for opcode `$31`.
It is evidence for drawing one glyph through the title command stream, not a
gameplay command or accepted player action. The later planar writes therefore
cannot be used as a proxy for a state-changing game action.

#### Recorder source/build review, 2026-10-07

The v21 patch was checked against the pinned FS-UAE v3.2.35 source commit
`4ae7ddaec50b567ed80d71ffbff067cb58e945a3`; `git apply --check` passed.
Review of the patch found bounded observer-side reads and writes to an
external record only; the observers do not modify guest memory. The v21
binary was rebuilt in the external trv2 review tree from that source and
patch. The rebuilt whole-file hash differs because the ELF build-id differs,
but all 26 loaded ELF sections compared byte-for-byte, including `.text`,
`.rodata`, writable data, relocations, and unwind sections. This supports the
pinned binary's source/build identity; it does not establish behavior outside
the reviewed hooks.

The physical04 receipt also passes the normal Deuteros receipt verifier
without `--allow-experimental-observer`; that switch is not an admission gate
for this Deuteros schema. The historical wording above that says the flag is
required and the work-queue wording that calls the recorder experimental are
incorrect. The recorder is now source/build reviewed and hash-pinned. The
capture remains diagnostic for gameplay: it shows a complete zero/zero planar
invocation and the “THE SUN” interface, but no accepted game control or
state-changing action. No runtime recovery admission or playability claim
follows from this review.

Reinspection of the already verified sidecars refines that boundary. Host
input ordinal 26/frame 5031 has a linked raw-PC passage through selector
entry `$1fe7a`, calls `$1fe84->$1fea8` and `$1fe92->$1fea8`, and returns at
`$1fe88` with D0 `$00310000` and `$1fe96` with D0 `$00300000`. The raw trace
then reaches `$1fbe6`, samples selector cells `$1f98c=$00` and `$1f98e=$00`,
and reaches `$1fc22`. The ordered caller PCs/opcodes and both selector cell
bytes are receipt-verified. This meets the existing captured-selector-passage
checkpoint; it does not assign meaning to host action 157 or prove a visible
state change. The display sidecar contains 2,049 records and ends at input
ordinal 20, so it cannot resolve the later selector's display effects. The
v22 follow-up below adds a separately bounded display-register sidecar after
that ordinal; a visible capture is still required to learn whether later input
produces such writes.

### Deuteros v22 late-input display observer build, 2026-10-07

The incremental FS-UAE v22 patch is retained outside Git at
`/home/trv2/.cache/project-eon-tools/v22-late-display.patch` (SHA-256
`60ecb8dbac4bb347f996e3ca24492775761ed4be02d91b121eaace439c49e180`). The
patch modifies only the reviewed observer header in the external v21 FS-UAE
v3.2.35 source/build tree. It adds a second observer-only output for writes to
the existing finite display-register allowlist after host-input ordinal 20;
the old title-display sidecar and its limits remain unchanged. The new output
has its own exclusive no-follow 0600 file, a 512 KiB cap, 2,048-record cap,
and a 64-record-per-register cap. It records host-input ordinal/frame for
chronology, without asserting causality or a displayed frame.

The built x86_64 executable is
`/home/trv2/.cache/project-eon-tools/v22-late-display/source-tree/fs-uae`
(62,031,592 bytes, SHA-256
`eb0995c70f7f355f674d448b08c0f3e647430562ffde7d179e5aeb12e5abca71`). The
loaded-section change report against pinned v21 is external at
`/home/trv2/.cache/project-eon-tools/v22-late-display/loaded-section-diff.txt`
(SHA-256
`b3a5ff35303c0153c7dfc97fb7a4809546b989277deeced73af401e4823bbda0`).
Schema 32 recognizes only this pinned binary and independently validates the
sidecar grammar, chronology, bounds, and hashes. Parser/verifier tests cover
valid later-input rows, wrong ordinals/frames, exact recorder identity, and a
complete synthetic schema-32 receipt. The full Python suite passes 472 tests
(6 skipped); the original physical04 schema-31 receipt still verifies using
the normal verifier. This is capture instrumentation progress, not new game
behavior evidence. No original media was accessed for the build. A later
visible v22 diagnostic is recorded next.

### Deuteros v22 visible no-input diagnostic, 2026-10-07

The current pinned-hash locator found the exact v22 binary after the older
trv2 project copy was found to lack the v22 registry entry. The first visible
no-input launch on display `:6` failed at GLX initialization. A second fresh
run with `LIBGL_ALWAYS_SOFTWARE=1` passed the read-only archive preflight,
loaded the pinned Kickstart and both recognised disk images, and produced a
schema-32 receipt verified by the current repository verifier. Its external
directory is
`/home/trv2/.cache/project-eon-tools/deuteros-amiga-capture-20261007-v22-software-render01/`.
The bounded raw-PC sidecar contains 1,024 records at eight sites, all before
host input; the later-input display and zero-route sidecars are empty, as
expected for a no-input run. The observer ran for its full 30-second window
and ended with the runner's timeout status. It confirms the recorder and media
preflight path but does not reach a state-changing game action or establish a
visible title. The corrected launch environment is useful for a subsequent
operator-driven capture; it does not waive the visible manual-input rule.

### Deuteros v23 main-stage latch observer, 2026-10-07

FS-UAE v23 is an observer-only successor to the pinned v22 build. Its patch
SHA-256 is `47c5dddc5d22761824b8a14d53947686d615be874746a2fefd6410617793e50d`;
the binary is 62,039,312 bytes with SHA-256
`e4e46e84cd75eceffb28d26882fef0062582c251b0ef26baa0fccf6aff2e8dd1`. The
observer is limited to the recovered main-stage instruction at `$21868`
(`13fc 0001 00021720`) within span `$21822..$21897`. It records an exact
pre/post RAM change of `$21720` from 0 to 1 and links it to the same
host-input ordinal/frame. It performs no guest write and has a 64-record,
16-KiB cap. Receipt schema 33 binds the binary and validates the fixed fields,
monotonic chronology, and exact input frame. Such a row would show that the
original instruction changed this latch during a host-input event; it would
not identify the input meaning or establish a rendered frame. The visible
operator-driven attempt on display `:6` at
`/home/trv2/.cache/project-eon-tools/deuteros-latch-evidence-20261007/capture-operator03/`
ended without a host-input receipt and was rejected; it has no valid run
receipt. No new gameplay behavior is admitted.

### Millennium DOS experimental first-INT-6 context, 2026-10-07

The English source archive was mounted read-only and revalidated as SHA-256
`e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123`
(328,383 bytes). An experimental DOSBox-X build from the pinned upstream
revision is SHA-256
`62e975184608cd51d00e896b65f54a009d01d3473c2472214024142ff17fca7d`
(132,984,816 bytes). Its bounded first-INT-6 observer and run helper remain
under the trv2 cache; they are not recovery-admissible recorder artifacts.

The visible 15-second no-input diagnostic wrote one mode-0600 sidecar at
`/home/trv2/.cache/project-eon-tools/millennium-dos-int6-diagnostic-20261007/capture-03/first-int6.raw`
(273 bytes, SHA-256
`98923a6c82a1ba2094b08ecb5d83bd00ee719874f284f366670f9a50399592f6`). The
bounded record identifies the DOSBox-X default callback at runtime
`f000:ca64` and a saved guest return context at `0e70:1900`; it also contains
a 16-byte code sample whose body is not retained in Git. Under the existing
flat COM-style candidate mapping, this context is compatible with the
zero-filled `2200AD.EXE` span at file offset `$1800` and does not match the
`TITLES.EXE` bytes there. This is only candidate compatibility: the sidecar
does not establish which executable DOS loaded at segment `$0e70`, whether
`$1900` is an instruction boundary, or why execution reached INT 6. No
runtime behavior may be inferred from it.

The console remained bounded at 796 bytes, the runner exited successfully,
and the read-only archive mount was removed. The experimental capture has no
complete `driver-load-return.raw`; the standard receipt verifier rejects it,
as intended. The result is diagnostics-only and cannot be admitted as a
recovered game trace. During shutdown, a hidden DOSBox-X quit-warning helper
inherited the recorder pipe; it had to be terminated as a host helper after
the emulator had already exited. Future runs must set `quit warning=false`
in their experiment-only configuration or otherwise avoid a stranded
helper. The original archive was not modified, and this observation does not
establish gameplay or playability.

### Millennium DOS experimental LOADNGO identity, 2026-10-07

The observer was rebuilt with a separate, bounded `LOADNGO` sidecar and run
against the same read-only archive in a fresh 15-second, no-input diagnostic.
The experimental DOSBox-X binary is SHA-256
`309f3bbfba36f9a5947eeb6c82b137f8250b9741308eb38a63b76d07e6cb16ab`
(133,013,752 bytes); its source, helper and outputs remain under the trv2
external cache. This binary is explicitly experimental and the receipt is
not recovery-admissible.

The mode-0600 `loadngo.raw` sidecar is 546 bytes with SHA-256
`b082f8174ed225515e024770a58bed37587e521d0e37562c54ce2096f13f170e`. It
records complete COM reads and planned entries for two fixed-label members:
`MILL.COM` (1,445 bytes, `0812:0100`, SHA-256
`4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e`) and
`TITLES.EXE` (7,022 bytes, `0a8d:0100`, SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`). Both
match their separately hash-identified direct-media members in
`~/.projecteon/millennium-return-to-earth-2-2/`. Paths and image bytes are
not retained in the sidecar or repository.

The existing observer also recorded 12 ordered `MILL.COM` post-INT-21 return
sites, two visits at each of `$02d4`, `$02ed`, `$02fc`, `$030b`, `$0315`, and
`$031b`; only the `$0315` read-buffer digest is present. Those records use
`CS=0812`, matching the observed `MILL.COM` entry segment. The first INT-6
sidecar remains unchanged: callback `f000:ca64`, saved context `0e70:1900`.
This binds the driver returns and the first two `LOADNGO` identities, but it
does not identify the executable active at `0e70:1900`, establish that
`$1900` is an instruction boundary, or explain the INT 6. The experiment-only
configuration now disables DOSBox-X's quit warning, and the runner stopped
the emulator after the observation window; the read-only archive mount was
removed. The receipt passes the integrity verifier only with
`--allow-experimental-observer`; this does not admit it for recovery. Next,
bind the `0e70` fetch to a hash-identified loaded image and retain bounded
effective-address and pre/post-write evidence. No guest input, gameplay, or
playable state was observed.

### Millennium DOS zero-context disassembly cross-check

The capture's flat COM-style candidate origin maps `CS:IP=$0e70:$18e4..$1900`
to file offsets `+$17e4..+$1800`. Direct reads were revalidated against the
full `TITLES.EXE` identity (7,022 bytes, SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`) and
`2200AD.EXE` identity (54,391 bytes, SHA-256
`427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`).
Across file offsets `+$17e4..+$1802`, the 30-byte `TITLES.EXE` span is
nonzero (SHA-256
`fdd42cec5c9f4e3c90d2ac6eea81431102d76a6f83852087c72de6deaba76166`),
while the corresponding `2200AD.EXE` span is zero (SHA-256
`0679246d6c4216de0daa08e5523fb2674db2b6599c3b72ff946b488a15290b62`).
The larger source-file zero run is exactly offsets `$124b..$26c3` inclusive
(5,241 bytes; SHA-256
`06a417324a33ae72f06a622bf739ce4e17894b9401b2b9bd97a133d518fca8f5`);
the following bytes at `$26c4` are `cc 12 84 13`. This establishes a bounded
zero-filled source span, not a runtime memory allocation or segment mapping.
Linear candidate disassembly of `TITLES.EXE` places runtime IP `$18e4` on the
second byte of an instruction beginning at `$18e3`, and IP `$1900` on the last
displacement byte of an instruction beginning at `$18fd`. The listing is not
code/data classified, so these are not established instruction boundaries.
The callback's 16-bit saved IP was subsequently shown to be insufficient for
mapping the actual fetch. Captures 07–10 below show that the core's effective
fetch address is not the flat COM candidate address used in this cross-check.
Therefore the apparent compatibility with the zero-filled `2200AD.EXE` span
is retracted; these bytes do not identify the image loaded in segment
`$0e70`. The complete linear report is retained externally at
`~/.cache/project-eon-tools/titles-exe-context-20261007/titles-exe-linear.md`
(SHA-256
`9142f2fe20bf8be4a60370610beb26368235f8b2f1f8f6cd0f2327b584123839`). The
matching 30-byte `2200AD.EXE` candidate span also appears as 15 `00 00`
instructions in the external linear listing; each decodes syntactically as
`ADD byte ptr [BX+SI],AL`. This is a valid 8086 instruction encoding, not a
NOP. If the candidate image mapping and real-mode decode were correct, the
sequence could mutate guest memory and arithmetic flags, but the current PC
sidecar contains no per-step registers, effective addresses, or write
readbacks, and code/data classification is unproven. Do not model those
effects from the zero bytes alone. The next boundary requires a reviewed,
read-only observation that binds the actual DOS-loaded image and entry segment
to this context and records the relevant instruction state and memory effects.

### Millennium DOS experimental INT 93h null-vector route, 2026-10-07

Captures 07–13 used experimental, diagnostic-only DOSBox-X builds against the
same read-only, hash-verified English archive. The pinned recorder-admission
rules do not admit these binaries or runs as recovered evidence. No guest input
was supplied and no gameplay state was observed. Raw files remain under
`/home/trv2/.cache/project-eon-tools/millennium-dos-int6-diagnostic-20261007/`;
only bounded metadata and digests are retained here.

Capture 08's 292-byte `invalid-opcode.raw` (SHA-256
`14b40e30e81a261aaa857b934d298e7b295f1a6b772d1208a008138f502f4ea1`)
measured the core's effective fetch rather than reconstructing an address from
the exception stack. It reported real mode, `CS=0e70`, `EIP=000a1900`,
segment base `$e700`, fetch address `$b0000`, and bytes `ff ff`. Thus the
earlier `0e70:1900` to `2200AD.EXE` mapping used the truncated 16-bit saved IP
and was invalid. Capture 09's bounded 96-record execution-history sidecar is
17,664 bytes (SHA-256
`4338d40c77c7965ff90be672a32d5d9ea6591754230af5153c1dcaece494a285`). It
shows zero bytes fetched through `CS=0e70:EIP=$a18fe`, then `ff ff` from
linear `$b0000` at `EIP=$a1900` before the INT-6 callback. This identifies the
last fetch location, not the code image or gameplay intent.

Capture 10 first recorded the transition from `CS=0e70:EIP=$fffe` at linear
`$1e6fe` to `EIP=$10000` with segment base `$e700`. Capture 11's 112-byte
`retf.raw` (SHA-256
`0ee0f07da4ff416101207f8305f813461027e1b3bd5d651746f71c32824bfbb9`)
identifies the preceding control transfer as `RETF $f000` at
`0000:0001`, with `SS:SP=0a8d:d9d2` and popped target `0e70:fffe`. Its
158-byte `high-eip.raw` (SHA-256
`7eec2d4a9355358828df2da915381c86cf59c2c52e7f971029192f2cd8603a29`)
records `CS` limit `$ffff`, real mode, and `code_big=0` as EIP reaches
`$10000`. Capture 12 repeated the same transition with DOSBox-X's `segment
limits=true`; it did not change the observed route. The experimental normal
core therefore fetches beyond the observed 64-KiB CS limit in this profile,
eventually into linear `$b0000`. This is an emulator observation, not a
Project Eon runtime result.

Capture 13's 17,376-byte `retf-history.raw` has SHA-256
`2f57aa0d02bb2b2ed07294173dc058f191c6ab52859b34f885786f96281d16fc`. Its
final records establish the route: the hash-identified `TITLES.EXE` executes
its original `INT 93h` at runtime `0a8d:0134` (member offset `$34`); the
recorded IVT target is `0000:0000`; execution then enters `0000:0000` and
`0000:0001`. The observed bytes there are `60 ca 00 f0`, followed by
`0e 00 70 00`. In this DOSBox-X run, those first four bytes match the installed
INT-0 callback pointer `f000:ca60` interpreted as instructions: `PUSHA`, then
`RETF $f000`. The PUSHA stack places the caller's `DI=$fffe` and `SI=$0e70`
at the top; RETF consequently transfers to `0e70:fffe`. The caller's SI/DI
values were already present before INT 93h and were saved by its local
register-preserving wrapper. This makes the immediate blocker concrete: the
current run has no INT-93 target, so it falls through the zero IVT entry into
DOSBox-X's low-memory callback bytes and resumes at this unverified register
target. It does not establish the original handler, whether the missing vector
is intentional, or any game behavior.

The two statically reviewed DOS Set-Vector sites at `TITLES.EXE+0x115c` and
`2200AD.EXE+0x416e` are later candidate sites; the V21 no-input run recorded
neither before its stop. A fresh hash-gated linear disassembly of the full
English DOS set also identifies an `INT 93h` wrapper in `2200GX.EXE+0x51`
(member SHA-256
`093f8416de6d23837d2faf82360ef79777c2c2bf146619aafad87626c61ab6fb`), in
addition to `TITLES.EXE+0x34` and `2200AD.EXE+0x36`. It still does not prove
which GX caller reaches that wrapper or how its return is used.

The same linear listing contains a plausible text-handler loader fragment in
`TITLES.EXE`: it selects `VGATXT.BIN`, `EG3TXT.BIN`, or `EG6TXT.BIN`, reads a
file through the far pointer at `CS:$011c`, and contains an
`AX=$2593` Set-Vector candidate at member offset `$115c`. It is not an
established startup route. In particular, the independent worklist from
entry `$1b80` does not reach the `$125c` Set-Vector instruction; the candidate
graph also does not establish that this loader fragment is reached. Whether
the mode byte obtained by the entry's `INT 91h` wrapper feeds this fragment
remains unknown. The direct-media `VGATXT.BIN` is
1,024 bytes with SHA-256
`c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318`; its
entry decodes as a register-saving dispatch prefix and has an `IRET` at file
offset `$1e`. `EG6TXT.BIN` is 2,040 bytes with SHA-256
`063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20`; it has
the same 31-byte dispatcher (`$0000..$001e`, SHA-256
`26ddd2baacb81d3f61d5c4950c5df444aa1edd4a0d93b02cbf8c82de111c8dad`). Both
dispatchers index a ten-word table at `$0027` using AH without checking the
index, then RET into a shared cleanup ending in IRET. The words are absolute
near offsets in the active handler CS. The exact `$0027..$003a` tables are
20 bytes (VGATXT SHA-256
`0d9fc888e3d7e5f611d8857106a201448de0f95645ebb90607119a84246a9525`, EG6TXT
SHA-256 `31d7a1e5fba25a172ce88ad032a2c7860f9220d5c2adcdfae0302ef73da5e102`);
VGATXT entries AH0..9 are
`0026,0330,038f,0040,03e9,03ee,0026,0046,03f3,004f`; EG6TXT entries are
`0026,068c,0724,0040,07c3,07d7,0026,0046,07eb,004f`. AH0 and AH6 target the
RET at `$0026`. The dispatcher sets DS=CS before dispatch. AH3 stores DX at
`CS:$20`; AH4/AH5 store AL at `CS:$24/$25`, and EG6 additionally computes
`$0608 + 8*AL` into the word at `CS:$688/$68a`. AH7 saves the current cursor
word from `CS:$20` to `CS:$22`; AH8 adds the mode stride `$0a00` (VGA) or
`$0280` (EG6) to `CS:$22`, then stores the result at both `CS:$22` and
`CS:$20`; AH9 restores `CS:$20` from `CS:$22`. The handler identities, common
dispatcher, exact ten-entry table, the shared RET at `$0026` for AH0/AH6, and
AH3/4/5/7/8/9 spans support these bounded instruction effects. They do not prove loader reachability,
installation, selected mode, or runtime effect. AH1/AH2 contain video-memory
and EGA-port writes whose visible results depend on device state; do not model
them as rendered game output without a recorder-backed route and device
contract. Common AH3/AH7/AH9 span hashes are respectively
`298c53f64503a40ab15f68f7ee7cad72b912a394998cbaca08026ae21b9c59e6`,
`a0720b1221739c19c79ebbbf59b6d400aa04f468b834d5436e746d955c3ff1ae`, and
`9f87f593869ed8152ad1e34ebd38a3a57068ada368a92c0cb6052402f751d7c9`. The
VGATXT AH4/AH5/AH8 spans hash to
`fff2bdc122ec8ad7a50cdf881578dabc4cfdab87c6c18984c2cf2186b2ab5b41`,
`ae698ba77c3bdb5bab4fa9c58b791e7f6e81beb3c4ae3a7f607fa46f5fca09dc`, and
`2851f4a262a8ee38ccb5e331f25a795fc0a172ce0a7d9fb7a5730523f4c427f3`; the
EG6TXT counterparts hash to
`d1a1dda1d5d411531bdc4c8db6a35442df18d24c1c8e1cfaba2f9a510d6b7ece`,
`25cbca908c1c04b3db133079a6d26588493b78211efaf7b7cdc3985d4f3ec3f3`, and
`002151afa70150d562f250674b15cf43432ada43f4487ec9e4f2379b26465a9c`.
`EG3TXT.BIN` is absent from the admitted 31-file direct-media set.

`MillenniumDosTextDriverProfile` and `MillenniumDosInt93TextSession` now
represent this static profile separately from the INT-91 EGA640/MCGA drivers.
The profile admits only the two full-member hashes above. The standalone
session requires an explicit loaded-member identity and observed INT-93 vector
matching that handler, then accepts exact table-selected AH0/3/4/5/6/7/8/9
entries; AH0/AH6 produce no writes and the others return ordered bounded
memory-write intents. Its real-media test
reads the existing installed leaves in place. This is a deterministic typed
model of candidate handler instructions, not evidence that TITLES or 2200AD
loads the member, installs the vector, invokes these calls, or produces a
visible frame; it is not connected to game execution. AH1/AH2 and the unknown
start-up route remain outside the session.

An exact direct-media byte scan still finds no immediate
`INT 21h/AH=25h/AL=93h` sequence in `MILL.COM`, `MCGA.BIN`, or `EGA640.BIN`;
the title/game installer candidates and the separate text-handler files
account for the current leads. The capture's zero IVT target proves that no
INT-93 target was installed at that particular observed call, but not whether
the title's candidate loader/setter had run or why it had not. Do not
synthesize INT 93h or model the zero-vector trampoline as game logic. Next
bind the INT 91h mode result, selected text file, successful bounded read,
Set-Vector result, and first subsequent INT 93h in one reviewed path before
changing runtime behavior.

The next allocation boundary is now more specifically mapped from the exact
English `TITLES.EXE` (7,022 bytes, SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`). Under
the existing static scenario, `$1b2d` is DOS `INT 21h/AH=$48` with BX=`$fa00`.
If that allocation returns successfully, the candidate continuation at
`$1b2f` stores BX in CS:`$1aa2`, moves returned AX to ES, and frees that block
at `$1b38`; it then requests `$1000` paragraphs at `$1b3f`. After successful
allocation, it stores AX through CS:`$010e`, obtains a file size for the
CS-relative NUL-terminated `title.lib` name at runtime `$0e4e` (file offset
`$0d4e`, 10 bytes, SHA-256
`62bfc3e4275f23097edf305a3e1144d3eac79b4a4c75cc35cfbb3eb0b9255aed`) using
the helper `$1af6..$1b1e`, and requests that many paragraphs at `$1b64`. The
helper's exact 41-byte source at file offset
`$19f6` hashes to
`4fd3a9694c9ea36d7baf33607ed0b70ac764bb1f27bb6b686c3401bce5ef6b3d`; it
performs open (`AH=$3d`), seek-to-end (`AX=$4202`), close (`AH=$3e`), then
rounded paragraph calculation, leaving error paths visible at its carry
branches. Successful allocation results are stored at CS:`$0112`, then a
one-paragraph request is made at `$1b74` and stored at DS:`$1a9e`. The caller
returns DX=0 on the success path or DX=1 at `$1b7c` on a checked failure.
The containing 88-byte source span at file offset `$1a28` hashes to
`b014a155ccc31c33a5f74e530634a09abfb00f5ec2de3686307dbf4d50ffc406`.
These are static candidate instructions and conditional outcomes; they do not
establish that `$1b2d` ran, any DOS result, the actual `title.lib` file result,
the allocation state, or a loaded driver. A useful next observation must retain
the ordered DOS returns and carry outcomes through this complete allocator
caller before interpreting writes or advancing the runtime.

An independent bounded worklist scan from the hash-identified title entry
`$1b80` decoded 1,346 candidate instructions but reported the `$125c`
Set-Vector target as `unreached-in-overapprox`. The scan follows both
conditional outcomes, near-call entries and return assumptions, and possible
interrupt returns; it stops at computed/far transfers and does not classify
code versus data. This negative result also prevents treating the linear
loader fragment as reached from the declared title entry; indirect or mutable
dispatch remains unresolved. Its complete raw report is external at
`~/.cache/project-eon-tools/millennium-int93-static-20261007/title-int93-reachability.md`
(82,175 bytes, SHA-256
`1ac734cafebbf5105eac923e0a9d8297dc0c6246673e22cf07cad70fd35f1d1c`).

The complete linear candidate report for all four verified DOS modules is
retained outside Git at
`~/.cache/project-eon-tools/millennium-int93-static-20261007/millennium-dos-en.md`
(52,240 lines, 1,683,090 bytes). It is raw/generated disassembly and must
remain outside the repository.

Capture 10 used DOSBox-X SHA-256
`e7ddae0eb84c7568ee9e26300a5ecf97331518a4db2e9f25490419823b36c1fd`
(133,062,864 bytes); capture 11 used
`cfc9b50a6a7db186f67f43797a781d586bfa12178b97d6154097e9e54f9ddac4`
(133,069,872 bytes); capture 13 used
`648af9a3da54be6c8546d8ceec5a46a5690c6b2bd7aa657873ddc101565213e0`
(133,101,000 bytes). Its 96-record `exec-history.raw` matches capture 09's
17,664-byte digest above; its `retf.raw` and `high-eip.raw` match capture 11's
digests above. These 30-second no-input runs ended by host process-control
timeout. They are not recorder receipts eligible for recovery, and the
original archive and installed media were not changed.

### English DOS main-entry reachability candidate, 2026-10-06

`tools/analyze_dos_reachability.py` now builds a bounded 16-bit worklist graph
from the direct, hash-verified English `2200AD.EXE` COM entry (`$0100`) and
separately from the already byte-established main entry (`$d2b0`). Both runs
revalidated direct-media set
`d938cd6a611a83897a745b257a371613b73a7dddffb2d336ec2167a192803783` and
member SHA-256
`427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`. The
`$0100` graph contains 4,507 decoded instruction starts and directly reaches
`$d2b0` by the initial jump.

The over-approximation has potential paths to all six addresses `$5d2e`,
`$5d7c`, `$6aa2`, `$6b0c`, `$ad06`, and `$ad15`. None has a path in the
direct-control-only graph, which excludes assumed returns. Each shortest
over-approximate route uses two assumed returns from the image's private
`INT $91` sites and 24–34 assumed returns from direct near calls. The report
labels each assumption and the control-transfer path. These are not proven
returns, dispatches, or reachable caller sites. The decoder does not classify
code versus data, takes both conditional outcomes without flag analysis, does
not match return addresses to a call stack, and stops at indirect jumps;
computed/table transfers and actual private-interrupt results remain unknown.

Reports are retained outside Git at
`~/.cache/project-eon-tools/dos-entry-reachability-20261007/from-com-entry-v3.tsv`
(SHA-256 `5b91180a78a071dc97ced009626bcb7127a791780f117595b287b9aaf231a60a`)
and `~/.cache/project-eon-tools/dos-entry-reachability-20261007/from-d2b0-v3.tsv`
(SHA-256 `5ba459189a172c6154004ab7f9a5dbdba1ce7a9bb779f4849dd0733da9293e9a`);
both have mode `0600`. Seven focused tests cover conditional successors,
near/far call handling, interrupt return labels, direct/indirect/far jump
boundaries, and invalid bounds. The result narrows the next evidence need to
observing the DOS-loaded image's private interrupt/call return path; it does
not authorize native execution of these candidates.

The shared CMake/Ninja build was refreshed in the external cache using
`TMPDIR` beneath that cache; CTest passed 22/22. The Python preservation suite
passed 470 tests (6 skipped), repository artifact policy passed, Gitleaks
reported no leaks, and `git diff --check` passed. These validate the current
tools and runtime scaffold, not game playability.

### Millennium DOS experimental origin observation, 2026-10-06

The trv2-only DOSBox-X origin experiment used the recognised English archive
SHA-256 `e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123`
(328,383 bytes), the experimental-only recorder SHA-256
`d2efd24ddcf0bf458847179987314f1f5b572868a7de610f30bab97302e910d3`
(132,978,520 bytes), and patch SHA-256
`e054a0dc498e96fb8f203ee20f80acec24e92bbc2d2e9225327017cfd8af6759`. The
original archive was mounted read-only as `ro,nosuid,nodev`; the runner
revalidated its identity after the session and unmounted it. The operator saw
a black DOSBox-X `TITLES` window, sent an ordinary Return key through VNC, then
closed the window manually. The observer's one-record receipt is retained
only in the external trv2 run directory
`/home/trv2/.cache/project-eon-tools/dos-origin-experiment-runs/origin-20261006-rebuilt04/`.

The raw receipt is 231 bytes, SHA-256
`3ffcd39d20d8c8125ed5934085102ac754e2273055efd3f71f861dd379cb937d`; the
generated configuration is 401 bytes, SHA-256
`453e90345abe60ef3e5ca6c83c6d8f0a34bec4608a4e9dc63f38934d3ace77a9`, and
the bounded console is 4,406 bytes, SHA-256
`959b1a49291dc9500a20a4d1d9f0eb0915066513c10b9a2ac9dcd32b40ad1af3`. The
configuration adds only DOSBox-X's `quit warning=false` to the experiments'
otherwise existing profile so a manual window close does not invoke an
external confirmation dialog. This setting is not added to the game's runtime
configuration.

The verified record says the previous normal-core fetch was `0000:0001`,
opcode `$ca`, and the first fetch with `CS=$0e70` was `IP=$fffe`, opcode
`$00`; the recorder labels this a cross-segment entry. The known flat
`TITLES.EXE` candidate interval is `[$0100,$1b6e)` (7,022 bytes), so neither
fetch address maps into that declared interval. The opcode bytes therefore
remain runtime-context values and are not attributed to the original image.
The experiment verifier accepted the metadata and exact hashes, but explicitly
classifies the result as experimental-only and not recovery-admissible. It
does not identify the actual DOS EXEC image or entry, establish a causal
transfer, explain the black display, or admit any state into the runtime. The
next useful observation must bind DOS EXEC's complete child identity and entry
CS:IP before interpreting any fetch outside the mapped source interval.

The exact hash-matched English `TITLES.EXE` member is 7,022 bytes and its
first word is `$1f0e`, not DOS `MZ` (`$5a4d`) or `ZM` (`$4d5a`). In the pinned
DOSBox-X source, the EXEC loader classifies a nonmatching signature as a COM
image, loads the bytes at the program segment, and initializes CS:IP to
PSP:`$0100`. That source control-flow fact predicts the loader's planned entry
for this member; it does not prove the run's guest memory or execution history.
In particular, the origin observer's `$0e70:$fffe` first recorded fetch is
outside the known flat candidate mapping and does not match the planned
`$0100` entry. The observation has no EXEC record or intervening PC chronology,
so it cannot show whether this segment belongs to the title child or how that
address was reached.

A direct-control-transfer candidate scan over the two exact English DOS images
examined all 15 observed step IPs. An overlapping byte-start scan produced two
apparent `TITLES.EXE` CALLs, but both start on the second byte of a preceding
`SHR` in the linear candidate listing and are rejected as instruction-boundary
evidence. Scanning only linearly decoded instruction starts found no direct
CALL/JMP/conditional-branch target into the 15-IP range. This is not a CFG or
reachability proof; it does not cover indirect transfers, computed returns, or
code/data misclassification. The empty metadata result is external at
`~/.cache/project-eon-tools/dos-zero-context-branch-scan-20261007/reproduced-candidates-v2.tsv`
(SHA-256
`b39e7d57565f18eba31610ca92896dffad21b593cfeb29c1dd12dd708fc7bafc`). It
was reproduced by `tools/scan_dos_transfer_targets.py` against the exact
English direct-media set and the two full member hashes above. The report
records all 15 target IPs and uses mode `0600`; focused tests verify both
instruction-boundary matching and rejection of mid-instruction byte matches.

### 2026-10-08 Millennium DOS context-sensitive title reachability

Added `tools/analyze_dos_context_reachability.py` as a bounded static
companion to the earlier linear title analysis. It reads the verified English
DOS media in place and binds its metadata to direct-media set SHA-256
`d938cd6a611a83897a745b257a371613b73a7dddffb2d336ec2167a192803783` and
`TITLES.EXE` (7,022 bytes, SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`). The
analysis starts at flat COM entry `$1b80` and checks `$0134` and `$125c`.
Near calls record an expected return IP and relative stack depth; a near RET
is followed only when both match and no intervening memory-operand instruction
occurred with a call frame active. This conservative boundary addresses
unmodeled aliasing of the return slot; stack-delta agreement alone is not
proof that the return word is intact. INT instructions, including INT `$91`,
are opaque stops and do not assume a return. Unknown conditional flags fork
both branches. Indirect/far transfers and unproven stack effects stop the path.
Code and data are not classified, so reference occurrences are byte-level
candidates rather than proof of executable references.

For this strict model, neither `$0134` nor `$125c` was reached. The first
blocked boundary was the software interrupt at `$0127` (vector `$91`), with
the expected return `$1b98` and stack delta `-$0c`. One little-endian byte
candidate for `$0134` occurs at file offset `$0a05`; no candidate for `$125c`
was emitted. These results do not establish runtime behavior, dead code, or
playability. The hash-bound raw report is kept outside the repository and
original media at
`~/.cache/project-eon-tools/millennium-title-context-reachability-20261008-v5.tsv`
(SHA-256
`189684aabaed24f40bce99c190f6af01e4fbe13a7971ee2055b28c36134d7c6a`, mode
`0600`). Eight focused tests cover near-call/RET matching, stack rejection,
opaque INT handling, conditional forks, byte-level references, and analysis
bounds. A ninth focused test verifies that any memory operand with an active
near-call frame stops analysis before a potentially aliased return word can
be consumed.

### 2026-10-08 Millennium DOS observed-return scenario continuation

The bounded analyzer now has an explicit scenario mode for the two observed
`TITLES.EXE` `$0127` private-`INT 91h` returns at `$0129`, AX `$0101` then
`$0000` (the raw observations are retained in
`MILLENNIUM_DOS_CAPTURE.md`). This mode is an assumption-driven static
exploration, not a claim that those returns were captured in this exact
caller sequence. It tracks AL/AH constants, local `CMP`/`TEST` zero results,
and only the matching JE/JNE decisions. Unknown flags still fork both ways;
all other interrupts and memory effects remain opaque.

The alias check now follows a memory operand with an active near-call frame
only when the code proves the access is disjoint from every live return word:
either CS-absolute with a tracked SS=CS relation and SP baseline, or DS:SI
with DS=CS and a finite SI set. For `LODSB`, an unknown direction flag forks
the SI set in both directions. It does not read or apply memory values. These
rules let the two-return scenario proceed through `$044c` and stop at the
candidate BIOS `INT 10h` at runtime `$046d` (file offset `+$036d`, image hash
as above). `$0134` and `$125c` remain unreached in this scenario. The path
sets AH/AL to `$10` before that interrupt; it does not establish the BIOS
request's other registers, return, effects, or runtime reachability. The
scenario therefore narrows a future recorder target to this BIOS boundary;
it does not identify the game path or playable state.

The external report is
`/home/trv2/.cache/project-eon-tools/millennium-title-context-reachability-20261008-v10.tsv`
(7,820 bytes, SHA-256
`6e9afca1fead092f539def88698f9d2a9d47f2e1695cb74c4d0dd45bf0cad252`, mode
`0600`). It records 69 explored states, 57 candidate instructions, and both
scenario returns consumed. The report body and raw instruction listing remain
outside the repository and supplied media. Seventeen focused tests cover the
scenario branch, register aliases, stack-return matching, and disjoint versus
overlapping CS/DS memory ranges.

### 2026-10-08 Millennium DOS hypothetical BIOS-return continuation

An opt-in static scenario lets the exact BIOS `INT 10h` at `$046d` IRET to
`$046f`, restores the caller's CS:IP and SS:SP, and preserves active near-call
return words. BIOS registers, flags, other memory and device effects remain
unknown; no other `INT 10h` site is modeled.
This assumption carries the two earlier `$0127` return values through the
`$044c` loop. The `LOOP` condition is not known, so both exits remain
candidates. The fallthrough path reaches `$0472`, returns to `$1ad4`, and
stops at `$1ad6`: `MOV [0107],AL` uses a DS-relative address while the active
near-call frame returns to `$1bb0`. The analyzer cannot prove DS disjoint from
that return word and applies no memory write. This identifies the next alias
and runtime-observation boundary without asserting the BIOS or caller route
ran. `$0134` and `$125c` remain unreached.

The report is external at
`/home/trv2/.cache/project-eon-tools/millennium-title-context-reachability-20261008-v13.tsv`
(8,845 bytes, SHA-256
`c9ecba7a83791125ad7237ef3d7ec639af5d1ff776366dbc29db696a240710f9`, mode
`0600`). It records 76 states and 64 candidate instructions. Raw report rows
remain outside Git and supplied media. Nineteen focused tests cover both
opaque and scenario BIOS handling, site limits, invalidated register facts,
the earlier INT 91h scenario, and the stack-alias boundaries.

### 2026-10-08 Millennium DOS memory-helper scenario continuation

The bounded model now treats `PUSH` as a read of its source register, so
`PUSH DS` no longer destroys a known DS=CS fact. A separately opted-in
scenario assumes that the exact `$0122..$012e` private-INT wrapper's saved
stack area is unchanged and restores its saved DS at `$012d`. The alias proof
also accepts DS-absolute memory only when DS=CS is known and the complete
access is disjoint from every active near-call return word. Neither rule
applies to unscoped paths or establishes private-handler behavior.

Combined with the separately marked BIOS return/DS assumptions at `$046d`,
the two observed AX returns continue through `$044c`, the candidate store at
`$1ad6`, and its matched return. The store is not applied. The path reaches
DOS `INT 21h` at `$1b26` with AH=`$4a`, ES=CS, BX=`$1000`; an additional
scenario assumes that interrupt returns to `$1b28` with the active caller
stack intact, while its registers, flags and memory effects remain unknown.
The code then sets BX=`$fa00`, AH=`$48` and reaches the next opaque DOS call at
`$1b2d`. The allocator result, memory-manager effects and all runtime
reachability remain unproven. `$0134` and `$125c` are still unreached.

The external report is
`/home/trv2/.cache/project-eon-tools/millennium-title-context-reachability-20261008-v16.tsv`
(10,597 bytes, SHA-256
`1f4750d18d5df57e8bc9161808345ebad139fd0462f55ae88fa76f286626c95a`, mode
`0600`). It records 90 states and 78 candidate instructions. Raw report rows
and listings remain outside Git and supplied media. Twenty-four focused tests
cover DS/CS absolute aliasing, exact wrapper-stack restoration, the BIOS and
DOS return scenarios, invalidated register facts, and rejected overlaps.

### 2026-10-08 Millennium DOS INT 93h installer disassembly cross-check

A fresh full linear listing was regenerated from the hash-verified English
`TITLES.EXE` (7,022 bytes; SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`) in the
verified direct-media set
`d938cd6a611a83897a745b257a371613b73a7dddffb2d336ec2167a192803783`.
The listing is a decode candidate only; it does not classify code and data.
Its complete body is external at
`~/.cache/project-eon-tools/millennium-dos-entry-handler-readonly-20261008.md`
(1,683,090 bytes, SHA-256
`62f9c61f21d8598efbf9e26afcc66975d2e9c8ffa805f4310e261b65dc77f864`, mode
`0600`).

The linear candidate at runtime `$104a..$1082` (file offsets `+$0f4a..+$0f82`)
contains a file-selection/read fragment that reads a far pointer from
`CS:$011c`. The candidate at `$1247..$1265` (file `+$1147..+$1165`) invokes
DOS `GetVect` for vector `$93`, saves the returned `BX:ES` at `$1243/$1245`,
loads `DX:DS` from `CS:$011c`, and invokes DOS `SetVect` for vector `$93`.
The source bytes at file `+$001c..+$001f` are zero. A bounded instruction-start
transfer scan records the internal conditional edge `$1061 -> $1066` and jump
`$1082 -> $1247`; it finds no direct transfer to `$104a`, `$124b`, or `$125c`.
An independent scan of `$0134`, `$115c`, `$124b`, and `$125c` finds no direct
instruction-start transfer. The exact 639-byte loader-target report has SHA-256
`fa0493e9c2a4d14a298ed79f638ff275fb45540dbc100bb3b8bd06c220f608e1`; the
423-byte INT 93h-target report has SHA-256
`f712a3d41cb6b2b847b958ff16c5d1694dca9d66ece414f3843e28605172188e`. Both
are external mode-`0600` metadata files.

These instruction edges establish only a candidate internal route. They do
not connect its entry to the modeled `$1b80` start, identify which file is
read, prove a write to the zero-filled pointer, establish the handler bytes,
or show execution of either INT 93h wrapper. The context-sensitive report
continues to stop at DOS `INT 21h/AH=48h` at `$1b2d` after the explicitly
assumed `$1b26` resize return. Capturing the allocator's carry/result and
memory state is required before extending that route; no DOS return or
allocation result is inferred here.

### 2026-10-08 Millennium DOS parent EXEC candidate

The same exact-media linear analysis includes `MILL.COM` (1,445 bytes,
SHA-256 `4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e`)
and `2200AD.EXE` (54,391 bytes, SHA-256
`427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57`).
The combined full linear candidate report is external on trv2 at
`/home/trv2/.cache/project-eon-tools/millennium-startup-analysis-20261008-parent-images-linear.md`
(769,893 bytes, SHA-256
`663a334d9b5f969072b4d8ee43a30e591020a2bc7007a52a038b04dda71c8825`, mode
`0600`).

In the `MILL.COM` candidate, the helper at runtime `$031c..$034b` (file
`+$021c..+$024b`) sets DS/ES to CS, uses parameter block BX=`$067a`, issues
DOS EXEC function `$4b00` at `$0336` (file `+$0236`), restores SS:SP, and
queries the child return code with function `$4d` on the carry-clear branch.
Two linear callers set DS=CS and DX=`$068f` at `$023d` or DX=`$069a` at
`$0249` before calling the helper. These are candidate filename pointers in
runtime memory; this listing does not prove their contents, which child each
call executes, or that either call ran. The existing experimental LOADNGO
records identify planned COM image reads but do not yet bind them to these
specific caller PCs or establish the resulting runtime path. This EXEC site
is therefore a concrete next observer location, not a recovered transfer.

### 2026-10-08 Deuteros VNC display authorization check

The trv2 Deuteros capture display is Xvnc `:6`, protected by the external
`Xauthority6` file. A physical-input capture started with `DISPLAY=:6` but no
`XAUTHORITY`; `xdpyinfo` failed against that environment, FS-UAE produced no
visible application window, and the runner rejected the result because no
host-input receipt was observed. Its raw-PC sidecar is 167,853 bytes, SHA-256
`91a05a69ce723695da661f1c9c0c8eb5fd4b71e7e5bffa4ad5e23256ae3904b9`; its
FS-UAE log hash is
`ba54b693e022ba9db63924463166fba761b08fa3f0f3b4497d8abad10fbbb9ac`.

`tools/run_deuteros_amiga_capture.py` now runs optional `xdpyinfo` validation
before mounting media or launching the recorder. The diagnostic rejects an
inaccessible X11 display with a message to check `DISPLAY` and `XAUTHORITY`,
without retaining probe output. If `xdpyinfo` is not installed, the previous
display-environment check remains. Three focused tests cover inaccessible,
accessible, and headless display cases. The updated helper was copied to the
trv2 external capture-tool cache; remote checks rejected `:6` without
`XAUTHORITY` and accepted it with the pinned display auth file.

A second visible v23 attempt used the correct display authorization and
showed the FS-UAE window in noVNC. The guest image remained black. The bounded
raw-PC receipt again contains no host-input links and ends at the sampled
`$21866` input-poll site; there is no host-input receipt or complete
`run-status.txt`, and the runner rejected the physical-input attempt. The
raw-PC hash is unchanged from the first attempt. The second FS-UAE log hash is
`44c3641602a49f9a272818a721543c19990652e637602822e0964e9f96c5a97f`. That
log records OpenGL vendor Mesa, renderer llvmpipe, version 4.5, successful
OpenGL setup, and the emulation thread starting. Thus the X11 window and GL
context were available even though the guest image was black; this does not
identify a guest display fault or establish why its output was black. Both
external run directories are under
`/home/trv2/.cache/project-eon-tools/deuteros-playability-20261008/`; their
read-only archive mounts were cleaned up. These diagnostics explain the VNC
authentication failure and show that it is corrected, but the black guest
image and absent physical-input receipt leave game progress unverified.

The second raw-PC file fills its 1,024-record budget exactly: 128 samples at
each of `$1fe84`, `$1fe96`, `$210d4`, `$21822`, `$2182a`, `$21834`, `$2185e`,
and `$21866`. All are linked to input ordinal zero. No sample appears at the
allowlisted title-display sites `$1eda6` or `$1f182`, selector read `$1fbe6`,
or dispatch `$1fc22`. This is bounded observation of the captured no-input
run, not proof those sites are globally unreachable. It narrows the next
display investigation to the startup/entry route before the repeating poll;
it does not authorize a synthetic title frame or input event.

### 2026-10-08 Deuteros normal-emulator CPU-probe diagnosis

The separate normal FS-UAE VNC troubleshooting session uses the read-only
Kickstart 1.3 ROM at `/home/trv2/.cache/project-eon-tools/vnc-troubleshoot-20261008-01/kickstart-ro/`
(262,144 bytes, SHA-256
`ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53`).
FS-UAE identifies it as A500 Kickstart 1.3 revision 34.5 and maps it in the
`$e00000`/`$f80000` ROM windows. The 76-byte ROM span at file offset `$0546`
(SHA-256
`a4afa888ad313e5c5a5af5614d624cf2fb659f450c486612a21eaee5d2b98d04`)
installs a temporary exception continuation at `$fc0582`, attempts the
68010-only `$4e7b` instruction at `$fc0564`, and restores the prior vectors,
stack, and saved registers at that continuation. The FS-UAE diagnostic
`Illegal instruction: 4e7b at 00FC0564 -> 00FC0582` is consistent with the
intentional 68000 capability-detection trap in this ROM routine; it is not by
itself evidence that the guest crashed. The diagnostic VNC snapshot from this
normal session shows the Deuteros intro logo. The separate v23 capture attempts
still showed a black guest image; this ROM probe does not explain that
capture-only display result or establish Deuteros input, title state, or
playability. No emulator input was sent, and this normal-emulator observation
is not capture evidence.

### 2026-10-08 Deuteros v23 software-rendering diagnostic

The schema-33 receipt verifier requires the zero-route observation status for
v23, but the capture runner wrote that status only for v21/v22. The runner now
uses one pinned-hash allowlist for both recorder activation and receipt
serialization, including the v23 recorder. The focused capture-runner and
receipt-verifier suites pass 86 tests.

A 30-second visible v23 no-input diagnostic was then run on the connected
Xvnc `:6` display with `LIBGL_ALWAYS_SOFTWARE=1`. Mesa created an OpenGL
`llvmpipe` renderer; the recorder produced a schema-33 receipt that passes the
current verifier. External artifacts are under
`/home/trv2/.cache/project-eon-tools/deuteros-capture-display6-20261008-softwarediag02/`.
The mode-`0600` `run-status.txt` is 2,768 bytes (SHA-256
`cff285f623719d4bf18eb2f6bd4b46751f2eec9d753a39f83ceb10abf9827829`); it
records diagnostic-no-input intent, no host-input receipt, and an absent
zero-route sidecar. The 167,853-byte raw-PC file is mode `0600`, SHA-256
`91a05a69ce723695da661f1c9c0c8eb5fd4b71e7e5bffa4ad5e23256ae3904b9`,
byte-identical to the earlier bounded v23 polling trace. Its 1,024 observations
remain at eight pre-input sites; no title-display, selector, or later-input
transition is established. Software OpenGL setup and a valid receipt improve
the diagnostic path, but this run supplies no game input, frame change, or
playability evidence.

### 2026-11-27 Millennium DOS AH=48h return boundary

The context-sensitive TITLES analyzer now has a separately named static
scenario for the exact DOS `INT 21h/AH=48h` at runtime `$1b2d` (file offset
`$1a2d`) in the hash-identified English `TITLES.EXE` above. The scenario assumes
only return to `$1b2f` with the active near-call return word and caller stack
intact. It clears tracked result-register and flag facts, models no DOS memory
allocation or register effects, and leaves following conditional outcomes
unknown. The emitted external report is
`/home/trv2/.cache/project-eon-tools/millennium-ah48-carry-20261127/ah48-return-candidates-v2.tsv`
(SHA-256
`bf60d25e821e0538b7803c97f47d0eaedbcb1f7665b179238632d580958973c2`, 11,341
bytes, mode `0600`). Its explicitly hypothetical predecessor assumptions are
the two observed INT `$91` AX values, preservation of that wrapper's saved
stack, return from BIOS INT `$10` at `$046d` with DS preserved, and return from
the DOS resize call at `$1b26` with the active stack intact. From those
assumptions, the report reaches `$1b38` (file offset `$1a38`), the next opaque
DOS `INT 21h` after candidate instructions `$1b2f..$1b36`. The intervening
instructions do not test carry; `$1b38` is the `AH=$49` free-memory call. This
does not establish that `$1b2d` or `$1b38` ran, that the allocation succeeded,
or that the subsequent free call had any effect. Native DOS execution remains
stopped pending a recorder-backed trace of the actual calls and DOS results.

### 2026-11-27 Deuteros v24 diagnostic recorder review

The v24 FS-UAE x86_64 diagnostic recorder was rebuilt on trv2 from upstream
FS-UAE commit `4ae7ddaec50b567ed80d71ffbff067cb58e945a3` after replacing dynamic
path strings in the optional VBL observer with fixed buffers and explicit
`openat()` component traversal. The final binary is 61,965,896 bytes, SHA-256
`a46be472e13a59fdbc583c6061ed8d2ce6dbf561d4f77a4df2a5be25f679f3c5`; its
observer header is SHA-256
`0a115c49f043e2e8bd20096119e823787e1ceeb075808fae66b9397e14d31c24`.
Independent review confirmed that the hook observes the actual low byte of
`$dff01f` only at PC `$2143a`, records value transitions within a 64-record
cap, and does not alter guest registers, memory, timing or input. The observer
rejects symlinked path components and existing output through no-follow,
exclusive creation with mode `0600`. A standalone harness passed with
`-Wall -Wextra -Werror`, emitted only three value transitions, and rejected a
symlink parent. The runner's fresh external output path remains required.

The exact binary is admitted in the runner only for a visible, explicit
`diagnostic-no-input` session. A fresh visible 60-second run used read-only
English Deuteros Amiga Disk 1/Disk 2 ZIPs and the supplied Kickstart 1.3 ZIP,
with Disk 2 also configured in DF1. FS-UAE visibly displayed the original
Deuteros intro. Receipt schema 34 verified against binary hash and size above.
The external run-status file is 2,268 bytes, SHA-256
`085eea8bf31f6c9412f4021274faa5f85120d72253827860c7a545b8648d0867`; the
77-byte `vblank-read.txt` is SHA-256
`30a0216e14711f1d6f8e9d56a71da2d422147e8d94d6de528678d747fc29b6d7`. It
contains one transition record: cycle `33917847552`, PC `$2143a`, address
`$dff01f`, value `$80`. No raw-PC, host-input, or title-display sidecar was
present; no input was sent. This validates the recorder's exact hardware-read
hook at the visible intro, not an Exec return, title transition, accepted game
action, or playable state. Evidence is external at
`/home/trv2/.cache/project-eon-tools/deuteros-diagnostic-noinput-v24-20261127-02/`.
The next Deuteros evidence target remains the early Exec/OpenLibrary route;
Millennium still requires genuine DOS/BIOS return observations.
### 2026-11-27 Deuteros v25 no-input execution-boundary probe

The independently reviewed trv2 FS-UAE v25 recorder (61,978,520 bytes,
SHA-256 `c6fe574f8b7b508770bac46602f6664a7b7fecf549fac1b31061146d0369ea09`)
adds a bounded pre-instruction observer at PCs `$40450`, `$4045e`, `$4046c`,
`$1ed80`, and `$1ed8c`. The raw fields are cycles, opcode, D0, A6, SR, USP,
ISP, and active A7; source header SHA-256 is
`a6da2117c4514ed79d3e433b7f04def4c060cbccd397cd5fa54c7ba6ff45a2d7`. Its
256-record, 64-KiB sidecar accepts only the reviewed PC/opcode pairs and does
not change CPU state. The pre-instruction snapshots do not by themselves
establish call-return semantics.

A visible 30-second realtime diagnostic-no-input run used the English Deuteros
Amiga disk archives and Kickstart 1.3 archives read in place from
`/home/trv2/.projecteon`. Their hashes are respectively
`7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533`,
`b98ee3c36141773485c5e03dd8bb4aa59784eaf08a1363fa6a2951a5eb5fdc0a`, and
`c9521c114900633c09317ca6ff979db7b9df34d3cb537de062f5d51811c42c04`.
The visible screen displayed the original Deuteros credits. Schema 35 verified
successfully. The 2,342-byte `run-status.txt` SHA-256 is
`e49346667e74369c7f9578f482aa6fc8fffe3f45581a0333f63022540d1d3512`; it
records no host input, no raw-PC data, no Exec-boundary data, and one VBL read
record. This no-input intro run does not reach the input-driven Exec route and
does not establish playability. All raw outputs remain external under
`/home/trv2/.cache/project-eon-tools/deuteros-v25-captures/input-01/`.

### 2026-12-06 Deuteros v25 no-input route recheck

A second 30-second visible, realtime `diagnostic-no-input` run used the same
reviewed v25 recorder and the read-only English disk/Kickstart archives on
trv2. The schema-35 receipt verified at
`/home/trv2/.cache/project-eon-tools/native-playability-20261206/deuteros-v25-noinput-20261206-01/`.
Its `run-status.txt` SHA-256 is
`eb9ea47d51a9fb52c981abb78e3cb8c5b33f155cecec74dca316ac8f5ab7ba9c`;
the 77-byte `vblank-read.txt` SHA-256 is
`6d38877c3c14ecb4cd1f5fba93c5bfba37408433534d9aa3d39c76a139fa6a70`.
The sidecar contains one `$2143a` read of `$dff01f` at cycle
`33919471616`, value `$80`. The receipt records no host input and no
Exec-boundary records. The visible noVNC image remained black during this
run, so it establishes neither a displayed game frame nor a navigable game
state; the one VBL-status read is not evidence of playability. The raw
receipt and sidecars remain external.

### 2026-11-27 retained Deuteros v23 Exec-route revalidation

The current schema-33 verifier admits the retained visible-input capture at
`/Volumes/Extern-disk/cache-relocation-20261025/project-eon-tools/deuteros-v23-capture-20261008-07-verified/`.
Its `run-status.txt` SHA-256 is
`58717a0aa96ba177c7cb5cb7de206cea006143f0e89f709f188bf241eff6d907`; its
`raw-pc.txt` SHA-256 is
`9a5c8e2da61547ef8777595fc12e42a3c91069243c250080b070cef48c3026a6` with
1,445 bounded observations. The exact English release identity is
`f4dc8dd1c27c5d389837783becd9b95ab09b78bafbc5a5097e95f8f7d1360533`.

Raw-PC record 1165 reaches `$4046c` at cycle `91231368704`, input ordinal 12,
frame 2148, with opcode `$4eb9`, D0=`$0007fff0`, A0=`$00021128`,
A6=`$00c00276`, and SR=`$0000`. Record 1166 reaches `$1ed80` at cycle
`91231373824` with the same ordinal/frame and registers; its opcode is
`$43f9`. This is admitted evidence that this recorded run reached the
OpenLibrary entry after the title's two Exec calls. It is not either call's
return snapshot: the receipt has no `$4045e` or `$40468` row, no A7/USP/ISP
values, and no `$1ed8c` OpenLibrary return. The native Exec bridge must not
derive stack or privilege effects from these rows. Obtain a visible v25
physical-input trace that records the two exact return PCs and stack tuple;
the existing v25 no-input run contains zero raw-PC and Exec-boundary records.

The v25 sidecar's pre-instruction site `$4045e` is opcode `$203c`
(`MOVE.L #$7fff0,D0`), not `$4eb9`; `$4046c` remains opcode `$4eb9` and
enters the local `OpenLibrary` call. The runner now validates this distinction
and can extract the raw post-`SuperState` snapshot at `$4045e` and
post-`UserState` snapshot at `$4046c` as an ordered pair, preserving D0, A6,
SR, USP, ISP, active SP, cycle count, and sidecar ordinal. Extraction requires
the pinned v25 recorder identity and one `$40450` entry followed by both
returns in order. It does not itself verify a capture receipt, update native
memory, or authorize execution; use remains contingent on a separately
verified genuine receipt. The retained v23 and v25 no-input captures do not
contain the required pair.

The native Exec-boundary observation now retains USP, ISP, and active A7 for
each return. It accepts the first snapshot only with supervisor SR and A7 equal
to USP, and the second only with user SR and A7 equal to USP; every pointer
must be nonzero and even. Rejected stack tuples leave the boundary unchanged.
This is an admission check for future receipt-backed records, not evidence that
the missing return pair has been captured.

### 2026-11-27 Millennium video INT 91h and sound INT 95h boundaries

The verified English `TITLES.EXE` path reaches its first private interrupt at
loaded `$0127` with `AX=$0000`, `ES=CS`, and `BX=$1ac4` (the hash-addressed
request span above). This is function zero of the selected **video** driver:
`MILL.COM` loads EGA640 or MCGA and installs that leaf at `INT 91h` from
`DS:$0000` at `$020c`. The exact English EGA640 and MCGA function-zero spans,
table entries, and BIOS `INT 10h` requests are documented above. Both
function-zero paths perform BIOS mode queries/changes, so the return and
device effects remain external boundaries; they cannot be replaced by a
sound-driver return or a generic success value.

The selected **sound** driver is separate. `MILL.COM` loads one of SIBM, SSBL,
or SCVX and installs that leaf at `INT 95h` with `AX=$2595` at `$0239`.
The first two bytes of its local function table encode function zero. Its
table anchors are SIBM
`$0020..$0021 = $04a8` (SHA-256
`b92dfdc1584684f6b733a0aae66323b90e6cd597cb16c87570ad816f58e19966`), SCVX
`$0020..$0021 = $0aa9` (SHA-256
`94ce19e2f2f6acdb9b1226b1259c511ab0168f1585e6bd618a3274981b9b5853`), and
SSBL `$239c..$239d = $1fa6` (SHA-256
`13f68e86183053b711b19fcba4f2054d459723209365894dd14dac059fcacfc7`). The
complete leaf identities are SIBM 2,871 bytes, SHA-256
`f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1`; SCVX
4,053 bytes, SHA-256
`99e110b91534206a6b83680a3e11cceadd0e5ddf863560aed53dcbd2c49df7c4`; and
SSBL 9,194 bytes, SHA-256
`be5a00e0b71d893a3aeaaa1127b1e5b870fe734dc876e636c6a933b6444f1b72`.

The SIBM function-zero span `$04a8..$04c7` (32 bytes, SHA-256
`fa8089e4e17500d3b1ee5b66b882fcd1437f10772ec80fc992fe59e1f82147bf`)
calls `$01f6` and `$0221`. The first exact helper span `$01f6..$0202` (13
bytes, SHA-256
`d21f5933a6d4c78d72fe1218d756c370f1a7b0504fa14759777631c33b527e10`)
reads and writes port `$61`. The second `$0221..$024a` (42 bytes, SHA-256
`4fd2fb8ee42b5990f90a0d449db7486bfdb01270e499d490b2ce9ccd2e3f456d`)
requests DOS INT `$21` services AH `$35` and `$25` to inspect and replace the
timer interrupt vector. SCVX function zero's exact span `$0aa9..$0b17` (111
bytes, SHA-256
`27bee140b347a487e275b85b7d9a407178d86a81fb6b87812f632766fad1c64e`)
calls additional helper routines whose effects have not been classified.
SSBL's function-zero table entry is `$1fa6`; it calls helpers at `$1b0d` and
`$0754`, whose device and DOS effects also remain unclassified. These are
hash-bound static instruction candidates; the linear listing does not
classify every byte as code, and the helper effects and DOS results have not
been captured.

The runtime now owns `MillenniumDosVideoFunctionZeroSession` for the title's
first video call. Its result API is scoped to the active English title and
the successfully observed INT `$91` vector; the driver bytes are reborrowed
from the active release by exact EGA640/MCGA SHA-256, and the cache byte is
read from the admitted DOS segment. Ordered BIOS results must match the
session's exact INT `$10` instruction, sequence, and order. The only memory
effect currently applied is the hash-bound cached-mode byte after the
optional AH=`$0f` result. The first generic title INT `$91` result is rejected
until the function-zero BIOS sequence has produced an outcome. This creates
a runtime observation path; it does not supply BIOS results, run an emulator,
prove the remaining driver return path, or establish a title frame or
playable state. A reviewed recorder and real result receipt are still
required.

### 2026-12-06 Eon-native DOS video-driver residency

The Eon-owned `MillenniumDosVideoDriverEonCompatibilityService` now admits
either exact English driver leaf by its full parser/hash profile and loads it
into a generation-owned DOS segment before the native COM startup reaches
`TITLES.EXE:$0127`. It writes the corresponding `INT $91` pointer into Eon's
owned IVT memory. CLI launches may choose `--dos-video-profile ega640` or
`mcga`; absent an explicit choice, Eon uses its documented portable MCGA
profile. These are Eon compatibility preferences and runtime effects. They do
not assert the original `MILL.COM` command-tail selector or hardware detector,
DOS file-service results, DOS `SetVect`, or an observed IVT read. The separate
observation-only driver-load API remains unchanged and is not satisfied by
this compatibility path.

The exact leaf bytes are copied from the verified release into runtime memory
only for the bounded native session. The service records its provenance and
whether the selector and DOS vector installation were actually observed; both
observation flags remain false for this path. A separate virtual VGA service
starts from explicit Eon-owned text mode `$03` and runs only the exact selected
function-zero call sequence: optional AH=`$0f`, AH=`$00`, then AH=`$0f`. It
reports AL mode, AH text columns, and BH active page for its own query records.
If the leaf's cache sentinel requires an initial query, the Eon mode is written
only to the loaded driver copy. This mode result has Eon provenance and does
not mutate the observation-only BIOS session. The separate count-one
continuation validates the exact selected driver and caller request, records
its Eon-owned AX/FLAGS return without marking an external observation, and
advances the title setup through the Eon no-cassette/vector policy to the next
function-$0004 private `INT $91` request at `$0127`. This second request has the
same numeric interrupt address as the initial function-zero call; its
checkpoint carries `AX=$0004`, `BX=$1ac5`, and the selected callee return.
The observation-only session remains at the first `$0127` result boundary.
SDL remains unattached, and no game frame or playable state is established by
virtual mode setup alone.

Those hash-bound static sound-driver spans are not `INT 91h` service results.
The linear listings do not classify every byte as code, and the helper effects
and DOS results have not been captured. No admitted capture currently shows
a runtime `INT 95h` invocation or establishes sound playback. The complete
linear candidate listings and these targeted spans remain only in the scoped
external disassembly cache; no raw listing or original-derived executable
bytes are in Git.

### 2026-12-05 Deuteros Eon-native Exec compatibility subset

`DeuterosAmigaExecCompatibilityService` is a separately labelled Eon-native
semantic service for only the title's `SuperState` call at `$4045a` (vector
`-$96`, return `$4045e`) and `UserState` call at `$40468` (vector `-$9c`,
return `$4046c`). Its semantics are based on the supplied Kickstart 1.3 ROM
SHA-256 `ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53`,
and the hash-verified routine bodies at ROM `+$1184` (44 bytes, SHA-256
`93ac3f036396eaaa80b4d09dcc025e345990d46a0b79cb058c222e7546e30094`) and
`+$11b0` (26 bytes, SHA-256
`20e1d0a1403bb3b7cb0bbd9ef1bcc87a47d1d2907de17bd765d5e2c3ccc8e8e8`).
The service does not execute those bytes or emulate the CPU. Given an explicit
Eon-owned initial process context, the user-mode `SuperState` operation sets
the supervisor bit and models the ROM callback's `MOVE USP,A7` stack effect.
Its D0 is left explicitly unknown because the ROM derives it from callback
stack state outside this subset; the title's intervening literal load supplies
`$7fff0` before the next call. The service returns at the hash-locked title
return address. The subsequent title `UserState` operation accepts only D0
`$7fff0`, models the callback's
supervisor-stack assignment and user-mode return, and preserves the user stack
at A7. Both operations require their exact call/vector/return tuple, an
ordered nonzero sequence, and even nonzero stack pointers within the Amiga
24-bit address range. The initial ISP is explicitly optional because this
route's first callback overwrites it before the second call. State changes
are committed only after all checks succeed.

Every result carries `eon_native_kickstart_13_subset` provenance and uses a
type distinct from `DeuterosAmigaObservedExecReturn`; it is not capture data
and must never be passed to the observation-only title bridge. The initial
context's stacks are Eon-owned inputs, not inferred ROM/game values; the
service does not need or assign an ExecBase address. This subset does not
define the general `Supervisor` vector, install
or resolve `graphics.library`, implement `OpenLibrary`, or advance the title
into graphics, display, input, or gameplay. The active native session drive
can run this two-call subset after the admitted local prefix and returns a
separate checkpoint at `$4046c`. Its runtime generation scopes the context;
reset clears it and source revocation hides it. The original observation-only
Exec boundary remains at `$40456` with no observed-return records, and its
APIs are unchanged. The focused tests cover call order, register/stack effects,
atomic rejection, integration, lifecycle cleanup, and the explicit stop.
Original ROM bytes and disassembly remain outside Git.

### 2026-12-06 Deuteros Eon-native graphics startup subset

`DeuterosAmigaGraphicsEonCompatibilityService` advances the Eon-owned title
context from the completed Exec subset through the statically verified local
graphics setup and stops before the first custom-chip write at `$40498`.
It is a distinct semantic capability, not a graphics.library observation:
the observation-only OpenLibrary/display-base APIs and their checkpoints
remain unchanged and contain no generated result. The capability is scoped to
the active runtime generation and reports `eon-native-graphics-library-subset`
provenance.

The title-specific profile is hash locked to the OpenLibrary caller
`42c96aa5...`, the local setup `d6b37bc6...`, the palette bytes
`5903a1c8...`, and the display clear `9b02afb7...` (full profile digests and
spans are held in the service source). It creates a bounded non-overlapping
24-bit allocation in Eon runtime memory, writes its Eon library token to
`$12fec`, its display base to `$12ff4`, applies the verified local counter and
pointer effects, copies the exact 20 original RGB4 palette words, and clears
the verified `0x7d00`-byte region. No original media is changed. The 32,000
byte clear does not prove a planar layout: no buffer decoding or rendering is
performed, and the checkpoint explicitly leaves `title_plane_layout_established`
false.

This only reaches the first custom-chip boundary `$40498`; it does not model
the four chip writes or the following title input-handler request. The
hash-locked title caller at `$1f04e` invokes Exec `SendIO` (vector `-$1ce`)
with A1=`$1eefa`. The request targets `input.device` at `$1edfc`, has
`io_Command=9` (`IND_ADDHANDLER`), and supplies the handler structure at
`$1ef48` through `io_Data`. That structure contains `is_Data=$1ef40`,
`is_Code=$1f056`, and priority 127. This is distinct from the main-stage
`AddIntServer` call at `$208b4` / vector `-$a8`.

### 2026-12-06 Deuteros Eon-native title startup shadow intents

`DeuterosAmigaTitleStartupEonCompatibilityService` continues from the exact
graphics subset checkpoint and records the four title custom-chip operations
as Eon shadow intents only: `$40498/$40/$7fff`, `$4049e/$42/$7fff`,
`$404a4/$9a/$c000`, `$404aa/$96/$87ff`, relative to `$dff000`. It performs
no hardware writes and does not append to or advance the observer-only custom
chip boundary. The inputs are constrained by the hash-locked title stage
profile (`48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03`)
and callback registration span (`f571a8e5e48c29fe3d6f493e503e2a3a0b3328ac4cafb425808eff48804c4f27`).

After those shadow intents, the Eon title-startup service applies the two
verified local zero stores preceding Exec `AddPort` at `$1ef90`. The
hash-locked caller has A1=`$1eed8`, Exec base `$4`, and returns at `$1ef94`;
the 34-byte original MsgPort image is all zero. Exec `AddPort` initializes its
message-list sentinel and inserts the port into the public list. The Eon
compatibility service models only the local sentinel links and the title's
IORequest reply-port field in Eon-owned memory; its `port_registered`
checkpoint is a local compatibility milestone, not an Exec public-port list
implementation or a successful observed Exec return. The image is
ADF `+0x79ed8`, length `0x22`, SHA-256
`eb142b0cae0baa72a767ebc0823d1be94e14c5bfc52d8e417fc4302fceb6240c`. Its
device-name string is ADF `+0x79dfc`, length `0x0d`, SHA-256
`d543ecd005cacbd8f468284ddfdd7eecf312f1cff6bd7c9cd3b6ded471ae54cf`.
See the [Exec AddPort autodoc](https://developer.amigaos3.net/autodocs/exec.library/AddPort.html).
The service writes the request reply port at `$1ef08` and stops before
`OpenDevice` at `$1efb0`. Eon has not opened `input.device`, sent the later
`IND_ADDHANDLER` command with `SendIO` at `$1f04e`, or invoked the callback.
First interactive gameplay remains unreached.

#### 2026-12-06 Eon-owned `input.device` compatibility step

`DeuterosAmigaInputDeviceEonCompatibilityService` now models the verified
startup sequence in its own generation-scoped state: Eon accepts the exact
`OpenDevice` operands at `$1efb0`, then accepts the verified
`IND_ADDHANDLER` request submitted by `SendIO` at `$1f04e`. It stops before
the first invocation of the callback at `$1f056`. The checkpoint labels these
as Eon semantics and explicitly keeps
`original_open_device_result_observed` and
`original_send_io_result_observed` false. It also reports
`sdl_event_mapping_installed=false`; this step neither executes the callback
nor supplies host input. The title still has no demonstrated interactive
menu or playable state.

The service is admitted only from the parser's hash-verified registration
profile (`f571a8e5e48c29fe3d6f493e503e2a3a0b3328ac4cafb425808eff48804c4f27`)
and the active runtime generation. Its profile includes `OpenDevice` vector
`-$1bc`, name `$1edfc`, request `$1eefa`, D0/D1=0, return `$1efb4`; the
subsequent handler call uses `SendIO` vector `-$1ce`, request `$1eefa`, command
9, descriptor `$1ef48`, code/data `$1f056`/`$1ef40`, and priority 127. The
service does not modify the observer-only Exec return records.

#### 2026-12-06 Eon host-event adapter

The verified 32-bit InputEvent fields are class at +4, code at +6, qualifier
at +8, and mouse coordinates at +10/+12. Eon now maps SDL physical US-QWERTY
positions to the verified rawkey range, preserving key-up with the Amiga
release bit. It also maps left/right mouse buttons and position events. This
is an Eon physical keyboard policy, not recovered locale semantics or original
control intent. SDL repeat events are ignored because the original repeat
policy is unresolved. Modifier qualifiers include left/right Shift, Caps,
Control, Alt and GUI; mouse qualifiers reflect held left/right buttons.

The adapter passes only hash-verified table bytes to the callback producer
model, checks the exact 160-byte table length and SHA-256, and writes resulting
queue cells and callback-local mirror values to Eon-owned native runtime
memory. It never mutates original observation records or reports original
Exec returns. RAWMOUSE position handling copies the two verified coordinates
and a gate-zero/code-`$00ff` motion event reaches local routine `$20118` (ADF
`+0x7b118`, 168 bytes, SHA-256
`9b16e7cdc97495a1b52656d49c7a3612e7e1617ce88996e2c5e7138e3f183ec3`). A
separate generation-scoped Eon service now checks that routine and the full
title-stage identity, reads the eight current words at
`$1ffc8/$1ee10/$1ffca/$1ffcc` and `$1ffce/$1ee12/$1ffd0/$1ffd2`, applies only
the routine's wrapping 16-bit add, signed checks and bounds, then atomically
writes the selected words to `$1ffc8/$1ffce`. It records the next call's
register values: D0=`(selected_first-$10)>>1`, D1=`selected_second-6`,
A0=`$12e12`, A1=`$1ffda`, with the graphics base loaded from `$12fec`.

The call at `$201b6` uses graphics.library vector `-$1aa`, identified as
`MoveSprite` by the [AmigaOS graphics.library autodoc](https://developer.amigaos3.net/autodocs/graphics.library/MoveSprite.html).
The API takes a ViewPort, SimpleSprite and x/y coordinates; it computes
hardware position data for a later display. Eon records those caller
arguments and stops before the vector. It does not create an original
graphics-library return, mutate chipset state, or claim that a menu item is
visibly selected. In Modern presentation only, the SDL view now draws an
Eon-owned software cursor at the recorded D0/D1 target after admitted mouse
motion. Its 16-by-12 opaque-pixel mask is decoded at runtime from the first
twelve two-plane rows in the 64-byte image window at `$1ffe6`, gated by window
SHA-256 `c09fe3ecd5dfb52b5806fd1960a47e920a025d10195e705c8d2703daf8c2bd39`.
Modern presentation retains the two-plane pixel codes and assigns distinct
Eon palette colors to opaque codes; these colors are not claimed as the
original sprite palette. SimpleSprite allocation, live ViewPort,
graphics.library tables, and hardware effect remain unresolved. Original
remains unchanged.
This gives visible Eon cursor feedback but does not establish original control
semantics, a playable menu, or parity.

The runtime checkpoint now exposes the profile's caller-owned arguments:
A0=`$1edfc` (`input.device`), A1=`$1eefa`, D0=0, D1=0, Exec vector
`-$1bc`, and return `$1efb4`. These facts are parser-validated against the
hash-locked title registration span. `open_device_result_observed` remains
false. The separate Eon input-device checkpoint records its modeled startup
state without creating an original result or changing the observation API.

### 2026-12-06 Millennium Eon virtual VGA and private return

`MillenniumDosVideoFunctionZeroEonCompatibilityService` binds the three
function-zero call sites to the exact selected English EGA640 or MCGA driver.
`MillenniumDosVirtualVgaEonCompatibilityService` starts from explicit Eon
text mode `$03`, models the hash-bound AH=`$0f`/AH=`$00`/AH=`$0f` sequence,
and applies only the Eon's cache-byte write. The typed mode result has Eon
provenance, is not attached to SDL, and never enters the observation-only
BIOS-result session; `original_bios_observed` remains false.

The Eon virtual VGA service now enforces the title's exact count-one input and
an explicit Eon BIOS contract that preserves `CX`. It hash-checks and executes
only the MCGA/EGA640 count-one driver tail. MCGA produces `AX=$0101`; EGA640
produces `AX=$0401` after its local stack round-trip and driver-byte store.
The Eon COM startup FLAGS choice is explicitly `$0202`; the wrapper preserves
it and the driver's `IRET` restores it. A separately tagged Eon result records
the AX/FLAGS pair, applies the proven driver and title caller writes, selects
the next `$0004` callee, and stops before `$0127` with `AX=$0004`,
`ES:BX=CS:$1ac5`, return `$1ad1`, and FLAGS `$0246` from `CMP AL,1`.
All non-one counts are rejected. This result never enters or advances the
observation-only BIOS session. The Eon mode remains independent of original
BIOS evidence, and no SDL mode change, rendered game frame, or gameplay is
established.

### 2026-12-06 Eon-owned DOS title memory chain

`MillenniumDosTitleMemoryEonCompatibilityService` continues the admitted MCGA
and EGA640 title paths from the palette service's `$1b26` request. It is
separate from the observation-only DOS result API. The service admits only the
7,022-byte English `TITLES.EXE` hash recorded above, the 67-byte allocator
caller span at file offset `+$1a1f` (SHA-256
`62bb857bf927ca3392900f9a8f26b9ab23f0780cd84c0ccf248f084e17c02ba7`), and
the exact `title.lib` name at file offset `+$0d4e` (SHA-256
`62bfc3e4275f23097edf305a3e1144d3eac79b4a4c75cc35cfbb3eb0b9255aed`).

The Eon arena already owns the title's `$1000`-paragraph process block, so the
same-size `$4a` request is accepted as an Eon resize result. The following
`$fa00`-paragraph request exceeds Eon's finite arena and returns an explicitly
Eon-specific insufficient-memory/max-block result; the subsequent `$49` on
that result is an Eon invalid-block failure which the recovered caller ignores.
The two later `$48` requests allocate `$1000` and `$0fa1` paragraphs from the
same owned arena. Their actual Eon segment results and the caller's exact
stores at `$010e` and `$0112` are retained. The successful path stops before
the next `title.lib` open at `$1af9`; an arena-exhaustion path follows the
verified carry branch to `$1c6a` and writes the Eon error word at `$1a9c`.

These are Eon arena semantics, not DOS allocator results: no historical DOS
maximum-block value, PSP, or MCB layout is inferred. The memory service itself
stops at `$1af9`; the following Eon file service continues separately below.

### 2026-12-06 Eon read-only `TITLE.LIB` file service

`MillenniumDosTitleFileEonCompatibilityService` admits only the exact English
`TITLES.EXE`, the hash-bound open/seek/close helper and allocation/loader spans,
the 10-byte `title.lib` name, the hash-verified 18,907-byte English
`TITLE.LIB` (`6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678`),
and the `$0fa1`-paragraph second buffer already owned by the Eon arena. It
models its own read-only source handle. The first open is Eon handle 1; the
seek-to-end length comes from the admitted source bytes (`DX:AX=$0000:$49db`),
and the caller-ignored close releases that handle. The exact 16-bit rounding
computes `($49db+$000f)>>4 = $049e` paragraphs.

The Eon arena then allocates `$049e` paragraphs for the library and executes
the caller's one-paragraph and `$fa00`-paragraph temporary requests. The latter
fails within Eon's finite arena; its max-block word is stored at `$1aa4`, and
the ensuing `$49` failure on Eon error AX is ignored by the verified caller.
The loader's subsequent `AX=$3d02` open reuses Eon handle 1. The fixed
nine-read loop at `$057c` returns the admitted 18,907-byte source on its first
call and Eon EOF/zero counts on its remaining eight calls. Writes stay within
the `$049e`-paragraph library allocation, and the caller-ignored close releases
the Eon handle. The path stops at its next profile-specific boundary. If the
sized `$049e`
allocation fails, the verified carry branch stores the Eon error at `$1a9c`
and stops at `$1c6a`.

This is Eon's read-only leaf service, not an original DOS handle or DOS result.
It performs no host file operation and does not change observation APIs. When
active, `drive_millennium_dos_session()` reports `eon_compatibility_boundary`
at its next Eon compatibility boundary (or `$1c6a` on Eon arena exhaustion)
with no external-observation requirement. The observer-only title
initialization checkpoint remains at its separate `$0127` private-interrupt
boundary. The library bytes are loaded in Eon-owned memory, but this alone
establishes no rendered frame or playable state.

### 2026-12-06 Eon virtual VGA palette block

For MCGA, `MillenniumDosVirtualVgaEonPaletteBlockService` continues the exact
loaded request at `$0fd8`. It admits the hash-verified English `TITLES.EXE`,
the 22-byte call/return span at file `+$0ec8` (SHA-256
`82a8f977cb2d26c2699e362afb25e7472edc50abc5359152327a765d54322215`), the
caller call bytes at `+$1aec` (runtime `$1bec`, SHA-256
`a5fce4d8258dbba13b076c3291f3c4dac5b866d6a7d97c17357880618dd08024`), and
the 768-byte palette already loaded into the Eon title segment at `$014c`.
The request registers must be AX=`$1012`, BX=0, CX=`$00ff`, DX=`$014c`, and
ES=title CS. Eon updates virtual VGA palette entries 0 through 254 from the
first 765 loaded bytes. Entry 255 remains unmodified and unknown; the final
triplet is not consumed by a 255-entry request.

The hash-bound local bytes restore DS and ES from CS at `$0fdb` and `$0fdd`,
then execute RET to the owned caller continuation `$1bef`. This is an Eon
virtual VGA result and local continuation, not a BIOS observation. The
observation-only BIOS API remains at its separate `$0fd8` boundary. The Eon
palette is not applied to SDL and does not establish a rendered frame or
playable title. The EGA640 path uses the same hash-bound local setup prefix
and reaches the DOS vector-zero request described below.

### 2026-12-06 Eon DOS vector-zero request prefix

`MillenniumDosTitleDosVectorZeroEonCompatibilityService` continues the owned
`$1bef -> $1aac` call only for the exact English title leaf and the admitted
MCGA/EGA640 library-read boundary. The caller bytes at file `+$1aef` are the
three-byte near call `E8 BA FE` (SHA-256
`802c3d3da0e9eebe7f5ccfaac938d6c4eba76d4dc6ffb190ef9d719d0a0c4044`). The
`$1aac` entry restores DS and ES from CS and calls `$10ec`; its first eight
bytes at file `+$19ac` hash to
`2ae282914321d47977eaac0044e4e15d5f4bbd885be6cfa88530c9ae1db0eb30`, and the
three-byte call at file `+$19b0` hashes to
`a24ba091ed9f92134fd4c8c2f40e7fc1408c26b078d4938081b1b5c89e3953b4`.

The helper prefix at file `+$0fec` pushes ES, DI, DS and SI, clears DF, and
loads AX=`$3500`. Its first eight bytes hash to
`d0bf1c73c98319c31b21671ceab22a72f4885aa72968595b794119a8c77f7494`; the
complete ten-byte prefix including `INT $21` hashes to
`a00fdf978777b8b563efc5c4d39f3e3fbafea0ef764f134c6ee308d9927b6e73`. Eon
executes only the first eight bytes and stops at INT `$21` instruction `$10f4`
with return `$10f6`, `AH=$35`, `AL=0`, and DS=ES=title CS. This is a request to
get DOS vector zero; no ES:BX result is supplied, no vector-table byte is
read or changed, and the observation-only DOS-vector API is not advanced.

`NativeRuntimeMemory` treats uninitialized vector cells as absent. The local
prefix service itself does not seed a vector table or supply an INT `$21`
result. The following separately named Eon policy is the only continuation;
it is not an implicit DOS result or historical vector snapshot.

### 2026-12-06 Eon virtual DOS vectors 0 and 4

`MillenniumDosTitleVirtualDosVectorPolicyEonService` defines an explicit
Eon-only default for the exact native title path. It requires the owned IVT
cells for vectors 0 and 4 to be absent and the loaded handler bytes at
title-segment:`$1124` to match the verified English `TITLES.EXE` range
file `+$1024`, length 8, SHA-256
`d224a2b11c7f7ab9a156c622b00ec0de019dc5b127ea9ab73b868e6ac341d67e`:
`XOR AX,AX; XOR DX,DX; MOV CX,$ffff; IRET`. Eon seeds both vector entries to
CS:`$1124`, the exact target this caller subsequently installs for both
vectors. Any future interrupt through that Eon handler remains its own
explicit boundary; the service does not execute or chain handler invocations.

The service admits the exact caller/return code: vector-zero result handling
and SetVect call at file `+$0ff6`, 18 bytes, SHA-256
`2b274ecea07db05da2e4f091e648ba5bbec8132d34d60668d47fd57681ae854b`; the
vector-four request at file `+$1008`, 5 bytes, SHA-256
`918d021be641065df0e5519ec984e3d556fb7300e6db321a79cc6b591a54c933`; the
vector-four result handling and SetVect call at file `+$100d`, 18 bytes,
SHA-256 `b78f3be0ba4b6067faaf00309ac1bf821468fae7ef2ec46e43c575de8f95860e`;
and the restoring return at file `+$101f`, 5 bytes, SHA-256
`f32140aa070695a63e56de66fdcdb32c78b2d378318715dc2d8da83a349f0787`.
AH=`$35` results are Eon-owned CS:`$1124` pointers. The original code stores
the old offset/segment at CS:`$10e4/$10e6` for vector 0 and CS:`$10e8/$10ea`
for vector 4. A byte-reference audit found those cells are written by this
sequence and never read elsewhere in `TITLES.EXE`. AH=`$25` installs the same
CS:`$1124` pointer into each Eon IVT entry. Eon's AH=`$25` contract preserves
BX so the subsequent local caller has a deterministic high byte.

The exact 16-byte caller at file `+$19b3` (runtime `$1ab3`), SHA-256
`dde8877e040d76e87057c69f7b6532402cbaf90ba3d34cb440ee4e70e14689b7`, loads
AH=`$01`, AL=`$1b`, and BL=`$46` before BIOS INT `$15` at `$1ab9`. Under this
Eon policy, BX from the exact handler offset is `$1124`; after BL is replaced,
the request is AX=`$011b`, BX=`$1146`, BH=`$11`, BL=`$46`, DX=`$1124`, and
CS=DS=ES=title segment. DF is clear. CX, SI, DI, BP, SS, SP, and the other
FLAGS bits remain unknown and are represented as such. Eon stops before the
BIOS result at `$1abb`; no original DOS or BIOS result is claimed and the
observer-only APIs are unchanged. This virtual-vector policy does not claim
historical DOS equivalence.

### 2026-12-06 Eon no-cassette INT 15 policy

`MillenniumDosTitleInt15EonNoCassetteService` is a separate, explicit Eon
compatibility policy. It is not a recorded BIOS result or a claim of original
BIOS equivalence. RBIL documents INT `$15`, AH=`$01` as cassette-motor-off on
IBM PC/PCjr and gives AH=`$86`, CF=1 for the absent-cassette case:
https://fd.lod.bz/rbil/interrup/bios/1501.html. Eon elects that documented
case for both exact requests in the English title. The service admits the
whole `TITLES.EXE` by SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`, caller
bytes at file `+$19b3` (16 bytes, SHA-256
`dde8877e040d76e87057c69f7b6532402cbaf90ba3d34cb440ee4e70e14689b7`), and
the continuation RET at file `+$19c3` (runtime `$1ac3`, one byte, SHA-256
`ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e`).

For each BIOS result, AH=`$86` and CF=1 are known; AL and all other result
registers/FLAGS are unknown. The service exposes AX's known mask as `$ff00`.
Between calls, Eon explicitly preserves BX (the caller changes BL and relies
on BH); this is an Eon policy choice, not a BIOS guarantee. With the preceding
Eon vector policy's BX=`$1124`, the first request is AX=`$011b`, BX=`$1146`,
and the second is AX=`$011c`, BX=`$1146`. After the second no-cassette result,
the exact local RET at runtime `$1ac3` returns to `$1bf2`. The standalone
policy computation stops before the hash-bound three-byte call at file
`+$1af2` (SHA-256
`8e9933fc8751a312d2c247e94987439ae91db1d7e288c14190035b2d6c3da1c8`), which
targets `$11a7`; it does not execute that callee. The observer-only BIOS API
remains distinct and unchanged.

In the deterministic runtime, the Eon policy result is stored in its own
checkpoint field and is never appended to `setup_bios_results`, which remains
reserved for supplied BIOS observations. The same native title session then
executes the hash-bound `$11a7` local setup and `$114e` prefix, advancing its
sequence and committing the four `$11a7` cells atomically. It stops before the
two far `MOVSW` reads at `$115d`; the typed requirement is two words from
`$0000:$0070` to `CS:$10dc/$10de`. No IVT words or handler state are supplied.
The Eon vector-policy checkpoint explicitly marks its preceding title
setup/palette/library scheduler boundaries superseded. Their original
observer records remain unchanged; this flag only prevents the deterministic
Eon route from stopping at an earlier diagnostic boundary it already passed.

The IBM PC/PCjr scope and result details are documented by the RBIL entry
above. The IBM PC Technical Reference is the historical platform reference:
https://archive.org/details/IBMPC_Technical_Reference_1983.

### 2026-12-06 Deuteros Eon response-loop caller step

SDL rawkey events that pass through the Eon input-device callback model now
continue through one queued byte of the hash-locked title response loop. The
step validates the complete loaded title-stage image (SHA-256
`48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03`), the
10-byte gate at `$405c6` (SHA-256
`68ccbd8edf32800e43fe55c47356e162896b8500b01d2e9fd461191ba1760736`), the
60-byte caller/loop at `$40638` (SHA-256
`b47192ea229873ef1ae47f841d044393bfd3e7e1a7fc0ca92308a555c2eb84d0`), and
the original zero state word at `$1bf36` (SHA-256
`96a296d224f285c67bee93c30f8a309157f0daa35dc5b87e410b78630a09cfc7`).

For the first caller `$40638->$4063e`, response `$43` applies the exact
`EOR.W #$0101` state write and selects the repeated caller `$40662`. Another
`$43` at `$40662->$40668` exits to `$40574`; any other byte on that repeated
route records the original `$0f00` write intent to `$dff180` and stays at
`$40662`. A nonmatching byte at the first caller returns to `$40574` without a
state or custom-register write. Queue consumption and the Eon state update are
committed together; COLOR00 remains a separate Eon shadow rather than a RAM
cell. When a main-stage palette is already active, its entry zero and current
SDL frame are updated from the exact RGB4 word. The next `$40574` services are
not executed. SDL key-to-rawkey conversion and translation-table output remain
explicit Eon host policy; they do not establish original user-control
semantics or an observed callback invocation.

### 2026-12-06 Deuteros SDL cursor-key host mapping

The Eon host adapter now maps SDL3 physical cursor scancodes Up/Down/Left/Right
(`82/81/80/79`) to Amiga input.device rawkeys `$4c/$4d/$4f/$4e`. SDL3's local
`SDL_scancode.h` declares those scancode values at lines 185–188 (SHA-256
`d5e3bb25b523b61ed354189919f2bcb058f0f2fa08e0529ce8e21480937c8ca5`); the
reviewed FS-UAE v3.2.35 `src/include/keyboard.h` defines `AK_UP`, `AK_DN`,
`AK_LF`, and `AK_RT` at lines 86–89 (SHA-256
`01eac710274ff8577241f760ed8cb92a0f9bf73276c0c8bff1a7f04f8782dcd9`). The
corresponding mappings are in
`src/engine/deuteros_amiga_input_device_eon_event_adapter.cpp` and are tested
through the active title callback in
`tests/deuteros_amiga_exec_runtime_test.cpp`.

This establishes only the standard host physical-key to Amiga rawkey encoding.
The original callback's translation-table byte remains sourced from the
hash-identified title stage. Neither the accepted key nor its translated byte
is assigned a game-control meaning. The response-loop path still stops at
`$40574`; the outer timer/service continuation and a response-linked complete
title frame remain unverified.

### 2026-12-06 retained Deuteros v23 physical-input receipt revalidation

The current receipt verifier independently accepts the two retained visible
v23 captures at
`/Volumes/Extern-disk/cache-relocation-20261025/project-eon-tools/existing-game-captures/`.
The `deuteros-amiga-playability-v23-input-20261008-07` `run-status.txt` is
SHA-256 `58717a0aa96ba177c7cb5cb7de206cea006143f0e89f709f188bf241eff6d907`;
it records 22 delivered host events, 1,445 raw-PC records with 421 input
links, 2,049 title-display writes, and one complete 147-record zero-route
invocation. The `...-08` run-status SHA-256 is
`5da6e35f57330fcee56607e624d0e9bc6df43532aaa7b86acdef851e0971b598`; it
records 18 delivered events, 1,288 raw-PC records with 1,032 input links,
2,049 title-display writes, and one complete 147-record zero-route
invocation. Both runs identify the same English Amiga release SHA-256
`f4dc8dd1c27c5d389837783becd9b95ab09b78baf40e94e39e2b7e590e470e04`.

These are repeatable input-linked title-path observations, not a complete
input timeline or a captured post-input frame: the display sidecar reached its
2,049-write cap, and the receipts do not establish an accepted game action,
the meaning of the recorded FS-UAE action values, or a playable state. Their
raw output remains external; only receipt metadata is retained here.

### 2026-12-06 Deuteros save-disk archive identity correction

Two user-supplied ZIP members previously inventoried as Amiga ADFs were read
in place and hashed, with no files written from either archive. Their 901,120-
byte members have SHA-256 `e59a67eec0ad1c464df78ccf9af6b390e5f3c2f04cf26246d507475e1464d520`
and `19dcb795782ef2b34cd4aec7ff8f0f0abfb939093a35d597d7d01d6783b2e11a`;
the corresponding outer ZIP hashes are
`23b8e7af55a60833fe9d2ba9a7510de891949df87c1fa61cb8900c3fc4b39344` and
`143ca04670aa7ff7746795c08f7d2157b77c0cbd792f18db7ec6ac037687242f`.
Both members begin with the Microsoft Cabinet signature `MSCF`, declare a
364,999-byte CAB v1.3 payload with one folder and 25 file-table entries, and
do not have the `DOS` or `DEU` Amiga disk identifier. The file-table names
identify Windows Internet Connection Wizard components, not Deuteros saves.
These members provide no Deuteros save-state or runtime evidence.

`eon.inventory.classify` now requires a standard 901,120-byte size and a
`DOS` or `DEU` disk identifier before reporting `amiga-adf`; a misleading
`.adf` suffix alone remains `unknown`. The exact-signature inventory tests
cover both supported identifiers and this cabinet false-positive case.

### 2026-12-06 Millennium Eon title INT 9 scan-state input

After the admitted English DOS title has handed off and its Eon INT 9 vector
policy is active, `MillenniumDosTitleKeyboardEonCompatibilityService` accepts
physical SDL positions mapped to non-extended PC Set-1 make/break scan codes.
It requires the exact 7,022-byte `TITLES.EXE` identity
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`, the
52-byte handler at `$126a` (file offset `+$116a`, SHA-256
`ddffb23923176ab10e635128aa0f8e876c71df299689c77d9d28e0a5807e563d`), those
same bytes loaded in the active DOS segment, and IVT INT 9 pointing to
`CS:$126a`. Each accepted host event atomically stores 1/0 at `CS:$1a1c+scan`
and the low-seven-bit scan at `CS:$10d9`, matching the recovered local
handler effects. Extended SDL keys without a single-byte Set-1 form are not
mapped.

This is an Eon physical keyboard policy that applies only the two local
state stores. It does not invoke the saved INT 9 vector at `CS:$1266`, perform
8042/PIC effects, or create an original IRQ result. It does not assign game
meaning to a key or prove that a later native game routine consumes the
state. The active gameplay input path and playable Millennium state remain
unverified.

### 2026-12-06 Deuteros graphics.library sprite-vector ROM map

The supplied Kickstart 1.3 ROM was read in place from its ZIP member; no ROM
bytes were written or retained. The 262,144-byte image has SHA-256
`ee05862d8102a08436ac4056da7d549db31625c7d47b24dfb7b3c9a5c113ca53`.
Its `graphics.library` Resident tag is at ROM address `$fc53e4`; the resident
function table is passed to `MakeLibrary` from `$fcaba2` using the table at
`$fcb05a`. Resolving the standard six-byte negative library vectors against
that exact table identifies the routines used by Deuteros:

| Vector | ROM entry stub | ROM implementation |
| --- | --- | --- |
| `-$198 GetSprite` | `$fc9af8` | `$fceb80` |
| `-$19e FreeSprite` | `$fc9b06` | `$fcec72` |
| `-$1a4 ChangeSprite` | `$fc9b12` | `$fced5e` |
| `-$1aa MoveSprite` | `$fc9b24` | `$fced90` |

The entry stubs marshal the documented register arguments to those internal
routines. The ROM code shows that `GetSprite` depends on the library's sprite
availability and pointer tables, while `FreeSprite` updates those same
library-owned tables. `ChangeSprite` writes the supplied image pointer into
the `SimpleSprite` and enters the `MoveSprite` path. These routines therefore
cannot be reproduced by returning a guessed sprite number or applying only
the title's local descriptor stores.

For `MoveSprite`, the 20-byte ROM entry stub at file offset `$09b24` has
SHA-256 `4ac2d0f1e6f3be24bd9494cff32698e85d532243dbf76723c899869a08f921cd`.
It marshals D1, D0, A1 and A0 before calling the implementation. The exact
336-byte body at ROM address `$fced90` (file offset `$0ed90`) has SHA-256
`1bc86b399a3835867696e20518c5eed99a0e89042e3b19c453361618768bcbf2`.
It indexes the graphics.library sprite-pointer table using the
`SimpleSprite` number, updates that table, and calls the internal sprite-list
helper; that path may move a linked sprite recursively. It writes the
`SimpleSprite` coordinates, adjusts them using ViewPort fields, and composes
position/control words through pointers in the sprite and image structures.
Those effects depend on the live library table, ViewPort, `SimpleSprite`,
linked sprites and image storage. A result-only shim or two coordinate stores
would omit required state changes. The address and hashes were independently
checked against the user-supplied Kickstart 1.3 ZIP member in place; the ROM
bytes and decoded listing were not retained in the repository.

The exact Deuteros call sequence remains hash-bound in the title-stage record
above. A separate earlier bootstrap profile does construct the ViewPort at
`$12e12` as part of the `$12e00` view, with width 320, height 200, and a
RasterInfo link; those stores are recorded in the bootstrap layout section.
The active title-stage launch path currently validates the bootstrap profile
and copies the title image, but does not commit those ViewPort stores into its
owned native-memory image. Bootstrap structure plans are not evidence that
the same values reach the title-stage session, and library-generated writes
are still unknown. The Eon graphics capability also reserves an opaque
library token rather than constructing the Kickstart library state consumed
by these routines. The next native work must reconcile the two hash-bound
paths and materialize only caller-owned stores whose relation to the active
title session is proven. It must keep library-generated state explicit until
the exact ROM routine and inputs establish it. These records do not establish
a visible sprite, title interaction, or gameplay frame, and do not authorize
an emulator or fabricated OS return.

#### Deuteros sprite image window

The caller's image pointer at `$1ffe6` names a 64-byte window at ADF offset
`$7afe6` in clean system disk 1
(`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`). The
window hash is
`c09fe3ecd5dfb52b5806fd1960a47e920a025d10195e705c8d2703daf8c2bd39`. Its
first POS/CTL words are zero; the following twelve rows each occupy two
16-pixel bitplanes, consistent with the caller's height value 12 and the
documented 16-pixel `SimpleSprite` layout. This supports decoding the rows as
2-bit pixel codes with code zero transparent. The later `$ffff,$ff7f` pair
and trailing zero pairs remain opaque: their role in the sprite DMA stream is
not established, and the window crosses runtime `$20000` where bytes also
belong to code. This decode is not proof of display or sprite-list
initialization.

Kickstart 1.3's exact GetSprite body scans the library's availability mask
from slot zero upward for a `$ffff` request, sets the chosen slot bit, stores
the number in `SimpleSprite+$a`, and returns `-1` if allocation fails.
FreeSprite(0) clears slot zero and its pointer-table entry. ChangeSprite
stores its A2 image pointer in the SimpleSprite, then passes its X/Y fields to
MoveSprite. Although this bounds a possible Eon-owned slot policy and image
decoder, the active session still lacks verified GfxBase tables and a live
ViewPort. Any software sprite presentation must remain explicitly Eon-owned
and opt-in; it cannot be described as the original graphics.library or
chipset result.

#### Deuteros title selector dispatch table

The exact English title-stage image (SHA-256
`48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03`) contains
a 16-entry function-pointer table at runtime `$212b0` / ADF `+$7d2b0`. Its
64 bytes hash to
`f71930214971967fe53fa011505e94150ff1f6a733fa73c751cbb366e25fd98e` and
resolve to indices 0 through 15:
`0, $23f60, $36a8c, $36e60, $358b6, $38380, $39632, $20cfe, $210d4,
$25128, $24b00, $324d6, $32466, $30118, $35d86, $242d0`. Index zero is a
null pointer. The hash-bound caller `$22354..$2238f` (ADF `+$7d354`, 60 bytes,
SHA-256 `ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c`)
reads the selector identity from `$22292`, reads the table index from
`$2229e`, scales the index by four, and invokes a nonzero entry indirectly.
It returns immediately for a zero identity or zero index. For a nonzero pair,
it tests `$222be` at `$22364` and branches at `$2236a` to `$2237c` when that
byte is nonzero. The exact eight bytes `4a39000222be6610` hash to
`df65dd135c771039be157166af423ce8408dfde5c9d81255a10550469350af90`; the
static parser now checks the branch opcode and displacement as well as the
table-load and indirect-call shape. The clean title image has byte `$00` at
ADF `+$7d2be`, but the descriptor route can self-modify it at `$2267a`; the
initial byte alone does not establish its live value after that path. The
checked table and call sequence are exposed by
`parse_deuteros_amiga_title_action_dispatch_profile`.

#### Deuteros Eon-owned title pre-dispatch prefix (2026-12-07)

The Eon click path now models the caller's zero-`$222be` pre-dispatch prefix,
stopping before `$2238e` (`JSR (A0)`). It requires the complete hash-admitted
title stage at `$13000..$7f9ff`, the caller prefix `$22354..$2238d` (58 bytes,
SHA-256 `e543ac987121ca17ae7f082cfe31199278534bdf34558a50d4c9baec16d7f59d`),
the `$3f780..$3f7a5` helper, `$3fbf8..$3fcaf` descriptor routine, and
`$2021e..$2025f` local state path at their recorded hashes above. It also
requires selector identity/index to match the Eon hit-map result and live
memory, `$222be=0`, `$1c396=0`, `$3f752=0`, `$1ffd8=0`, `$1ffd9=0`,
`$3f7be=0`, and the selected descriptor row in active memory to match the
original title-stage bytes.

For the upper map, hit selection supplies `$3f77c=4`; the `$3f780` helper then
passes D0=`$17`, D1=`$0c` and row `$3f93c` (ADF `+$9a93c`, 14 bytes,
SHA-256 `3bda88ddb810ba4b51b9882e91c6ffcd078ecd304d880f91bacf25d99c2fcf19`).
For the lower map, `$3f77c=1` supplies D0=`$14` and row `$3f912` (ADF
`+$9a912`, 14 bytes, SHA-256
`700466801210b7bc0f52f676f6a7103b53bf47bb562f54782639fe8614ab242f`). Both
rows take the positive-pointer local path. The Eon-owned batch ORs `$000c`
into `$3f7be`, copies the exact selected row to `$3f7de` and `$3f7ec`, and
sets `$1ffd9=1`; `$2021e` returns locally because `$1ffd8=0`. The batch also
reports the table-resolved action target but does not execute it.

This is a hash-bound Eon compatibility policy over the active copied title
image, not an observation that the original caller executed or that the click
was accepted. The next boundary is the action target itself; target-specific
calls and effects remain unmodeled, so no game-start or gameplay claim follows.

The title's preceding mouse-position routine derives selector identity and
index values from the current `$1ffc8/$1ffce` coordinates and hit-map data.
The upper hit map at `$214d8` (ADF `+$7c4d8`, 38 bytes, SHA-256
`cf578644be98bd6cbbd3e3f3da8053d393b7d3cd111fb9ff02a320aa10821c78`) has
count 8, record pointer `$1301a`, and identity/index pairs `{1a,1}` through
`{1f,6}`, followed by `{04,7}` and `{08,8}`. The lower hit map at `$214fe`
(ADF `+$7c4fe`, 28 bytes, SHA-256
`4663b8959a0bc6828d5b907f2341f98cc779305068704d43a398ae0436af3562`)
contains 14 words beginning with count `$000d`; its remaining words are
`$000e,$000f,$0010,$0013,$0063,$000a,$000c,$0012,$000b,$0000,$0011,$0000,$0000`.
Both maps and the dispatch caller are now validated by the same static parser.

A complete linear M68000 decode of the exact ADF member was reproduced on
2026-12-07 to inspect the selector producer and its callers. The outer ZIP
SHA-256 is `7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533`;
the nested ADF SHA-256 is the clean system image above. The external listing
contained 162,970 lines and 5,271,382 bytes (SHA-256
`6c3390c40d8c5127fe5644845d6de2f50245b36c50c4de95abbd5e1f61f3bf9e`) and was
removed after recording these metadata. It is not retained or committed.
The coordinate-driven selector path at `$223f0..$2275c` reads the live mouse
coordinates, consults the two maps and additional descriptor records, and
writes selector identity `$22292` and index `$2229e`. Its visible motion
entry `$20118` performs bounded coordinate transforms and writes the selected
coordinates `$1ffc8/$1ffce`; the following `MoveSprite` call at `$201b6`
remains an explicit graphics-library boundary. This static decode confirms
the call relationship but does not establish that a specific menu selection
dispatches successfully at runtime or reaches gameplay. The coordinate-
selector body through its final branch at `$2275c` is hash-locked as 880 bytes
at `$223f0..$22760`, SHA-256
`82dadd8a4a30271e9051f57913a6281a9861c0ff5baa44f0b136443932ed922b`. The
SDL mouse callback still advances only the coordinate transform and stops at
`$201b6`; the Eon host runtime now invokes the separate bounded map service as
an explicitly owned pointer policy after motion or button-down and does not
claim that original control-flow edge. Its descriptor branch still requires
the initialized `$222b2/$222b6` pointers and complete read ranges.

The Eon bounded upper/lower map service models only the selector prefix and
never calls either unresolved helper or the outer indirect dispatcher. Its
write provenance is instruction-address exact: every admitted upper or lower
entry executes `MOVE.B #0,$20a13` at `$22404`; the upper branch writes
`$3f77c=4` at `$22414`, and the lower branch writes `$3f77c=1` at `$2250e`.
Those writes occur whether or not the resulting selector identity changes.
For a valid upper row, `$222a0` and `$2229e` are written at `$22446` and
`$22458`; valid lower rows write them at `$22542` and `$22558`. These index
writes also happen on the unchanged-identity RTS paths (`$22466` and `$22566`).
`$22292` is written only on an identity change: `$22468` for a valid upper
row, `$22568` for a valid lower row, and `$22504` when either row bound clears
a prior selection. In that invalid-row clear case `$2229e=0` is written
at `$224fe`, while `$222a0` is untouched; if identity was already zero, neither
index nor identity is written and execution stops at `$224fc`. The selector
source branch `$223fc` routes `X >= $61` to unresolved descriptor reads via
`$222b2/$222b6`; the service rejects that branch without effects. It stops
before `$3fbf8` or `$1fb9a` and never advances the caller before indirect JSR
`$2238c`. Static disassembly shows a direct outer selector branch:
`$223ba BCC` enters `$223f0` after the routine at `$223b2` reads `$1ffd4` and
shifts its low byte right by two. The registered input.device callback's
accepted rawmouse button path already writes `$1ffd4` in Eon's owned runtime
memory using the recovered two-bit qualifier transform; mouse-motion events
write coordinates instead. Thus the exact branch condition can be derived
from an owned word. The active title-stage session still does not own an
original next-PC continuation at `$223aa`, `$223b2`, `$223ba`, or `$223f0`.
The SDL motion callback `$20118` stops at `$201b6`, while the rawmouse button
callback returns at `$1f150` without a proven original edge into the outer
selector. The Eon host policy now independently maps SDL viewport coordinates
to the selector's owned coordinate cells and runs the hash-locked upper/lower
prefix; it does not claim or synthesize the original `$2238e->$223aa` return.
A real-media runtime test selects upper slot 0/index 1 at `(32,24)` and upper
slot 6/index 7 at `(32,64)`, whose table target is initializer candidate
`$20cfe`. A later bounded Eon policy now applies the exact zero-`$222be`
pre-dispatch prefix and stops before the action's `$2238e` indirect JSR. Index
7 is not proved to mean game start. Separately resolve `$222b2/$222b6` for the
descriptor route and admit the required initializer services. Map selection
and pre-dispatch state are not gameplay evidence.
The lower mask `$0bc1` activates slots 0, 6, 7, 8, 9 and
11; exact code sets the dispatch index to `9 + slot`. Only slots 0 and 6 yield
indices within the parser's verified 16-entry table. The local selector still
writes the exact values 16, 17, 18 and 20 for slots 7, 8, 9 and 11. The service
preserves those proven `$2229e` values while leaving `dispatch_target` absent;
it never reads an adjacent pointer or calls the table with those indices.

Table index 14 points to `$35d86` (ADF `+$90d86`). Its first `$80` bytes hash
to `90c17e735f55bc78fd0126244420ac60f2a143e87abccce2e4f7c4d1d4f5c000` and
set `$1be86=1`, call `$41170(1)`, `$41bb4($1f)`, and `$35df8`, then set
`$22d34=9` and `$222b2=$2201c` before calling `$3599c`. The hash-locked 512-
byte linear candidate at ADF `+$90d86` has SHA-256
`ccdecc0bc967985be59b8ed5e789f52caa6bb35cb13efd1a2891f8b0df9a01d2`; it is
retained outside the repository at
`/Volumes/Extern-disk/cache-relocation-20261025/project-eon-tools/deuteros-title-outer-loop-20261206/title-35d86.md`.
The called route has a retained return address: `$35d86` JSRs `$35df8`, which
calls `$35aae` and then reaches `$35d62`; `$35d62` reaches `$359e6`, whose RTS
can return to `$35d9e` in the original caller. Consequently the writes
`$22d34=9` and `$222b2=$2201c` are reachable only if the called route returns.
`$35aae` reads `$19d1e+$ef` and `$1be90`, then polls custom register
`$dff01f` bit 5 while issuing calls and writes. The Amiga Hardware Reference
Manual identifies `$DFF01E` as the read-only `INTREQR` register and bit 5 as
the vertical-blank interrupt request; its register map also allows byte access
to the appropriate lane, so the code's odd-byte read at `$DFF01F` samples that
low-byte bit. This resolves the register identity, not the live request timing
or the game's control flow. The register address and bit definition follow the
[Amiga Hardware Reference Manual, Appendix A](https://www.ikod.se/wp-content/uploads/2020/08/Amiga_Hardware_Reference_Manual_3rd_Edition.pdf)
and the [OCS custom register map](https://arisamiga.github.io/amiga-bootcamp/01_hardware/ocs_a500/custom_registers/).
An Eon synchronous no-op cannot safely stand in for that hardware interaction.
The state dispatch at `$35d62` and `$23e4e` still depends on
`$19d1e+$ef` and `$1be90`.
In the clean title-stage image, the four bytes at `$19d1e` and the 160-byte
table at `$1be90` are zero-filled, as are `$1be86`, `$22d34`, `$1a1c6`, and
`$1a126`. This describes the loaded image, not all later title code: the
action table's index 7 points to `$20cfe`, whose local initializer at
`$20d62` stores `$19dc6` in `$19d1e` and sets `$1be86` to one. The separate
hash-bound `$40536->$20cfe` call plan still stops for its typed return. A new
Eon-only branch can also be requested by the hash-locked title click path:
upper-map slot 6 at `(32,64)` selects table index 7, identity `$04`, and target
`$20cfe`, then passes the exact zero-`$222be` pre-dispatch prefix. The branch
revalidates the 60-byte action caller at `$22354..$2238f` (SHA-256
`ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c`), the
64-byte action table at `$212b0` (SHA-256
`f71930214971967fe53fa011505e94150ff1f6a733fa73c751cbb366e25fd98e`), and
the active selected identity/index/descriptor flags. It applies only the
local `$20e18..$20e69` prefix in a separate Eon memory fork and stops before
`$20e6a->$1fb9a`. The title action JSR is not executed, and the branch is not
merged into canonical runtime memory. This records a candidate continuation;
it does not prove that the original callback accepted the click or that it
starts gameplay. `$1fb9a` still requires unresolved selector-dependent data.
Index 14 remains a gated render/status transition, not proven game start or
gameplay; its custom-register wait and object prerequisites remain unresolved.
Do not initialize these cells by policy or invent the hardware result.

A complete-linear read-only disassembly of the initializer and its adjacent
local routines was generated from the exact clean English Disk 1 ADF in
memory; the report is external at
`/Volumes/Extern-disk/cache-relocation-20261025/project-eon-tools/current-turn-20261207/deuteros-20cfe-callee-audit-20261207.dis`.
The verified ADF SHA-256 is
`6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38`; runtime
addresses map to ADF offsets by `+$5b000`. The 104-byte `$20cfe..$20d65`
initializer prefix hashes to
`ed9b6fe66a8c55c46eb32cf367b6c3066ae7cc8bad91c0eb666f8b7c0e3d3a72` and
calls `$20e18`, `$41170`, `$41bb4`, `$3f7a8`, `$3fbf8` twice, and `$20cba`
before its local tail at `$20d62`. Its zero `$20a0e` route then calls `$20bf2`
and jumps to `$22bca`; the alternate route returns at `$20dfc`. This is static
control flow only. It adds no active-runtime register values or call returns.
In particular, the `$41170`, `$41bb4`, `$3fbf8`, `$20bf2`, and `$22bca`
effects still need to be sourced from the exact current runtime state or
explicitly admitted compatibility services before the `$20cfe` boundary can
advance.

#### Millennium DOS Eon P00 post-record continuation (historical Dec 6–7 check)

For English DOS release SHA-256
`e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123` with
explicit EGA640, the Eon-owned P00 codec writes 64,000 pixels to its owned
buffer at runtime `$4124:0000` and verifies SHA-256
`85ec11c9f943672df2ba2a4e2837ce1f3158d61648ec07bcdc84b381bd24f4ee`. It then
validates TITLES.EXE bytes `$1488..$149e` (file `+$1388`, 23 bytes, SHA-256
`7967c8650f118732cc5c884ea6d332a8dbe6dc060e5736088e7b5d0f1fb081ad`) and
selects the EGA640 first-header boundary at `$14f0`. The runtime reads the
bounded header operands only when their segmented addresses resolve into the
exact loaded TITLE.LIB bytes and match owned runtime memory. A 2026-12-06
trace recorded a later `$13aa` wait at `$6546:0003`. With the owned library
base `$60c5`, that far address aliases `TITLE.LIB+$4813`, the directory pair
`$0006/$0000` for P00; the bytes are present in the hash-verified loaded
allocation. A fresh 2026-12-07 CLI recheck with EGA640 and each startup input
`0`, `1`, and `2` instead stopped at `$13aa` before reporting a P00 codec
output. The current native continuation has not established that the P00
directory entry is the descriptor-loop item requested at this caller state.
All three runs report `WAIT=FAR-WORDS @$13aa SRC=$6546:3 WIDTH=2`; no later
directory entry, display, or gameplay is inferred. This Eon-owned path does
not claim that the original decoder returned. The later Dec 7 integration
below supersedes this earlier stop.

#### Millennium DOS Eon EGA640 descriptor continuation (2026-12-07)

For the same English DOS release and explicit EGA640 profile, the setup
integration transfers the Eon fixed nine-read `TITLE.LIB` checkpoint into the
native title session only after verifying the admitted library hash,
allocation size, bounded destinations, all 18,907 returned bytes, and exact
directory relocation writes. The initial caller `$6546:0003` resolves to file
offset `$4813` within that owned prefix and reads pair `$0006/$0000`.

The Eon P00 decoder writes 64,000 indices to `$4124:0000`, hash
`85ec11c9f943672df2ba2a4e2837ce1f3158d61648ec07bcdc84b381bd24f4ee`. Its
mode-four planar continuation uses the P00 record at `TITLE.LIB+$0006` and the
exact lookup table at `+$291d`; later descriptor entries use their own
hash-verified records and tables. The corrected owner transition completes
the loop through index 37. A bounded CLI diagnostic (`--native-step-diagnostics-json`,
EGA640, recovered startup input `1`) reports 130 native steps and stops at
`TITLES.EXE:$0127` for private INT `$91`, function `$0013`. This proves the
Eon-owned startup and planar transforms reached that call. It does not prove
the private service returned, SDL presented the planes, or the game accepted
input; no original hardware result or user input was synthesized.

#### Millennium DOS Eon EGA retrace and function-six continuation (2026-12-07)

The EGA640 function-$0013 wait now has a generation-scoped Eon host-clock
path. It runs only for the exact English EGA640 driver
(`EGA640.BIN`, 4,632 bytes, SHA-256
`ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a`) and the
owned title boundary at `$1937 -> $0122 -> INT $91` function `$0013`. The
50 Hz SDL host scheduler supplies one explicitly Eon-owned status pair per
eligible tick: `$03da` reads at `$0d3a/$0d3f` with bit `$08` clear then set.
Those samples are not original VGA observations. A typed function-$0013
session executes the admitted EGA path and IRET; stale generations, repeated
ticks, and malformed status transitions are rejected.

The hash-verified `TITLES.EXE` wrapper is the full file identity
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`; its
file span `[$0022,$002f)` (runtime `$0122..$012e`, 13 bytes) has SHA-256
`5d17daad68e9062dc6852ae76740db4afdcb81555ba9fb7d15d4e4aa8d088175`. It
pushes DS/SI/DI/BP/ES, invokes INT `$91`, restores those registers, and RETs
to `$193a`. The title session records the Eon result separately from observed
AX/FLAGS and leaves stack bytes unmodeled; only the byte-verified wrapper's
balanced stack delta is recorded. The runtime now continues into the first
dynamic `$193a` draw-helper iteration but does not render a frame or gameplay.

The EGA640 function-six continuation first covers driver
`[$091a,$0959)` (file offset equals runtime address, 63 bytes, SHA-256
`d490f193d033de16a62768c71e2fcd6b5d431c847b17bf3f15ba466f13aebc61`). It
accepts the completed `$0678` lookup outcome and typed descriptor reads,
models the carry cleanup, derives `$01c5/$01c6` writes and DI, and selects the
aligned `$0959` or clipped `$0a5d` path. On the aligned path, a second
hash-bound session reads the three actual stack words consumed by `$095b`,
`$0962`, and `$0963`; computes source/destination row advances; and models
the `$0975..$098c` mask cleanup when selected. It then verifies and consumes
the saved FLAGS word at `SS:$d9e2`, applies POPF, and follows JNZ/TEST through
the active branch (`$09fe`, `$09e0`, or `$099a`). For English EGA640 media,
the native model executes the admitted full-byte path from `$099a` to its
`$09fd` RET and records bounded EGA plane writes. The combined
`[$091a,$099a)` span is 128 bytes with
SHA-256 `b3fea4bcc79dc3533edc20e148b0edee22e92de736c8497ec8c4bc54c03068b6`.
Mutable driver locals and descriptor/source bytes remain runtime inputs; no
RGBA frame is inferred from planar transform hashes.

The next caller row selects the EGA640 unaligned route at file/runtime
`$0a5d`. Its bounded transfer span `[$0a5d,$0b2e)` is 209 bytes with
SHA-256 `eebda597796fd3b5528fe6f1700589ca28f7cfb91c3d06ae7690c82df6fa5e7e`.
The hash-verified 16-bit disassembly shows a sequencer map-mask write through
`$03c4`, graphics-controller bit-mask writes through `$03ce`, and
`XCHG AL,[ES:DI]` read/write cycles. The runtime now derives the owned row-two
descriptor, verifies the first map-mask and bit-mask writes, then applies the
first edge XCHG at `$0ae4` to initialized EGA planes. It derives the
interior-loop counter from the owned width, X phase, and validated edge masks,
writes GC8=`$ff` at `$0af0`, and applies all three full-byte XCHGs at `$0af8`.
It applies the trailing edge at `$0b10`, then follows the hash-bound row and
plane epilogue through `$0b2e` and the register-restore sequence `$09ec..$09fc`
(17 bytes, SHA-256
`db39761947b81d8f6d85b90fd861d2c0895ffd77282513ff2a18f922759c5f76`). For
the admitted direct-media title caller this completes 23 rows across four
planes, with 455 repeated XCHGs after the initial selected-plane row, and
returns to `$09fd`. These are bounded Eon memory and control-flow effects; they
do not establish original VGA equivalence or a visible reference frame.

A separate entry-state session now validates the exact subspan
`[$0a5d,$0aae)` (81 bytes, SHA-256
`61a196e38a2397c789ca0c7fcacdbae279d2bc2c284190078a8ed8f47ec7725d`). It
reads the four caller stack words already owned at SS:`$d9dc..$d9e3`, checks
them against the descriptor and prepare outcome, and derives the unaligned
register state through `$0aae`. Its outcome includes the edge masks, plane
bitmap test, row height, source/destination advances, and per-row interior
loop bound. It produces no pixel writes and stops before the `$0aae` branch's
selected-plane body.

The next admitted instructions at `$0b14..$0b2e` are the unaligned routine's
row and plane epilogue. `$0b14..$0b16` pop AX, DX, and BX saved by the three
pushes at `$0ac1..$0ac3`; `$0b17/$0b19` advance DI/SI, `$0b1b/$0b1c` decrement
BP and may branch back to `$0ac1`. Once BP reaches zero, `$0b1e..$0b21` restore
CX/SI/DI/BP, `$0b22` advances SI by the code-local plane stride at CS:`$01c3`,
and `$0b27..$0b2e` shifts/tests CH to select the next enabled plane or return.
The preceding hash-bound entry session now verifies the caller stack words at
SS:`$d9dc..$d9e3` against the descriptor and prepare outcome, derives ES/DS/BX/
SI/BP/DI/CX/DX through the `$0aae` plane test, and records the selected plane,
mask state, and bounded row/interior loop counts. The words pushed at
`$0ac1..$0ac3` can therefore be derived as shadow values from that state; they
are not missing caller inputs. The runtime now models the sequential
push/pop effects, BP row iteration, and `$0b22..$0b2e` plane selection using
these shadow values and validated source/destination bounds. It preserves the
exact write-mask behavior and records per-operation plane and row indices;
unsupported dimensions, masks, or spans remain rejected.

Eon's EGA mode-set path now also owns the documented mode-$0e video-memory
clear: AH=$00, AL=$0e has bit 7 clear, so four 16,000-byte planar surfaces
are initialized to color index zero before title drawing. The
`MillenniumDosVirtualVgaEonCheckpoint` labels this as an Eon mode-set effect
and reports 64,000 initialized bytes; it does not claim an observed BIOS
write. The rule and mode dimensions are specified in *EGA/VGA: A Programmer's
Reference Guide*, Function Call 0, and *System BIOS for IBM PC/XT/AT Computers
and Compatibles*, INT 10h AH=00h; [reference guide, mode-set contract](https://www.vtda.org/books/Computing/Programming/EGA-VGA-ProgrammersReferenceGuide2ndEd_BradleyDyckKliewer.pdf#page=20),
[Phoenix BIOS reference, mode-set effects](https://www.vtda.org/books/Computing/Programming/SystemBIOSforIBMPC_XT_ATComputersandCompatibles_Phoenix.pdf#page=232).
This establishes destination preimages for every plane. The separate mode
profile and latch primitive below cover documented register defaults and the
explicit XCHG operations reached by the current bounded runtime path.

The Eon virtual VGA checkpoint now carries a separate compatibility profile
for documented mode-$0e state: sequencer map mask `$0f`, sequencer memory mode
`$06`, graphics-controller registers 0 through 5 at their documented zero
defaults, and graphics-controller miscellaneous register `$05`. GC7 remains
unknown because it is irrelevant to read mode 0, and GC8 remains unknown until
the title writes its bit mask. The title's `$08ce` output updates the modeled
GC3 value. These values initialize Eon's compatibility state; they are not
claims about observed BIOS port writes. The current row-two path verifies its
first map-mask and bit-mask writes and applies the edge byte plus the complete
three-byte interior loop and trailing edge to the selected plane; the other
plane iterations remain open.

An isolated native primitive now models one `XCHG AL,[ES:DI]` at the exact
hash-admitted driver sites `$0ae4`, `$0af8`, or `$0b10`. It requires known
graphics-controller registers 0, 1, 3, 4, 5, 6, and 8, a known sequencer map
mask, and initialized destination bytes in all four planes. It loads all four
latches from that preimage, returns the selected read-map byte in AL, applies
write-mode-0 rotate, set/reset, logical-function, bit-mask, and plane-mask
semantics, then commits only enabled planes. The driver-profile test covers
masked writes, set/reset, rotation, XOR, unknown registers, missing preimages,
mode rejection, altered driver bytes, and destination bounds. The active
runtime derives inputs for the first operation at `$0ae4`, then derives the
three-count `$ae8` loop from owned width/phase and edge-mask state, applies the
full-byte GC8 mask, executes three interior XCHGs at `$0af8`, and applies the
trailing edge at `$0b10`, stopping at `$0b14`. Later plane iterations are not
yet modeled.

A bounded first-operation session now validates the full driver and this
routine-span hash, reads the two initialized source bytes at the supplied
segment:offset, forms the little-endian word used by `SHR AX,CL`, and executes
one of the three exact XCHG sites through the latch primitive. It returns the
next instruction address (`site + 3`) and marks that point as an explicit
boundary. Its inputs are caller-owned shift count, source and destination
addresses, and known VGA registers. The active runtime derives the first site's
inputs from its owned descriptor and hash-bound instruction prefix, applies
the corresponding register writes, and executes one edge XCHG at `$0ae4`.
The continuation derives the three-count `$ae8` loop, applies GC8=`$ff`, and
executes all three interior XCHGs at `$0af8` and the trailing edge at `$0b10`,
stopping at `$0b14`. The remaining plane iterations are not yet modeled.

#### First EGA title draw caller: owned function-six boundary (2026-12-07)

The Eon host-tick return is now connected to the first caller iteration
`$193a->$1917->$18f9->$1712`. It reads only the active hash-admitted English
`TITLES.EXE` image (7,022 bytes, SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`) and
current Eon COM memory. In this active-runtime case, owned `CS:$1181` and
`CS:$18f7` are both `$0000`; the Eon COM compatibility PSP owns `$cd` at
`CS:$0000`. The hash-bound `$18f9` selector therefore reads `$cd`, masks it to
`$0d`, and increments it to selector `$0e`. `$1712` computes displacement
`$0e * $0170 = $1420` and writes it to owned `CS:$1341`.

The first `$1917` iteration sets `SI=$1768`. The hash-bound `$1712..$1767`
helper preserves SI and jumps directly to `$174a`, bypassing `$1745`'s
separate `CS:$170c+AX` lookup. The reached two-word row is therefore the first
entry in the loaded executable's table at file `+$1668` / runtime `CS:$1768`:
60 bytes, SHA-256
`9c40c1fa63248237383703aa0aaf6659630e8d4fb48bc6ddd1c633ed4d26846f`. The
native caller verifies the exact table identity and the reached row against
owned COM memory, copies its words into `CS:$1351/$134f`, then reads the
already-owned descriptor dimensions at `CS:$1357/$1359` and copies them to
`CS:$133d/$133f`. `CS:$2b2c` remains uninitialized but is not read on this
first caller path. No `TITLE.LIB` bytes are substituted.

With both owned dimensions present, the caller now stops immediately before
`$1764`, the private INT `$91` function `$0006` call. The Eon COM contract
establishes `SS=CS=$3000`; hash-bound `$1b80..$1b8b` sets `SP=$da00`, and the
owned `$1aa0=$da00` return word corroborates that baseline. Counting the
verified CALL/PUSH/POP/RET sequence from `$1c25` through `$1764` derives
`SS:SP=$3000:$d9f8` before CALL `$0122`. The five wrapper pushes and three
INT-frame words place the Eon dispatcher entry at `$3000:$d9e6`. The checkpoint
and real-media test now record these values. They describe Eon's compatibility
stack only; stack bytes remain unmodeled, and this does not establish historical
DOS equivalence. Eon continues only through the typed, byte-proven function-six
path described below; it does not invoke the original DOS private service. After
the first plane copy, a separately labelled Eon shadow-stack step validates the
exact 19-byte EGA dispatcher prefix, the 13-byte title INT `$91` wrapper, the
`$1712..$1767` helper, and the `$1917..$1930` loop. It computes the balanced
return chain `$09fd RET -> $0012 IRET -> $0129..$012e wrapper -> $1767 RET ->
$1929`, without reading or writing original stack bytes. From the verified
`PUSH CX`/`PUSH SI` at `$191f/$1920`, it then derives the first loop-tail state:
shadow words SI=`$1768` at `SS:$d9fa` and CX=`$000f` at `SS:$d9fc`; after
`POP SI`, `POP CX`, `ADD SI,4`, and `LOOP`, row two begins at `$191f` with
SI=`$176c`, CX=`$000e`, SP=`$d9fe`. This is Eon control-flow provenance, not a
guest stack observation. The Eon tick resolves the first row from the
hash-bound table at file `+$1668` / runtime `CS:$1768..$17a3`, runs its typed
function-six path, and records the row checkpoint. Its copy writes 92
initialized bytes per plane. The next table row has X=`$002e`; the exact EGA
alignment prefix branches to `$0a5d`. Eon commits the first row, verifies the
unaligned register writes, and completes the bounded row/plane loops for this
caller (23 rows by four planes). It restores EGA registers at `$09ec..$09fc`
and reaches `$09fd`; the direct-media test checks 92 plane-rows, 455 repeated
XCHGs, and all 15 title draw records. This is bounded Eon title rendering,
not original VGA equivalence, a reference-captured complete frame, or playable
gameplay.

The active Eon boundary now also requires the exact English EGA640 image
(4,632 bytes, SHA-256
`ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a`), the
19-byte common INT `$91` dispatcher prefix at file/runtime `$0000` (SHA-256
`a7d507882cf6bfe5b51db64b2dfb3ea8dd66f9d032b52622af2edac0a5ba81aa`), and
the function-six table word at `$002c` resolving to `$08a6`. For AX=`$0006`,
the dispatcher doubles AX to `$000c`, calls `[DS:$002c]`, and the handler enters
at `$08a6`; the active title boundary records this resolution. The Eon path now
continues through the hash-bound clipping reads at `$08a6/$08b0`, sourcing
descriptor width from `$1359` and X from `$1351`. Any proven width clip is
committed only to cloned Eon runtime memory. It then reads the owned attribute
byte at `$135b`, derives the `OR AH,AH` flags for the Eon stack contract, then
executes the Eon-owned `OUT $03ce,AX` in the virtual VGA service. The checkpoint
stores only graphics-controller register 3 as known and labels its value and
write as Eon-owned; it does not claim original VGA state. The same runtime
tick now continues through the exact `$08cf..$0908` prepare prefix: it reads the
descriptor's source far pointer and dimensions from initialized Eon memory,
applies the derived PUSHF/stack writes and byte-count write, then executes the
hash-bound `$0908` call and `$029a` return using the owned stack word. The
checkpoint records the resulting source address, dimensions, row offset, and
stride, then follows the hash-bound `$090b..$091a` caller into `$0678`. It reads
the driver-local threshold and lookup cells, balances the helper's stack, and
continues through `$091a..$0959` until carry cleanup, aligned setup, or the
clipped route is selected. The active aligned route follows the owned stack
through `$0959..$099a` and records the lookup-derived destination segment,
descriptor-backed source segment, DI, computed row advances, and actual
branch. It stops before the selected VGA register or pixel-transfer path. No
rendered frame or gameplay parity is claimed.

#### EGA640 aligned full-byte continuation disassembly (2026-12-07)

The exact user-supplied `EGA640.BIN` remains read in place at
`~/.projecteon/millennium-return-to-earth-2-2/EGA640.BIN`; its size is 4,632
bytes and SHA-256 is
`ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a`. NDISASM
3.02 was run directly on that file with `-b 16 -o 0x0000`. The complete raw
listing stays outside the repository at
`/Volumes/Extern-disk/cache-relocation-20261025/project-eon-tools/current-turn-20261207/EGA640-BIN-full.disasm`;
it has 2,097 lines and SHA-256
`505f10049b522ffdaafc458709281f97bd74f1be02fd347280f4f03f9e74d8d3`.
The observed aligned full-byte branch enters `$099a`. Instructions
`$099a..$09df` save registers, program sequencer/graphics-controller state,
perform masked or `REP MOVSB` copies, advance SI/DI, and repeat the row loop
using BP. `$09e0..$09eb` advances the source plane and tests CH before looping
back to `$0993`; `$09ec..$09fc` restores EGA registers and returns. This
confirms `$099a` is a real graphics-copy routine in the driver; the earlier
listing from `TITLES.EXE` was from the wrong module and is not evidence about
this address.

The Eon runtime now executes only the observed active aligned full-byte case:
`first_mask=$ff`, `second_mask=0`, graphics function 0, plane-control mask
`$0f`, destination `$a000`, and driver branch byte `$0f`. It follows the
disassembly's `CH=1,2,4,8` map-mask sequence, copies the observed 4 bytes by 23
rows per plane from initialized DOS source memory, applies the destination and
source row advances, then reaches the `$09fd` RET. The 368 writes are held in
four bounded 16,000-byte Eon planar surfaces, with 92 writes per plane. A
real-media regression checks this count in runtime memory. The SDL Original
view now composes known four-plane pixels with the admitted Eon RGB6 palette;
pixels without four initialized plane bytes stay transparent over the existing
original title presentation. This is a proved partial title blit, not a
complete 640x200 frame or gameplay. The masked-edge paths, other function-six
branches, complete title-plane initialization, and game input remain open.

#### Hash-bound EGA640 aligned mask and plane selection model

The Eon `$099a..$09fd` model now also follows the first/last-byte bit masks and
the per-plane selector tested at `$0993`. Its row-span length must agree with
both source and destination row advances; the copy count must match the
disassembly's optional trailing masked byte. A masked destination byte is
combined with its source only when the prior Eon-owned plane byte is known.
When that preimage is unknown, the model records an unresolved masked write
and leaves the destination uninitialized. Plane bits absent from `$0193` skip
their source reads and destination writes, matching the `$0993->$09e0` loop.
The direct-media regression uses the exact hash-admitted EGA640 driver and
checks masked edges, skipped planes, and unknown destination preservation.

This section records the aligned `$099a` route and its independent mask
coverage. The active Eon startup also models the separately documented
unaligned `$0a5d` route; neither path claims original hardware observation.
Other clipped branches, reference-frame comparison, title-frame completeness,
and gameplay remain unproven.

Current EGA640 status: the admitted aligned and unaligned caller paths execute
the bounded register/pixel operations, restore EGA registers, and complete all
15 title draw records; initialized four-plane pixels are composited in the SDL
Original view. This is Eon-owned runtime output, not historical DOS/VGA
observation or gameplay parity. Clipped/alternate-mask cases and
reference-frame comparison remain open. The active DOS playability boundary is
the private INT `$91` input/action path and its connection to gameplay.

The Deuteros action path remains blocked by a separate evidence gap. Although
title code contains an initializer at `$20cfe/$20d62`, no current runtime-owned
startup stage executes it before the selector action reads these cells. The
clean image's `$1be90..$1bf2f` table remains zero-filled. The candidate
`$22bb4` call still lands inside an instruction under the admitted load map.
Do not synthesize these objects or execute/stub that target. Resolve it with a
trusted PC/exception and byte/write chronology around `$22bb2..$22bb9` and the
first reads/writes of `$19d1e` and `$1be90`.

#### Deuteros Amiga v26 visible startup boundary (2026-12-07)

The external schema-36 capture
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v26-20261207-01/`
verifies against recorder SHA-256
`06ce96eb793f65ea29b73e329caec9e366b55b52ad6a4f5ef566951995f189ab`.
Receipt SHA-256 is
`8e8645d8097b288e215b8f656dea43f46d063f1a12e10b48f94454e5fc2de620`;
48 successful host-to-core delivery rows hash to
`e3559eb4d3858abe07c22229628f39c13703dc901c8c493168dd505d4e81ab7d`.
The bounded Exec sidecar hash is
`6366e85549076d288f8e453e70d18e8da27f20ce393d3da50836dbda9b72ae6c` and
records pre-instruction PCs `$40450`, `$4045e`, `$4046c`, `$1ed80`, and
`$1ed8c`. The bounded VBL sidecar hash is
`1ec04699fc815f51c64933fda412c28aff2ff6472684ee0b8b4e6cdae0a22398`; its
single read is at `$2143a` from `$dff01f`. No raw-PC, selector, or title-display
sidecar was produced. The visible capture reached the English selector and
Disk 2 prompt, accepted the visible disk change and Return, then showed a
black display until the 240-second timeout. The verified machine sites and
host deliveries do not establish guest acceptance or a playable main stage;
the black display's cause remains unknown. Original archives were mounted
read-only and their pinned identities remained unchanged.

#### Deuteros Amiga v27 OpenLibrary return (2026-12-07)

The external schema-37 capture
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v27-20261207-01/`
passes receipt verification against recorder SHA-256
`446658488ed2ac0c8f8433b6d57769496e6e094cc834faa522c18c201b7ff05e`.
`run-status.txt` hashes to
`d0ed83fd05401c7ff7b31c702854a3672ebb4ce2763372a985c523c78a11aeac`.
The host-input receipt has 26 delivered rows and SHA-256
`3eb2dd363f55b02976049416c9b860745513e8d2ed9fd82691f2854759a4a78f`.
Original Disk 1, Disk 2, and Kickstart archives were mounted read-only and
matched their pinned hashes.

Return was sent while the animated logo was visible and no prompt was shown,
contrary to the prompt-only input constraint. The receipt is therefore only a
delivery diagnostic and this capture cannot support an input-driven route or
gameplay claim. The `$1ed90` CPU observation remains a bounded startup
measurement; use a fresh compliant capture before relying on its input path.

The six-record Exec sidecar hashes to
`6b3ec6e1251b5a2cd692f11a036bf8d1c79772142fd023c24a55c8616fe26980` and
observes `$40450`, `$4045e`, `$4046c`, `$1ed80`, `$1ed8c`, and `$1ed90`. At
`$1ed90`, the instruction after the Exec vector call, it records
`D0=$00c01e1e` and `SR=$0000`. The nonzero return is consistent with the
OpenLibrary success path; the zero-result loop site `$1edf6` was not observed.
The single VBL-read record hashes to
`6d38877c3c14ecb4cd1f5fba93c5bfba37408433534d9aa3d39c76a139fa6a70`. The
capture produced no raw-PC, late-input, selector, or title-display sidecars.
The visible view showed the animated Deuteros logo during the startup attempt
and was black after capture; the run timed out at 240 seconds (exit status
124). These observations do not establish a complete title screen, accepted
game action, or playable state. Keep the receipt and full capture external.
The existing native boundary can consume this return value and advance the
byte-proven local path through caller `$40472` to `$1eda6`. The next recorder
should add only a guarded pre-instruction observation of the longword read
from `$12ff4` at `$1eda6` (opcode `$2039`), then stop before the custom-chip
boundary at `$40498`. This can supply the graphics-base input to the existing
bounded display setup but does not admit the out-of-prompt key or establish a
playable interface.

#### Deuteros Amiga v28 no-input display-base probe (2026-12-07)

The external diagnostic-no-input run at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v28-20261207-03/`
used the pinned v28 recorder (61,988,744 bytes, SHA-256
`1344c322c33e97fb7ea47537c93a567ae2b2e970f9872e2677aa91f5d8c7a3be`). The
read-only original archives passed the runner's before/after identity checks,
and the views were unmounted during cleanup. The visible VNC screen showed
only the animated credits/logo sequence; no language, disk, or continue prompt
appeared, and no host input was sent.

The 77-byte `vblank-read.txt` hashes to
`6d38877c3c14ecb4cd1f5fba93c5bfba37408433534d9aa3d39c76a139fa6a70`. Its
single record is at `$2143a`, reading `$dff01f` at cycle `33919471616` with
value `$80`. The Exec-boundary and host-input sidecars are absent. The runner
rejected the capture (exit status 2) because it did not observe the required
`$1eda6` longword read from `$12ff4`; accordingly, no `run-status.txt` receipt
was produced. This is not an admitted schema-38 capture and does not establish
the OpenLibrary return, display-base value, title menu, or playable state. The
next evidence step remains reaching `$1eda6` through prompt-compliant visible
input; do not infer or inject the missing value.

#### Deuteros Amiga v28 visible title-input probe (2026-12-07)

The external attempt at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v28-20261207-04/`
used the same pinned v28 recorder. On the visible animated title logo, one
Return and one Space were sent manually, each followed by a screen check. The
image remained on the logo; no language selector, disk prompt, or game screen
appeared. The host-input receipt has six recorder delivery rows and SHA-256
`46a13da7c78cf76b6b743f9e4d5cd5a574e4105ae70d32e43aadee59b36a92aa`. The
77-byte VBL sidecar repeats the one `$2143a` read of `$dff01f` at cycle
`33919471616`, value `$80` (SHA-256
`6d38877c3c14ecb4cd1f5fba93c5bfba37408433534d9aa3d39c76a139fa6a70`). The
Exec-boundary sidecar is absent. The runner rejected the attempt (exit status
2) because `$1eda6` did not read `$12ff4`; it produced no `run-status.txt`, so
this is not an admitted schema-38 receipt. The host-input rows prove delivery
only and do not establish guest acceptance or a game action. No playable
state is established.

#### Deuteros Amiga v28 visible game-screen capture (2026-12-07)

The external physical-input run at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v28-20261207-05/`
used the pinned v28 recorder (61,988,744 bytes, SHA-256
`1344c322c33e97fb7ea47537c93a567ae2b2e970f9872e2677aa91f5d8c7a3be`). The
45-second visible focus period and 600-second realtime capture completed;
the schema-38 receipt was verified. Its `run-status.txt` SHA-256 is
`842ac536560f5cb3068d4aa2a4b9a20035e2687489be538952d7b49b55985ae1`.

The visible sequence was the animated logo, the English/French/German
selector, “Please Insert Deuteros Data Disk Into Drive DF0”, and “Press Any
Key When Ready”. A held left-button drag on the visible logo reached the
language selector. `1` was sent only at that selector, F10 only at the data
disk prompt, and Return only at the continue prompt. The subsequent visible
frame showed the Deuteros game scene with its “THE SUN” label, left-side
controls, and status panel. A click on one left-side control did not produce
a clearly visible change; the capture does not prove an accepted gameplay
action or interactive playability.

The bounded 36-row host-input receipt SHA-256 is
`eee656a820f542c0fe7031aa675a2742c8737d187a484a0f83abcdc25a53914c`. The
1,057-byte Exec-boundary receipt has SHA-256
`a18bf104c22b4ed911988460277ee4622ac7b74aae9a7012d1cd41152a155c30` and seven
ordered pre-instruction records through `$1eda6` opcode `$2039`. That genuine
read loads `$0000ab00` from `$12ff4`; the earlier `$1ed90` record has
`D0=$00c01e1e`, `SR=$0000`. The 77-byte VBL receipt records one `$dff01f`
read at `$2143a`, cycle `33919471616`, value `$80`; its SHA-256 is
`6d38877c3c14ecb4cd1f5fba93c5bfba37408433534d9aa3d39c76a139fa6a70`. The
raw-PC sidecar is absent. Original archive identities passed the before/after
checks and read-only views were unmounted during cleanup.

The value `$0000ab00` now has admitted real-capture provenance for the
existing native `observe_deuteros_amiga_title_display_base` path, which models
the hash-bound local setup through `$40498`. The capture does not establish
that next boundary's hardware writes, a complete native frame, accepted game
input, or playability. Full capture data remains external.

#### v28 repeated control delivery (2026-12-07)

The second fresh physical-input capture is external at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v28-20261207-06/`.
It uses the same pinned 61,988,744-byte v28 recorder, SHA-256
`1344c322c33e97fb7ea47537c93a567ae2b2e970f9872e2677aa91f5d8c7a3be`, and
the same schema 38 `$1eda6` observation: runtime `$1eda6`, opcode `$2039`,
absolute-long source `$12ff4`. The run-status SHA-256 is
`6a5c6a244f91c6c9212ed27b9af163c82701b012e6ba3dd6fb7df7da61b0be78`.
Its 1,454-byte 28-row host-input receipt has SHA-256
`78d3ba5df692921ddd56160333726c04644607e9ab1318e30fd3e65e82f98261` and
verifies as physical event delivery. The 1,057-byte seven-record Exec receipt
hashes to `6054f7c6fe72d6b280972e937783ed0cdb8ee957541bd92f909b83f9bc8772d7`;
the 77-byte one-record VBL receipt retains hash
`6d38877c3c14ecb4cd1f5fba93c5bfba37408433534d9aa3d39c76a139fa6a70`.
The raw-PC, title-display, late-input-PC, and late-display sidecars are absent.
Visible VNC showed the “THE SUN” scene during delivered clicks without a
clearly attributable state transition; the changing score field is not
attributed to those inputs. Disk 1, Disk 2, and Kickstart hashes after capture
match their pinned before-run values exactly. This evidence proves neither
callback execution nor click-to-action mapping. Keep it external and retain
the game-action boundary as unresolved.

#### v28 third visible-control probe (2026-12-07)

The external schema-38 run at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v28-20261207-08/`
was verified with the current `verify_capture_receipt.py`. Its run-status
SHA-256 is `2d149d5222b4b9bd7817d8f876845c81e7a2914396447f20b0d514fa022e136a`.
It used the reviewed 61,988,744-byte v28 FS-UAE recorder (SHA-256
`1344c322c33e97fb7ea47537c93a567ae2b2e970f9872e2677aa91f5d8c7a3be`) and
the exact read-only English Disk 1, Disk 2, and Kickstart archives. The
24-row host-input receipt SHA-256 is
`941a0f438eb4fc5ca2ffce928b665d36451659397461fd112044ccc7573ce5cf`.
Visible input advanced the logo, selected English at the language prompt,
inserted Disk 2 at the visible disk prompt, and continued at the visible
"Press Any Key When Ready" prompt. The resulting `THE SUN` scene remained
visually unchanged after four manual clicks across the left control area,
panel, system-name plate, and central scene. These screenshots were used only
for live troubleshooting, not retained as evidence.

The seven-record Exec sidecar is 1,057 bytes, SHA-256
`6054f7c6fe72d6b280972e937783ed0cdb8ee957541bd92f909b83f9bc8772d7`; its
sites are `$40450`, `$4045e`, `$4046c`, `$1ed80`, `$1ed8c`, `$1ed90`, and
`$1eda6`. The v28 guard again observes opcode `$2039` reading `$12ff4`; the
vblank sidecar is the same one-record `$2143a` read documented above. Raw-PC,
title-display, late-input-PC, late-display, selector, and custom-chip-write
sidecars are absent. The timeout exit status is expected for the bounded
300-second operator window. Receipt verification and the runner's before/after
checks admit delivery and unchanged original archive identities only. The
capture adds no accepted gameplay action, display-write result, or interactive
playability evidence. Do not treat absence from v28's bounded raw-PC sidecar as
proof that the game did not process a click.

#### v28 visible-input follow-up (2026-12-08)

The fourth fresh 300-second realtime physical-input capture is external at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v28-20261208-01/`.
Its schema-38 receipt verifies against the pinned 61,988,744-byte v28 recorder
(SHA-256 `1344c322c33e97fb7ea47537c93a567ae2b2e970f9872e2677aa91f5d8c7a3be`).
The run-status SHA-256 is
`a168c276f42b4ac58351be210a5b2b33aec627567e2018330dc697f64b0ce763`; its
34-row host-input receipt SHA-256 is
`df6d7442f8b359045ae9f182084826266285fe0129e26793c7feb177ceb450f9`.
Visible input reached the Disk 2 insertion prompt. The final noVNC view after
the bounded run was black; no retained game-scene screenshot or accepted
control transition is available from this run.

The seven-record Exec sidecar SHA-256 is
`3113156e4bb86b5d74b5d795b17921bff1643efd8768e59b5ffef8d2e9fb7570`; it
repeats `$40450/$4045e/$4046c`, `$1ed80/$1ed8c/$1ed90`, and `$1eda6`. The
`$1eda6` opcode `$2039` read observes `$12ff4=$0000ab00`. The single `$2143a`
VBL record retains SHA-256
`6d38877c3c14ecb4cd1f5fba93c5bfba37408433534d9aa3d39c76a139fa6a70`. The
raw-PC, selector, title-display, and custom-chip-write sidecars are absent.
Receipt verification confirms unchanged read-only archive identities and
host-event delivery only. The run adds no evidence of Disk 2 acceptance,
gameplay rendering, an accepted action, or playability. Keep full output
external.

#### v28 prompt-continuation follow-up (2026-12-08)

The fifth fresh 300-second realtime physical-input capture is external at
`/home/trv2/.cache/project-eon-tools/deuteros-playability-v28-20261208-02/`.
Its schema-38 receipt verifies against the same pinned v28 recorder. The
run-status SHA-256 is
`511d672b90744d9ebb6148ebb521eae8ff5c6c3ae3cdf411e1af6bf0b6000023`; the
34-row host-input receipt SHA-256 is
`184dd04be4474992504c7c3d3f24bbd1e175ee01e89c18932ff74f39aa7a4b6f`.
Visible input reached the language selector, selected English, reached the
Disk 2 insertion prompt, and continued at the visible “Press Any Key When
Ready” prompt. The display then remained black through the rest of the
operator window; no game scene or control transition was observed.

The seven-record Exec sidecar SHA-256 is
`3647e98213430ce7152a9f4d78b215094ea40e4a5aeee2b6a6d28282035db75d`. Its
sites again end at `$1eda6`, whose `$2039` instruction reads
`$12ff4=$0000ab00`. The one-record VBL sidecar repeats the `$2143a` read with
SHA-256 `6d38877c3c14ecb4cd1f5fba93c5bfba37408433534d9aa3d39c76a139fa6a70`.
Raw-PC, selector-dispatch, title-display, and custom-chip-write sidecars are
absent. Receipt verification confirms host-event delivery and unchanged
read-only archive identities only. It adds no evidence of Disk 2 acceptance,
game rendering, an accepted action, or playability. Full output remains
external.

### FS-UAE v29 clean custom-chip recorder (admitted for diagnostics)

An external x86_64 Linux FS-UAE candidate from upstream commit
`4ae7ddaec50b567ed80d71ffbff067cb58e945a3` has SHA-256
`69c6c701a53b64a810ce522e6c41f0933036cb6db7cc4f5c4a04187e7eaf0f1a` and
size 36,291,936 bytes. The modified `src/custom.cpp` is hash-addressed as
`5b02b33b915eb4936b9285eb4bab2f3a4fac40ab63d53110261f6f95238cae79`; the
observer header `src/eon_custom_chip_write_observer.hpp` is
`11d30a521287de2a49f33343687b3c7bfe82676a5d2c34518fdb67402bb757ae2`.
The source and executable remain outside Git under the external cache
`/Volumes/Extern-disk/cache-relocation-20261025/project-eon-tools/current-turn-20261207/fsuae-v29-linux`.

The observer allows only four CPU-side writes from runtime PCs `$40498`,
`$4049e`, `$404a4`, and `$404aa` to custom-chip addresses `$dff040`,
`$dff042`, `$dff09a`, and `$dff096`, with values `$7fff`, `$7fff`, `$c000`,
and `$87ff`. These are write-boundary facts only; they do not prove device
effects, a display frame, or user action. The binary was assembled after GCC
crashed under QEMU user-mode by reusing GCC objects and compiling missing
objects with Clang 18 `-O0`; its source worktree is incomplete. Therefore this
hash is a candidate identity and is rejected. The clean x86_64 Linux build has
SHA-256 `723f7d3073675023f35f6404d2cc298061817dde9994627e01175f6aec46748e`
and size 61,999,744 bytes, built from the pinned upstream commit and
repository patch. Independent source and parser review confirmed the bounded
observers and schema-39 evidence restrictions. The runner and verifier bind
this clean hash to the v29 protocol. It is admitted for visible diagnostic
capture only; no capture had been run at admission and gameplay is not
established.

### Deuteros initializer text-dispatch candidate (2026-12-07)

The reproducible full linear candidate listing for the exact clean English
Disk 1 ADF is external at
`/Volumes/Extern-disk/cache-relocation-20261025/project-eon-tools/current-turn-20261207/deuteros-disassembly-20261207/deuteros-amiga-clean-loaded-spans.md`
(162,970 lines, SHA-256
`6c3390c40d8c5127fe5644845d6de2f50245b36c50c4de95abbd5e1f61f3bf9e`). Its
external index is SHA-256
`4c40a49d8ffccf3d8920b8b52055b421b7f5146ed96d3b283c5addd27068d0bb`.
The static `$20e18` prefix passes literal D0=`$f9` to `$1fb9a` at `$20e6a`.
That target is the already profiled 24-byte table dispatcher and calls the
`$1fa00` command interpreter; this is separate from the unresolved `$22bb4`
main-stage target.

The first title-stage image contains a candidate signed word `$1235` at
`$1c674` (ADF `+$77674`, two-byte SHA-256
`9a6479a9fba8499a864820c0ec67734994e4a2926eda30b8fdcca05da345d009`). With
base `$1c482`, it points to `$1d6b7` (ADF `+$786b7`), whose candidate
command-boundary bytes through the zero opcode are 14 bytes with SHA-256
`1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869`.
That is only the pre-copy image. The hash-bound `$389e2` loader later reads
four chunks from Disk 1 into `$26cc0..$2c4bf`, then may copy `$2880` bytes
over `$1c482..$1ed01` from `$26cc0` or `$29540`. Therefore the source of the
`$f9` table word depends on the still-unobserved selector:

- Selector 2 copies from `$26cc0`; the word comes from ADF `+$141f2`, has
  value `$6c65` and two-byte SHA-256
  `61098a4bf2a5e216533e5f2994d8f290308b310f2efa046548a96302afe412ea`; with
  base `$1c482` the signed-relative target is `$230e7`. The two candidate
  bytes at ADF `+$1ac65` hash to
  `7e46dde720f00e74467c313a1142b572a18a5f03561bc08d6633de9a09d9eaa6`, but
  that offset is beyond the four-read `$14000..$19800` disk span and beyond the
  `$5800` loaded buffer. `$230e7` is also outside the `$2880` copy destination
  span. The initial title-stage image maps `$230e7` to ADF `+$7e0e7` and has a
  different two-byte hash,
  `e4ab5012eff32a5171b3672b59d29950fe8b3dcb4d2dadf971ebbcbc2fbb0d41`.
  Therefore neither the disk candidate nor the initial image proves the active
  `$230e7` command bytes; a later load/copy route remains unresolved.
- Other nonzero selectors copy from `$29540` (buffer offset `$2880`); the word
  comes from ADF `+$16a72`, has value `$0800` and two-byte SHA-256
  `e545d395bb3fd971f91bf9a2b6722831df704efae6c1aa9da0989ed0970b77bb`, and
  points to candidate stream `$1cc82`, which is offset `$800` inside the
  `$1c482..$1ed02` copy destination. Its 11 command-boundary bytes through
  zero at ADF `+$17080` are therefore inside the selected copy and hash to
  `4ab1f73ebb6abe3ed3eb4bf093c268c6019bf834fedd00ba19201bd0b9b897f5`.

These are source-derived alternatives, not evidence that the selector value
or payload has entered active runtime memory. The Eon trackdisk service
already returns exact read-only Disk 1 bytes for the four recovered requests,
and the title-load selector boundary now stages the exact contiguous `$5800`
bytes from ADF `+$14000` into Eon's private memory at `$26cc0`. This path is
available only after all four typed DoIO return/status pairs and the typed
`$208c0` local return have passed their existing gates; immediately before
admitting the selector, it revalidates the `$404f0`, `$389e2`, `$208c0`,
`$20902`, `$1fb9a`, and `$1fa00` source hashes plus the Eon-seeded IORequest
and dispatch-table pointers. The four reads remain the read-only Trackdisk
service's exact offsets and `$1600` lengths.
Checkpoint provenance records the source Disk 1 hash, byte count and payload
hash, while `original_doio_payload_observed` remains false. This is an Eon
media result, not a reconstruction of bytes returned by original Exec.

No selector value is inferred by the media staging step. The selected source copy
is now chosen only after the actual `$389fa` selector observation has passed
the session gate. For a nonzero selector, Eon copies the selected `$2880` bytes
to `$1c482` as a separate private-memory policy and records that no original
copy payload was observed. It rechecks `$1f97c` and reads the active word at
`$1c674` from the owned destination, hashes the word, and computes its
signed-relative target from the owned base. For target `$1cc82`, the active
copy contains the exact 11-byte stream through zero and its hash is recorded;
the command is not treated as original observed data. If a separate index-7
click candidate exists in the same generation, a detached Eon branch now
requires that exact Trackdisk selector/copy checkpoint, verifies the active
dispatcher and `$1fa00` interpreter hashes, copies the stream into its branch,
and admits the first opcode `$20` as the route `$1fac2->$1fbe6`. The call is
not executed: the branch stops before `$1fac2`, preserves the canonical memory,
and marks `original_command_bytes_observed` false. Selector 2 targets `$230e7`, whose bytes are not
in the selected copy or four-read buffer, so its stream remains unresolved.
Selector-zero and selector-one paths do not perform this copy. A typed
`$1fbe6` result and subsequent command effects remain unresolved; the candidate
does not establish an accepted click or playable action.

#### Millennium title keyboard-state readers (2026-12-07)

The exact English `TITLES.EXE` identity is 7,022 bytes with SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`.
Its hash-checked `$096e..$09f9` routine (file offset `+$086e`, 140 bytes,
SHA-256 `ae5952c7ff952245faa5ad91f29b5de6bd77bae1a3816af73fd94591a7425f59`)
reads `CS:$1a1c+0x36`, then walks 13 bytes beginning at `CS:$1a63` and
combines corresponding `CS:$07d6` flags before updating the bounded pointer
coordinates at `$07c6/$07c8`. The adjacent hash-checked `$0a93..$0ae1`
wait routines (file offset `+$0993`, 79 bytes, SHA-256
`bde5c93d4d33f573e38e811f8a46e6b870de97f03b07b3a9d1202486208b0bde`)
poll `CS:$1a1c+0x4c`; one waits for the state to clear and the other waits for
it to become set when `$07d5=1`. Their alternate branch polls mouse-button
state through INT `$33`.

These are source-backed consumers of the local state cells written by the
admitted Eon keyboard policy. This disassembly alone does not establish their
callers, the meaning of the `$07d6` flag table, a complete DOS key/IRQ path, or
a transition to gameplay. The active runtime still must connect a proven
caller to these routines before applying their effects; host scan-state writes
alone are not a playable input path. The hash-addressed full listing remains
outside the repository under the external analysis cache.

#### Deuteros Eon pointer-to-hit-map path (2026-12-07)

The Eon SDL input path now feeds absolute 320x200 game-viewport coordinates
into the hash-locked title hit-map service after mouse motion or button-down.
Those two coordinate writes are explicitly Eon host policy at `$1ffc8/$1ffce`,
not an observation of original callback stores. The service validates the
exact English title-stage identity and selector/hit-map hashes, reads the
owned pointer chains and masks, and applies the local selector effects to Eon
runtime memory. The native integration test moves/clicks at `(32,24)` and
checks upper-map slot 0, selector index 1, identity `$1a`, then moves to
`(32,64)` and checks slot 6/index 7 and table target `$20cfe`. The button
callback's rawmouse state update is preserved. Unsupported coordinates or
selector paths remain explicit boundaries. The click path now applies the
exact local pre-dispatch prefix under Eon ownership and reports its hash-bound
table target; the outer indirect JSR at `$2238e` is not executed. Index 7's
target does not establish game start or a playable state.

#### Millennium EGA outer draw loop continuation (2026-12-07)

The EGA640 title runner now advances the hash-bound outer `$1931..$1940`
wait-and-draw loop across separate Eon host display ticks. The initial outer
CX is derived only from the current owned `CS:$1896` word read at `$1c20` and
shifted at `$1c23`; no file-literal fallback is used. Each completed inner
15-row `$1917..$1930` loop returns to `$193d`, where an Eon shadow-CX models
`POP CX; LOOP $1933`. The four-byte continuation at TITLES.EXE file
`+$183d` / runtime `$193d..$1940` is hash-bound to
`780b482cea1ea1015d840054b79cac974fe570382f49bc4abd93e2457544d2ca`.
Each remaining iteration requires a later increasing host tick with the same
generation; Eon runs the exact function-$0013 wrapper/typed retrace contract
and redraws the 15 source-backed rows. The model accepts counts 1 through 32
and stops before the first `$1c28` call to `$0d0a` after the final RET. A zero
counter (which would make the x86 LOOP execute 65,536 times) and larger counts
are explicitly outside this bounded compatibility path. The current native
integration test reads count 5 from owned memory and executes five display
ticks. This is Eon scheduler/render policy; it does not establish historical
VGA timing, an accepted title input, or gameplay.

The EGA640 input path now keeps an active, hash-admitted English title session
when the Eon COM compatibility process is started. For `TITLES.EXE` SHA-256
`3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6`, a DOS
AH=`06h` nonzero availability observation is ignored before the descriptor
loop and five `$1931` passes reach continuation `$1c28`; at that source poll
it hands the session to the existing title-to-game bridge. The exact
`$1c28..$1c69` span is file offset `+$1b28`, 66 bytes, SHA-256
`d08916b10f92fe78e643a3335680c341f2347c361cded2419954422c0c37e6dd`.
After the nonzero branch, the next call is `$1c54->$1968`; the 7-byte entry
at file offset `+$1868` has SHA-256
`964b6704df7b2a452669a3a4acbf934eaea023fc29343430e70b02b62c0d888f`.
Its five more `$1931` passes and subsequent title cleanup were not advanced by
the earlier input handoff model. That handoff was replaced: an admitted EGA640
availability event at `$1c28` now enters the exact `$1968` sequence, seeds
`CX=5` from its immediate `MOV AX,5`, and reuses the bounded EGA retrace and
15-row draw model. The real-media test checks five additional ticks and 75
additional rows, then stops at the source return `$196e`, before `PUSH CS` and
the subsequent DOS cleanup. The input remains an Eon typed poll and the draw
uses Eon host-display ticks; this does not establish physical input timing,
original VGA timing, DOS EXEC completion, a `2200AD.EXE` process entry, or
playable gameplay.
