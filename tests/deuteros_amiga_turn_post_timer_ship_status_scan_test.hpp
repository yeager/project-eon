#pragma once

#include "engine/deuteros_amiga_turn_post_timer_ship_status_scan_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_post_ship_status_scan(const NativeRuntimeMemory& original) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    auto memory = original;
    const auto write = [&memory](std::uint32_t at, W width, std::uint32_t value) {
        assert(memory.apply({"post-ship-status-scan-test-" + std::to_string(memory.revision()), true,
            {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    const auto ship = 0x13810U;
    write(ship + 0x80, W::byte, 0);
    for (unsigned i = 0; i < 4; ++i) write(ship + 0x84 + 2 * i, W::word, 0);
    write(ship, W::word, 0x8001);
    write(ship + 0x84, W::word, 0x8001);
    write(ship + 0x88, W::word, 0);
    write(ship + 0x8a, W::word, 0x0080);
    DeuterosPostShipGroupEon caller;
    caller.accepted = true; caller.id = 1; caller.stop_before_address = 0x360fe;
    auto scan = advance_deuteros_post_ship_status_scan(caller, memory);
    if (!scan.accepted) throw std::runtime_error(scan.error
        + " code360fe=" + std::to_string(matches(memory, 0x360fe, 0x32, "aa3cd16816e9c94014c25719b08c7e57f051aa6657a72af9556fb07c62605749"))
        + " code36130=" + std::to_string(matches(memory, 0x36130, 0x58, "2242d72283cf029ed18f8c640fc35417c711284753aded5cbf29b3c0dec4adb0"))
        + " kind=" + std::to_string(read(memory, ship + 0x80, 1).value_or(999)));
    assert(scan.accepted && scan.index == 0 && scan.argument == 0x8001);
    assert(!resume_deuteros_post_ship_status_scan_ignored(scan, memory).accepted);
    write(ship + 0x84, W::word, 0x0080);
    scan = advance_deuteros_post_ship_status_scan(caller, memory);
    scan = resume_deuteros_post_ship_status_scan_ignored(scan, memory);
    assert(scan.accepted && scan.index == 3 && scan.argument == 0x0080);
    scan = resume_deuteros_post_ship_status_scan_ignored(scan, memory);
    assert(scan.accepted && scan.stop_before_address == 0x36156);
    write(ship + 0x80, W::byte, 1);
    assert(!advance_deuteros_post_ship_status_scan(caller, memory).accepted);
}
} // namespace eon::test
