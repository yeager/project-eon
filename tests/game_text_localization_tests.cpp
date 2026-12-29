#include "game_text_localization.hpp"
#include "engine/millennium_dos_assignment_warning_presentation.hpp"
#include "data/sha256.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace {
// Additional source-addressed translations recovered after the original checks.
struct SourceExpectation {
    std::string_view id;
    eon::Platform platform;
    std::size_t offset, size;
    std::string_view original, canonical, language;
};

bool matches_additional_source(const eon::GameTextDefinition& definition) {
    constexpr std::array<SourceExpectation, 70> sources{{
        {"deuteros.atari.sidebar.resource-mining-rig-en", eon::Platform::atari_st, 0xad63, 16, "Resource Mining Rig", "Resource Mining Rig", "en"},
        {"deuteros.atari.sidebar.resource-mining-rig-fr", eon::Platform::atari_st, 0x222e0, 29, "Unité d'Exploitation Minière", "Resource Mining Rig", "fr"},
        {"deuteros.atari.sidebar.resource-mining-rig-de", eon::Platform::atari_st, 0x26f60, 18, "Bergbauausrüstung", "Resource Mining Rig", "de"},
        {"deuteros.atari.sidebar.training-en", eon::Platform::atari_st, 0xaa7c, 8, "Training", "Training", "en"},
        {"deuteros.atari.sidebar.training-fr", eon::Platform::atari_st, 0x21fc7, 9, "Formation", "Training", "fr"},
        {"deuteros.atari.sidebar.training-de", eon::Platform::atari_st, 0x26c34, 8, "Schulung", "Training", "de"},
        {"deuteros.atari.training.recruit-en", eon::Platform::atari_st, 0xabdf, 7, "Recruit", "Recruit", "en"},
        {"deuteros.atari.training.recruit-fr", eon::Platform::atari_st, 0x22158, 8, "Recruter", "Recruit", "fr"},
        {"deuteros.atari.training.recruit-de", eon::Platform::atari_st, 0x26dd1, 6, "Rekrut", "Recruit", "de"},
        {"deuteros.atari.production.apprentice-en", eon::Platform::atari_st, 0xad30, 10, "Apprentice", "Apprentice", "en"},
        {"deuteros.atari.production.apprentice-fr", eon::Platform::atari_st, 0x222ac, 8, "Apprenti", "Apprentice", "fr"},
        {"deuteros.atari.production.apprentice-de", eon::Platform::atari_st, 0x26f26, 8, "Lehrling", "Apprentice", "de"},
        {"deuteros.atari.sidebar.production-en", eon::Platform::atari_st, 0xaa97, 10, "Production", "Production", "en"},
        {"deuteros.atari.sidebar.production-fr", eon::Platform::atari_st, 0x21fe5, 10, "Production", "Production", "fr"},
        {"deuteros.atari.sidebar.production-de", eon::Platform::atari_st, 0x26c52, 10, "Produktion", "Production", "de"},
        {"deuteros.amiga.action.orbital-french", eon::Platform::amiga, 0x146c0, 8, "Orbitale", "Orbital", "fr"},
        {"deuteros.amiga.action.city-french", eon::Platform::amiga, 0x146c9, 5, "Ville", "City", "fr"},
        {"deuteros.amiga.action.colony-french", eon::Platform::amiga, 0x146cf, 7, "Colonie", "Colony", "fr"},
        {"deuteros.amiga.title.earth-french", eon::Platform::amiga, 0x15958, 4, "TERRE", "Earth", "fr"},
        {"deuteros.amiga.title.earth-city-french", eon::Platform::amiga, 0x13764, 11, "Terre-Ville", "Earth City", "fr"},
        {"deuteros.amiga.research.item-analysis-french", eon::Platform::amiga, 0x13db2, 15, "ANALYSE ARTICLE", "Item Analysis", "fr"},
        {"deuteros.amiga.research.hydrogen-methanol-fuel-french", eon::Platform::amiga, 0x13b2e, 13, "Carburant MeH", "Hydrogen Methanol Fuel", "fr"},
        {"deuteros.amiga.research.orbital-factory-section-french", eon::Platform::amiga, 0x13b3c, 22, "Section Usine Orbitale", "Orbital Factory Section", "fr"},
        {"deuteros.amiga.shuttle-view.ground-french", eon::Platform::amiga, 0x144e3, 14, "En Soute Sol  ", "In Ground Bay", "fr"},
        {"deuteros.amiga.shuttle-view.ground-german", eon::Platform::amiga, 0x16db1, 14, "In Bodenhangar", "In Ground Bay", "de"},
        {"deuteros.amiga.shuttle-view.fuel-french", eon::Platform::amiga, 0x143eb, 5, "Carb.", "Fuel:", "fr"},
        {"deuteros.amiga.shuttle-view.fuel-german", eon::Platform::amiga, 0x16cbc, 9, "Treibstf:", "Fuel:", "de"},
        {"deuteros.amiga.shuttle-view.crew-french", eon::Platform::amiga, 0x14403, 10, "Equipage: ", "Crew:", "fr"},
        {"deuteros.amiga.shuttle-view.crew-german", eon::Platform::amiga, 0x16cd6, 6, "Crew: ", "Crew:", "de"},
        {"deuteros.amiga.shuttle-view.not-installed-french", eon::Platform::amiga, 0x144bc, 12, "Non install}", "Not Installed", "fr"},
        {"deuteros.amiga.shuttle-view.not-installed-german", eon::Platform::amiga, 0x16d86, 14, "Nicht installt", "Not Installed", "de"},
        {"deuteros.amiga.shuttle-view.cargo-french", eon::Platform::amiga, 0x1443f, 6, "Cargo:", "Cargo:", "fr"},
        {"deuteros.amiga.shuttle-view.cargo-german", eon::Platform::amiga, 0x16d03, 7, "Fracht:", "Cargo:", "de"},
        {"deuteros.amiga.shuttle-view.free-french", eon::Platform::amiga, 0x13acf, 5, "libre", "free", "fr"},
        {"deuteros.amiga.shuttle-view.free-german", eon::Platform::amiga, 0x1634a, 4, "frei", "free", "de"},
        {"deuteros.amiga.shuttle-view.eta-french", eon::Platform::amiga, 0x14803, 4, "HEA:", "ETA:", "fr"},
        {"deuteros.amiga.shuttle-view.eta-german", eon::Platform::amiga, 0x170d2, 4, "GAZ:", "ETA:", "de"},
        {"deuteros.amiga.earth-shuttle.resource-label-german", eon::Platform::amiga, 0x173c4, 3, "MeH", "MeH", "de"},
        {"deuteros.amiga.earth-shuttle.resource-label-french", eon::Platform::amiga, 0x14aed, 3, "MeH", "MeH", "fr"},
        {"deuteros.amiga.new-shuttle-french", eon::Platform::amiga, 0x146d7, 16, "Nouvelle Navette", "New Shuttle", "fr"},
        {"deuteros.amiga.new-shuttle-german", eon::Platform::amiga, 0x16faa, 12, "Neues Schiff", "New Shuttle", "de"},
        {"deuteros.amiga.production.bay-vacant-french", eon::Platform::amiga, 0x13f79, 8, "  VIDE  ", "Vacant", "fr"},
        {"deuteros.atari.start.credit-en", eon::Platform::atari_st, 0xaa3e, 16, "@ 1991 i.r.bird ", "© 1991 I. R. Bird", "en"},
        {"deuteros.atari.start.credit-language-en", eon::Platform::atari_st, 0xaa4e, 7, "ENGLISH", "English", "en"},
        {"deuteros.atari.start.credit-fr", eon::Platform::atari_st, 0x21f77, 19, "@1991 i.r.bird. v1(", "© 1991 I. R. Bird", "fr"},
        {"deuteros.atari.start.credit-language-fr", eon::Platform::atari_st, 0x21f8a, 8, "francais", "French", "fr"},
        {"deuteros.atari.start.credit-de", eon::Platform::atari_st, 0x26bf1, 19, "@1991 i.r.bird v1 (", "© 1991 I. R. Bird", "de"},
        {"deuteros.atari.start.credit-language-de", eon::Platform::atari_st, 0x26c04, 7, "deutsch", "German", "de"},
        {"deuteros.atari.sidebar.send-team-to-bay-en", eon::Platform::atari_st, 0xb308, 16, "Send Team To Bay", "Send Team To Bay", "en"},
        {"deuteros.atari.sidebar.send-team-to-bay-fr", eon::Platform::atari_st, 0x22915, 26, "D}placer Equipe vers Soute", "Send Team To Bay", "fr"},
        {"deuteros.atari.sidebar.send-team-to-bay-de", eon::Platform::atari_st, 0x2759f, 24, "Team zum Hangar schicken", "Send Team To Bay", "de"},
        {"deuteros.atari.production.none-en", eon::Platform::atari_st, 0xacf5, 4, "None", "None", "en"},
        {"deuteros.atari.production.none-fr", eon::Platform::atari_st, 0x22271, 5, "Néant", "None", "fr"},
        {"deuteros.atari.production.none-de", eon::Platform::atari_st, 0x26eeb, 5, "Keine", "None", "de"},
        {"deuteros.atari.status.city-en", eon::Platform::atari_st, 0xaa32, 4, "City", "City", "en"},
        {"deuteros.atari.status.city-fr", eon::Platform::atari_st, 0x21f6a, 5, "Ville", "City", "fr"},
        {"deuteros.atari.status.city-de", eon::Platform::atari_st, 0x26be5, 4, "City", "City", "de"},
        {"deuteros.atari.status.earth-en", eon::Platform::atari_st, 0xaa2c, 5, "Earth", "Earth", "en"},
        {"deuteros.atari.status.earth-fr", eon::Platform::atari_st, 0x21f64, 5, "Terre", "Earth", "fr"},
        {"deuteros.atari.status.earth-de", eon::Platform::atari_st, 0x26be0, 4, "Erde", "Earth", "de"},
        {"deuteros.atari.sidebar.advance-time-en", eon::Platform::atari_st, 0xaaf3, 12, "Advance Time", "Advance Time", "en"},
        {"deuteros.atari.sidebar.advance-time-fr", eon::Platform::atari_st, 0x22056, 12, "Avance Temps", "Advance Time", "fr"},
        {"deuteros.atari.sidebar.advance-time-de", eon::Platform::atari_st, 0x26cd0, 17, "Zeitbeschleuniger", "Advance Time", "de"},
        {"deuteros.atari.prompt.please-wait", eon::Platform::atari_st, 0x2db45, 11, "please wait", "please wait", "en"},
        {"deuteros.atari.start.language.english", eon::Platform::atari_st, 0xeaf0, 7, "english", "English", "en"},
        {"deuteros.atari.start.language.french", eon::Platform::atari_st, 0xeafb, 8, "francais", "French", "fr"},
        {"deuteros.atari.start.language.german", eon::Platform::atari_st, 0xeb07, 7, "deutsch", "German", "de"},
        {"deuteros.atari.prompt.insert-deuteros", eon::Platform::atari_st, 0xd0d8, 22, "Please Insert Deuteros", "Please insert Deuteros", "en"},
        {"deuteros.atari.prompt.data-disk-drive", eon::Platform::atari_st, 0xd0ef, 23, "DATA Disk Into Drive A:", "DATA disk into drive A:", "en"},
        {"deuteros.atari.prompt.press-any-key", eon::Platform::atari_st, 0xd111, 25, "Press Any Key When Ready.", "Press any key when ready.", "en"},
    }};
    for (const auto& source : sources) {
        if (definition.id != source.id) continue;
        const bool atari = source.platform == eon::Platform::atari_st;
        return definition.game == eon::Game::deuteros && definition.platform == source.platform
            && definition.source_offset == source.offset && definition.source_size == source.size
            && definition.original_text == source.original && definition.canonical_english == source.canonical
            && definition.source_language == source.language
            && definition.source_leaf == (atari
                ? "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st"
                : "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf")
            && definition.source_sha256 == (atari
                ? "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
                : "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
    }
    return false;
}

constexpr std::string_view mill_com_sha256 =
    "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e";
}

