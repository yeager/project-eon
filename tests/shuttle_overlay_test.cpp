#include "engine/deuteros_amiga_shuttle_text_overlay_eon.hpp"
#include <cassert>

int main(int argc, char** argv) {
    assert(argc == 2);
    const auto defs = eon::game_text_definitions();
    const auto d = std::ranges::find(defs, "deuteros.amiga.shuttle-view.earth", &eon::GameTextDefinition::id);
    assert(d != defs.end());
    const eon::AdmittedGameText token{std::string(d->id), std::string(d->original_text),
        std::string(d->canonical_english), std::string(d->source_leaf), std::string(d->source_sha256),
        d->source_offset, d->source_size, std::string(d->source_language)};
    const std::array admitted{token};
    const auto translator = eon::Translator::from_po_file(std::filesystem::path(argv[1]) / "sv.po");
    eon::DeuterosAmigaTitlePlanarSurfaceSnapshot original;
    original.valid_pixels.resize(320*200, 1);
    original.color_indices.resize(320*200, 3);
    original.rgba.resize(320*200*4, 17);
    const eon::DeuterosShuttlePlanetTextEon text{0x20b18, 0, 0x799da,
        "deuteros.amiga.shuttle-view.earth", 4, 0x50000+41, 5};
    auto surface = original;
    assert(!eon::localize_shuttle_planet_overlay_eon(surface, text, 2, 1, 0x50000,
        admitted, "sv", translator, {1,2,3}, 0xffffffff));
    assert(surface == original);
    assert(eon::localize_shuttle_planet_overlay_eon(surface, text, 1, 1, 0x50000,
        admitted, "en", translator, {1,2,3}, 0xffffffff));
    assert(surface == original);
    assert(eon::localize_shuttle_planet_overlay_eon(surface, text, 1, 1, 0x50000,
        admitted, "sv", translator, {1,2,3}, 0xffffffff));
    assert(surface.text_overlays.size() == 1 && surface.text_overlays[0].utf8 == "Jorden");
    assert(surface.text_overlays[0].x == 8 && surface.text_overlays[0].y == 1
        && surface.text_overlays[0].width == 40);
    assert(surface.rgba[4*(320+8)] == 1 && surface.rgba[4*(320+7)] == 17);
    surface = original;
    surface.valid_pixels[320+8] = 0;
    const auto invalid = surface;
    assert(!eon::localize_shuttle_planet_overlay_eon(surface, text, 1, 1, 0x50000,
        admitted, "sv", translator, {1,2,3}, 0xffffffff));
    assert(surface == invalid);
    auto wrong = text;
    ++wrong.source_offset;
    assert(!eon::localize_shuttle_planet_overlay_eon(surface, wrong, 1, 1, 0x50000,
        admitted, "sv", translator, {1,2,3}, 0xffffffff));
}
