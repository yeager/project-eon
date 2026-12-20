#pragma once

#include "engine/deuteros_amiga_title_workspace_load_eon.hpp"

namespace eon {

struct DeuterosAmigaPostWorkspaceEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t stop_before_address = 0x4050a;
    std::uint32_t graphics_call = 0;
    std::uint8_t initial_flag = 0;
    bool eon_completed = false;
    bool eon_sprite_updated = false;
    bool original_graphics_return_observed = false;
};

struct DeuterosAmigaPostWorkspaceEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostWorkspaceEonCheckpoint checkpoint;
};

// $389a4 returns to $40504. The first local path tests $1ffd8,
// optionally calls the already owned ChangeSprite subset, then clears
// $1ffd9 at $2022e. No original library return is asserted.
[[nodiscard]] inline DeuterosAmigaPostWorkspaceEonResult
advance_deuteros_amiga_post_workspace(
    const DeuterosAmigaTitleWorkspaceLoadEonCheckpoint& load,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaPostWorkspaceEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto pointer = [&memory](std::uint32_t address) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, 4);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    const auto flag = memory.read_linear_range(0x1ffd8, 2);
    const auto& g = graphics.checkpoint();
    if (!load.eon_loaded || !load.generation || load.generation != g.generation
        || load.stop_before_address != 0x389a4 || load.bytes != 0x30200
        || !flag || (*flag)[0] != 0 || !pointer(0x12fec)
        || *pointer(0x12fec) != g.library_token
        || !matches(0x389a4, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(0x40504, 6, "ce9c44a0a83e370fdf54b5ec8ef0ffd72c170b007419176403293d2a54f91188")
        || !matches(0x2022a, 76, "a7f7c0c3efa60284b3d292249b3560da4d832ff0c5dfa34711b72604760b39a9")
        || !matches(0x200dc, 30, "6e36c860c280c651947ad0ea6ef868759fbc7bfac67d89af219135e4751e6e6f")
        || pointer(0x2008e) != std::optional<std::uint32_t>{0x1ffe6}
        || !g.title_sprite_image_bound || g.title_sprite_descriptor != 0x1ffda
        || g.title_sprite_image_address != 0x1ffe6)
        return reject("Deuteros post-workspace path lacks owned code, flag or sprite");

    auto next_memory = memory;
    auto next_graphics = graphics;
    const auto applied = next_memory.apply({"deuteros-post-workspace-flags-"
        + std::to_string(load.generation), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2008e},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1ffe6},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
    }});
    if (!applied.accepted) { result.error = applied.error; return result; }
    try {
        if (!next_graphics.reenter_title_change_sprite(0x1ffda, 0x1ffe6,
                g.library_token, next_memory)
            || !next_graphics.reenter_title_move_sprite(0x12e12, 0x1ffda,
                g.title_sprite_x, g.title_sprite_y, g.library_token, next_memory))
            return reject("Deuteros post-workspace ChangeSprite is outside the owned path");
        next_graphics.advance_title_sprite_control_eon(next_memory);
        if (!next_graphics.advance_title_sprite_list_eon(next_memory))
            return reject("Deuteros post-workspace sprite list is outside the owned path");
    } catch (const std::exception& error) {
        result.error = error.what();
        return result;
    }
    const auto cleared = next_memory.apply({"deuteros-post-workspace-clear-"
        + std::to_string(load.generation), true, {{
        1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd9},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
    if (!cleared.accepted) { result.error = cleared.error; return result; }
    result.checkpoint.generation = load.generation;
    result.checkpoint.graphics_call = 0x200f4;
    result.checkpoint.eon_completed = true;
    result.checkpoint.eon_sprite_updated = true;
    memory = std::move(next_memory);
    graphics = std::move(next_graphics);
    result.accepted = true;
    return result;
}

} // namespace eon