int main() {
    // Original DOS/Amiga/ST strings are byte sequences, not necessarily
    // seven-bit ASCII. Provenance comparison must preserve high-bit source
    // bytes regardless of whether plain `char` is signed on the host.
    const std::vector<std::uint8_t> legacy_encoded_text{0x80U, 0xe5U};
    const std::string legacy_original{
        static_cast<char>(0x80U), static_cast<char>(0xe5U)};
    const std::string legacy_sha = eon::to_hex(eon::sha256(legacy_encoded_text));
    const eon::GameTextDefinition legacy_definition{
        eon::Game::deuteros, eon::Platform::amiga, "test.legacy", "TEST.BIN",
        legacy_sha, 0, legacy_encoded_text.size(), legacy_original,
        "Legacy text", "und"};
    assert(eon::verify_game_text_source(legacy_definition, legacy_encoded_text));

    const auto definitions = eon::game_text_definitions();
    {
        const std::array<std::pair<std::string_view,std::size_t>,3> labels{{
            {"deuteros.atari.production.none-en",0xacf5},
            {"deuteros.atari.production.none-fr",0x22271},
            {"deuteros.atari.production.none-de",0x26eeb}}};
        for(const auto& [id,offset]:labels) {
            const auto found=std::ranges::find(definitions,id,&eon::GameTextDefinition::id);
            assert(found!=definitions.end() && found->source_offset==offset
                && found->canonical_english=="None");
            const auto& d=*found;
            const eon::AdmittedGameText token{std::string(d.id),std::string(d.original_text),
                std::string(d.canonical_english),std::string(d.source_leaf),
                std::string(d.source_sha256),d.source_offset,d.source_size,std::string(d.source_language)};
            const auto localized=eon::localize_admitted_game_text_by_id(eon::Game::deuteros,
                eon::Platform::atari_st,std::span(&token,1),id,"sv",eon::Translator::from_language("sv"));
            assert(localized.displayed_text=="Ingen");
        }
    }
    {
        const std::array<std::pair<std::string_view, std::size_t>, 10> warnings{{
            {"present-output", 0x1167}, {"base", 0x117c}, {"generator", 0x1183},
            {"too-low", 0x1196}, {"refinery", 0x11ab}, {"mining", 0x2a9d},
            {"requires", 0x2ab2}, {"at-least", 0x2abd}, {"personnel", 0x2acb}, {"prompt", 0x12ac}}};
        for (const auto& [suffix, offset] : warnings) {
            const auto id = std::string("millennium.dos.resource-warning.") + std::string(suffix);
            const auto found = std::ranges::find(definitions, id, &eon::GameTextDefinition::id);
            assert(found != definitions.end() && found->source_offset == offset
                && found->source_leaf == "2200AD4.BIN"
                && found->source_sha256 == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
        }
    }
    {
        const std::array<std::pair<std::string_view, std::string_view>, 3> languages{{
            {"deuteros.atari.start.language.english", "Engelska"},
            {"deuteros.atari.start.language.french", "Franska"},
            {"deuteros.atari.start.language.german", "Tyska"}}};
        for (const auto& [id, expected] : languages) {
            const auto found = std::ranges::find(definitions, id, &eon::GameTextDefinition::id);
            assert(found != definitions.end());
            const auto& d = *found;
            const eon::AdmittedGameText token{std::string(d.id), std::string(d.original_text),
                std::string(d.canonical_english), std::string(d.source_leaf),
                std::string(d.source_sha256), d.source_offset, d.source_size, std::string(d.source_language)};
            const auto localized = eon::localize_admitted_game_text_by_id(eon::Game::deuteros,
                eon::Platform::atari_st, std::span(&token, 1), id, "sv", eon::Translator::from_language("sv"));
            assert(localized.displayed_text == expected);
        }
    }
    {
        std::vector<eon::AdmittedGameText> credits;
        for (const auto& definition : definitions) {
            if (definition.id != "deuteros.amiga.title.credit-french"
                && definition.id != "deuteros.amiga.title.credit-german") continue;
            credits.push_back({std::string(definition.id), std::string(definition.original_text),
                std::string(definition.canonical_english), std::string(definition.source_leaf),
                std::string(definition.source_sha256), definition.source_offset,
                definition.source_size, std::string(definition.source_language)});
        }
        assert(credits.size() == 2);
        const auto localized = eon::localize_admitted_game_text_table(
            eon::Game::deuteros, eon::Platform::amiga, credits, "en", eon::Translator{});
        assert(localized.size() == 2 && localized[0].source_language == "fr"
            && localized[1].source_language == "de");
        credits[0].source_language = "en";
        bool rejected = false;
        try {
            static_cast<void>(eon::localize_admitted_game_text_table(
                eon::Game::deuteros, eon::Platform::amiga, credits, "en", eon::Translator{}));
        } catch (const std::runtime_error&) { rejected = true; }
        assert(rejected);
    }
    assert(!definitions.empty());
    std::set<std::string> keys;
    for (const auto& definition : definitions) {
        if (definition.id == "millennium.dos.target-order.transit") {
            assert(definition.source_leaf == "2200AD4.BIN" && definition.source_offset == 0x12d6
                && definition.source_size == 14 && definition.original_text == "In transit to "
                && definition.canonical_english == "In transit to");
            const eon::AdmittedGameText token{std::string(definition.id), std::string(definition.original_text),
                std::string(definition.canonical_english), std::string(definition.source_leaf),
                std::string(definition.source_sha256), definition.source_offset, definition.source_size,
                std::string(definition.source_language)};
            const auto localized = eon::localize_admitted_game_text_by_id(eon::Game::millennium,
                eon::Platform::dos, std::span(&token, 1), token.id, "sv", eon::Translator::from_language("sv"));
            assert(localized.displayed_text == "På väg till" && localized.original_text == "In transit to ");
        }
        if (definition.id == "millennium.dos.home-order.landing") {
            assert(definition.source_leaf == "2200AD4.BIN" && definition.source_offset == 0x131c
                && definition.source_size == 11 && definition.original_text == "Landing on "
                && definition.canonical_english == "Landing on");
            const eon::AdmittedGameText token{std::string(definition.id), std::string(definition.original_text),
                std::string(definition.canonical_english), std::string(definition.source_leaf),
                std::string(definition.source_sha256), definition.source_offset, definition.source_size,
                std::string(definition.source_language)};
            const auto localized = eon::localize_admitted_game_text_by_id(eon::Game::millennium,
                eon::Platform::dos, std::span(&token, 1), token.id, "sv", eon::Translator::from_language("sv"));
            assert(localized.displayed_text == "Landar på" && localized.original_text == "Landing on ");
        }
        if (definition.id == "deuteros.amiga.title.earth-city") {
            assert(definition.source_offset == 90080 && definition.source_size == 9
                && definition.original_text == "Erde City" && definition.source_language == "de");
            const eon::AdmittedGameText token{std::string(definition.id), std::string(definition.original_text),
                std::string(definition.canonical_english), std::string(definition.source_leaf),
                std::string(definition.source_sha256), definition.source_offset, definition.source_size,
                std::string(definition.source_language)};
            const auto localized = eon::localize_admitted_game_text_by_id(eon::Game::deuteros,
                eon::Platform::amiga, std::span(&token, 1), token.id, "sv", eon::Translator::from_language("sv"));
            assert(localized.displayed_text == "Jordstaden" && localized.original_text == "Erde City");
        }
        if (definition.id == "deuteros.amiga.title.earth") {
            assert(definition.source_offset == 98776 && definition.source_size == 4
                && definition.original_text == "ERDE" && definition.source_language == "de");
            const eon::AdmittedGameText token{std::string(definition.id), std::string(definition.original_text),
                std::string(definition.canonical_english), std::string(definition.source_leaf),
                std::string(definition.source_sha256), definition.source_offset, definition.source_size,
                std::string(definition.source_language)};
            const auto localized = eon::localize_admitted_game_text_by_id(eon::Game::deuteros,
                eon::Platform::amiga, std::span(&token, 1), token.id, "sv", eon::Translator::from_language("sv"));
            assert(localized.displayed_text == "Jorden" && localized.original_text == "ERDE");
        }
        if (definition.id == "deuteros.amiga.title.moon") {
            const eon::AdmittedGameText token{std::string(definition.id), std::string(definition.original_text),
                std::string(definition.canonical_english), std::string(definition.source_leaf),
                std::string(definition.source_sha256), definition.source_offset, definition.source_size,
                std::string(definition.source_language)};
            const auto localized = eon::localize_admitted_game_text_by_id(eon::Game::deuteros,
                eon::Platform::amiga, std::span(&token, 1), token.id, "sv", eon::Translator::from_language("sv"));
            assert(localized.displayed_text == "Månen" && localized.original_text == "MOND");
        }
        assert(!definition.id.empty());
        assert(matches_additional_source(definition) || definition.source_leaf == "MILL.COM"
            || definition.source_leaf == "2200AD4.BIN"
            || (definition.source_leaf == "MILL22B.INF"
                && definition.source_sha256 == "e315b0ec01f2fe429fdce101765577b893d031389c540de1fbe43eca121d53e9"
                && ((definition.id == "millennium.atari.prompt.insert-disk-2"
                        && definition.source_offset == 0xc0d6 && definition.source_size == 18)
                    || (definition.id == "millennium.atari.prompt.press-any-key"
                        && definition.source_offset == 0xc0eb && definition.source_size == 15)))
            || (definition.source_leaf == "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st"
                && definition.id == "deuteros.atari.prompt.please-wait"
                && definition.source_sha256 == "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
                && definition.source_offset == 0x2db45 && definition.source_size == 11)
            || (definition.source_leaf == "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st"
                && definition.source_sha256 == "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
                && ((definition.id == "deuteros.atari.prompt.insert-deuteros" && definition.source_offset == 0xd0d8 && definition.source_size == 22)
                    || (definition.id == "deuteros.atari.prompt.data-disk-drive" && definition.source_offset == 0xd0ef && definition.source_size == 23)
                    || (definition.id == "deuteros.atari.prompt.press-any-key" && definition.source_offset == 0xd111 && definition.source_size == 25)
                    || (definition.id == "deuteros.atari.start.language.english" && definition.source_offset == 0xeaf0 && definition.source_size == 7)
                    || (definition.id == "deuteros.atari.start.language.french" && definition.source_offset == 0xeafb && definition.source_size == 8)
                    || (definition.id == "deuteros.atari.start.language.german" && definition.source_offset == 0xeb07 && definition.source_size == 7)))
            || (definition.source_leaf == "2200AD.EXE"
                && definition.id == "millennium.dos.home-order.base"
                && definition.source_sha256 == "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
                && definition.source_offset == 0x8b5a && definition.source_size == 5)
            || definition.source_leaf
                == "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf");
        assert(definition.source_sha256.size() == 64);
        if (definition.id == "deuteros.amiga.shuttle-view.earth") {
            assert(definition.source_offset == 0x799da && definition.source_size == 4
                && definition.original_text == "EARTH" && definition.canonical_english == "Earth");
        } else if (matches_additional_source(definition)) {
            // Some original text uses a different number of bytes than UTF-8.
        } else if (definition.id == "deuteros.amiga.title.the-sun") {
            // This original title is nibble-encoded in five source bytes.
            assert(definition.source_size == 5 && definition.original_text == "THE SUN");
        } else if (definition.id == "deuteros.amiga.title.moon") {
            assert(definition.source_offset == 98780 && definition.source_size == 3
                && definition.original_text == "MOND" && definition.canonical_english == "Moon");
        } else if (definition.id == "deuteros.amiga.research.status-unassigned-name") {
            // The four displayed letters occupy three nibble-encoded source bytes.
            assert(definition.source_offset == 0x9bcbc && definition.source_size == 3
                && definition.original_text == "None" && definition.canonical_english == "None");
        } else if (definition.id == "deuteros.amiga.research.status-jackson"
            || definition.id == "deuteros.amiga.research.status-straker") {
            const bool straker = definition.id == "deuteros.amiga.research.status-straker";
            assert(definition.source_offset == (straker ? 0x9bccc : 0x9bcc5) && definition.source_size == 7
                && definition.original_text == (straker ? "Straker " : "Jackson ")
                && definition.canonical_english == (straker ? "Straker" : "Jackson"));
            const eon::AdmittedGameText token{std::string(definition.id), std::string(definition.original_text),
                std::string(definition.canonical_english), std::string(definition.source_leaf),
                std::string(definition.source_sha256), definition.source_offset, definition.source_size,
                std::string(definition.source_language)};
            const auto localized = eon::localize_admitted_game_text_by_id(eon::Game::deuteros,
                eon::Platform::amiga, std::span(&token, 1), token.id, "sv", eon::Translator::from_language("sv"));
            assert(localized.displayed_text == (straker ? "Straker" : "Jackson"));
        } else if (definition.id == "deuteros.amiga.production.status-apprentice"
            || definition.id == "deuteros.amiga.production.status-apprentice-german") {
            const bool german = definition.id.ends_with("-german");
            assert(definition.source_offset == (german ? 0x1632c : 0x77aeb)
                && definition.source_size == (german ? 8 : 10)
                && definition.original_text == (german ? "Lehrling" : "Apprentice")
                && definition.canonical_english == "Apprentice");
        } else if (definition.id == "deuteros.amiga.training.return-to-pool-german") {
            // The original uses one byte for ü.
            assert(definition.source_size == 15 && definition.original_text == "Zurück zum Pool");
        } else if (definition.id == "deuteros.amiga.research.shuttle-chassis"
            || definition.id == "deuteros.amiga.research.shuttle-drive-unit") {
            const bool chassis = definition.id == "deuteros.amiga.research.shuttle-chassis";
            assert(definition.source_offset == (chassis ? 0x77b2f : 0x77b36)
                && definition.source_size == (chassis ? 6 : 13)
                && definition.original_text == (chassis ? "Shuttle Chassis" : "Shuttle Drive Unit"));
        } else {
            assert(definition.source_size == definition.original_text.size());
        }
        assert(!definition.original_text.empty());
        if (definition.platform == eon::Platform::atari_st && definition.source_language != "en") {
            assert(matches_additional_source(definition) || (definition.source_language == "fr" && definition.id == "deuteros.atari.production.none-fr"
                    && definition.source_offset == 0x22271 && definition.source_size == 5
                    && definition.original_text == "Néant" && definition.canonical_english == "None")
                || (definition.source_language == "de" && definition.id == "deuteros.atari.production.none-de"
                    && definition.source_offset == 0x26eeb && definition.source_size == 5
                    && definition.original_text == "Keine" && definition.canonical_english == "None")
                || (definition.source_language == "fr" && definition.id == "deuteros.atari.start.language.french"
                    && definition.source_offset == 0xeafb && definition.source_size == 8
                    && definition.original_text == "francais" && definition.canonical_english == "French")
                || (definition.source_language == "de" && definition.id == "deuteros.atari.start.language.german"
                    && definition.source_offset == 0xeb07 && definition.source_size == 7
                    && definition.original_text == "deutsch" && definition.canonical_english == "German"));
        } else if (definition.source_language != "en" && definition.source_language != "es") {
            assert(definition.game == eon::Game::deuteros && definition.platform == eon::Platform::amiga
                && definition.source_leaf == "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf"
                && definition.source_sha256 == "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
            const bool recognized_translation = (definition.source_language == "fr" && definition.id == "deuteros.amiga.special-report.heading-french"
                    && definition.source_offset == 86778 && definition.source_size == 17
                    && definition.original_text == "Bulletin Sp}cial." && definition.canonical_english == "Special bulletin.")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.special-report.heading-german"
                    && definition.source_offset == 97341 && definition.source_size == 13
                    && definition.original_text == "Sondermeldung" && definition.canonical_english == "Special bulletin.")
                || (definition.source_language == "fr" && definition.id == "deuteros.amiga.special-report.end-french"
                    && definition.source_offset == 86812 && definition.source_size == 12
                    && definition.original_text == "Fin Message." && definition.canonical_english == "Message Ends.")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.special-report.end-german"
                    && definition.source_offset == 97371 && definition.source_size == 12
                    && definition.original_text == "Meldung Ende" && definition.canonical_english == "Message Ends.")
                || (definition.source_language == "fr" && definition.id == "deuteros.amiga.training.return-to-pool-french"
                    && definition.source_offset == 80201 && definition.source_size == 14)
                || (definition.source_language == "fr" && definition.id == "deuteros.amiga.training.recruit-french"
                    && definition.source_offset == 80216 && definition.source_size == 8)
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.training.return-to-pool-german"
                    && definition.source_offset == 90561 && definition.source_size == 15)
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.training.recruit-german"
                    && definition.source_offset == 90577 && definition.source_size == 6)
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.title.earth-city"
                    && definition.source_offset == 90080 && definition.source_size == 9)
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.action.space"
                    && definition.source_offset == 94100 && definition.source_size == 8)
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.action.city"
                    && definition.source_offset == 94109 && definition.source_size == 4)
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.action.colony"
                    && definition.source_offset == 94114 && definition.source_size == 7)
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.title.earth"
                    && definition.source_offset == 98776 && definition.source_size == 4)
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.title.moon"
                    && definition.source_offset == 98780 && definition.source_size == 3
                    && definition.original_text == "MOND" && definition.canonical_english == "Moon")
                || (definition.source_language == "fr" && definition.id == "deuteros.amiga.title.credit-french"
                    && definition.source_offset == 79735 && definition.source_size == 28)
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.title.credit-german"
                    && definition.source_offset == 90097 && definition.source_size == 27)
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.title.news-bulletins"
                    && definition.source_offset == 90403 && definition.source_size == 20)
                || (definition.source_language == "fr" && definition.id == "deuteros.amiga.news.report-french"
                    && definition.source_offset == 87090 && definition.source_size == 12
                    && definition.original_text == "RAPPORT INFO" && definition.canonical_english == "Report")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.news.report-german"
                    && definition.source_offset == 97644 && definition.source_size == 7
                    && definition.original_text == "MELDUNG" && definition.canonical_english == "Report")
                || (definition.source_language == "fr" && definition.id == "deuteros.amiga.title.training-french"
                    && definition.source_offset == 0x137c7 && definition.original_text == "Formation")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.title.training-german"
                    && definition.source_offset == 0x16034 && definition.original_text == "Schulung")
                || (definition.source_language == "fr" && definition.id == "deuteros.amiga.title.research-french"
                    && definition.source_offset == 0x137db && definition.original_text == "Recherche")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.title.research-german"
                    && definition.source_offset == 0x16048 && definition.original_text == "Forschung")
                || (definition.source_language == "fr" && definition.id == "deuteros.amiga.title.production-french"
                    && definition.source_offset == 0x137e5 && definition.source_size == 10
                    && definition.original_text == "Production" && definition.canonical_english == "Production")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.title.production-german"
                    && definition.source_offset == 0x16052 && definition.source_size == 10
                    && definition.original_text == "Produktion" && definition.canonical_english == "Production")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.production.status-empty-german"
                    && definition.source_offset == 0x170e3 && definition.source_size == 4
                    && definition.original_text == "Leer" && definition.canonical_english == "Empty")
                || (definition.source_language == "fr" && definition.id == "deuteros.amiga.production.status-empty-french"
                    && definition.source_offset == 0x14817 && definition.source_size == 4
                    && definition.original_text == "Vide" && definition.canonical_english == "Empty")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.production.send-team-to-bay-german"
                    && definition.source_offset == 0x169b0 && definition.source_size == 24
                    && definition.original_text == "Team zum Hangar schicken" && definition.canonical_english == "Send Team To Bay")
                || (definition.source_language == "fr" && definition.id == "deuteros.amiga.production.status-none-french"
                    && definition.source_offset == 0x13a76 && definition.source_size == 5
                    && definition.original_text == "N}ant" && definition.canonical_english == "None")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.production.status-none-german"
                    && definition.source_offset == 0x162f1 && definition.source_size == 5
                    && definition.original_text == "Keine" && definition.canonical_english == "None")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.marker.team-german"
                    && definition.source_offset == 92337 && definition.source_size == 14
                    && definition.original_text == "Team arbeitet." && definition.canonical_english == "Team working.")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.marker.project-german"
                    && definition.source_offset == 92356 && definition.source_size == 11
                    && definition.original_text == "Projekt ist" && definition.canonical_english == "Project is")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.marker.percent-german"
                    && definition.source_offset == 92372 && definition.source_size == 16
                    && definition.original_text == "% fertiggestellt" && definition.canonical_english == "% complete")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.item-analysis-german"
                    && definition.source_offset == 0x16638 && definition.source_size == 19
                    && definition.original_text == "GEGENSTANDS-ANALYSE" && definition.canonical_english == "Item Analysis")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.hydrogen-methanol-fuel-german"
                    && definition.source_offset == 0x163a2 && definition.source_size == 29
                    && definition.original_text == "Wasserstoff-Methan-Treibstoff" && definition.canonical_english == "Hydrogen Methanol Fuel")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.orbital-factory-section-german"
                    && definition.source_offset == 0x163c0 && definition.source_size == 24
                    && definition.original_text == "Abschnitt Weltraumfabrik" && definition.canonical_english == "Orbital Factory Section")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.status-technician-german"
                    && definition.source_offset == 0x16732 && definition.source_size == 9
                    && definition.original_text == "Techniker" && definition.canonical_english == "Technician")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.completed-hydrogen-methanol-fuel-german"
                    && definition.source_offset == 0x17110 && definition.source_size == 12 && definition.original_text == "MeH-Treibstf")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.completed-orbital-factory-section-german"
                    && definition.source_offset == 0x1711d && definition.source_size == 10 && definition.original_text == "Element WF")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.chart.hydrogen-german"
                    && definition.source_offset == 0x16236 && definition.source_size == 9 && definition.original_text == "Wasserstf")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.chart.methane-german"
                    && definition.source_offset == 0x1624a && definition.source_size == 6 && definition.original_text == "Methan")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.cost.iron-german"
                    && definition.source_offset == 0x1620f && definition.source_size == 5
                    && definition.original_text == "Eisen" && definition.canonical_english == "Iron")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.cost.titanium-german"
                    && definition.source_offset == 0x16215 && definition.source_size == 5
                    && definition.original_text == "Titan" && definition.canonical_english == "Titanium")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.cost.aluminium-german"
                    && definition.source_offset == 0x1621b && definition.source_size == 9
                    && definition.original_text == "Aluminium" && definition.canonical_english == "Aluminium")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.cost.carbon-german"
                    && definition.source_offset == 0x16225 && definition.source_size == 9
                    && definition.original_text == "Kohlenstf" && definition.canonical_english == "Carbon")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.cost.copper-german"
                    && definition.source_offset == 0x1622f && definition.source_size == 6
                    && definition.original_text == "Kupfer" && definition.canonical_english == "Copper")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.production.status-apprentice-german"
                    && definition.source_offset == 0x1632c && definition.source_size == 8
                    && definition.original_text == "Lehrling" && definition.canonical_english == "Apprentice")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.production.bay-artisan-german"
                    && definition.source_offset == 0x167fc && definition.source_size == 12
                    && definition.original_text == "Facharbeiter" && definition.canonical_english == "Artisan")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.production.bay-vacant-german"
                    && definition.source_offset == 0x1680d && definition.source_size == 8
                    && definition.original_text == "  Frei  " && definition.canonical_english == "Vacant")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.production.assign-to-production-german"
                    && definition.source_offset == 0x169c9 && definition.source_size == 23
                    && definition.original_text == "Der Produktion zuweisen" && definition.canonical_english == "Assign to Production")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.chart.any-factory-german"
                    && definition.source_offset == 0x166fc && definition.source_size == 16 && definition.original_text == "von jeder Fabrik")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.shuttle-chassis-german"
                    && definition.source_offset == 0x16378 && definition.source_size == 15
                    && definition.original_text == "Schiffs-Chassis" && definition.canonical_english == "Shuttle Chassis")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.shuttle-drive-unit-german"
                    && definition.source_offset == 0x16388 && definition.source_size == 25
                    && definition.original_text == "Schiffs-Triebwerkseinheit" && definition.canonical_english == "Shuttle Drive Unit")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.completed-shuttle-chassis-german"
                    && definition.source_offset == 0x170fa && definition.source_size == 9
                    && definition.original_text == "Chassis S" && definition.canonical_english == "Shuttle Chassis")
                || (definition.source_language == "de" && definition.id == "deuteros.amiga.research.completed-shuttle-drive-unit-german"
                    && definition.source_offset == 0x17104 && definition.source_size == 11
                    && definition.original_text == "Triebwerk S" && definition.canonical_english == "Shuttle Drive Unit");
            assert(recognized_translation || matches_additional_source(definition));
        }
        if (definition.id.starts_with("deuteros.amiga.research.marker.")) {
            const eon::AdmittedGameText token{std::string(definition.id), std::string(definition.original_text),
                std::string(definition.canonical_english), std::string(definition.source_leaf),
                std::string(definition.source_sha256), definition.source_offset, definition.source_size,
                std::string(definition.source_language)};
            const auto localized = eon::localize_admitted_game_text_by_id(eon::Game::deuteros,
                eon::Platform::amiga, std::span(&token, 1), token.id, "sv", eon::Translator::from_language("sv"));
            assert(localized.original_text == definition.original_text);
            const auto expected = definition.canonical_english == "Team working." ? "Teamet arbetar."
                : definition.canonical_english == "Project is" ? "Projektet är" : "% klart";
            assert(localized.displayed_text == expected);
        }
        if (definition.id == "deuteros.amiga.production.status-none") {
            assert(definition.source_language == "en" && definition.source_offset == 0x77ab0
                && definition.source_size == 8 && definition.original_text == "None    "
                && definition.canonical_english == "None");
        }
        if (definition.id == "deuteros.amiga.news.report-english") {
            assert(definition.source_offset == 0x79328 && definition.source_size == 12
                && definition.original_text == "NEWS REPORTS" && definition.source_language == "en");
        }
        if (definition.id == "deuteros.amiga.news.report-english"
            || definition.id == "deuteros.amiga.news.report-french"
            || definition.id == "deuteros.amiga.news.report-german") {
            const eon::AdmittedGameText token{std::string(definition.id), std::string(definition.original_text),
                std::string(definition.canonical_english), std::string(definition.source_leaf),
                std::string(definition.source_sha256), definition.source_offset, definition.source_size,
                std::string(definition.source_language)};
            const auto localized = eon::localize_admitted_game_text_by_id(eon::Game::deuteros,
                eon::Platform::amiga, std::span(&token, 1), token.id, "sv", eon::Translator::from_language("sv"));
            assert(localized.displayed_text == "Rapport" && localized.original_text == definition.original_text);
        }
        assert(!definition.canonical_english.empty());
        assert(keys.emplace(std::string(definition.id) + ":"
            + std::string(definition.source_sha256)).second);
    }

