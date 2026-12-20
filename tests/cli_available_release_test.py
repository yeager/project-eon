#!/usr/bin/env python3
"""Check launch admission for each active release actually present in a media root."""

import json
import subprocess
import sys


def main() -> int:
    executable, media_root = sys.argv[1:]
    base = [executable, "--data", media_root]
    inspection = subprocess.run(
        [*base, "--inspect-json"], check=True, capture_output=True, text=True
    )
    releases = json.loads(inspection.stdout)["releases"]
    games = {"Millennium 2.2": "millennium", "Deuteros": "deuteros"}
    platforms = {"DOS": "dos", "Amiga": "amiga", "Atari ST": "atari-st"}
    checked = 0
    for release in releases:
        game, platform, language = (
            release["game"], release["platform"], release["language"]
        )
        if (game, platform, language) == ("Millennium 2.2", "DOS", "es"):
            continue
        command = [
            *base, "--game", games[game], "--platform", platforms[platform],
            "--release-language", language, "--release-sha256", release["sha256"],
            "--presentation", "original", "--launch-check-json",
        ]
        result = subprocess.run(command, capture_output=True, text=True)
        if result.returncode:
            raise SystemExit(
                f"Launch admission failed for {game} / {platform} / {language} "
                f"/ {release['sha256']}: {result.stdout} {result.stderr}"
            )
        report = json.loads(result.stdout)
        expected = {key: release[key] for key in ("game", "platform", "language", "sha256")}
        if (report["schema"] != "project-eon.launch-check/v1"
                or report["release"] != expected or report["presentation"] != "original"
                or report["runtime_admission"] != "READY"
                or report["runtime_rejection"] != "NONE"):
            raise SystemExit(f"Launch identity or admission changed for {expected}: {report}")
        checked += 1
    if not checked:
        raise SystemExit("No active verified releases found in the supplied media root")
    print(f"Launch admission passed for {checked} available releases")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
