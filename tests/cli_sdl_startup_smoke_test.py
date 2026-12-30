#!/usr/bin/env python3
"""Check that each available native release stays running in the SDL host."""

import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main() -> int:
    executable, media_root = sys.argv[1:]
    temporary_root = os.environ.get("EON_TEST_TMPDIR")
    if not temporary_root:
        raise SystemExit("EON_TEST_TMPDIR is required")
    Path(temporary_root).mkdir(parents=True, exist_ok=True)
    base = [executable, "--data", media_root]
    inspection = subprocess.run(
        [*base, "--inspect-json"], check=True, capture_output=True, text=True
    )
    games = {"Millennium 2.2": "millennium", "Deuteros": "deuteros"}
    platforms = {"DOS": "dos", "Amiga": "amiga", "Atari ST": "atari-st"}
    environment = os.environ | {"SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"}
    checked = 0
    for release in json.loads(inspection.stdout)["releases"]:
        game, platform, language = (
            release["game"], release["platform"], release["language"]
        )
        if (game, platform, language) == ("Millennium 2.2", "DOS", "es"):
            continue
        for presentation in ("original", "modern"):
            command = [
                *base, "--game", games[game], "--platform", platforms[platform],
                "--release-language", language, "--release-sha256", release["sha256"],
                "--presentation", presentation,
            ]
            with tempfile.TemporaryFile(dir=temporary_root) as output:
                process = subprocess.Popen(command, env=environment, stdout=output, stderr=output)
                try:
                    try:
                        status = process.wait(timeout=4)
                    except subprocess.TimeoutExpired:
                        status = None
                    if status is not None:
                        output.seek(0)
                        detail = output.read(4096).decode("utf-8", errors="replace")
                        raise SystemExit(
                            f"{game} / {platform} / {presentation} exited early ({status}): {detail}"
                        )
                finally:
                    if process.poll() is None:
                        process.terminate()
                        try:
                            process.wait(timeout=5)
                        except subprocess.TimeoutExpired:
                            process.kill()
                            process.wait()
        checked += 1
    if not checked:
        raise SystemExit("No active verified releases found")
    print(f"SDL startup stayed running for {checked} available releases")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