#ifdef EON_DIRECT_DATA_DIR
    const auto load_hash_bound_source_leaf = [](const eon::GameTextDefinition& definition) {
        std::vector<std::filesystem::path> candidates;
        const auto root = std::filesystem::path(EON_DIRECT_DATA_DIR);
        for (const auto& entry : std::filesystem::recursive_directory_iterator(root)) {
            std::error_code error;
            if (!entry.is_regular_file(error) || error || entry.is_symlink(error) || error
                || entry.path().filename() != definition.source_leaf) continue;
            candidates.push_back(entry.path());
        }
        std::ranges::sort(candidates);
        for (const auto& candidate : candidates) {
            std::ifstream source_file(candidate, std::ios::binary);
            if (!source_file) continue;
            std::vector<std::uint8_t> bytes{
                std::istreambuf_iterator<char>(source_file),
                std::istreambuf_iterator<char>()};
            if (eon::to_hex(eon::sha256(bytes)) == definition.source_sha256) return bytes;
        }
        throw std::runtime_error("hash-bound game-text source leaf was not found");
    };
    std::map<std::string, std::vector<std::uint8_t>> source_leaves;
    for (const auto& definition : definitions) {
        // This configured installed directory is the exact English DOS set.
        // Spanish source ranges are exercised when the archive corpus is
        // supplied to the broader native tests; never substitute this leaf.
        if (definition.source_language != "en"
            || definition.game != eon::Game::millennium
            || definition.platform != eon::Platform::dos) continue;
        auto& source_bytes = source_leaves[std::string(definition.source_leaf)];
        if (source_bytes.empty()) {
            source_bytes = load_hash_bound_source_leaf(definition);
        }
        assert(eon::verify_game_text_source(definition, source_bytes));
    }
    const auto warning_tokens = eon::admit_all_game_text_from_source(eon::Game::millennium,
        eon::Platform::dos, "2200AD4.BIN", source_leaves.at("2200AD4.BIN"));
    const auto warning = eon::millennium_dos_assignment_warning_presentation(1, 0x11, warning_tokens);
    assert(warning && warning->selected_text.size() == 5);
    assert(warning->selected_text.front().text.id == "millennium.dos.assignment.colony-ship-for");
    assert(warning->selected_text.back().text.source_offset == 0x2841);
    const auto other_warning = eon::millennium_dos_assignment_warning_presentation(1, 0x12, warning_tokens);
    assert(other_warning && other_warning->selected_text[1].text.id == "millennium.dos.celestial.12-phobos");
    assert(other_warning->selected_text[2].x == 176 + 7 * 16);
    assert(!eon::millennium_dos_assignment_warning_presentation(1, 0x2e, warning_tokens));
    const auto incomplete = eon::millennium_dos_assignment_message_presentation(1, 0x16b, 0x11, warning_tokens);
    const auto invalid = eon::millennium_dos_assignment_message_presentation(1, 0x16f, 0x11, warning_tokens);
    assert(incomplete && incomplete->selected_text.size() == 5 && incomplete->selected_text[2].x == 224);
    assert(invalid && invalid->selected_text.size() == 4 && invalid->selected_text[2].x == 256);
    auto detached_warning_tokens = warning_tokens;
    for (auto& token : detached_warning_tokens)
        if (token.id == "millennium.dos.assignment.constructed") token.source_sha256[0] = '0';
    assert(!eon::millennium_dos_assignment_warning_presentation(1, 0x11, detached_warning_tokens));
    const auto welcome = std::ranges::find_if(definitions, [](const auto& definition) {
        return definition.id == "millennium.dos.sound.welcome";
    });
    assert(welcome != definitions.end());
    auto altered = source_leaves.at("MILL.COM");
    altered[welcome->source_offset] ^= 1U;
    assert(!eon::verify_game_text_source(*welcome, altered));

    const eon::Translator source_english;
    const auto source_welcome = eon::localize_game_text_at_source(
        eon::Game::millennium, eon::Platform::dos, "MILL.COM",
        source_leaves.at("MILL.COM"), welcome->source_offset,
        welcome->source_size, "en", source_english);
    assert(source_welcome.id == welcome->id);
    assert(source_welcome.displayed_text == "Welcome to Millennium.");

    const auto all_launcher_text = eon::localize_all_game_text_from_source(
        eon::Game::millennium, eon::Platform::dos, "MILL.COM",
        source_leaves.at("MILL.COM"), "en", source_english);
    assert(all_launcher_text.size() == 10);
    for (std::size_t index = 1; index < all_launcher_text.size(); ++index) {
        assert(all_launcher_text[index - 1].source_offset
            < all_launcher_text[index].source_offset);
    }

    const auto all_static_text = eon::localize_all_game_text_from_source(
        eon::Game::millennium, eon::Platform::dos, "2200AD4.BIN",
        source_leaves.at("2200AD4.BIN"), "sv",
        eon::Translator::from_language("sv"));
    assert(all_static_text.size() == 205);
    std::vector<eon::LocalizedGameText> all_celestial_text;
    std::copy_if(all_static_text.begin(), all_static_text.end(),
        std::back_inserter(all_celestial_text), [](const auto& text) {
            return text.id.starts_with("millennium.dos.celestial.");
        });
    assert(all_celestial_text.size() == 41);
    assert(all_celestial_text.front().language == "sv");
    assert(all_celestial_text.front().catalog_translation_used);

    bool source_rejected = false;
    const auto admitted_static_text = eon::admit_all_game_text_from_source(
        eon::Game::millennium, eon::Platform::dos, "2200AD4.BIN",
        source_leaves.at("2200AD4.BIN"));
    assert(admitted_static_text.size() == 205);
    for (const auto& [id, offset, size] : std::array{
        std::tuple{"millennium.dos.control-log.craft", 0x14deU, 17U},
        std::tuple{"millennium.dos.control-log.colonies", 0x14f7U, 9U},
        std::tuple{"millennium.dos.control-log.population", 0x1508U, 11U},
        std::tuple{"millennium.dos.control-log.ctr", 0x151bU, 7U},
        std::tuple{"millennium.dos.control-log.heading", 0x14cbU, 11U},
        std::tuple{"millennium.dos.control-log.quit", 0x2ff3U, 6U},
        std::tuple{"millennium.dos.control-log.sure", 0x3001U, 11U},
        std::tuple{"millennium.dos.control-log.no", 0x3014U, 6U},
        std::tuple{"millennium.dos.research-panel.insufficient", 0x148dU, 16U},
        std::tuple{"millennium.dos.research-panel.staff", 0x14a0U, 16U},
        std::tuple{"millennium.dos.research-panel.project", 0xe6dU, 9U},
        std::tuple{"millennium.dos.research-panel.progress", 0xe79U, 13U},
        std::tuple{"millennium.dos.research-panel.demand", 0xe89U, 16U},
        std::tuple{"millennium.dos.research-panel.stock", 0x155bU, 5U},
        std::tuple{"millennium.dos.research-panel.transfer", 0x156dU, 8U}}) {
        const auto token = std::find_if(admitted_static_text.begin(), admitted_static_text.end(),
            [id](const auto& entry) { return entry.id == id; });
        assert(token != admitted_static_text.end() && token->source_offset == offset && token->source_size == size);
    }
    const auto research_transfer = eon::localize_admitted_game_text_by_id(
        eon::Game::millennium, eon::Platform::dos, admitted_static_text,
        "millennium.dos.research-panel.transfer", "sv", eon::Translator::from_language("sv"));
    assert(research_transfer.original_text == "Transfer" && research_transfer.displayed_text == "Överföring");
    for (const auto& [id, offset] : std::array{
        std::tuple{"millennium.dos.file-panel.save-failed", 0x2b1cU},
        std::tuple{"millennium.dos.file-panel.load-failed", 0x2b31U},
        std::tuple{"millennium.dos.file-panel.not-found", 0x2b55U}}) {
        const auto token = std::find_if(admitted_static_text.begin(), admitted_static_text.end(),
            [id](const auto& entry) { return entry.id == id; });
        assert(token != admitted_static_text.end() && token->source_offset == offset && token->source_size == 13);
        assert(eon::localize_admitted_game_text_by_id(eon::Game::millennium, eon::Platform::dos,
            admitted_static_text, id, "sv", eon::Translator::from_language("sv")).catalog_translation_used);
    }
    const auto batteries = eon::localize_admitted_game_text_by_id(
        eon::Game::millennium, eon::Platform::dos, admitted_static_text,
        "millennium.dos.energy.batteries", "sv", eon::Translator::from_language("sv"));
    assert(batteries.original_text == "Batteries" && batteries.displayed_text == "Batterier");
    const auto power_source = eon::localize_admitted_game_text_by_id(
        eon::Game::millennium, eon::Platform::dos, admitted_static_text,
        "millennium.dos.energy.power-source", "sv", eon::Translator::from_language("sv"));
    assert(power_source.displayed_text == "Energikälla:");
    const auto mark = eon::localize_admitted_game_text_by_id(
        eon::Game::millennium, eon::Platform::dos, admitted_static_text,
        "millennium.dos.energy.mark-10", "sv", eon::Translator::from_language("sv"));
    assert(mark.original_text == " MkI0 " && mark.displayed_text == "MkI0");
    const auto analysis_none = eon::localize_admitted_game_text_by_id(
        eon::Game::millennium, eon::Platform::dos, admitted_static_text,
        "millennium.dos.analysis.none", "sv", eon::Translator::from_language("sv"));
    const auto analysis_progress = eon::localize_admitted_game_text_by_id(
        eon::Game::millennium, eon::Platform::dos, admitted_static_text,
        "millennium.dos.analysis.progress", "sv", eon::Translator::from_language("sv"));
    assert(analysis_none.displayed_text == "Ingen");
    assert(analysis_progress.displayed_text == "Förlopp:   %");
    const auto analysis = eon::localize_admitted_game_text_by_id(
        eon::Game::millennium, eon::Platform::dos, admitted_static_text,
        "millennium.dos.f4.analysis", "sv", eon::Translator::from_language("sv"));
    assert(analysis.displayed_text == "Analys:");
    const auto bulletin = eon::localize_admitted_game_text_by_id(
        eon::Game::millennium, eon::Platform::dos, admitted_static_text,
        "millennium.dos.f5.bulletin-board", "sv", eon::Translator::from_language("sv"));
    assert(bulletin.displayed_text == "Anslagstavla.");
    const auto colony_bulletin = eon::localize_admitted_game_text_by_id(
        eon::Game::millennium, eon::Platform::dos, admitted_static_text,
        "millennium.dos.f5.colony-established", "sv", eon::Translator::from_language("sv"));
    assert(colony_bulletin.original_text == "Colony Established."
        && colony_bulletin.displayed_text == "Koloni etablerad.");
    std::vector<eon::AdmittedGameText> admitted_celestial_text;
    std::copy_if(admitted_static_text.begin(), admitted_static_text.end(),
        std::back_inserter(admitted_celestial_text), [](const auto& text) {
            return text.id.starts_with("millennium.dos.celestial.");
        });
    assert(admitted_celestial_text.size() == 41);
    const auto admitted_swedish = eon::localize_admitted_game_text(
        eon::Game::millennium, eon::Platform::dos,
        admitted_celestial_text.front(), "sv", eon::Translator::from_language("sv"));
    assert(admitted_swedish.displayed_text == all_celestial_text.front().displayed_text);
    // Runtime tables use one presentation-mode-independent route. Calling it
    // for the same admitted source and locale therefore produces identical
    // Original and Modern text without either path retaining media bytes.
    const auto original_table = eon::localize_admitted_game_text_table(
        eon::Game::millennium, eon::Platform::dos, admitted_celestial_text,
        "sv", eon::Translator::from_language("sv"));
    const auto modern_table = eon::localize_admitted_game_text_table(
        eon::Game::millennium, eon::Platform::dos, admitted_celestial_text,
        "sv", eon::Translator::from_language("sv"));
    assert(original_table.size() == 41);
    assert(original_table.front().displayed_text == modern_table.front().displayed_text);
    assert(original_table.back().displayed_text == modern_table.back().displayed_text);
    auto reordered_table = admitted_celestial_text;
    std::swap(reordered_table[0], reordered_table[1]);
    source_rejected = false;
    try {
        static_cast<void>(eon::localize_admitted_game_text_table(
            eon::Game::millennium, eon::Platform::dos, reordered_table,
            "sv", eon::Translator::from_language("sv")));
    } catch (const std::runtime_error&) {
        source_rejected = true;
    }
    assert(source_rejected);
    source_rejected = false;
    try {
        static_cast<void>(eon::localize_admitted_game_text_table(
            eon::Game::millennium, eon::Platform::dos, {}, "en", source_english));
    } catch (const std::runtime_error&) {
        source_rejected = true;
    }
    assert(source_rejected);
    auto mixed_table = admitted_celestial_text;
    mixed_table.push_back(eon::admit_all_game_text_from_source(
        eon::Game::millennium, eon::Platform::dos, "MILL.COM",
        source_leaves.at("MILL.COM")).front());
    source_rejected = false;
    try {
        static_cast<void>(eon::localize_admitted_game_text_table(
            eon::Game::millennium, eon::Platform::dos, mixed_table,
            "en", source_english));
    } catch (const std::runtime_error&) {
        source_rejected = true;
    }
    assert(source_rejected);
    const auto admitted_by_id = eon::localize_admitted_game_text_by_id(
        eon::Game::millennium, eon::Platform::dos, admitted_celestial_text,
        admitted_celestial_text.front().id, "sv", eon::Translator::from_language("sv"));
    const auto admitted_by_original = eon::localize_admitted_game_text_by_original(
        eon::Game::millennium, eon::Platform::dos, admitted_celestial_text,
        admitted_celestial_text.front().original_text, "sv",
        eon::Translator::from_language("sv"));
    assert(admitted_by_id.id == admitted_swedish.id);
    assert(admitted_by_original.displayed_text == admitted_swedish.displayed_text);
    auto ambiguous_tokens = admitted_celestial_text;
    ambiguous_tokens.push_back(admitted_celestial_text.front());
    source_rejected = false;
    try {
        static_cast<void>(eon::localize_admitted_game_text_by_original(
            eon::Game::millennium, eon::Platform::dos, ambiguous_tokens,
            admitted_celestial_text.front().original_text, "en", source_english));
    } catch (const std::runtime_error&) {
        source_rejected = true;
    }
    assert(source_rejected);
    auto forged_token = admitted_celestial_text.front();
    forged_token.source_offset += 1;
    source_rejected = false;
    try {
        static_cast<void>(eon::localize_admitted_game_text(
            eon::Game::millennium, eon::Platform::dos, forged_token,
            "en", source_english));
    } catch (const std::runtime_error&) {
        source_rejected = true;
    }
    assert(source_rejected);

    source_rejected = false;
    try {
        static_cast<void>(eon::localize_game_text_at_source(
            eon::Game::millennium, eon::Platform::dos, "MILL.COM", altered,
            welcome->source_offset, welcome->source_size,
            "en", source_english));
    } catch (const std::runtime_error&) {
        source_rejected = true;
    }
    assert(source_rejected);

    source_rejected = false;
    try {
        static_cast<void>(eon::localize_all_game_text_from_source(
            eon::Game::millennium, eon::Platform::dos, "WRONG.BIN",
            source_leaves.at("MILL.COM"), "en", source_english));
    } catch (const std::runtime_error&) {
        source_rejected = true;
    }
    assert(source_rejected);
