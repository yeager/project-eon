#include "engine/deuteros_amiga_post_exec_graphics_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <stdexcept>
#include <string>

namespace eon {

DeuterosAmigaPostExecGraphicsEonCompatibilityService::
DeuterosAmigaPostExecGraphicsEonCompatibilityService(
    const std::uint64_t generation,
    const DeuterosAmigaTitlePostExecGraphicsVectorProfile& graphics,
    const DeuterosAmigaTitlePostExecStateInitProfile& state_init,
    const NativeRuntimeMemory& memory) {
    if (generation == 0 || graphics.caller_address != 0x403f4
        || graphics.entry_address != 0x403c8 || graphics.a1_literal != 0x1ed24
        || graphics.a0_literal != 0x12e12 || graphics.d0_literal != 20
        || graphics.graphics_library_base_address != 0x12fec
        || graphics.graphics_library_vector != -0xc0
        || graphics.return_address != 0x403e6
        || graphics.routine_sha256
            != "3f9cf2302a4078faddd0796fc05268386d46c4be64f294b8082ba085b9609f5f"
        || state_init.caller_address != 0x403fa || state_init.entry_address != 0x20510
        || state_init.cleared_word_address != 0x202c4
        || state_init.cleared_word_value != 0 || state_init.initial_word_address != 0x2027e
        || state_init.initial_word_value != 0xf690 || state_init.initial_long_address != 0x20280
        || state_init.initial_long_value != 1 || state_init.copied_word_source_address != 0x20276
        || state_init.copied_word_destination_address != 0x2027c
        || state_init.copied_word_source_initial_value != 0
        || state_init.copied_word_source_file_offset != 0x7b276
        || state_init.loaded_stage_sha256
            != "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03"
        || state_init.return_address != 0x20536
        || state_init.routine_sha256
            != "60ee2fcb4a18f62cd2066aba2429e760a64f14cd3f07f3cfe8467972030008bc") {
        throw std::runtime_error("Unsupported Deuteros post-Exec Eon graphics profile");
    }

    const auto palette_bytes = memory.read_linear_range(0x1ed24, 40);
    const auto batch_call = memory.read_linear_range(0x404ce, 6);
    const auto batch_body = memory.read_linear_range(0x403f4, 26);
    const auto graphics_call = memory.read_linear_range(0x403f4, 6);
    const auto graphics_code = memory.read_linear_range(0x403c8, 30);
    const auto state_init_call = memory.read_linear_range(0x403fa, 6);
    const auto state_init_code = memory.read_linear_range(0x20510, 38);
    if (!palette_bytes || to_hex(sha256(*palette_bytes)) != palette_sha256
        || !batch_call
        || to_hex(sha256(*batch_call))
            != "555513267ef304f2a5cec2303f8565db8e4ed9ecb2abd7bc87b73dbe5d6c0976"
        || !batch_body
        || to_hex(sha256(*batch_body))
            != "5353ab8b18d63a51e12ef2f586a68d872981fa491ca13531198f18a2a38edf07"
        || !graphics_call
        || to_hex(sha256(*graphics_call)) != graphics.caller_sha256
        || !graphics_code
        || to_hex(sha256(*graphics_code))
            != "3f9cf2302a4078faddd0796fc05268386d46c4be64f294b8082ba085b9609f5f"
        || !state_init_call || to_hex(sha256(*state_init_call)) != state_init.caller_sha256
        || !state_init_code
        || to_hex(sha256(*state_init_code))
            != "60ee2fcb4a18f62cd2066aba2429e760a64f14cd3f07f3cfe8467972030008bc") {
        throw std::runtime_error("Deuteros Eon LoadRGB4 inputs are not owned/hash-bound");
    }

    checkpoint_.generation = generation;
    checkpoint_.palette_source_sha256 = std::string(palette_sha256);
    checkpoint_.copied_word_source_value = state_init.copied_word_source_initial_value;
    checkpoint_.copied_word_source_file_offset = state_init.copied_word_source_file_offset;
    checkpoint_.loaded_stage_sha256 = state_init.loaded_stage_sha256;
    checkpoint_.copied_word_from_hash_bound_title_image = true;
    checkpoint_.state_init_return_completed = true;
    for (std::size_t index = 0; index < checkpoint_.rgb4_palette.size(); ++index) {
        const auto high = (*palette_bytes)[index * 2U];
        const auto low = (*palette_bytes)[index * 2U + 1U];
        const auto color = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(high) << 8U) | low);
        if ((color & 0xf000U) != 0)
            throw std::runtime_error("Deuteros post-Exec palette contains a non-RGB4 word");
        checkpoint_.rgb4_palette[index] = color;
    }

    // LoadRGB4 returns void. Its Eon meaning is to retain these exact source
    // colors as palette state for the opaque target token. No target memory is
    // read or written, and no display format is inferred.
    effects_ = {"deuteros-amiga-post-exec-graphics-eon-"
            + std::to_string(generation), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x202c4},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2027e},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0xf690},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20280},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 1},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2027c},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
            state_init.copied_word_source_initial_value},
    }};
}

} // namespace eon
