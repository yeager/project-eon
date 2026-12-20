#pragma once

#include "data/deuteros_amiga_title_stage.hpp"
#include "engine/native_runtime_memory.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace eon {

enum class DeuterosAmigaGraphicsEonProvenance : std::uint8_t {
    eon_native_graphics_library_subset,
};

enum class DeuterosAmigaGraphicsEonState : std::uint8_t {
    stopped_before_custom_chip_boundary,
};

struct DeuterosAmigaGraphicsEonCheckpoint {
    std::uint64_t generation = 0;
    DeuterosAmigaGraphicsEonProvenance provenance =
        DeuterosAmigaGraphicsEonProvenance::eon_native_graphics_library_subset;
    DeuterosAmigaGraphicsEonState state =
        DeuterosAmigaGraphicsEonState::stopped_before_custom_chip_boundary;
    std::uint32_t library_token = 0;
    std::uint32_t display_base = 0;
    std::uint32_t display_byte_count = 0x7d00;
    std::uint32_t allocation_base = 0;
    std::uint32_t allocation_byte_count = 0x8000;
    std::uint32_t stop_before_address = 0x40498;
    bool title_plane_layout_established = false;
    bool observation_api_mutated = false;
    // Eon-private simple-sprite allocation. No chipset output is implied.
    bool title_sprite_allocated = false;
    std::int16_t title_sprite_number = -1;
    std::uint32_t title_sprite_descriptor = 0;
    std::uint32_t title_sprite_stop_before = 0;
    bool title_sprite_image_bound = false;
    std::uint32_t title_sprite_image_address = 0;
    std::uint32_t title_sprite_viewport = 0;
    std::uint16_t title_sprite_x = 0;
    std::uint16_t title_sprite_y = 0;
    std::array<std::uint32_t, 8> eon_sprite_slots{};
    bool title_sprite_move_prefix_applied = false;
    // Eon policy, not an observed graphics.library or chipset result.
    bool eon_sprite_viewport_initialized = false;
    bool eon_sprite_control_written = false;
    std::uint32_t eon_sprite_control = 0;
    bool eon_sprite_list_updated = false;
    bool eon_title_sprite_hidden = false;
    std::uint32_t eon_sprite_list_address = 0;
    std::array<std::uint32_t, 12> modern_title_sprite_rows{};
};

// Eon's explicitly owned semantic subset for this title's first
// graphics.library request. It prepares an opaque library token and a
// bounded 24-bit display range, then applies only the hash-locked title
// result store, local palette copy and clear. It does not execute 68k code,
// create observed OpenLibrary records, interpret custom-chip registers, or
// claim a display-plane format.
class DeuterosAmigaGraphicsEonCompatibilityService {
public:
    static constexpr std::string_view open_library_caller_sha256 =
        "42c96aa502e36711ed274b9ddf4d2d1de53abfebb4ebdf88fa99346d2b03e30b";
    static constexpr std::string_view local_setup_caller_sha256 =
        "d6b37bc6431a1fe9145ae9403a5165028ccfd856a6529d1752f824b166807223";
    static constexpr std::string_view palette_source_sha256 =
        "5903a1c83619d7667c04ac1f3c923dfaa3a1ce0d090d6fd95109616a9b506a55";
    static constexpr std::string_view clear_loop_sha256 =
        "9b02afb723e201cacb93d18d87613dee0f56369707867989209a41d9430ec5f3";

    DeuterosAmigaGraphicsEonCompatibilityService(
        std::uint64_t generation,
        const DeuterosAmigaTitleGraphicsSetupProfile& setup,
        const DeuterosAmigaTitleDisplayClearProfile& clear,
        const NativeRuntimeMemory& memory);

    // Execute the admitted FreeSprite(0), GetSprite(descriptor, -1) subset
    // against Eon's initially empty private sprite registry.
    [[nodiscard]] std::int16_t execute_title_sprite_setup(NativeRuntimeMemory& memory);
    // Apply the image-pointer store of ChangeSprite. MoveSprite remains pending.
    void bind_title_sprite_image(NativeRuntimeMemory& memory);
    // Apply the empty-list MoveSprite prefix up to the viewport check.
    void advance_title_sprite_move_prefix(NativeRuntimeMemory& memory);
    // Supply Eon's virtual display origins and apply the bounded MoveSprite
    // control-word calculation. Stops before the ROM's sprite-list helper.
    void advance_title_sprite_control_eon(NativeRuntimeMemory& memory);
    // Apply the unlinked sprite's virtual list update, using the private
    // end marker outside the viewport. This does not establish hardware DMA.
    [[nodiscard]] bool advance_title_sprite_list_eon(NativeRuntimeMemory& memory);

    // Re-enter ChangeSprite for the same owned descriptor and image. The
    // downstream MoveSprite viewport and chipset work remain pending.
    [[nodiscard]] bool reenter_title_change_sprite(
        std::uint32_t descriptor, std::uint32_t image, std::uint32_t library_base,
        NativeRuntimeMemory& memory);

    // Apply the title's ChangeSprite call with the original empty image.
    [[nodiscard]] bool hide_title_sprite_eon(std::uint32_t descriptor,
        std::uint32_t image, std::uint32_t library_base, NativeRuntimeMemory& memory);

    [[nodiscard]] bool reenter_title_move_sprite(std::uint32_t viewport,
        std::uint32_t descriptor, std::uint16_t x, std::uint16_t y,
        std::uint32_t library_base, NativeRuntimeMemory& memory);

    [[nodiscard]] const DeuterosAmigaGraphicsEonCheckpoint& checkpoint() const noexcept {
        return checkpoint_;
    }
    [[nodiscard]] const NativeRuntimeEffectBatch& effects() const noexcept {
        return effects_;
    }

private:
    DeuterosAmigaGraphicsEonCheckpoint checkpoint_;
    NativeRuntimeEffectBatch effects_;
};

} // namespace eon
