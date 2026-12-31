"""Keep the shipped launcher translations complete and reviewable.

The native reader intentionally consumes PO source directly, so this lightweight
test checks the source catalog contract without requiring gettext tooling in
CI. Original game bytes stay in verified media, while every recovered string
shown to a player is represented by a stable presentation message in the same
catalog contract for Original and Modern mode.
"""

from __future__ import annotations

import ast
import json
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]
PO = ROOT / "po"
LAUNCHER_SOURCE = (ROOT / "src" / "main.cpp").read_text(encoding="utf-8")
GAME_TEXT_SOURCE = (ROOT / "src" / "game_text_localization.cpp").read_text(encoding="utf-8")
CATALOGS = {
    "ar", "de", "el", "en_GB", "es", "fi", "fr", "hi", "it", "ja",
    "ko", "nl", "no", "pl", "pt_BR", "ru", "sv", "tr", "uk", "zh_CN",
}
PLACEHOLDER_PREFIX = re.compile(
    r"^(?:ARABIC|ARABISKA|DEUTSCH|ELLINIKA|ENGLISH|ESPANOL|ESPAGNOL|"
    r"FRANCAIS|HINDI|ITALIANO|JAPANESE|KOREAN|NEDERLANDS|NORSK|POLSKI|"
    r"PORTUGUES|RUSSIAN|SVENSKA|TURKCE|UKRAINIAN|CHINESE):\s",
    re.IGNORECASE,
)

# These are names or intentionally stable technical/product labels, not
# untranslated launcher prose. Keeping this allow-list per catalogue makes a
# newly added English fallback visible in review and in CI.
INTENTIONALLY_IDENTICAL_TRANSLATIONS = {
    "ar": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2"},
    "de": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "MODERN", "ORIGINAL", "ORIGINAL 4:3", "PROJECT EON", "SCANLINES"},
    "el": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "PROJECT EON"},
    "es": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "ORIGINAL", "ORIGINAL 4:3", "PROJECT EON"},
    "fi": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "PROJECT EON"},
    "fr": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "ORIGINAL", "ORIGINAL 4:3", "PAGE", "PROJECT EON"},
    "hi": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2"},
    "it": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "PROJECT EON"},
    "ja": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2"},
    "ko": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2"},
    "nl": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "MODERN", "PLATFORM: ", "PROJECT EON", "Platform: ", "Project"},
    "no": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "ORIGINAL", "ORIGINAL 4:3", "PROJECT EON"},
    "pl": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "PROJECT EON"},
    "pt_BR": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "ORIGINAL", "ORIGINAL 4:3", "PROJECT EON"},
    "ru": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2"},
    "sv": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "MODERN", "ORIGINAL", "ORIGINAL 4:3", "PROJECT EON"},
    "tr": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2", "MODERN", "PLATFORM: ", "PROJECT EON", "Platform: "},
    "uk": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2"},
    "zh_CN": {"AMIGA", "ATARI ST", "CRT", "DEUTEROS", "DOS", "MILLENNIUM 2.2"},
}

# Hardware and product names are proper nouns in every shipped language. The
# numeric forms are complete user-facing choices, not untranslated prose.
GAME_TEXT_PRODUCT_NAMES = {
    "Grazer", "Waverider", "Carrack", "S.I.O.S.",
    "kW",
    "Sound Blaster", "Covox Sound Master",
    "1 = Sound Blaster", "2 = Covox Sound Master",
    "1: DOS   2: DEUTEROS",
}
CELESTIAL_PROPER_NAMES = {
    "Sun", "Mercury", "Venus", "Earth", "Mars", "Jupiter", "Saturn",
    "Uranus", "Neptune", "Pluto", "Moon", "Phobos", "Deimos",
    "Amalthea", "Io", "Europa", "Ganymede",
    "Callisto", "Leda", "Himalia", "Elara", "Pasiphae", "Mimas",
    "Enceladus", "Tethys", "Dione", "Rhea", "Titan", "Hyperion",
    "Iapetus", "Phoebe", "Miranda", "Ariel", "Umbriel", "Titania",
    "Oberon", "Triton", "Nereid", "Charon",
}
LANGUAGE_NEUTRAL_GAME_PUNCTUATION = {".", "!"}
INTENTIONALLY_IDENTICAL_TRANSLATIONS["es"].add("No...")
INTENTIONALLY_IDENTICAL_TRANSLATIONS["it"].update({"No...", "File"})
for _language in {"es", "fr", "it", "no", "pt_BR"}:
    # Base is the standard spelling in these languages.
    INTENTIONALLY_IDENTICAL_TRANSLATIONS[_language].add("Base")
for _language in INTENTIONALLY_IDENTICAL_TRANSLATIONS:
    INTENTIONALLY_IDENTICAL_TRANSLATIONS[_language].add("C.T.R.")
INTENTIONALLY_IDENTICAL_TRANSLATIONS["fr"] |= {"Artisan", "Colonies", "Population"}
for _language in INTENTIONALLY_IDENTICAL_TRANSLATIONS:
    # The source's resource abbreviation is retained until its expansion is verified.
    INTENTIONALLY_IDENTICAL_TRANSLATIONS[_language].add("MeH")
