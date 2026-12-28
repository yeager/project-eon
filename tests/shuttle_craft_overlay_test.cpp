#include "engine/deuteros_amiga_shuttle_craft_overlay_eon.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    assert(argc == 2);
    const auto defs = eon::game_text_definitions();
    const auto d = std::ranges::find(defs, "deuteros.amiga.shuttle-view.craft", &eon::GameTextDefinition::id);
    assert(d != defs.end());
    const eon::AdmittedGameText token{std::string(d->id), std::string(d->original_text),
        std::string(d->canonical_english), std::string(d->source_leaf), std::string(d->source_sha256),
        d->source_offset, d->source_size, std::string(d->source_language)};
    const std::array admitted{token};
    eon::DeuterosAmigaTitlePlanarSurfaceSnapshot original;
    original.valid_pixels.resize(320*200, 1);
    original.color_indices.resize(320*200, 3);
    original.rgba.resize(320*200*4, 17);
    for (const auto& [language, expected] : {std::pair{"fr","Navette spatiale"},
                                            std::pair{"de","Shuttle-Fähre"}}) {
        const auto translator = eon::Translator::from_po_file(std::filesystem::path(argv[1]) / (std::string(language)+".po"));
        auto surface = original;
        assert(!eon::localize_shuttle_craft_overlay_eon(surface, 2, 1, admitted, language, translator, {1,2,3}, 0xffffffff));
        assert(surface == original);
        assert(eon::localize_shuttle_craft_overlay_eon(surface, 1, 1, admitted, "en", translator, {1,2,3}, 0xffffffff));
        assert(surface == original);
        assert(eon::localize_shuttle_craft_overlay_eon(surface, 1, 1, admitted, language, translator, {1,2,3}, 0xffffffff));
        assert(surface.text_overlays.size() == 1 && surface.text_overlays[0].utf8 == expected);
        assert(surface.text_overlays[0].x == 16 && surface.text_overlays[0].y == 8
            && surface.text_overlays[0].width == 104);
        assert(surface.rgba[4*(8*320+16)] == 1 && surface.rgba[4*(8*320+15)] == 17);
        surface = original;
        surface.valid_pixels[8*320+16] = 0;
        const auto invalid = surface;
        assert(!eon::localize_shuttle_craft_overlay_eon(surface, 1, 1, admitted, language, translator, {1,2,3}, 0xffffffff));
        assert(surface == invalid);
        auto forged = token;
        ++forged.source_offset;
        const std::array bad{forged};
        assert(!eon::localize_shuttle_craft_overlay_eon(surface, 1, 1, bad, language, translator, {1,2,3}, 0xffffffff));
    }
}
