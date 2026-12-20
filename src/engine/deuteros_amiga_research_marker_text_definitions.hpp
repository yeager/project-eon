#pragma once

#include "game_text_localization.hpp"
#include <array>

namespace eon {
// Marker metadata also appears in the central game-text table. The focused
// source test checks both copies for agreement.
inline constexpr std::string_view deuteros_research_marker_leaf =
    "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf";
inline constexpr std::string_view deuteros_research_marker_disk_hash =
    "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38";
inline constexpr std::array deuteros_research_marker_text_definitions{
    GameTextDefinition{Game::deuteros, Platform::amiga, "deuteros.amiga.research.marker.team-english",
        deuteros_research_marker_leaf, deuteros_research_marker_disk_hash, 491455, 13,
        "Team Working.", "Team working.", "en"},
    GameTextDefinition{Game::deuteros, Platform::amiga, "deuteros.amiga.research.marker.project-english",
        deuteros_research_marker_leaf, deuteros_research_marker_disk_hash, 491473, 10,
        "Project is", "Project is", "en"},
    GameTextDefinition{Game::deuteros, Platform::amiga, "deuteros.amiga.research.marker.team-german",
        deuteros_research_marker_leaf, deuteros_research_marker_disk_hash, 92337, 14,
        "Team arbeitet.", "Team working.", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga, "deuteros.amiga.research.marker.project-german",
        deuteros_research_marker_leaf, deuteros_research_marker_disk_hash, 92356, 11,
        "Projekt ist", "Project is", "de"}
};
} // namespace eon
