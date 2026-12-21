#include "engine/deuteros_atari_intro_host_session.hpp"
#include "engine/deuteros_atari_intro_host_session.hpp"
#include "engine/deuteros_atari_physical_raw_reader.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    const auto physical_state0 = eon::read_deuteros_atari_physical_raw_range(*disk, 0x4800, 0x4800);
    assert(physical_state0 && eon::to_hex(eon::sha256(*physical_state0)) ==
        "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2");
    const auto side_switch = eon::read_deuteros_atari_physical_raw_range(*disk, 79 * 0x1200, 0x2400);
    const eon::DeuterosAtariDisk physical_disk(*disk);
    const auto last_side0 = physical_disk.read_sectors(79, 0, 1, 9);
    const auto first_side1 = physical_disk.read_sectors(0, 1, 1, 9);
    assert(side_switch && std::equal(last_side0.begin(), last_side0.end(), side_switch->begin())
        && std::equal(first_side1.begin(), first_side1.end(), side_switch->begin() + 0x1200));
    assert(!eon::read_deuteros_atari_physical_raw_range(*disk, 1, 512));
    assert(!eon::read_deuteros_atari_physical_raw_range(*disk, 159 * 0x1200, 0x1400));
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

}