# Model designations retain the source's spelling in every language.
MODEL_DESIGNATIONS = {"MkI", "MkI0", *(f"Mk{i}" for i in range(2, 10))}
PERSONAL_NAMES = {"Jackson", "Straker", "© 1991 I. R. Bird"}
for _language in {"de", "es", "pt_BR", "sv"}:
    # Material is the standard spelling in these catalogues.
    INTENTIONALLY_IDENTICAL_TRANSLATIONS[_language].add("Material")

# These German and Turkish month abbreviations use the English spelling.
INTENTIONALLY_IDENTICAL_TRANSLATIONS["de"] |= {"Jan", "Feb", "Apr", "Jun", "Jul", "Aug", "Sep", "Nov"}
INTENTIONALLY_IDENTICAL_TRANSLATIONS["tr"].add("Mar")

# Laser is the standard spelling in these catalogues. French uses Purge,
# and Brazilian Portuguese uses Capacitor for the corresponding labels.
for _language in {"de", "fi", "fr", "it", "nl", "no", "pl", "pt_BR", "sv"}:
    INTENTIONALLY_IDENTICAL_TRANSLATIONS[_language].add("Laser")
INTENTIONALLY_IDENTICAL_TRANSLATIONS["fr"].add("Purge")
INTENTIONALLY_IDENTICAL_TRANSLATIONS["pt_BR"].add("Capacitor")

for _language in INTENTIONALLY_IDENTICAL_TRANSLATIONS:
    INTENTIONALLY_IDENTICAL_TRANSLATIONS[_language] |= GAME_TEXT_PRODUCT_NAMES

# These source names and technical terms have the same spelling in the indicated languages.
for _language, _names in {
    "de": {"Aluminium", "Sulphuroid", "Methanoid", "Hydrogoid", "Nitroid"},
    "fr": {"Aluminium", "Uranium", "Production", "Tonnes"},
    "nl": {"Aluminium", "Uranium", "Silica", "Water"},
    "no": {"Aluminium", "Nitrogen", "Hydrogen", "Hydrogoid", "Nitroid"},
    "pl": {"Aluminium", "Nitroid"},
    "sv": {"Aluminium", "Silver", "Hydrogoid", "Nitroid"},
    "tr": {"Nitroid"},
}.items():
    INTENTIONALLY_IDENTICAL_TRANSLATIONS[_language] |= _names

# The source's Professor skill label has this spelling in these catalogues.
for _language in {"de", "nl", "no", "pt_BR", "sv"}:
    INTENTIONALLY_IDENTICAL_TRANSLATIONS[_language].add("Professor")

# These date units use the same one-letter abbreviations in the indicated
# languages. Review them individually because a single letter can also be
# an untranslated English fallback.
for _language, _units in {
    "de": {"h", "m"}, "es": {"d", "h", "m"}, "fi": {"m"},
    "fr": {"h", "m"}, "it": {"m"}, "nl": {"d", "m"},
    "no": {"d", "m"}, "pl": {"d", "m"}, "pt_BR": {"d", "h", "m"},
    "sv": {"d", "m"}, "tr": {"y"},
}.items():
    INTENTIONALLY_IDENTICAL_TRANSLATIONS[_language] |= _units


def po_messages(path: Path) -> dict[str, str]:
    """Parse the singular, UTF-8 PO subset accepted by src/i18n.cpp."""
    messages: dict[str, str] = {}
    message_id: str | None = None
    translation: str | None = None
    field: str | None = None

    def commit() -> None:
        nonlocal message_id, translation, field
        if message_id:
            messages[message_id] = translation or ""
        message_id = translation = field = None

    for raw in path.read_text(encoding="utf-8").splitlines() + [""]:
        line = raw.strip()
        if not line:
            commit()
        elif line.startswith("msgid "):
            commit()
            message_id = ast.literal_eval(line[6:])
            translation = ""
            field = "id"
        elif line.startswith("msgstr "):
            translation = ast.literal_eval(line[7:])
            field = "translation"
        elif line.startswith('"') and field == "id":
            message_id = (message_id or "") + ast.literal_eval(line)
        elif line.startswith('"') and field == "translation":
            translation = (translation or "") + ast.literal_eval(line)
    return messages


def po_message_ids(path: Path) -> list[str]:
    """Return IDs in source order so duplicate UI keys cannot hide in a dict."""
    message_ids: list[str] = []
    message_id: str | None = None
    field: str | None = None
    for raw in path.read_text(encoding="utf-8").splitlines() + [""]:
        line = raw.strip()
        if not line:
            if message_id:
                message_ids.append(message_id)
            message_id = field = None
        elif line.startswith("msgid "):
            if message_id:
                message_ids.append(message_id)
            message_id = ast.literal_eval(line[6:])
            field = "id"
        elif line.startswith('"') and field == "id":
            message_id = (message_id or "") + ast.literal_eval(line)
    return message_ids


