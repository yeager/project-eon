# Archive parser fuzzing

The optional Clang libFuzzer target requires a Clang installation with
libFuzzer and sanitizer runtimes. Some Apple Xcode toolchains omit libFuzzer.
The target exercises ZIP and STX parsing with
AddressSanitizer and UndefinedBehaviorSanitizer. It limits input to 64 KiB
and decoded ZIP output to 1 MiB per input. The deterministic
`parser-mutation-stress` CTest remains available in normal builds.

Choose an existing scoped directory outside the checkout and original media
for `EON_CACHE`. The corpus and crash artifacts may contain generated test
inputs and must remain there.

```sh
export EON_CACHE=/path/to/external/project-eon-cache
mkdir -p "$EON_CACHE/tmp" "$EON_CACHE/fuzz-artifacts"
export TMPDIR="$EON_CACHE/tmp"
cmake -S . -B "$EON_CACHE/fuzz-build" -G Ninja \
  -DCMAKE_CXX_COMPILER=clang++ -DEON_BUILD_FUZZERS=ON
cmake --build "$EON_CACHE/fuzz-build" --target eon-fuzz-archive-parsers
python3 tools/make_archive_fuzz_seeds.py "$EON_CACHE/fuzz-corpus"
"$EON_CACHE/fuzz-build/eon-fuzz-archive-parsers" "$EON_CACHE/fuzz-corpus" \
  -max_len=65536 -rss_limit_mb=1024 -timeout=10 -max_total_time=600 \
  -artifact_prefix="$EON_CACHE/fuzz-artifacts/"
```

The seed generator refuses to overwrite existing seeds. Subsequent runs can
reuse the corpus without invoking the generator. Inspect any failure with
the same sanitizer build and retain the generated input in the external cache.

## Linux verification

On 2026-12-17, Clang 22 with AddressSanitizer and UndefinedBehaviorSanitizer
completed 4,358,248 archive-parser fuzz runs in 601 seconds without a crash.
The libFuzzer seed was `1232011821`. The run used the three generated
synthetic seeds, a 65,536-byte input limit and a 1,024 MiB RSS limit. To repeat
the initial sequence, use a fresh corpus and add `-seed=1232011821` to the
command above. Wall-clock limits and compiler versions can affect the count.

The deterministic mutation test also completed 250,000 iterations with seed
`1831565813`.

## Launcher arguments

The separate CLI target generates bounded synthetic argument lists, checks
repeatable parsing and validates basic request invariants. It never launches
the application or scans media. Reuse the external build above with

```sh
cmake --build "$EON_CACHE/fuzz-build" --target eon-fuzz-launcher-arguments
mkdir -p "$EON_CACHE/launcher-corpus"
"$EON_CACHE/fuzz-build/eon-fuzz-launcher-arguments" "$EON_CACHE/launcher-corpus" \
  -max_len=4096 -rss_limit_mb=1024 -timeout=10 -max_total_time=600 \
  -artifact_prefix="$EON_CACHE/fuzz-artifacts/"
```
