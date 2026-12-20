#pragma once

#include "engine/runtime_host.hpp"
#include "deuteros_amiga_action_return_test.hpp"

#include <algorithm>
#include <cassert>

// Inspect the live host after the second real button press.
inline void test_deuteros_amiga_action_resume(eon::RuntimeHost& host) {
    using namespace eon;
    const auto chain = host.deuteros_amiga_title_dependency_chain_checkpoint();
    const auto memory = host.native_runtime_memory_checkpoint();
    assert(chain && memory && chain->native_callback_action_resume
        && chain->native_graphics_compatibility);
    const auto& resume = *chain->native_callback_action_resume;
    const auto& graphics = *chain->native_graphics_compatibility;
    assert(resume.eon_applied && !resume.original_execution_observed
        && !resume.original_graphics_return_observed && resume.stop_before_address == 0x22390
        && !graphics.eon_title_sprite_hidden && graphics.eon_sprite_list_updated
        && graphics.title_sprite_x == resume.sprite_x && graphics.title_sprite_y == resume.sprite_y);
    const auto read = [&](std::uint32_t address, unsigned width) {
        std::uint32_t value = 0;
        for (unsigned i = 0; i < width; ++i) {
            const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, address + i};
            const auto cell = std::lower_bound(memory->initialized_bytes.begin(),
                memory->initialized_bytes.end(), location,
                [](const auto& item, const auto& target) { return item.location < target; });
            assert(cell != memory->initialized_bytes.end() && cell->location == location);
            value = (value << 8U) | cell->value;
        }
        return value;
    };
    assert(read(0x1ffc8, 2) == resume.pointer_x && read(0x1ffce, 2) == resume.pointer_y
        && read(0x1ffda, 4) == 0x1ffe6 && read(0x2008e, 4) == 0x1ffe6
        && read(0x1ffd8, 1) == 1 && read(0x1ffd9, 1) == 0
        && read(0x202c4, 2) == 0 && read(0x2027e, 2) == 0xf690 && read(0x20280, 4) == 1);
    // Independently evaluate the word-sized ADD/TST/CMP branches at $20128.
    // X is explicitly reset to $4a by $23fc6 before the movement call.
    const auto source_step = [](std::uint16_t initial, std::uint16_t delta,
                                 std::uint16_t lower, std::uint16_t upper) {
        const auto sum = static_cast<std::uint16_t>(initial + delta);
        if (delta & 0x8000U) {
            if ((sum & 0x8000U) || sum < lower) return lower;
        } else if (sum >= upper) return upper;
        return sum;
    };
    assert(source_step(10, 0xffff, 10, 30) == 10); // lower clamp
    assert(source_step(0, 0xffff, 10, 30) == 10); // negative word
    assert(source_step(29, 1, 10, 30) == 30); // upper equality
    assert(source_step(20, 0xfffe, 10, 30) == 18); // interior
    assert(source_step(0x7fff, 1, 10, 0xffff) == 0x8000); // word arithmetic
    assert(resume.pointer_x == source_step(0x4a, static_cast<std::uint16_t>(read(0x1ee10, 2)),
        static_cast<std::uint16_t>(read(0x1ffca, 2)), static_cast<std::uint16_t>(read(0x1ffcc, 2))));
    assert(resume.sprite_x == (static_cast<std::uint16_t>(resume.pointer_x - 0x10U) >> 1U)
        && resume.sprite_y == static_cast<std::uint16_t>(resume.pointer_y - 6U));
    if (!chain->native_callback_action_return)
        throw std::runtime_error("Deuteros action return did not reach its stream");
    test_deuteros_amiga_action_return(host);
}
