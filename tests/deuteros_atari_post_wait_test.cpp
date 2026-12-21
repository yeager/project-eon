#include "engine/deuteros_atari_native_runtime_implementation.hpp"
#include "data/zip_archive.hpp"
#include "data/sha256.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <thread>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    eon::DeuterosAtariNativeRuntime runtime;
    assert(runtime.begin(*disk, 9));
    const auto tick = [&] {
        std::this_thread::sleep_for(std::chrono::milliseconds(21));
        return runtime.advance();
    };
    while (runtime.snapshot()->sequence < 83) assert(tick());
    // A press on odd source clock 83 is latched until clock 84.
    assert(runtime.observe_mouse_buttons(false, true));
    assert(tick() && runtime.snapshot()->sequence == 84);
    // $13a80 holds the previous screen until the right button is released.
    assert(!tick() && runtime.snapshot()->sequence == 84);
    assert(runtime.observe_mouse_buttons(false, false));
    assert(tick() && runtime.snapshot()->sequence == 85);
    assert(!runtime.snapshot()->wait_text);
    while (runtime.snapshot()->sequence < 277) assert(tick());
    // A brief press on the odd counter survives release at the even
    // counter. The source dispatches it without a release wait.
    assert(runtime.observe_mouse_buttons(false, true));
    assert(tick() && runtime.snapshot()->sequence == 278);
    // Original 68000 trace, source VBL clock $c1, sprite $15.
    assert(eon::to_hex(eon::sha256(runtime.snapshot()->frame.rgba)) ==
        "03f9c8118ef95f2732b56a041baaca53fc78e1998971d70a650c2bdfaffaaba7");
    // Selection 1 reaches the sound fade service immediately on the
    // even source counter, without waiting for right-button release.
    assert(runtime.observe_mouse_buttons(false, false));
    const auto revision = runtime.snapshot()->presentation_revision;
    assert(tick() && runtime.snapshot()->sequence == 278);
    assert(runtime.snapshot()->stop_before_address == 0x1563e);
    assert(runtime.snapshot()->presentation_revision > revision);
    unsigned waits = 0;
    while (runtime.snapshot()->stop_before_address != 0xb000 && waits++ < 769)
        assert(tick() && runtime.snapshot()->sequence == 278);
    assert(runtime.snapshot()->stop_before_address == 0xb000);
    // The reloaded entry now continues into the source-bound language menu.
    assert(tick() && runtime.snapshot()->menu_phase == eon::DeuterosAtariMenuPhase::language);
    assert(runtime.snapshot()->stop_before_address == 0x27b28);
    assert(!tick()); // The menu waits for a fresh keyboard input.
}
