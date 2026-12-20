#include "engine/deuteros_atari_intro_presentation.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk && disk->size() == 737280);
    eon::DeuterosAtariRawRangeLoadPlan plan;
    plan.source_offset = 0x55800;
    plan.destination = 0xb000;
    plan.byte_count = 0x5e400;
    const auto state = std::span<const std::uint8_t>(*disk).subspan(plan.source_offset, plan.byte_count);
    // Controlled host state only. The disk does not establish these values.
    eon::DeuterosAtariIntroDisplayState display{3, 5, 0x78000, 0x78000, 0, true, {}};
    display.palette[15] = 0x0777;
    const std::vector<std::uint8_t> screen(32000);
    const auto frame = eon::present_deuteros_atari_intro(state, plan, display, screen, 3, 4);
    assert(frame && frame->partial && frame->records == 18 && frame->next_relative_offset == 0x48442);
    assert(frame->frame.width == 320 && frame->frame.height == 200);
    bool white = false;
    for (std::size_t i = 0; i < frame->frame.rgba.size(); i += 4) {
        const auto& p = frame->frame.rgba;
        if (p[i] == 255 && p[i + 1] == 255 && p[i + 2] == 255) white = true;
        assert(p[i + 3] == 255);
    }
    assert(white);
    assert(!eon::present_deuteros_atari_intro(state, plan, display, screen, 4, 4));
    assert(!eon::present_deuteros_atari_intro(state, plan, display, screen, 3, 5));
    display.setscreen_returned = false;
    assert(!eon::present_deuteros_atari_intro(state, plan, display, screen, 3, 4));
    display.setscreen_returned = true;
    display.physical_screen += 256;
    assert(!eon::present_deuteros_atari_intro(state, plan, display, screen, 3, 4));
    display.physical_screen = display.logical_screen;
    display.resolution = 1;
    assert(!eon::present_deuteros_atari_intro(state, plan, display, screen, 3, 4));
    display.resolution = 0;
    display.palette[0] = 0x0888;
    assert(!eon::present_deuteros_atari_intro(state, plan, display, screen, 3, 4));
}
