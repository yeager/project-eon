#pragma once

#include "engine/millennium_dos_post_gx_mcga_setup_eon.hpp"
#include "engine/millennium_dos_title_initialization_session.hpp"

namespace eon {
struct MillenniumDosTitleMcgaDispatch {
    std::uint64_t generation = 0;
    std::uint16_t handler = 0, return_ip = 0, handler_sp = 0;
    MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome setup;
    NativeRuntimeEffectBatch effects;
};

[[nodiscard]] MillenniumDosTitleMcgaDispatch execute_millennium_dos_title_mcga_dispatch(
    std::span<const std::uint8_t> titles, std::span<const std::uint8_t> driver,
    const MillenniumDosTitleMcgaDrawPrefix& prefix, std::uint16_t title_segment,
    std::uint16_t driver_segment, const NativeRuntimeMemory& memory);
}
