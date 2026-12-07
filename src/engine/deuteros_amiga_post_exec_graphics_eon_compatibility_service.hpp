#pragma once

#include "data/deuteros_amiga_title_stage.hpp"
#include "engine/native_runtime_memory.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace eon {

enum class DeuterosAmigaPostExecGraphicsEonState : std::uint8_t {
    returned_to_batch_after_hash_bound_state_init,
};

struct DeuterosAmigaPostExecGraphicsEonCheckpoint {
    std::uint64_t generation = 0;
    DeuterosAmigaPostExecGraphicsEonState state =
        DeuterosAmigaPostExecGraphicsEonState::returned_to_batch_after_hash_bound_state_init;
    std::uint32_t call_address = 0x403e0;
    std::uint32_t palette_target_token = 0x12e12;
    std::uint32_t palette_source_address = 0x1ed24;
    std::uint32_t color_count = 20;
    std::array<std::uint16_t, 20> rgb4_palette{};
    std::string palette_source_sha256;
    std::uint16_t copied_word_source_value = 0;
    std::uint32_t copied_word_source_file_offset = 0;
    std::string loaded_stage_sha256;
    std::uint32_t state_init_entry = 0x20510;
    std::uint32_t return_address = 0x40400;
    std::uint32_t stop_before_address = 0x40400;
    bool copied_word_from_hash_bound_title_image = false;
    bool state_init_return_completed = false;
    bool load_rgb4_return_is_void = true;
    bool viewport_layout_claimed = false;
    bool display_copy_claimed = false;
    bool observation_api_mutated = false;
};

// Eon's private semantic subset for the hash-locked post-Exec LoadRGB4 call.
// `$12e12` is treated only as an opaque palette-target token: this service
// never dereferences it or claims an Amiga ViewPort representation. The
// state-init source word comes only from its offset in the exact hash-locked
// title load image, not from an invented runtime observation.
class DeuterosAmigaPostExecGraphicsEonCompatibilityService {
public:
    static constexpr std::string_view palette_sha256 =
        "5903a1c83619d7667c04ac1f3c923dfaa3a1ce0d090d6fd95109616a9b506a55";

    DeuterosAmigaPostExecGraphicsEonCompatibilityService(
        std::uint64_t generation,
        const DeuterosAmigaTitlePostExecGraphicsVectorProfile& graphics,
        const DeuterosAmigaTitlePostExecStateInitProfile& state_init,
        const NativeRuntimeMemory& memory);

    [[nodiscard]] const DeuterosAmigaPostExecGraphicsEonCheckpoint& checkpoint()
        const noexcept { return checkpoint_; }
    [[nodiscard]] const NativeRuntimeEffectBatch& effects() const noexcept {
        return effects_;
    }

private:
    DeuterosAmigaPostExecGraphicsEonCheckpoint checkpoint_;
    NativeRuntimeEffectBatch effects_;
};

} // namespace eon
