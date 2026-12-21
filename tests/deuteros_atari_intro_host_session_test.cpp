#include "engine/deuteros_atari_intro_host_session.hpp"
#include "engine/deuteros_atari_intro_runtime.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    eon::DeuterosAtariRawRangeLoadPlan plan;
    plan.source_offset = 0x55800;
    plan.destination = 0xb000;
    plan.byte_count = 0x5e400;
    const auto bytes = std::span<const std::uint8_t>(*disk).subspan(plan.source_offset, plan.byte_count);
    const auto source = eon::parse_deuteros_atari_state1_display_service_boundary(bytes, plan);
    eon::DeuterosAtariVirtualDisplay display;
    display.generation = 4;
    display.sequence = 7;
    display.logical_screen = display.physical_screen = 0x78000;
    display.palette[0] = 0x123;
    display.palette[15] = 0x456;
    display.screen.resize(32000);
    eon::DeuterosAtariIntroHostSession session;
    using Kind = eon::DeuterosAtariIntroHostEventKind;
    using Result = eon::DeuterosAtariIntroHostDisposition;
    assert(session.submit({4, 8, Kind::key_down, 4}, bytes, plan) == Result::rejected);
    assert(!session.begin(bytes, plan, source, {4, 8, 0}, display, false));
    assert(session.begin(bytes, plan, source, {4, 8, 0}, display, true));
    assert(!session.begin(bytes, plan, source, {4, 9, 0}, display, true));
    assert(session.submit({5, 9, Kind::key_down, 4}, bytes, plan) == Result::rejected);
    assert(session.submit({4, 8, Kind::key_down, 4}, bytes, plan) == Result::rejected);
    assert(session.submit({4, 9, static_cast<Kind>(99), 4}, bytes, plan) == Result::rejected);
    assert(session.submit({4, 9, Kind::key_down, 4, true}, bytes, plan) == Result::ignored);
    assert(session.submit({4, 10, Kind::focus_lost}, bytes, plan) == Result::ignored);
    assert(session.submit({4, 11, Kind::key_down, 4}, bytes, plan) == Result::ignored);
    assert(session.submit({4, 12, Kind::focus_gained}, bytes, plan) == Result::ignored);
    assert(session.submit({4, 13, Kind::key_up, 4}, bytes, plan) == Result::ignored);
    assert(session.submit({4, 14, Kind::key_down, 512}, bytes, plan) == Result::rejected);
    auto damaged = std::vector<std::uint8_t>(bytes.begin(), bytes.end());
    damaged[0x48006] ^= 1;
    assert(session.submit({4, 15, Kind::key_down, 4}, damaged, plan) == Result::rejected);
    assert(!session.restore() && session.state()->display.palette[0] == 0x777);
    assert(session.submit({4, 16, Kind::key_up, 4}, bytes, plan) == Result::ignored);
    assert(session.submit({4, 17, Kind::key_down, 4}, bytes, plan) == Result::restored);
    assert(session.restore()->stop_before_relative_offset == 0x48a52
        && !session.restore()->original_execution_observed);
    assert(session.state()->display.palette[0] == 0x123
        && session.state()->display.palette[15] == 0x456);
    assert(session.submit({4, 18, Kind::key_down, 5}, bytes, plan) == Result::rejected);
    std::array<std::uint8_t, 0x1200> destination{};
    const eon::DeuterosAtariIntroCallReturn call{4, 18, 19, 0x47a, 0x1234, 0x1234, 0x48a54, true, true};
    const eon::DeuterosAtariIntroStackRange stack{4, 20, 0x90000, 0x8ff00, 0x90000, true};
    const eon::DeuterosAtariIntroTrapReturn trap{4, 21, 14, 8, 0, 0x90000 - 24, 0x70000, 0, 2, true};
    const eon::DeuterosAtariIntroCopyStack copy{4, 22, 0x90000 - 4, 0x70000, 0x1e00, true, true};
    auto invalid = trap;
    invalid.result_word = 0x8000;
    assert(!session.advance_read(*disk, bytes, plan, call, stack, invalid, copy, destination));
    assert(!session.copy());
    const auto copied = session.advance_read(*disk, bytes, plan, call, stack, trap, copy, destination);
    assert(copied && copied->next_address == 0x1e00 && copied->sp == 0x90000);
    assert(session.copy() && session.state()->display.sequence == 22);
    assert(!session.advance_read(*disk, bytes, plan, call, stack, trap, copy, destination));
    const eon::DeuterosAtariIntroEntryCpu cpu{4, 23, 0x2700, 0x78000};
    assert(!session.enter(destination, {4, 22, 0x2700, 0x78000}));
    const auto entry = session.enter(destination, cpu);
    assert(entry && entry->next_address == 0x1ec4 && session.entry());
    assert(session.state()->display.sequence == 23 && !session.enter(destination, cpu));

    eon::DeuterosAtariIntroRuntime runtime;
    auto damaged_disk = *disk;
    damaged_disk[0] ^= 1;
    assert(!runtime.begin(damaged_disk, plan, source, 9));
    assert(!runtime.snapshot());
    assert(runtime.begin(*disk, plan, source, 9));
    const auto first = runtime.snapshot();
    assert(first && first->waiting && !first->restored && first->frame.width == 320
        && first->frame.height == 200 && first->frame.rgba.size() == 320U * 200U * 4U);
    assert(first->localized_frame && first->text_positions
        && first->localized_frame->rgba != first->frame.rgba);
    for (const auto& position : *first->text_positions)
        assert(position.width && position.x + position.width <= 320 && position.y + 9 <= 200);
    assert(!runtime.begin(*disk, plan, source, 9));
    assert(runtime.submit(Kind::key_down, 4, true, *disk, plan) == Result::ignored);
    assert(runtime.snapshot()->waiting);
    assert(runtime.submit(Kind::focus_lost, 0, false, *disk, plan) == Result::ignored);
    assert(runtime.submit(Kind::key_down, 4, false, *disk, plan) == Result::ignored);
    assert(runtime.submit(Kind::focus_gained, 0, false, *disk, plan) == Result::ignored);
    assert(runtime.submit(Kind::key_down, 4, false, *disk, plan) == Result::restored);
    const auto restored = runtime.snapshot();
    assert(restored && restored->restored && !restored->waiting
        && restored->sequence > first->sequence && restored->frame.rgba != first->frame.rgba);
    assert(!restored->localized_frame && !restored->text_positions);
}