class CatalogTests(unittest.TestCase):
    def test_declarative_game_text_map_matches_compiled_registry(self) -> None:
        document = json.loads((ROOT / "docs" / "game-text-map.json").read_text(encoding="utf-8"))
        self.assertEqual(document["schema"], 1)
        pattern = re.compile(
            r'GameTextDefinition\{Game::(\w+), Platform::(\w+),\s*'
            r'"([^"]+)", "([^"]+)", "([0-9a-f]{64})",\s*(0x[0-9a-f]+|\d+),\s*(\d+),\s*'
            r'"([^"]+)",\s*"([^"]+)"(?:,\s*"([^"]+)")?\}')
        compiled = []
        for match in pattern.finditer(GAME_TEXT_SOURCE):
            game, platform, key, leaf, digest, offset, size, original, message, source_language = match.groups()
            entry = {
                "id": key, "game": game, "platform": platform,
                "source_leaf": leaf, "source_sha256": digest,
                "source_offset": int(offset, 0), "source_size": int(size),
                "original_text": original, "catalog_msgid": message,
            }
            if source_language:
                entry["source_language"] = source_language
            compiled.append(entry)
        self.assertTrue(compiled)
        self.assertEqual(len(compiled), GAME_TEXT_SOURCE.count("GameTextDefinition{Game::"))
        self.assertEqual(document["entries"], compiled)

    def test_game_text_map_covers_both_original_celestial_tables(self) -> None:
        document = json.loads((ROOT / "docs" / "game-text-map.json").read_text(encoding="utf-8"))
        entries = document["entries"]
        self.assertEqual(len(entries), 507)
        probe = next(entry for entry in entries if entry["id"] == "millennium.dos.probe-name-prefix")
        self.assertEqual((probe["source_offset"], probe["original_text"], probe["catalog_msgid"]),
                         (0x8ae7, "PRB", "Probe"))
        training = [entry for entry in entries if entry["id"].startswith("deuteros.atari.training.recruit-")]
        self.assertEqual([(entry["source_language"], entry["original_text"]) for entry in training],
                         [("en", "Recruit"), ("fr", "Recruter"), ("de", "Rekrut")])
        self.assertEqual(len({entry["catalog_msgid"] for entry in entries}), 304)
        modes = [entry for entry in entries if entry["id"].startswith("millennium.dos.control.")]
        self.assertEqual([(entry["source_offset"], entry["source_size"], entry["original_text"])
                          for entry in modes], [(0x2bd6, 10, "MOUSE MODE"), (0x2bea, 13, "KEYBOARD MODE")])
        animation = [entry for entry in entries if entry["id"].startswith("millennium.dos.status-animation.")]
        self.assertEqual([(entry["source_offset"], entry["source_size"], entry["catalog_msgid"])
                          for entry in animation],
                         [(0xcd2, 9, "Laser"), (0xcde, 9, "Activated"), (0xced, 9, "Targets"),
                          (0xcf9, 9, "Locked"), (0xd08, 9, "Capacitor"), (0xd14, 9, "Charged"),
                          (0xd25, 9, "Purge"), (0xd3a, 7, "Targets"), (0xd44, 9, "Destroyed")])
        secondary = next(entry for entry in entries if entry["id"] == "millennium.dos.secondary.build-sios-for")
        self.assertEqual((secondary["source_offset"], secondary["source_size"], secondary["catalog_msgid"]),
                         (0xb50, 19, "Build S.I.O.S. for:"))
        contact = next(entry for entry in entries if entry["id"] == "millennium.dos.f5.contact-lost")
        self.assertEqual((contact["source_offset"], contact["source_size"],
                          contact["original_text"], contact["catalog_msgid"]),
                         (0x1c89, 17, "...contact lost !", "Contact lost"))
        solar = [entry for entry in entries if entry["id"].startswith("millennium.dos.solar-generator.")]
        self.assertEqual([(entry["source_offset"], entry["source_size"], entry["original_text"],
                           entry["catalog_msgid"]) for entry in solar],
                         [(0x65c, 7, "SolaGen", "Solar generator"), (0x687, 3, "Mk4", "Mk4")])
        shuttle = [entry for entry in entries if entry["id"].startswith("deuteros.amiga.shuttle-view.")]
        self.assertEqual(len(shuttle), 27)
        self.assertEqual({entry["catalog_msgid"] for entry in shuttle},
                         {"Shuttle Craft", "Shuttle", "In Ground Bay", "Earth", "Fuel:", "Crew:",
                          "Engine is", "Not Installed", "Cargo:", "free", "ETA:"})
        date_labels = [entry for entry in entries if entry["id"].startswith("millennium.dos.home-order.date-")
                       or entry["id"] == "millennium.dos.home-order.eta"]
        self.assertEqual([(entry["source_offset"], entry["source_size"], entry["original_text"])
                          for entry in date_labels],
                         [(0x794, 1, "y"), (0x798, 1, "d"), (0x79b, 1, "h"), (0x79e, 1, "m"),
                          (0x7ac, 4, "ETA:")])
        landing = next(entry for entry in entries if entry["id"] == "millennium.dos.home-order.landing")
        transit = next(entry for entry in entries if entry["id"] == "millennium.dos.target-order.transit")
        self.assertEqual((transit["source_leaf"], transit["source_offset"], transit["source_size"],
                          transit["original_text"], transit["catalog_msgid"]),
                         ("2200AD4.BIN", 0x12d6, 14, "In transit to ", "In transit to"))
        self.assertEqual((landing["source_leaf"], landing["source_offset"], landing["source_size"],
                          landing["original_text"], landing["catalog_msgid"]),
                         ("2200AD4.BIN", 0x131c, 11, "Landing on ", "Landing on"))
        file_errors = [entry for entry in entries if entry["id"] in {
            "millennium.dos.file-panel.save-failed", "millennium.dos.file-panel.load-failed",
            "millennium.dos.file-panel.not-found"}]
        self.assertEqual([(entry["source_offset"], entry["source_size"], entry["catalog_msgid"])
                          for entry in file_errors],
                         [(0x2b1c, 13, "Save failed."), (0x2b31, 13, "Load failed."),
                          (0x2b55, 13, "Not found")])
        debit_labels = [entry for entry in entries if entry["id"] in {
            "millennium.dos.research-panel.stock", "millennium.dos.research-panel.transfer"}]
        self.assertEqual([(entry["source_offset"], entry["source_size"], entry["catalog_msgid"])
                          for entry in debit_labels], [(0x155b, 5, "Stock"), (0x156d, 8, "Transfer")])
        marker = [entry for entry in entries if entry["id"].startswith("deuteros.amiga.research.marker.")]
        self.assertEqual([(entry["source_offset"], entry["source_size"], entry["catalog_msgid"])
                          for entry in marker],
                         [(491455, 13, "Team working."), (491473, 10, "Project is"),
                          (92337, 14, "Team working."), (92356, 11, "Project is"),
                          (491488, 10, "% complete"), (92372, 16, "% complete")])
        moon = next(entry for entry in entries if entry["id"] == "deuteros.amiga.title.moon")
        self.assertEqual((moon["source_offset"], moon["source_size"], moon["original_text"],
                          moon["catalog_msgid"], moon["source_language"]),
                         (0x181dc, 3, "MOND", "Moon", "de"))
        research_panel = [entry for entry in entries if entry["id"] in {
            "millennium.dos.research-panel.insufficient", "millennium.dos.research-panel.staff"}]
        self.assertEqual([(entry["source_offset"], entry["source_size"], entry["original_text"], entry["catalog_msgid"])
                          for entry in research_panel],
                         [(0x148d, 16, "  INSUFFICIENT  ", "Insufficient"),
                          (0x14a0, 16, "    STAFF ! !   ", "Staff!")])
        project_labels = [entry for entry in entries if entry["id"] in {
            "millennium.dos.research-panel.project", "millennium.dos.research-panel.progress",
            "millennium.dos.research-panel.demand"}]
        self.assertEqual([(entry["source_offset"], entry["source_size"], entry["original_text"], entry["catalog_msgid"])
                          for entry in project_labels],
                         [(0xe6d, 9, "PROJECT :", "Project"), (0xe79, 13, "Progress:   %", "Progress"),
                          (0xe89, 16, "Demand  :     Kw", "Demand")])
        suffixes = [entry for entry in entries if entry["id"] in {
            "millennium.dos.f5.research-complete", "millennium.dos.f5.production-complete",
            "millennium.dos.f5.colony-established"}]
        self.assertEqual([(entry["source_offset"], entry["source_size"], entry["original_text"])
                          for entry in suffixes],
                         [(0x1c0f, 18, "-research complete"), (0x1c22, 20, "-production complete"),
                          (0x1c4f, 19, "Colony Established.")])
        research_marker = next(entry for entry in entries if entry["id"] == "deuteros.amiga.research.item-analysis")
        self.assertEqual((research_marker["source_offset"], research_marker["source_size"],
                          research_marker["catalog_msgid"]), (0x77d8f, 13, "Item Analysis"))
        production = [entry for entry in entries if entry["id"].startswith("deuteros.amiga.title.production-")]
        self.assertEqual([(entry["source_offset"], entry["original_text"]) for entry in production],
                         [(0x77852, "Production"), (0x137e5, "Production"), (0x16052, "Produktion")])
        training_actions = [entry for entry in entries if entry["id"].startswith("deuteros.amiga.training.")]
        self.assertEqual([(entry["source_offset"], entry["source_size"], entry["catalog_msgid"])
                          for entry in training_actions],
                         [(489867, 14, "Return To Pool"), (489882, 7, "Recruit"),
                          (80201, 14, "Return To Pool"), (80216, 8, "Recruit"),
                          (90561, 15, "Return To Pool"), (90577, 6, "Recruit")])
        departments = [entry for entry in entries if entry["id"].startswith(
            ("deuteros.amiga.title.training-", "deuteros.amiga.title.research-"))]
        self.assertEqual([(entry["source_offset"], entry["original_text"], entry["catalog_msgid"])
                          for entry in departments],
                         [(0x77837, "Training", "Training"), (0x137c7, "Formation", "Training"),
                          (0x16034, "Schulung", "Training"), (0x77849, "Research", "Research"),
                          (0x137db, "Recherche", "Research"), (0x16048, "Forschung", "Research")])
        resources = [entry for entry in entries if entry["id"].startswith("millennium.dos.resources.")]
        self.assertEqual(len(resources), 17)
        material = next(entry for entry in resources if entry["id"] == "millennium.dos.resources.material")
        self.assertEqual((material["source_offset"], material["original_text"]), (0xee6, "Material"))
        planet = [entry for entry in entries if entry["id"] in {
            "millennium.dos.planet.nodules", "millennium.dos.planet.atmosphere",
            "millennium.dos.planet.life-type", "millennium.dos.planet.capacity",
            "millennium.dos.planet.population",
        }]
        self.assertEqual(
            [(entry["source_offset"], entry["source_size"], entry["original_text"]) for entry in planet],
            [(0xd55, 11, "Nodules   :"), (0xd63, 11, "Atmosphere:"), (0xd71, 11, "Life Type :"),
             (0xd7f, 11, "Capacity  :"), (0xd8d, 11, "Population:")],
        )
        self.assertTrue(all(entry["source_leaf"] == "2200AD4.BIN" and entry["source_sha256"]
                            == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
                            for entry in planet))
        celestial = [entry for entry in entries if ".celestial." in entry["id"]]
        self.assertEqual(len(celestial), 82)
        by_language = {
            language: [entry for entry in celestial
                       if entry.get("source_language", document["default_source_language"])
                       == language]
            for language in ("en", "es")
        }
        self.assertEqual([len(by_language[language]) for language in ("en", "es")], [41, 41])
        self.assertEqual(
            {entry["id"] for entry in by_language["en"]},
            {entry["id"] for entry in by_language["es"]},
        )
        for language, rows in by_language.items():
            with self.subTest(language=language):
                ordered = sorted(rows, key=lambda entry: entry["source_offset"])
                self.assertTrue(all(
                    left["source_offset"] + left["source_size"] < right["source_offset"]
                    for left, right in zip(ordered, ordered[1:])
                ))

    def test_exactly_twenty_shipped_catalogs(self) -> None:
        self.assertEqual({path.stem for path in PO.glob("*.po")}, CATALOGS)

    def test_every_shipped_catalog_translates_every_launcher_message(self) -> None:
        source = po_messages(PO / "ProjectEon.pot")
        self.assertTrue(source)
        for language in sorted(CATALOGS):
            with self.subTest(language=language):
                catalog = po_messages(PO / f"{language}.po")
                missing = sorted(set(source) - set(catalog))
                extra = sorted(set(catalog) - set(source))
                blank = sorted(key for key in source if not catalog.get(key))
                self.assertEqual(missing, [])
                self.assertEqual(extra, [])
                self.assertEqual(blank, [])

    def test_direct_launcher_translation_calls_are_declared_in_the_pot(self) -> None:
        """A literal passed directly to ``tr`` cannot bypass all 20 catalogs.

        Dynamic diagnostic fragments remain intentionally outside this narrow
        static check, but every direct user-visible launcher literal must be
        declared by the one source catalog before it reaches rendering.
        """
        source_catalog = po_messages(PO / "ProjectEon.pot")
        direct_messages = set(re.findall(r'\btr\("((?:[^"\\]|\\.)*)"\)', LAUNCHER_SOURCE))
        self.assertTrue(direct_messages)
        self.assertEqual(sorted(direct_messages - set(source_catalog)), [])

    def test_card_and_selection_labels_are_catalogued_before_rendering(self) -> None:
        # These labels belong to Project Eon's shell, not to the supplied
        # game media. They therefore must not bypass the launcher catalog.
        labels = {
            "MILLENNIUM 2.2", "RETURN TO EARTH", "DEUTEROS", "THE NEXT MILLENNIUM",
            "DOS", "AMIGA", "ATARI ST", "ATARI BOOTSTRAP ONLY", "BOOTSTRAP ONLY", "PRESERVATION ONLY", "UNKNOWN PLATFORM",
            "RECOVERY COVERAGE", "RECOVERED STARTUP", "RECOVERED OPENING",
            "SELECT AN ORIGINAL RELEASE", "CHOOSE A LANGUAGE; NO EDITION FALLBACK IS USED",
            "ENGLISH", "LANGUAGE", "SPANISH", "RELEASE IDENTITY IS FIXED AT LAUNCH",
            "ORIGINAL", "PRESERVATION PROFILE", "MODERN", "ENHANCED PROFILE",
            "CUSTOM", "TUNE MODERN SETTINGS",
        }
        source_catalog = po_messages(PO / "ProjectEon.pot")
        self.assertTrue(labels <= set(source_catalog))
        self.assertIn("tr(card.title)", LAUNCHER_SOURCE)
        self.assertIn("tr(card.subtitle)", LAUNCHER_SOURCE)
        self.assertIn("tr(launcher_game_label(selected))", LAUNCHER_SOURCE)
        self.assertIn("tr(launcher_platform_label(*active_platform))", LAUNCHER_SOURCE)
        for language in sorted(CATALOGS):
            with self.subTest(language=language):
                catalog = po_messages(PO / f"{language}.po")
                self.assertTrue(all(catalog.get(label) for label in labels))

    def test_modern_graphics_popup_labels_are_catalogued_in_every_language(self) -> None:
        """F10 settings are Eon's UI, so they cannot fall back to English."""
        labels = {
            "MODERN GRAPHICS SETTINGS",
            "UP/DOWN: SELECT   LEFT/RIGHT: CHANGE   F10: CLOSE",
            "TOUCH: TAP ROW TO CHANGE   TAP OUTSIDE TO CLOSE",
            "OUTPUT RESOLUTION", "ASPECT RATIO", "RENDER PACING",
            "VSYNC (DISPLAY)", "120 FPS (RENDER ONLY)", "UNCAPPED (RENDER ONLY)",
            "GRAPHICS PRESET", "CLEAN", "CRT", "CINEMATIC", "HIGH CONTRAST", "CUSTOM",
            "PIXEL RECONSTRUCTION", "SMOOTH SCALING", "SCANLINES", "MODERN FRAME",
            "MODERN ASSET PACK", "CHOOSE…", "READY", "REJECTED",
            "ORIGINAL 4:3", "SQUARE PIXELS 8:5", "WIDESCREEN 16:9",
            "SCALE2X (MEMORY ONLY)", "SCALE4X (MEMORY ONLY)", "OFF (ORIGINAL PIXELS)", "ON", "OFF",
            "SETTINGS APPLY TO SDL RENDERING ONLY.",
            "DEVELOPER DIAGNOSTICS", "OPEN", "MODERN RUNTIME DIAGNOSTICS",
            "F10 / ESC: BACK TO SETTINGS", "RELEASE IDENTITY", "RUNTIME ADMISSION",
            "REJECTED: IDENTITY", "REJECTED: ARCHIVE HASH", "REJECTED: ADAPTER",
            "NONE", "LAUNCH IDENTITY", "ORIGINAL MEDIA", "RUNTIME CAPABILITY",
            "ADAPTER CONSTRUCTION", "INPUT CONTRACT", "CHILD SESSION",
            "LIFECYCLE TRANSITION",
            "RECOVERY MAP BOUNDARIES",
            "STARTUP BOUNDARY", "TRACE ADMISSION", "MODERN PACK", "PACK RENDER TARGETS",
            "NOT LOADED", "NOT SELECTED", "RENDERER SETTINGS", "FRAME PACING",
            "SDL VSYNC: ON", "SDL VSYNC: OFF",
            "DIAGNOSTICS ARE READ-ONLY; ORIGINAL DATA IS NOT MODIFIED.",
            "ENTER: VIEW FUNCTION MAP   F10 / ESC: BACK TO SETTINGS",
            "RECOVERY FUNCTION MAP", "UP/DOWN: PAGE   F10 / ESC: BACK TO DIAGNOSTICS",
            "PAGE", "NO HASH-BOUND FUNCTION ENTRIES FOR THIS RELEASE.",
            "DECLARATIVE DIAGNOSTICS ONLY; THIS DOES NOT EXECUTE ORIGINAL CODE.",
            "CODE IMAGES", "EXCLUDED", "ACTIVE",
        }
        source_catalog = po_messages(PO / "ProjectEon.pot")
        self.assertTrue(labels <= set(source_catalog))
        for language in sorted(CATALOGS):
            with self.subTest(language=language):
                catalog = po_messages(PO / f"{language}.po")
                self.assertTrue(all(catalog.get(label) for label in labels))

    def test_runtime_rejection_vocabulary_is_localized_in_every_catalog(self) -> None:
        """Safe native admission reasons are launcher UI, never raw errors."""
        labels = {
            "NONE", "LAUNCH IDENTITY", "ORIGINAL MEDIA", "RUNTIME CAPABILITY",
            "ADAPTER CONSTRUCTION", "INPUT CONTRACT", "CHILD SESSION",
            "LIFECYCLE TRANSITION",
        }
        source_catalog = po_messages(PO / "ProjectEon.pot")
        self.assertTrue(labels <= set(source_catalog))
        for language in sorted(CATALOGS):
            with self.subTest(language=language):
                catalog = po_messages(PO / f"{language}.po")
                self.assertTrue(all(catalog.get(label) for label in labels))

    def test_runtime_admission_labels_are_all_catalogued(self) -> None:
        # These labels are passed through tr() as runtime strings on the
        # launcher, so the direct literal-call check cannot discover them.
        source = (ROOT / "src" / "engine" / "release_runtime.cpp").read_text(encoding="utf-8")
        labels_start = source.index("release_runtime_admission_label(")
        labels_source = source[labels_start:source.index("namespace {", labels_start)]
        labels = set(re.findall(r'return "([^"]+)"', labels_source))
        self.assertTrue(labels)
        self.assertIn("tr(launcher_runtime_admission)", LAUNCHER_SOURCE)
        self.assertIn("tr(launcher_runtime_rejection)", LAUNCHER_SOURCE)
        self.assertTrue(labels <= set(po_messages(PO / "ProjectEon.pot")))
        for language in sorted(CATALOGS):
            with self.subTest(language=language):
                catalog = po_messages(PO / f"{language}.po")
                self.assertTrue(all(catalog.get(label) for label in labels))

    def test_function_map_page_has_no_english_fallback_in_completed_catalogs(self) -> None:
        """The whole F10 function-map page is Project Eon UI, not game text."""
        labels = {
            "ENTER: VIEW FUNCTION MAP   F10 / ESC: BACK TO SETTINGS",
            "RECOVERY FUNCTION MAP",
            "UP/DOWN: PAGE   F10 / ESC: BACK TO DIAGNOSTICS",
            "NO HASH-BOUND FUNCTION ENTRIES FOR THIS RELEASE.",
            "DECLARATIVE DIAGNOSTICS ONLY; THIS DOES NOT EXECUTE ORIGINAL CODE.",
            "MODERN PACK",
            "PACK RENDER TARGETS",
        }
        # English is the deliberate source-language default. Every other
        # shipped launcher catalogue must cover this whole Eon-only page.
        for language in CATALOGS - {"en_GB"}:
            with self.subTest(language=language):
                catalog = po_messages(PO / f"{language}.po")
                self.assertTrue(all(catalog.get(label) not in {None, "", label}
                                    for label in labels))

    def test_complete_f10_diagnostics_have_no_english_fallback(self) -> None:
        """The expanded F10 diagnostics are Eon UI in every script family."""
        labels = {
            "DEVELOPER DIAGNOSTICS", "MODERN RUNTIME DIAGNOSTICS",
            "F10 / ESC: BACK TO SETTINGS", "RELEASE IDENTITY",
            "RECOVERY MAP BOUNDARIES", "TRACE ADMISSION", "RENDERER SETTINGS",
            "FRAME PACING", "SDL VSYNC: ON", "SDL VSYNC: OFF",
            "DIAGNOSTICS ARE READ-ONLY; ORIGINAL DATA IS NOT MODIFIED.",
            "SCALE4X (MEMORY ONLY)", "NOT LOADED", "OPEN",
            "CODE IMAGES", "EXCLUDED", "ACTIVE",
            "STATIC FLOW: {documents} DOCUMENTS / {ranges} RANGES / {candidates} CANDIDATES",
            "TITLE TARGETS: 640={small}; 1280={large}",
            "OPENING TARGETS: 640={small}/{total}; 1280={large}/{total}",
        }
        # English is the source-language default; every other shipped
        # catalogue must translate this complete Eon-owned diagnostics page.
        for language in CATALOGS - {"en_GB"}:
            with self.subTest(language=language):
                catalog = po_messages(PO / f"{language}.po")
                self.assertTrue(all(catalog.get(label) not in {None, "", label}
                                    for label in labels))

    def test_diagnostic_templates_keep_their_named_placeholder_contract(self) -> None:
        """Translations may reorder values, but cannot silently drop them."""
        templates = {
            "STATIC FLOW: {documents} DOCUMENTS / {ranges} RANGES / {candidates} CANDIDATES",
            "TITLE TARGETS: 640={small}; 1280={large}",
            "OPENING TARGETS: 640={small}/{total}; 1280={large}/{total}",
            "REJECTIONS: SIZE {size}; HASH {hash}; UNREADABLE {unreadable}; LINKS {links}",
            "VERIFIED RELEASES: {unique}; DUPLICATES: {duplicates}",
        }
        source_catalog = po_messages(PO / "ProjectEon.pot")
        placeholder_pattern = re.compile(r"\\{[a-z]+\\}")
        for template in templates:
            self.assertIn(template, source_catalog)
            expected = sorted(placeholder_pattern.findall(template))
            for language in sorted(CATALOGS):
                with self.subTest(language=language, template=template):
                    translated = po_messages(PO / f"{language}.po")[template]
                    self.assertEqual(sorted(placeholder_pattern.findall(translated)), expected)

    def test_dynamic_diagnostic_summaries_use_the_catalog_formatter(self) -> None:
        """Counts and target reports must not reconstruct English UI at runtime."""
        self.assertIn("eon::format_translation(translator,", LAUNCHER_SOURCE)
        self.assertIn("STATIC FLOW: {documents} DOCUMENTS", LAUNCHER_SOURCE)
        self.assertIn("TITLE TARGETS: 640={small}; 1280={large}", LAUNCHER_SOURCE)
        self.assertIn("OPENING TARGETS: 640={small}/{total}; 1280={large}/{total}", LAUNCHER_SOURCE)

    def test_common_title_pack_and_page_labels_are_localized(self) -> None:
        """These launcher labels are not original-game strings or asset names."""
        for language in CATALOGS - {"en_GB"}:
            with self.subTest(language=language, label="MODERN TITLE PACK"):
                catalog = po_messages(PO / f"{language}.po")
                self.assertNotEqual(catalog.get("MODERN TITLE PACK: "), "MODERN TITLE PACK: ")
        # `PAGE` is already the correct French spelling; all other translated
        # catalogues intentionally use their language's distinct UI label.
        for language in CATALOGS - {"en_GB", "fr"}:
            with self.subTest(language=language, label="PAGE"):
                catalog = po_messages(PO / f"{language}.po")
                self.assertNotEqual(catalog.get("PAGE"), "PAGE")

    def test_unselected_diagnostics_identity_is_translated_before_rendering(self) -> None:
        self.assertIn('diagnostics.release_identity = tr("NOT SELECTED");', LAUNCHER_SOURCE)
        source_catalog = po_messages(PO / "ProjectEon.pot")
        self.assertIn("NOT SELECTED", source_catalog)
        for language in sorted(CATALOGS):
            with self.subTest(language=language):
                self.assertTrue(po_messages(PO / f"{language}.po").get("NOT SELECTED"))

    def test_catalogs_do_not_use_language_name_prefixed_english_placeholders(self) -> None:
        for language in sorted(CATALOGS):
            with self.subTest(language=language):
                for message_id, translation in po_messages(PO / f"{language}.po").items():
                    self.assertIsNone(
                        PLACEHOLDER_PREFIX.match(translation),
                        f"{language} leaves a placeholder for {message_id!r}",
                    )

    def test_non_english_catalogs_have_only_reviewed_identical_labels(self) -> None:
        """All other equal source/translation pairs are untranslated UI regressions."""
        for language, allowed in INTENTIONALLY_IDENTICAL_TRANSLATIONS.items():
            with self.subTest(language=language):
                catalog = po_messages(PO / f"{language}.po")
                identical = {message_id for message_id, translation in catalog.items()
                             if message_id and message_id == translation}
                self.assertEqual(
                    identical - CELESTIAL_PROPER_NAMES - LANGUAGE_NEUTRAL_GAME_PUNCTUATION
                    - MODEL_DESIGNATIONS - PERSONAL_NAMES,
                    allowed,
                )

    def test_catalog_headers_and_keys_are_structurally_unambiguous(self) -> None:
        for language in sorted(CATALOGS):
            with self.subTest(language=language):
                source = (PO / f"{language}.po").read_text(encoding="utf-8")
                self.assertIn('"Content-Type: text/plain; charset=UTF-8\\n"', source)
                self.assertIn(f'"Language: {language}\\n"', source)
                message_ids = po_message_ids(PO / f"{language}.po")
                self.assertEqual(len(message_ids), len(set(message_ids)))

    def test_unicode_renderer_replaces_debug_renderer_for_shipped_catalogs(self) -> None:
        """All non-ASCII catalogs must use the bundled renderer, not host fonts."""
        source = (ROOT / "src" / "main.cpp").read_text(encoding="utf-8")
        self.assertIn("SDL_RenderDebugText", source)
        for language in ("ar", "ja", "zh_CN"):
            with self.subTest(language=language):
                translations = po_messages(PO / f"{language}.po").values()
                self.assertTrue(any(any(ord(character) > 0x7F for character in text)
                                    for text in translations))
        documentation = (PO / "README.md").read_text(encoding="utf-8")
        self.assertIn("Unicode rendering", documentation)
        self.assertIn("SDL_ttf", documentation)
        self.assertIn("bundled Noto fallback chain", documentation)

    def test_unicode_renderer_plan_covers_every_shipped_catalog(self) -> None:
        """The bundled renderer must not drop a catalog by accident."""
        plan = (ROOT / "docs" / "UNICODE_RENDERING.md").read_text(encoding="utf-8")
        self.assertIn("release-3.2.2", plan)
        self.assertIn("SDLTTF_HARFBUZZ", plan)
        self.assertIn("SDL3_ttf::SDL3_ttf", plan)
        self.assertIn("OFL-1.1", plan)
        for language in sorted(CATALOGS):
            with self.subTest(language=language):
                self.assertIn(f"`{language}`", plan)

    def test_native_drive_failure_has_localized_host_notice(self) -> None:
        source = (ROOT / "src" / "main.cpp").read_text(encoding="utf-8")
        start = source.index("// A failed native driver must remain visible")
        end = source.index("// These are Project Eon launcher credits", start)
        notice = source[start:end]
        self.assertIn("active_native_session_drive->first == runtime.generation()", notice)
        self.assertIn("MillenniumDosSessionStopReason::failed", notice)
        self.assertIn("DeuterosAmigaSessionStopReason::failed", notice)
        self.assertIn('tr("SESSION BOUNDARY")', notice)
        self.assertIn('tr("The simulation is incomplete; no synthetic substitute will run.")', notice)

    def test_native_millennium_surface_hides_preview_labels(self) -> None:
        source = (ROOT / "src" / "main.cpp").read_text(encoding="utf-8")
        start = source.index("const bool native_surface = game_active")
        end = source.index("if (texture) SDL_SetTextureScaleMode", start)
        preview = source[start:end]
        self.assertIn("|| (mcga_presentation && mcga_presentation->native_dac_active)", preview)
        self.assertIn("if (!native_surface && modern && millennium_external_modern_texture", preview)
        self.assertIn("else if (!native_surface)", preview)
        self.assertNotIn("else if (!game_active)", preview)

    def test_variable_evidence_panel_uses_language_neutral_notation(self) -> None:
        """Addresses and bytes may vary, but launcher wording must use PO text."""
        source = (ROOT / "src" / "main.cpp").read_text(encoding="utf-8")
        panel_start = source.index('            draw_text(renderer, 64, 56, tr("LAUNCH REQUEST ACCEPTED"));')
        panel_end = source.index("        SDL_RenderPresent(renderer);", panel_start)
        panel = source[panel_start:panel_end]
        dynamic_english = {
            "ORIGINAL ACTION LOOP:", "HANDLER $", "REIMPLEMENTED PREFIX ONLY:",
            "NO SAVE WRITE, NO NATIVE CALL", "LEFT/RIGHT: TABLE PAGE",
            " length 0x", ", entry 0x",
        }
        for phrase in dynamic_english:
            with self.subTest(phrase=phrase):
                self.assertNotIn(phrase, panel)


if __name__ == "__main__":
    unittest.main()
