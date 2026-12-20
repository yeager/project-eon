#pragma once

#include "game_text_localization.hpp"
#include <array>

namespace eon {
inline constexpr std::array deuteros_research_marker_suffix_definitions{
    GameTextDefinition{Game::deuteros, Platform::amiga, "deuteros.amiga.research.marker.percent-english",
        "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf",
        "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 491488, 10,
        "% Complete", "% complete", "en"},
    GameTextDefinition{Game::deuteros, Platform::amiga, "deuteros.amiga.research.marker.percent-german",
        "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf",
        "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 92372, 16,
        "% fertiggestellt", "% complete", "de"}
};
} // namespace eon