#endif

    const eon::Translator english;
    const auto original = eon::localize_game_text(eon::Game::millennium,
        eon::Platform::dos, mill_com_sha256, "Welcome To MILLENIUM.", "en", english);
    assert(original.id == "millennium.dos.sound.welcome");
    assert(original.original_text == "Welcome To MILLENIUM.");
    assert(original.displayed_text == "Welcome to Millennium.");
    assert(original.original_bytes_preserved);
    assert(!original.catalog_translation_used);

    for (const auto language : eon::supported_launcher_languages()) {
        if (language == "en") continue;
        const auto translator = eon::Translator::from_language(language);
        assert(!translator.empty());
        for (const auto& definition : definitions) {
            const eon::AdmittedGameText token{std::string(definition.id), std::string(definition.original_text),
                std::string(definition.canonical_english), std::string(definition.source_leaf),
                std::string(definition.source_sha256), definition.source_offset, definition.source_size,
                std::string(definition.source_language)};
            const auto localized = eon::localize_admitted_game_text(
                definition.game, definition.platform, token, language, translator);
            assert(localized.original_text == definition.original_text);
            assert(localized.source_language == definition.source_language);
            assert(!localized.displayed_text.empty());
            assert(localized.original_bytes_preserved);
            assert(localized.catalog_translation_used);
        }
    }

    bool rejected = false;
    try {
        static_cast<void>(eon::localize_game_text(eon::Game::millennium,
            eon::Platform::dos, mill_com_sha256, "unknown media text", "en", english));
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    assert(rejected);

    rejected = false;
    try {
        static_cast<void>(eon::localize_game_text(eon::Game::millennium,
            eon::Platform::dos, mill_com_sha256,
            "Welcome To MILLENIUM.", "sv", english));
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    assert(rejected);

    rejected = false;
    try {
        static_cast<void>(eon::localize_game_text(eon::Game::millennium,
            eon::Platform::dos, std::string(64, '0'),
            "Welcome To MILLENIUM.", "en", english));
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    assert(rejected);
}
