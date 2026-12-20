#include "engine/deuteros_atari_intro_interrupt_trap.hpp"
#include "engine/deuteros_atari_intro_host_session.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    const auto copied = eon::DeuterosAtariDisk(*disk).read_sectors(2, 0, 1, 9);
    eon::DeuterosAtariIntroEntryResult entry{7, 11, 0, 0, 0x2478, 0x7b000, 0x1ec4};
    eon::DeuterosAtariIntroInterruptInput input{7, 12, 0x12345678, true, true};
    const auto trap = eon::prepare_deuteros_atari_intro_interrupt_trap(copied, entry, input);
    assert(trap && trap->saved_selector == 0x5678 && trap->sp == 0x2472
        && trap->trap_address == 0x1edc && trap->return_address == 0x1ede);
    assert((trap->stack == std::array<std::uint8_t, 6>{0, 0x26, 0, 0, 0x1f, 0xa6}));
    input.stack_owned = false;
    assert(!eon::prepare_deuteros_atari_intro_interrupt_trap(copied, entry, input));
    input.stack_owned = true;
    auto corrupt = copied;
    corrupt[0xc4] ^= 1;
    assert(!eon::prepare_deuteros_atari_intro_interrupt_trap(corrupt, entry, input));

    eon::DeuterosAtariRawRangeLoadPlan plan;
    plan.source_offset = 0x55800; plan.destination = 0xb000; plan.byte_count = 0x5e400;
    const auto bytes = std::span<const std::uint8_t>(*disk).subspan(plan.source_offset, plan.byte_count);
    const auto source = eon::parse_deuteros_atari_state1_display_service_boundary(bytes, plan);
    eon::DeuterosAtariVirtualDisplay display;
    display.generation = 4; display.sequence = 7;
    display.logical_screen = display.physical_screen = 0x78000;
    display.screen.resize(32000);
    eon::DeuterosAtariIntroHostSession session;
    assert(session.begin(bytes, plan, source, {4, 8, 0}, display, true));
    using Kind = eon::DeuterosAtariIntroHostEventKind;
    assert(session.submit({4, 9, Kind::key_down, 4}, bytes, plan)
        == eon::DeuterosAtariIntroHostDisposition::restored);
    std::array<std::uint8_t, 0x1200> destination{};
    const eon::DeuterosAtariIntroCallReturn call{4, 10, 11, 0x47a, 0x1234, 0x1234, 0x48a54, true, true};
    const eon::DeuterosAtariIntroStackRange stack{4, 12, 0x90000, 0x8ff00, 0x90000, true};
    const eon::DeuterosAtariIntroTrapReturn returned{4, 13, 14, 8, 0, 0x90000 - 24, 0x70000, 0, 2, true};
    const eon::DeuterosAtariIntroCopyStack copy{4, 14, 0x90000 - 4, 0x70000, 0x1e00, true, true};
    assert(session.advance_read(*disk, bytes, plan, call, stack, returned, copy, destination));
    assert(session.enter(destination, {4, 15, 0x2700, 0x78000}));
    eon::DeuterosAtariIntroInterruptInput owned{4, 16, 0x12345678, true, true};
    assert(!session.prepare_interrupt_trap(corrupt, owned) && !session.interrupt_trap());
    owned.generation = 5;
    assert(!session.prepare_interrupt_trap(destination, owned));
    owned.generation = 4;
    assert(session.prepare_interrupt_trap(destination, owned));
    assert(session.interrupt_trap() && session.state()->display.sequence == 16);
    assert(!session.prepare_interrupt_trap(destination, {4, 17, 0, true, true}));
}
