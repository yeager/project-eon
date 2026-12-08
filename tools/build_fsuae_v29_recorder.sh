#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
cache_root="${1:?usage: build_fsuae_v29_recorder.sh ABSOLUTE_EXTERNAL_CACHE_DIR}"

if [[ "$cache_root" != /* || "$cache_root" == /tmp || "$cache_root" == /tmp/* ]]; then
    echo "Build output must use an absolute cache path outside /tmp" >&2
    exit 2
fi
mkdir -p "$cache_root"
cache_root="$(cd "$cache_root" && pwd -P)"
case "$cache_root/" in
    "$repo_root/"*)
        echo "Build output must remain outside the repository" >&2
        exit 2
        ;;
esac

export TMPDIR="$cache_root/tmp"
mkdir -p "$TMPDIR"

source_root="$cache_root/fs-uae-source"
patch_file="$repo_root/tools/recorder_patches/fsuae-v29-custom-chip-write.patch"
expected_patch_sha256="b2e1290ea092d7578b60e0615b0dc97281ea1964a959f2b22df0397d33163bba"
expected_source_commit="4ae7ddaec50b567ed80d71ffbff067cb58e945a3"

actual_patch_sha256="$(sha256sum "$patch_file" | cut -d ' ' -f 1)"
if [[ "$actual_patch_sha256" != "$expected_patch_sha256" ]]; then
    echo "Recorder patch SHA-256 does not match its reviewed identity" >&2
    exit 2
fi

git clone --depth 1 --branch v3.2.35 https://github.com/FrodeSolheim/fs-uae.git "$source_root"
actual_source_commit="$(git -C "$source_root" rev-parse HEAD)"
if [[ "$actual_source_commit" != "$expected_source_commit" ]]; then
    echo "FS-UAE source commit does not match the reviewed identity" >&2
    exit 2
fi

git -C "$source_root" apply --check "$patch_file"
git -C "$source_root" apply "$patch_file"
cd "$source_root"
./bootstrap
./configure --disable-jit --without-libmpeg2 --disable-cdtv
# This release declares these files as built sources, but separate targets
# include them directly and can start before their generators under parallel
# make. Generate them before compiling the remaining targets.
make gen/blit.h gen/linetoscr.cpp
make -j2 fs-uae

binary="$source_root/fs-uae"
if [[ ! -x "$binary" ]]; then
    echo "FS-UAE build did not produce src/fs-uae" >&2
    exit 1
fi
if ! file "$binary" | grep -Eq 'ELF 64-bit LSB pie executable, x86-64'; then
    echo "Recorder build is not an x86_64 Linux executable" >&2
    exit 1
fi

cp "$binary" "$cache_root/fs-uae-v29-candidate"
{
    printf 'source_commit=%s\n' "$actual_source_commit"
    printf 'patch_sha256=%s\n' "$actual_patch_sha256"
    printf 'binary_bytes=%s\n' "$(wc -c < "$cache_root/fs-uae-v29-candidate" | tr -d ' ')"
    printf 'binary_sha256=%s\n' "$(sha256sum "$cache_root/fs-uae-v29-candidate" | cut -d ' ' -f 1)"
    printf 'binary_version=%s\n' "$("$cache_root/fs-uae-v29-candidate" --version 2>&1 | head -n 1)"
    printf 'compiler=%s\n' "$(gcc --version | head -n 1)"
    printf 'configure=--disable-jit --without-libmpeg2 --disable-cdtv\n'
} > "$cache_root/build-manifest.txt"
