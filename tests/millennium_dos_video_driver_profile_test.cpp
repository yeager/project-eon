#include "data/millennium_dos_video_driver.hpp"
#include "engine/millennium_dos_video_function_31_session.hpp"
#include "engine/millennium_dos_video_function_13_session.hpp"
#include "engine/millennium_dos_video_function_13_interrupt_session.hpp"
#include "engine/millennium_dos_video_function_zero_session.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"
#include "engine/millennium_dos_video_function_four_eon_compatibility.hpp"
#include "engine/millennium_dos_virtual_vga_eon_palette.hpp"
#include "engine/millennium_dos_title_memory_eon_compatibility.hpp"
#include "engine/millennium_dos_title_file_eon_compatibility.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_video_function_six_clip_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_address_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_register_select_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_prepare_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_address_call_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_lookup_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_alignment_session.hpp"
#include "engine/millennium_dos_video_function_six_ega_plane_copy_session.hpp"
#include "engine/millennium_dos_ega_latch_xchg.hpp"
#include "engine/millennium_dos_ega_unaligned_copy_session.hpp"
#include "engine/millennium_dos_ega_unaligned_entry_session.hpp"
#include "engine/millennium_dos_video_function_six_mcga_table_session.hpp"
#include "engine/millennium_dos_video_function_six_mcga_pointer_setup_session.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

std::vector<std::uint8_t> read_driver(const std::filesystem::path& path,
    const std::size_t expected_size) {
    if (expected_size == 0 || expected_size > 4'632) {
        throw std::runtime_error("Invalid bound for Millennium DOS video-driver leaf");
    }
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        throw std::runtime_error("Missing real Millennium DOS video-driver leaf: " + path.filename().string());
    }
    std::vector<std::uint8_t> bytes(expected_size);
    stream.read(reinterpret_cast<char*>(bytes.data()),
        static_cast<std::streamsize>(bytes.size()));
    if (stream.gcount() != static_cast<std::streamsize>(bytes.size())) {
        throw std::runtime_error("Millennium DOS video-driver leaf changed size while being read");
    }
    char trailing_byte = 0;
    if (stream.get(trailing_byte)) {
        throw std::runtime_error("Millennium DOS video-driver leaf exceeds its bounded size");
    }
    if (!stream.eof() || stream.bad()) {
        throw std::runtime_error("Unable to finish reading Millennium DOS video-driver leaf");
    }
    return bytes;
}

std::vector<std::uint8_t> read_title(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) throw std::runtime_error("Missing real Millennium TITLES.EXE");
    std::vector<std::uint8_t> bytes(7022);
    stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (stream.gcount() != static_cast<std::streamsize>(bytes.size()))
        throw std::runtime_error("Millennium TITLES.EXE changed size while being read");
    char trailing = 0;
    if (stream.get(trailing) || !stream.eof() || stream.bad())
        throw std::runtime_error("Millennium TITLES.EXE exceeds its bounded size");
    return bytes;
}

std::vector<std::uint8_t> read_title_library(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) throw std::runtime_error("Missing real Millennium TITLE.LIB");
    std::vector<std::uint8_t> bytes(18'907);
    stream.read(reinterpret_cast<char*>(bytes.data()),
        static_cast<std::streamsize>(bytes.size()));
    if (stream.gcount() != static_cast<std::streamsize>(bytes.size()))
        throw std::runtime_error("Millennium TITLE.LIB changed size while being read");
    char trailing = 0;
    if (stream.get(trailing) || !stream.eof() || stream.bad())
        throw std::runtime_error("Millennium TITLE.LIB exceeds its bounded size");
    return bytes;
}

struct DriverPairPaths {
    std::filesystem::path ega;
    std::filesystem::path mcga;
};

DriverPairPaths find_hash_admitted_driver_pair(const std::filesystem::path& root) {
    constexpr std::uintmax_t ega_size = 4'632;
    constexpr std::uintmax_t mcga_size = 4'366;
    constexpr std::size_t max_entries = 10'000;
    struct Candidate {
        std::filesystem::path ega;
        std::filesystem::path mcga;
    };
    std::map<std::filesystem::path, Candidate> candidates;
    std::size_t visited = 0;
    std::error_code error;
    std::filesystem::recursive_directory_iterator entry(
        root, std::filesystem::directory_options::skip_permission_denied, error);
    const std::filesystem::recursive_directory_iterator end;
    if (error) throw std::runtime_error("Unable to scan direct Millennium DOS media directory");
    for (; entry != end; entry.increment(error)) {
        if (error) throw std::runtime_error("Unable to continue scanning direct Millennium DOS media directory");
        if (++visited > max_entries) {
            throw std::runtime_error("Direct Millennium DOS media scan exceeds its entry bound");
        }
        const auto status = entry->symlink_status(error);
        if (error) throw std::runtime_error("Unable to inspect direct Millennium DOS media entry");
        if (std::filesystem::is_symlink(status)) {
            if (entry->is_directory(error)) entry.disable_recursion_pending();
            if (error) throw std::runtime_error("Unable to inspect direct Millennium DOS symlink");
            continue;
        }
        if (!std::filesystem::is_regular_file(status)) continue;
        const auto name = entry->path().filename().string();
        const bool is_ega = name == "EGA640.BIN";
        const bool is_mcga = name == "MCGA.BIN";
        if (!is_ega && !is_mcga) continue;
        const auto expected_size = is_ega ? ega_size : mcga_size;
        const auto size = entry->file_size(error);
        if (error) throw std::runtime_error("Unable to inspect direct Millennium DOS driver size");
        if (size != expected_size) continue;
        auto& candidate = candidates[entry->path().parent_path()];
        (is_ega ? candidate.ega : candidate.mcga) = entry->path();
    }
    if (error) throw std::runtime_error("Unable to finish scanning direct Millennium DOS media directory");

    for (const auto& [directory, candidate] : candidates) {
        static_cast<void>(directory);
        if (candidate.ega.empty() || candidate.mcga.empty()) continue;
        auto ega_bytes = read_driver(candidate.ega, static_cast<std::size_t>(ega_size));
        auto mcga_bytes = read_driver(candidate.mcga, static_cast<std::size_t>(mcga_size));
        try {
            static_cast<void>(eon::parse_millennium_dos_video_driver(
                ega_bytes, eon::MillenniumDosVideoDriverKind::ega640));
            static_cast<void>(eon::parse_millennium_dos_video_driver(
                mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga));
            return {candidate.ega, candidate.mcga};
        } catch (const std::exception&) {
            // A collection can include unrelated files with the same leaf
            // names. Continue until both hash-bound driver identities match.
        }
    }
    throw std::runtime_error("No hash-admitted EGA640/MCGA driver pair found in direct media directory");
}

template<typename Function>
void expect_rejected(Function&& function) {
    bool rejected = false;
    try {
        function();
    } catch (const std::exception&) {
        rejected = true;
    }
    assert(rejected);
}

} // namespace

int main(const int argc, char** argv) {
    if (argc != 2) {
        return 2;
    }
    const auto root = std::filesystem::path(argv[1]);
    const auto driver_paths = find_hash_admitted_driver_pair(root);
    const auto ega_bytes = read_driver(driver_paths.ega, 4'632);
    const auto mcga_bytes = read_driver(driver_paths.mcga, 4'366);
    const auto eg6_bytes = read_driver(driver_paths.mcga.parent_path() / "EG6TXT.BIN", 2'040);
    const auto title_bytes = read_title(driver_paths.mcga.parent_path() / "TITLES.EXE");
    const auto title_library_bytes = read_title_library(
        driver_paths.mcga.parent_path() / "TITLE.LIB");
    constexpr std::uint16_t eon_title_segment = 0x3000;
    const auto ega = eon::parse_millennium_dos_video_driver(
        ega_bytes, eon::MillenniumDosVideoDriverKind::ega640);
    const auto mcga = eon::parse_millennium_dos_video_driver(
        mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga);

    assert(ega.function_zero_cached_mode_known_branch_target == 0x1db);
    assert(ega.function_zero_cached_mode_query_interrupt_site == 0x1d6);
    assert(ega.function_zero_cached_mode_store_instruction == 0x1d8);
    assert(ega.function_zero_verify_mode_interrupt_site == 0x1e2);
    assert(ega.function_zero_mode_match_branch_target == 0x1eb);
    assert(ega.function_zero_mode_mismatch_return == 0x1ea);
    assert(mcga.function_zero_cached_mode_known_branch_target == 0x1f9);
    assert(mcga.function_zero_cached_mode_query_interrupt_site == 0x1f4);
    assert(mcga.function_zero_cached_mode_store_instruction == 0x1f6);
    assert(mcga.function_zero_verify_mode_interrupt_site == 0x200);
    assert(mcga.function_zero_mode_match_branch_target == 0x209);
    assert(mcga.function_zero_mode_mismatch_return == 0x208);

    // The exact EGA640 $099a loop supports partial first/last bytes and skips
    // planes disabled by the runtime $0193 map mask. Test its byte semantics
    // with an owned destination preimage so unknown pixels are never filled.
    constexpr std::uint16_t copy_source_segment = 0x2000;
    constexpr std::uint16_t copy_source_offset = 0x0100;
    constexpr std::uint16_t copy_destination_offset = 804;
    eon::NativeRuntimeMemory edge_copy_memory;
    eon::NativeRuntimeEffectBatch edge_copy_seed{
        "millennium-ega-edge-copy-real-driver-fixture",true,{}};
    for (std::uint8_t plane = 0; plane < 4U; ++plane) {
        for (std::uint16_t row = 0; row < 2U; ++row) {
            for (std::uint16_t column = 0; column < 3U; ++column) {
                const auto source_value = static_cast<std::uint8_t>(
                    0x20U + plane * 0x20U + row * 3U + column);
                edge_copy_seed.effects.push_back({edge_copy_seed.effects.size() + 1U,
                    {eon::NativeRuntimeAddressSpace::dos_segmented,copy_source_segment,
                        copy_source_offset + static_cast<std::uint32_t>(plane) * 0x20U
                            + static_cast<std::uint32_t>(row) * 5U + column},
                    eon::MemoryTransferElementWidth::byte,
                    eon::NativeRuntimeByteOrder::little_endian,source_value});
                edge_copy_seed.effects.push_back({edge_copy_seed.effects.size() + 1U,
                    {eon::NativeRuntimeAddressSpace::ega_planar,plane,
                        copy_destination_offset + static_cast<std::uint32_t>(row) * 80U + column},
                    eon::MemoryTransferElementWidth::byte,
                    eon::NativeRuntimeByteOrder::little_endian,0xa5U});
            }
        }
    }
    assert(edge_copy_memory.apply(edge_copy_seed).accepted);
    const eon::MillenniumDosVideoFunctionSixEgaPlaneCopySession xor_copy(
        ega_bytes,edge_copy_memory,copy_source_segment,copy_source_offset,0x20,5,2,
        0xa000,copy_destination_offset,77,2,2,0xf0,0x0f,0x18,0x099a,0x0f);
    assert(xor_copy.outcome().writes.size() == 24
        && xor_copy.outcome().unknown_masked_write_count == 0);
    {
        // The real post-layout sprite targets the off-screen EGA aperture.
        // Match its two-byte row and $c0 right mask with owned test bytes.
        eon::NativeRuntimeMemory offscreen;
        eon::NativeRuntimeEffectBatch seed{"ega-offscreen-edge", true, {}};
        const auto put = [&](const eon::NativeRuntimeLocation location, std::uint8_t value) {
            seed.effects.push_back({seed.effects.size() + 1U, location,
                eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, value});
        };
        for (unsigned offset = 0; offset < 3U * 0x18U + 7U * 3U + 3U; ++offset)
            put({eon::NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x65f6U + offset}, 0x5a);
        for (unsigned plane = 0; plane < 4; ++plane)
            for (unsigned row = 0; row < 8; ++row)
                for (unsigned col = 0; col < 3; ++col) {
                    put({eon::NativeRuntimeAddressSpace::ega_planar,
                        static_cast<std::uint16_t>(plane), 0x46cfU + row * 80U + col}, 0xa5);
                }
        assert(offscreen.apply(seed).accepted);
        const eon::MillenniumDosVideoFunctionSixEgaPlaneCopySession copy(
            ega_bytes, offscreen, 0x3000, 0x65f6, 0x18, 3, 0, 0xa000, 0x46cf,
            77, 2, 8, 0xff, 0xc0, 0x18, 0x099a, 0x0f);
        assert(copy.outcome().writes.size() == 96 && !copy.outcome().unknown_masked_write_count);
        for (const auto& write : copy.outcome().writes)
            assert(write.value == ((write.offset - 0x46cfU) % 80U < 2
                ? (0xa5U ^ 0x5aU) : (0xa5U ^ (0x5aU & 0xc0U))));
    }
    for (const auto& write : xor_copy.outcome().writes) {
        const auto row = (write.offset - copy_destination_offset) / 80U;
        const auto column = (write.offset - copy_destination_offset) % 80U;
        const auto source = static_cast<std::uint8_t>(0x20U + write.plane * 0x20U + row * 3U + column);
        const auto mask = column == 0 ? 0xf0U : column == 2 ? 0x0fU : 0xffU;
        assert(write.value == static_cast<std::uint8_t>(0xa5U ^ (source & mask)));
    }
    const eon::MillenniumDosVideoFunctionSixEgaPlaneCopySession edge_copy(
        ega_bytes,edge_copy_memory,copy_source_segment,copy_source_offset,0x20,5,2,
        0xa000,copy_destination_offset,77,2,2,0xf0,0x0f,0,0x099a,0x0f);
    assert(edge_copy.outcome().width_bytes == 3
        && edge_copy.outcome().height == 2
        && edge_copy.outcome().writes.size() == 4U * 2U * 3U
        && edge_copy.outcome().unknown_masked_write_count == 0
        && edge_copy.outcome().next_instruction_address == 0x09fd);
    eon::NativeRuntimeEffectBatch edge_copy_effects{
        "millennium-ega-edge-copy-real-driver-effects",true,{}};
    for (const auto& write : edge_copy.outcome().writes) {
        edge_copy_effects.effects.push_back({edge_copy_effects.effects.size() + 1U,
            {eon::NativeRuntimeAddressSpace::ega_planar,write.plane,write.offset},
            eon::MemoryTransferElementWidth::byte,
            eon::NativeRuntimeByteOrder::little_endian,write.value});
    }
    assert(edge_copy_memory.apply(edge_copy_effects).accepted);
    for (std::uint8_t plane = 0; plane < 4U; ++plane) {
        for (std::uint16_t row = 0; row < 2U; ++row) {
            const auto source_base = copy_source_offset
                + static_cast<std::uint32_t>(plane) * 0x20U
                + static_cast<std::uint32_t>(row) * 5U;
            const auto destination_base = copy_destination_offset
                + static_cast<std::uint32_t>(row) * 80U;
            const auto first_source = *edge_copy_memory.read_byte({
                eon::NativeRuntimeAddressSpace::dos_segmented,copy_source_segment,source_base});
            const auto middle_source = *edge_copy_memory.read_byte({
                eon::NativeRuntimeAddressSpace::dos_segmented,copy_source_segment,source_base + 1U});
            const auto last_source = *edge_copy_memory.read_byte({
                eon::NativeRuntimeAddressSpace::dos_segmented,copy_source_segment,source_base + 2U});
            assert(edge_copy_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,
                plane,destination_base}) == static_cast<std::uint8_t>((0xa5U & 0x0fU)
                    | (first_source & 0xf0U)));
            assert(edge_copy_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,
                plane,destination_base + 1U}) == middle_source);
            assert(edge_copy_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,
                plane,destination_base + 2U}) == static_cast<std::uint8_t>((0xa5U & 0xf0U)
                    | (last_source & 0x0fU)));
        }
    }

    // The row-two unaligned routine contains three hash-admitted XCHG sites.
    // Exercise one instruction with fully owned plane preimages and explicit
    // register knowledge; this does not model the caller or row loop.
    constexpr std::uint16_t latch_offset = 1'200;
    eon::NativeRuntimeMemory latch_memory;
    eon::NativeRuntimeEffectBatch latch_seed{"ega-latch-owned-preimage",true,{}};
    constexpr std::array<std::uint8_t, 4> latch_preimage{0xa5,0x33,0x5a,0xc3};
    for (std::uint8_t plane = 0; plane < 4U; ++plane) {
        latch_seed.effects.push_back({latch_seed.effects.size() + 1U,
            {eon::NativeRuntimeAddressSpace::ega_planar,plane,latch_offset},
            eon::MemoryTransferElementWidth::byte,
            eon::NativeRuntimeByteOrder::little_endian,latch_preimage[plane]});
    }
    assert(latch_memory.apply(latch_seed).accepted);
    eon::MillenniumDosEgaLatchRegisterState latch_registers;
    latch_registers.graphics_controller = {0,0,0,0,0,0,0x05,0,0x0f};
    latch_registers.graphics_controller_known_mask = (1U << 0U) | (1U << 1U)
        | (1U << 3U) | (1U << 4U) | (1U << 5U) | (1U << 6U) | (1U << 8U);
    latch_registers.sequencer_map_mask = 0x05;
    latch_registers.sequencer_map_mask_known = true;
    const auto latch_xchg = eon::MillenniumDosEgaLatchXchg::execute(ega_bytes,
        latch_registers,0x0ae4,latch_offset,0x3c,latch_memory,"ega-latch-xchg-test");
    assert(latch_xchg.instruction_address == 0x0ae4
        && latch_xchg.read_data_returned_in_al == latch_preimage[0]
        && latch_xchg.latches_before_write == latch_preimage
        && latch_xchg.plane_write_mask == 0x05
        && latch_xchg.memory_applied
        && latch_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,0,latch_offset})
            == 0xac
        && latch_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,1,latch_offset})
            == latch_preimage[1]
        && latch_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,2,latch_offset})
            == 0x5c
        && latch_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,3,latch_offset})
            == latch_preimage[3]);

    auto set_reset_registers = latch_registers;
    set_reset_registers.graphics_controller[0] = 0x01;
    set_reset_registers.graphics_controller[1] = 0x01;
    set_reset_registers.graphics_controller[8] = 0xff;
    set_reset_registers.sequencer_map_mask = 0x01;
    const auto set_reset = eon::MillenniumDosEgaLatchXchg::execute(ega_bytes,
        set_reset_registers,0x0af8,latch_offset,0x00,latch_memory,
        "ega-latch-set-reset-test");
    assert(set_reset.read_data_returned_in_al == 0xac
        && set_reset.plane_values_after_write[0] == 0xff
        && set_reset.plane_write_mask == 0x01
        && latch_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,0,latch_offset})
            == 0xff);

    auto rotate_registers = latch_registers;
    rotate_registers.graphics_controller[3] = 0x01;
    rotate_registers.graphics_controller[8] = 0xff;
    rotate_registers.sequencer_map_mask = 0x02;
    const auto rotated = eon::MillenniumDosEgaLatchXchg::execute(ega_bytes,
        rotate_registers,0x0b10,latch_offset,0x03,latch_memory,
        "ega-latch-rotate-test");
    assert(rotated.plane_values_after_write[1] == 0x81
        && latch_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,1,latch_offset})
            == 0x81);

    auto xor_registers = latch_registers;
    xor_registers.graphics_controller[3] = 0x18;
    xor_registers.graphics_controller[8] = 0xff;
    xor_registers.sequencer_map_mask = 0x04;
    const auto xored = eon::MillenniumDosEgaLatchXchg::execute(ega_bytes,
        xor_registers,0x0ae4,latch_offset,0x0f,latch_memory,"ega-latch-xor-test");
    assert(xored.plane_values_after_write[2] == 0x53
        && latch_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,2,latch_offset})
            == 0x53);

    constexpr std::uint16_t unaligned_source_segment = 0x2100;
    constexpr std::uint16_t unaligned_source_offset = 0x0200;
    constexpr std::uint16_t unaligned_destination_offset = 1'300;
    eon::NativeRuntimeMemory unaligned_memory;
    eon::NativeRuntimeEffectBatch unaligned_seed{"ega-unaligned-first-xchg-inputs",true,{}};
    unaligned_seed.effects.push_back({1,
        {eon::NativeRuntimeAddressSpace::dos_segmented,unaligned_source_segment,
            unaligned_source_offset},eon::MemoryTransferElementWidth::byte,
        eon::NativeRuntimeByteOrder::little_endian,0x3c});
    unaligned_seed.effects.push_back({2,
        {eon::NativeRuntimeAddressSpace::dos_segmented,unaligned_source_segment,
            unaligned_source_offset + 1U},eon::MemoryTransferElementWidth::byte,
        eon::NativeRuntimeByteOrder::little_endian,0x96});
    for (std::uint8_t plane = 0; plane < 4U; ++plane) {
        unaligned_seed.effects.push_back({unaligned_seed.effects.size() + 1U,
            {eon::NativeRuntimeAddressSpace::ega_planar,plane,unaligned_destination_offset},
            eon::MemoryTransferElementWidth::byte,
            eon::NativeRuntimeByteOrder::little_endian,latch_preimage[plane]});
    }
    assert(unaligned_memory.apply(unaligned_seed).accepted);
    const auto unaligned_first =
        eon::MillenniumDosEgaUnalignedCopySession::execute_first_xchg(ega_bytes,
            latch_registers,unaligned_memory,unaligned_source_segment,
            unaligned_source_offset,unaligned_destination_offset,2,0x0ae4,
            "ega-unaligned-first-edge");
    assert(unaligned_first.xchg_instruction_address == 0x0ae4
        && unaligned_first.next_instruction_address == 0x0ae7
        && unaligned_first.first_source_byte == 0x3c
        && unaligned_first.second_source_byte == 0x96
        && unaligned_first.cpu_data_written == 0x25
        && unaligned_first.xchg.cpu_data_before_read == 0x25
        && unaligned_first.xchg.read_data_returned_in_al == latch_preimage[0]
        && unaligned_first.stopped_at_next_instruction_boundary
        && unaligned_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,
            0,unaligned_destination_offset}) == 0xa5
        && unaligned_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,
            1,unaligned_destination_offset}) == latch_preimage[1]
        && unaligned_memory.read_byte({eon::NativeRuntimeAddressSpace::ega_planar,
            2,unaligned_destination_offset}) == 0x55);

    eon::MillenniumDosVideoFunctionSixEgaPrepareOutcome unaligned_prepared;
    unaligned_prepared.source_segment = 0x2100;
    unaligned_prepared.ds_restored = 0x2800;
    unaligned_prepared.source_width = 16;
    unaligned_prepared.source_height = 2;
    unaligned_prepared.width_groups = 4;
    unaligned_prepared.image_byte_count_low = 8;
    unaligned_prepared.bp_source_row_offset = 0x0200;
    unaligned_prepared.stack_writes = {{{0x08f2,0x3000,0xd9e0,4},
        {0x08fb,0x3000,0xd9de,0x2100}}};
    eon::MillenniumDosVideoFunctionSixEgaAlignmentOutcome unaligned_alignment;
    unaligned_alignment.endpoint =
        eon::MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::unaligned_route;
    unaligned_alignment.next_instruction_address = 0x0a5d;
    unaligned_alignment.final_di = 1'203;
    unaligned_alignment.reads = {{1,0x091e,0x3000,0x1351,2},
        {2,0x0930,0x3000,0x1359,16},{3,0x0944,0x3000,0x1355,3}};
    unaligned_alignment.first_mask_write =
        eon::MillenniumDosVideoFunctionSixEgaAlignmentByteWrite{0x092d,0x2800,0x01c5,0x0f};
    unaligned_alignment.second_mask_write =
        eon::MillenniumDosVideoFunctionSixEgaAlignmentByteWrite{0x0941,0x2800,0x01c6,0xf0};
    const auto make_unaligned_entry_memory = [](const std::uint8_t bitmap) {
        eon::NativeRuntimeMemory memory;
        eon::NativeRuntimeEffectBatch seed{"ega-unaligned-entry-owned-register-inputs",true,{}};
        const auto append_word = [&](const std::uint16_t segment, const std::uint16_t offset,
            const std::uint16_t value) {
            seed.effects.push_back({seed.effects.size() + 1U,
                {eon::NativeRuntimeAddressSpace::dos_segmented,segment,offset},
                eon::MemoryTransferElementWidth::word,
                eon::NativeRuntimeByteOrder::little_endian,value});
        };
        const auto append_byte = [&](const std::uint16_t segment, const std::uint16_t offset,
            const std::uint8_t value) {
            seed.effects.push_back({seed.effects.size() + 1U,
                {eon::NativeRuntimeAddressSpace::dos_segmented,segment,offset},
                eon::MemoryTransferElementWidth::byte,
                eon::NativeRuntimeByteOrder::little_endian,value});
        };
        append_word(0x3000,0x1351,2);
        append_word(0x3000,0x1355,3);
        append_word(0x3000,0x1357,2);
        append_word(0x3000,0x1359,16);
        append_word(0x3000,0xd9dc,16);
        append_word(0x3000,0xd9de,0x2100);
        append_word(0x3000,0xd9e0,4);
        append_word(0x3000,0xd9e2,0x0246);
        append_word(0x2800,0x01c3,8);
        append_byte(0x2800,0x01c5,0x0f);
        append_byte(0x2800,0x01c6,0xf0);
        append_byte(0x2800,0x0193,bitmap);
        assert(memory.apply(seed).accepted);
        return memory;
    };
    auto unaligned_entry_memory = make_unaligned_entry_memory(0x0d);
    const auto unaligned_entry = eon::MillenniumDosEgaUnalignedEntrySession::derive(
        ega_bytes,unaligned_entry_memory,0x2800,0x3000,0x1349,0x3000,0xd9dc,
        0xa000,1'203,0x1234,0x0246,unaligned_prepared,unaligned_alignment);
    constexpr std::array<std::uint16_t,4> unaligned_consumed_words{
        16,0x2100,4,0x0246};
    assert(unaligned_entry.entry_instruction_address == 0x0a5d
        && unaligned_entry.next_instruction_address == 0x0aae
        && unaligned_entry.consumed_stack_words
            == unaligned_consumed_words
        && unaligned_entry.stack_pointer_after_pops == 0xd9e4
        && unaligned_entry.entry_ax == 0x1201
        && unaligned_entry.entry_bx == 0x1349
        && unaligned_entry.entry_cx == 0x0204
        && unaligned_entry.entry_dx == 0xa000
        && unaligned_entry.entry_ds == 0x2800
        && unaligned_entry.entry_es == 0x3000
        && unaligned_entry.entry_si == 0x0200
        && unaligned_entry.entry_di == 1'203
        && unaligned_entry.entry_bp == 2
        && unaligned_entry.entry_sp == 0xd9dc
        && unaligned_entry.source_segment == 0x2100
        && unaligned_entry.source_width_groups == 4
        && unaligned_entry.destination_segment == 0xa000
        && unaligned_entry.destination_offset == 1'203
        && unaligned_entry.source_offset == 0x0200
        && unaligned_entry.height == 2
        && unaligned_entry.x_phase == 2 && unaligned_entry.y_phase == 3
        && unaligned_entry.shift_count == 6
        && unaligned_entry.grouped_width == 5
        && unaligned_entry.destination_row_advance == 75
        && unaligned_entry.source_row_advance_before_dec == 0xffff
        && unaligned_entry.source_row_advance_at_push == 0xfffe
        && unaligned_entry.adjusted_ax == 4
        && unaligned_entry.bx_at_plane_test == 0xfffe
        && unaligned_entry.cx_at_plane_test == 0x0102
        && unaligned_entry.dx_at_plane_test == 75
        && unaligned_entry.first_mask == 0x0f
        && unaligned_entry.second_mask == 0xf0
        && unaligned_entry.plane_bitmap == 0x0d
        && unaligned_entry.selected_plane_mask == 0x01
        && unaligned_entry.selected_plane
        && unaligned_entry.interior_full_byte_count == 3
        && unaligned_entry.destination_xchg_count == 5
        && !unaligned_entry.mask_cleanup_taken
        && unaligned_entry.stopped_before_plane_body);
    auto unselected_entry_memory = make_unaligned_entry_memory(0x0e);
    const auto unselected_entry = eon::MillenniumDosEgaUnalignedEntrySession::derive(
        ega_bytes,unselected_entry_memory,0x2800,0x3000,0x1349,0x3000,0xd9dc,
        0xa000,1'203,0x1234,0x0246,unaligned_prepared,unaligned_alignment);
    assert(!unselected_entry.selected_plane
        && unselected_entry.next_instruction_address == 0x0aae
        && unselected_entry.interior_full_byte_count == 3
        && unselected_entry.height == 2);
    auto detached_stack_memory = make_unaligned_entry_memory(0x0d);
    eon::NativeRuntimeEffectBatch detached_stack{"ega-unaligned-entry-detached-stack",true,{{1,
        {eon::NativeRuntimeAddressSpace::dos_segmented,0x3000,0xd9e0},
        eon::MemoryTransferElementWidth::word,
        eon::NativeRuntimeByteOrder::little_endian,5}}};
    assert(detached_stack_memory.apply(detached_stack).accepted);
    expect_rejected([&] {
        static_cast<void>(eon::MillenniumDosEgaUnalignedEntrySession::derive(
            ega_bytes,detached_stack_memory,0x2800,0x3000,0x1349,0x3000,0xd9dc,
            0xa000,1'203,0x1234,0x0246,unaligned_prepared,unaligned_alignment));
    });

    expect_rejected([&] {
        auto unknown = latch_registers;
        unknown.graphics_controller_known_mask &= static_cast<std::uint16_t>(~(1U << 5U));
        static_cast<void>(eon::MillenniumDosEgaLatchXchg::execute(ega_bytes,unknown,
            0x0ae4,latch_offset,0,latch_memory,"ega-latch-unknown-register"));
    });
    expect_rejected([&] {
        auto unsupported = latch_registers;
        unsupported.graphics_controller[5] = 1;
        static_cast<void>(eon::MillenniumDosEgaLatchXchg::execute(ega_bytes,unsupported,
            0x0af8,latch_offset,0,latch_memory,"ega-latch-write-mode-one"));
    });
    expect_rejected([&] {
        auto changed_driver = ega_bytes;
        changed_driver[0x0ae4] ^= 1U;
        static_cast<void>(eon::MillenniumDosEgaLatchXchg::execute(changed_driver,
            latch_registers,0x0ae4,latch_offset,0,latch_memory,"ega-latch-changed-driver"));
    });
    expect_rejected([&] {
        eon::NativeRuntimeMemory uninitialized;
        static_cast<void>(eon::MillenniumDosEgaLatchXchg::execute(ega_bytes,
            latch_registers,0x0b10,latch_offset,0,uninitialized,
            "ega-latch-missing-preimage"));
    });
    expect_rejected([&] {
        static_cast<void>(eon::MillenniumDosEgaLatchXchg::execute(ega_bytes,
            latch_registers,0x0ae4,16'000,0,latch_memory,"ega-latch-offset-bound"));
    });

    eon::NativeRuntimeMemory unknown_edge_memory;
    eon::NativeRuntimeEffectBatch unknown_edge_seed{
        "millennium-ega-edge-copy-unknown-destination",true,{}};
    for (std::uint16_t row = 0; row < 2U; ++row) {
        for (std::uint16_t column = 0; column < 3U; ++column) {
            unknown_edge_seed.effects.push_back({unknown_edge_seed.effects.size() + 1U,
                {eon::NativeRuntimeAddressSpace::dos_segmented,copy_source_segment,
                    copy_source_offset + static_cast<std::uint32_t>(row) * 5U + column},
                eon::MemoryTransferElementWidth::byte,
                eon::NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint8_t>(0x40U + row * 3U + column)});
        }
    }
    assert(unknown_edge_memory.apply(unknown_edge_seed).accepted);
    const eon::MillenniumDosVideoFunctionSixEgaPlaneCopySession unknown_edge_copy(
        ega_bytes,unknown_edge_memory,copy_source_segment,copy_source_offset,0x20,5,2,
        0xa000,copy_destination_offset,77,3,2,0xf0,0,0,0x099a,0x01);
    assert(unknown_edge_copy.outcome().writes.size() == 4
        && unknown_edge_copy.outcome().unknown_masked_write_count == 2);

    const eon::MillenniumDosVideoFunctionSixEgaPlaneCopySession selected_planes_copy(
        ega_bytes,edge_copy_memory,copy_source_segment,copy_source_offset,0x20,5,2,
        0xa000,copy_destination_offset,77,2,2,0xf0,0x0f,0,0x099a,0x05);
    assert(selected_planes_copy.outcome().writes.size() == 2U * 2U * 3U
        && std::ranges::all_of(selected_planes_copy.outcome().writes,
            [](const auto& write) { return write.plane == 0U || write.plane == 2U; }));

    const auto exercise_virtual_vga = [&title_bytes, &title_library_bytes, &eg6_bytes](const auto& bytes,
        const eon::MillenniumDosVideoDriverKind kind,
        const eon::MillenniumDosVideoDriverEonProvenance provenance,
        const std::uint64_t generation, const std::uint16_t segment,
        const std::uint8_t expected_mode, const std::uint8_t expected_columns) {
        eon::MillenniumDosVideoDriverEonCheckpoint driver_checkpoint;
        driver_checkpoint.provenance = provenance;
        driver_checkpoint.driver_kind = kind;
        driver_checkpoint.load_segment = segment;
        driver_checkpoint.admitted_byte_count = bytes.size();
        driver_checkpoint.vector_segment = segment;
        driver_checkpoint.exact_leaf_hash_admitted = true;
        driver_checkpoint.driver_bytes_loaded = true;
        driver_checkpoint.eon_owned_vector_installed = true;
        driver_checkpoint.video_mode_request.mode = expected_mode;
        driver_checkpoint.video_mode_request.width = expected_mode == 0x13 ? 320 : 640;
        driver_checkpoint.video_mode_request.height = 200;

        const eon::MillenniumDosVideoFunctionZeroEonCompatibilityService pending(
            bytes, provenance, kind, generation, segment);
        eon::MillenniumDosVirtualVgaEonCompatibilityService virtual_vga(
            generation,
            eon::MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
        const auto executed = virtual_vga.execute_function_zero(
            bytes, title_bytes, driver_checkpoint, pending.checkpoint());
        assert(executed.accepted && executed.backend_result
            && executed.backend_result->mode_before == 0x03
            && executed.backend_result->mode_after == expected_mode
            && executed.backend_result->set_mode_accepted
            && executed.checkpoint.initial_mode == 0x03
            && executed.checkpoint.current_mode == expected_mode
            && executed.checkpoint.requested_mode == expected_mode
            && executed.checkpoint.active_text_columns == expected_columns
            && executed.checkpoint.active_display_page == 0
            && executed.checkpoint.function_zero_complete
            && !executed.checkpoint.original_bios_observed
            && !executed.checkpoint.sdl_renderer_attached
            && executed.checkpoint.private_int91_return_created
            && executed.checkpoint.function_zero_request_count == 1
            && executed.checkpoint.private_int91_return
            && executed.checkpoint.private_int91_return->provenance
                == eon::MillenniumDosPrivateInt91EonProvenance::eon_virtual_vga_count_one_path
            && !executed.checkpoint.private_int91_return->original_bios_observed
            && !executed.checkpoint.private_int91_return->observer_api_advanced
            && executed.checkpoint.private_int91_return->driver_return_flags == 0x0202
            && executed.checkpoint.private_int91_return->driver_return_ax
                == (kind == eon::MillenniumDosVideoDriverKind::mcga ? 0x0101 : 0x0401)
            && executed.checkpoint.private_int91_return->selected_mode_callee
                == 0x1ac6
            && executed.checkpoint.private_int91_return->next_request_ax == 4
            && executed.checkpoint.private_int91_return->next_request_bx == 0x1ac5
            && executed.checkpoint.private_int91_return->next_interrupt_address == 0x0127
            && executed.checkpoint.private_int91_return->next_request_flags == 0x0246
            && executed.checkpoint.private_int91_return->next_wrapper_return_address == 0x1ad1
            && executed.checkpoint.call_count
                == (pending.checkpoint().cached_mode_query_required ? 3U : 2U));
        if (expected_mode == 0x0e) {
            constexpr std::uint16_t eg6_segment = 0x5000;
            eon::MillenniumDosInt93TextSession text(eg6_bytes, eon::MillenniumDosTextDriverKind::ega6,
                {"063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20",
                    eg6_segment, eg6_segment, 0});
            eon::MillenniumDosInt93EgaDrawObservation draw;
            draw.sequence = 1; draw.handler_segment = eg6_segment;
            draw.handler_offset = text.profile().handler_offsets[1]; draw.ah = 1; draw.al = '0';
            const auto glyph = text.observe_ega_draw(draw);
            assert(glyph.port_writes.size() == 66);
            auto corrupt = glyph.port_writes;
            corrupt.back().value = 0;
            assert(!virtual_vga.execute_ega_opaque_text_ports(eg6_bytes, corrupt, generation).accepted);
            assert(!virtual_vga.execute_ega_opaque_text_ports(eg6_bytes, glyph.port_writes, generation + 1U).accepted);
            const auto opaque = virtual_vga.execute_ega_opaque_text_ports(eg6_bytes, glyph.port_writes, generation);
            assert(opaque.accepted && opaque.checkpoint.ega_sequencer_registers[2] == 15
                && (opaque.checkpoint.ega_sequencer_known_mask & (1U << 2U))
                && opaque.checkpoint.ega_graphics_controller_write_count
                    == executed.checkpoint.ega_graphics_controller_write_count);
        }
        if (pending.checkpoint().cached_mode_query_required) {
            assert(executed.checkpoint.calls[0].operation
                    == eon::MillenniumDosVirtualVgaEonInt10Operation::query_mode_0f
                && executed.checkpoint.calls[0].result_al == 0x03
                && executed.checkpoint.calls[0].result_ah_columns == 80
                && executed.checkpoint.calls[0].result_bh_active_page == 0);
        }
        const auto& verify = executed.checkpoint.calls[
            executed.checkpoint.call_count - 1U];
        assert(verify.operation
                == eon::MillenniumDosVirtualVgaEonInt10Operation::query_mode_0f
            && verify.result_al == expected_mode
            && verify.result_ah_columns == expected_columns
            && verify.result_bh_active_page == 0
            && verify.input_cx == 1 && verify.result_cx == 1
            && verify.cx_preserved_by_eon_contract);

        const eon::MillenniumDosVideoFunctionZeroEonCompatibilityService completed(
            bytes, provenance, kind, generation, segment, *executed.backend_result);
        assert(completed.checkpoint().outcome
                == eon::MillenniumDosVideoFunctionZeroEonOutcome::mode_match
            && !completed.checkpoint().original_bios_observed);

        eon::MillenniumDosVideoFunctionFourEonCompatibilityService function_four;
        const auto profile = eon::parse_millennium_dos_video_driver(bytes, kind);
        const auto continued = function_four.execute(bytes, title_bytes, driver_checkpoint,
            completed.checkpoint(), executed.checkpoint, eon_title_segment,
            title_bytes[0x19c5], bytes[profile.function_four_state_address]);
        const auto& continuation = continued.checkpoint;
        assert(continued.accepted && continuation.generation == generation
            && continuation.provenance == provenance
            && continuation.driver_kind == kind
            && continuation.interrupt_address == 0x0127
            && continuation.request_ax == 4 && continuation.request_bx == 0x1ac5
            && continuation.wrapper_return_address == 0x1ad1
            && continuation.function_address == profile.function_four_address
            && continuation.input_record_byte == 0
            && continuation.state_before == bytes[profile.function_four_state_address]
            && continuation.state_after == 0 && continuation.driver_return_ax == 0
            && continuation.exact_title_hash_admitted
            && continuation.exact_driver_hash_admitted
            && continuation.selected_caller_admitted
            && continuation.driver_bytes_match_loaded_state
            && !continuation.original_bios_observed
            && !continuation.observer_api_advanced
            && continuation.memory_effects.size() == 2
            && continuation.memory_effects[0].segment == segment
            && continuation.memory_effects[0].offset == profile.function_four_state_address
            && continuation.memory_effects[0].value == 0
            && continuation.memory_effects[1].segment == eon_title_segment
            && continuation.memory_effects[1].offset == 0x0107
            && continuation.memory_effects[1].value == 1
            && continuation.first_int10
            && continuation.first_int10->instruction_address == 0x046d
            && continuation.first_int10->interrupt_number == 0x10
            && continuation.first_int10->ah == 0x10
            && continuation.first_int10->al == 0x10
            && continuation.first_int10->bx == 0
            && continuation.first_int10->cx == 0
            && continuation.first_int10->ds == eon_title_segment
            && continuation.first_int10->es == eon_title_segment
            && continuation.first_int10->si == 0x014f
            && continuation.first_int10->dh == 0);
        auto wrong_loaded_state = function_four.execute(bytes, title_bytes,
            driver_checkpoint, completed.checkpoint(), executed.checkpoint, eon_title_segment,
            title_bytes[0x19c5], static_cast<std::uint8_t>(
                bytes[profile.function_four_state_address] ^ 1U));
        assert(!wrong_loaded_state.accepted && !wrong_loaded_state.checkpoint.first_int10);

        eon::MillenniumDosVirtualVgaEonPaletteService palette_service;
        const auto loaded_palette = std::span<const std::uint8_t>(title_bytes).subspan(0x4c, 48);
        const auto palette = palette_service.execute(bytes, title_bytes, loaded_palette,
            driver_checkpoint, completed.checkpoint(), continuation);
        assert(palette.accepted
            && palette.checkpoint.generation == generation
            && palette.checkpoint.service_provenance
                == eon::MillenniumDosVirtualVgaEonPaletteProvenance::eon_virtual_vga_palette_service
            && palette.checkpoint.provenance == provenance
            && palette.checkpoint.driver_kind == kind
            && palette.checkpoint.driver_segment == segment
            && palette.checkpoint.title_segment == eon_title_segment
            && palette.checkpoint.title_sha256
                == "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6"
            && palette.checkpoint.palette_sha256
                == "9d1fdeadf710e7f0a6736f172415e15d7db87480588ec771327f30128afb43e9"
            && palette.checkpoint.request_count == 16
            && palette.checkpoint.remaining_loop_iterations_executed == 15
            && palette.checkpoint.eon_palette_updated
            && !palette.checkpoint.sdl_renderer_applied
            && !palette.checkpoint.original_bios_observed
            && !palette.checkpoint.observer_api_advanced
            && palette.checkpoint.memory_effects.size() == 1
            && palette.checkpoint.memory_effects[0].segment == eon_title_segment
            && palette.checkpoint.memory_effects[0].offset == 0x0107
            && palette.checkpoint.memory_effects[0].value == 1
            && palette.checkpoint.next_dos_boundary
            && palette.checkpoint.next_dos_boundary->instruction_address == 0x1b26
            && palette.checkpoint.next_dos_boundary->return_address == 0x1b28
            && palette.checkpoint.next_dos_boundary->interrupt_number == 0x21
            && palette.checkpoint.next_dos_boundary->ah == 0x4a
            && palette.checkpoint.next_dos_boundary->al == 0x01
            && palette.checkpoint.next_dos_boundary->bx == 0x1000
            && palette.checkpoint.next_dos_boundary->es == eon_title_segment
            && !palette.checkpoint.next_dos_boundary->carry_known);
        for (std::size_t index = 0; index < palette.checkpoint.palette.size(); ++index) {
            const auto offset = 0x4c + index * 3U;
            const auto& color = palette.checkpoint.palette[index];
            assert(color.red == title_bytes[offset]
                && color.green == title_bytes[offset + 1U]
                && color.blue == title_bytes[offset + 2U]
                && palette.checkpoint.writes[index].bios_instruction_address == 0x046d
                && palette.checkpoint.writes[index].register_index == index
                && palette.checkpoint.writes[index].source_address == 0x014c + index * 3U
                && palette.checkpoint.writes[index].color == color);
        }
        auto wrong_palette = std::vector<std::uint8_t>(loaded_palette.begin(), loaded_palette.end());
        wrong_palette[1] ^= 1U;
        const auto rejected_palette = palette_service.execute(bytes, title_bytes, wrong_palette,
            driver_checkpoint, completed.checkpoint(), continuation);
        assert(!rejected_palette.accepted
            && !rejected_palette.checkpoint.eon_palette_updated
            && !rejected_palette.checkpoint.next_dos_boundary);

        const auto exercise_memory_chain = [&](bool exhaust_arena) {
            eon::MillenniumDosCompatibilityRunner runner(generation, 1,
                eon_title_segment);
            const auto process_allocation = runner.allocate_title_paragraphs(0x1000);
            const auto environment_allocation = runner.allocate_title_paragraphs(2);
            const auto driver_allocation = runner.allocate_title_paragraphs(
                static_cast<std::uint32_t>((bytes.size() + 15U) / 16U));
            assert(process_allocation.allocation && environment_allocation.allocation
                && driver_allocation.allocation
                && process_allocation.allocation->segment == eon_title_segment);
            eon::MillenniumDosTitleComCompatibilityService process(title_bytes,
                *process_allocation.allocation, *environment_allocation.allocation,
                runner.next_sequence() - 1U);
            if (exhaust_arena) {
                const auto remaining = runner.remaining_title_paragraphs();
                assert(remaining != 0);
                const auto fill = runner.allocate_title_paragraphs(remaining);
                assert(fill.allocation);
            }
            eon::MillenniumDosTitleMemoryEonCompatibilityService memory_service;
            return memory_service.execute(title_bytes, palette.checkpoint,
                process.checkpoint(), runner);
        };
        const auto memory_chain = exercise_memory_chain(false);
        assert(memory_chain.accepted
            && memory_chain.checkpoint.provenance
                == eon::MillenniumDosTitleMemoryEonProvenance::eon_compatibility_paragraph_arena
            && memory_chain.checkpoint.generation == generation
            && memory_chain.checkpoint.resize_matched_eon_process_block
            && memory_chain.checkpoint.oversized_allocation_failed_in_eon_arena
            && memory_chain.checkpoint.invalid_free_failure_ignored
            && memory_chain.checkpoint.completed_call_count == 5
            && memory_chain.checkpoint.calls[0].ah == 0x4a
            && memory_chain.checkpoint.calls[0].result_ax == 1
            && !memory_chain.checkpoint.calls[0].carry
            && memory_chain.checkpoint.calls[1].ah == 0x48
            && memory_chain.checkpoint.calls[1].al == 1
            && memory_chain.checkpoint.calls[1].result_ax == 8
            && memory_chain.checkpoint.calls[1].carry
            && memory_chain.checkpoint.calls[2].ah == 0x49
            && memory_chain.checkpoint.calls[2].es == 8
            && memory_chain.checkpoint.calls[2].result_ax == 9
            && memory_chain.checkpoint.calls[2].carry
            && memory_chain.checkpoint.calls[2].caller_ignores_carry
            && memory_chain.checkpoint.calls[3].ah == 0x48
            && memory_chain.checkpoint.calls[3].al == 9
            && !memory_chain.checkpoint.calls[3].carry
            && memory_chain.checkpoint.calls[4].ah == 0x48
            && memory_chain.checkpoint.calls[4].bx == 0x0fa1
            && !memory_chain.checkpoint.calls[4].carry
            && memory_chain.checkpoint.stop
                == eon::MillenniumDosTitleMemoryEonStop::next_file_open_request
            && memory_chain.checkpoint.next_open_boundary
            && memory_chain.checkpoint.next_open_boundary->instruction_address == 0x1af9
            && memory_chain.checkpoint.next_open_boundary->ax == 0x3d00
            && memory_chain.checkpoint.next_open_boundary->dx == 0x0e4e
            && memory_chain.checkpoint.memory_writes.size() == 3
            && !memory_chain.checkpoint.original_dos_observed
            && !memory_chain.checkpoint.observer_api_advanced);
        const auto failed_buffer = exercise_memory_chain(true);
        assert(failed_buffer.accepted
            && failed_buffer.checkpoint.stop
                == eon::MillenniumDosTitleMemoryEonStop::first_buffer_allocation_failure
            && failed_buffer.checkpoint.failure_address == 0x1c6a
            && failed_buffer.checkpoint.completed_call_count == 4
            && !failed_buffer.checkpoint.next_open_boundary
            && failed_buffer.checkpoint.memory_writes.size() == 3
            && failed_buffer.checkpoint.memory_writes[1].offset == 0x010e
            && failed_buffer.checkpoint.memory_writes[2].offset == 0x1a9c);

        const auto driver_paragraphs = static_cast<std::uint32_t>(
            (bytes.size() + 15U) / 16U);
        const auto constrained_end = static_cast<std::uint16_t>(0x3000U + 0x1000U
            + 2U + driver_paragraphs + 0x1000U + 0x0fa1U);
        eon::MillenniumDosCompatibilityRunner constrained_runner(generation, 1,
            eon_title_segment, constrained_end);
        const auto constrained_process_allocation =
            constrained_runner.allocate_title_paragraphs(0x1000);
        const auto constrained_environment_allocation =
            constrained_runner.allocate_title_paragraphs(2);
        const auto constrained_driver_allocation =
            constrained_runner.allocate_title_paragraphs(driver_paragraphs);
        assert(constrained_process_allocation.allocation
            && constrained_environment_allocation.allocation
            && constrained_driver_allocation.allocation);
        eon::MillenniumDosTitleComCompatibilityService constrained_process(
            title_bytes, *constrained_process_allocation.allocation,
            *constrained_environment_allocation.allocation,
            constrained_runner.next_sequence() - 1U);
        eon::MillenniumDosTitleMemoryEonCompatibilityService constrained_memory_service;
        const auto constrained_memory = constrained_memory_service.execute(title_bytes,
            palette.checkpoint, constrained_process.checkpoint(), constrained_runner);
        assert(constrained_memory.accepted
            && constrained_memory.checkpoint.next_open_boundary
            && constrained_memory.checkpoint.next_open_boundary->instruction_address == 0x1af9
            && constrained_runner.remaining_title_paragraphs() == 0);
        eon::MillenniumDosTitleFileEonCompatibilityService constrained_file_service;
        const auto constrained_file = constrained_file_service.execute(title_bytes,
            title_library_bytes, constrained_memory.checkpoint,
            constrained_process.checkpoint(), constrained_runner);
        assert(constrained_file.accepted
            && constrained_file.checkpoint.stop
                == eon::MillenniumDosTitleFileEonStop::sized_library_allocation_failure
            && constrained_file.checkpoint.failure_address == 0x1c6a
            && constrained_file.checkpoint.completed_call_count == 4
            && !constrained_file.checkpoint.next_read_boundary
            && constrained_file.checkpoint.calls[3].ax == 0x489e
            && constrained_file.checkpoint.calls[3].result_ax == 8
            && constrained_file.checkpoint.calls[3].carry
            && constrained_file.checkpoint.memory_writes.size() == 1
            && constrained_file.checkpoint.memory_writes[0].offset == 0x1a9c
            && constrained_file.checkpoint.memory_writes[0].value == 8
            && !constrained_file.checkpoint.original_dos_observed
            && !constrained_file.checkpoint.observer_api_advanced);

        auto wrong_generation = pending.checkpoint();
        wrong_generation.generation += 1U;
        eon::MillenniumDosVirtualVgaEonCompatibilityService rejected_vga(
            generation,
            eon::MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
        const auto rejected = rejected_vga.execute_function_zero(
            bytes, title_bytes, driver_checkpoint, wrong_generation);
        assert(!rejected.accepted && !rejected.backend_result
            && rejected_vga.checkpoint().current_mode == 0x03
            && rejected_vga.checkpoint().call_count == 0);
        auto wrong_count_title = title_bytes;
        wrong_count_title[0x19c4] = 2;
        eon::MillenniumDosVirtualVgaEonCompatibilityService rejected_count_vga(
            generation,
            eon::MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03);
        const auto rejected_count = rejected_count_vga.execute_function_zero(
            bytes, wrong_count_title, driver_checkpoint, pending.checkpoint());
        assert(!rejected_count.accepted && !rejected_count.backend_result
            && !rejected_count_vga.checkpoint().private_int91_return_created);
    };
    exercise_virtual_vga(mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga,
        eon::MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference,
        77, 0x2200, 0x13, 40);
    exercise_virtual_vga(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640,
        eon::MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference,
        78, 0x2300, 0x0e, 80);
    exercise_virtual_vga(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640,
        eon::MillenniumDosVideoDriverEonProvenance::eon_default_ega640,
        79, 0x2400, 0x0e, 80);

    using FunctionSixClipSession = eon::MillenniumDosVideoFunctionSixClipSession;
    using FunctionSixClipState = eon::MillenniumDosVideoFunctionSixClipState;
    const std::uint16_t descriptor_es = 0x3210;
    const std::uint16_t descriptor_bx = 0xfff8;
    const eon::MillenniumDosVideoFunctionSixEgaAddressSession ega_address(ega_bytes);
    assert((ega_address.evaluate(0x0000, 0x0000)
        == eon::MillenniumDosVideoFunctionSixEgaAddressOutcome{
            0x0000, 0x0000, 0x0300, 0x0000, 0x0006, 0x03}));
    assert((ega_address.evaluate(0x0001, 0x0001)
        == eon::MillenniumDosVideoFunctionSixEgaAddressOutcome{
            0x0001, 0x0001, 0x0310, 0x0050, 0x0004, 0x03}));
    assert((ega_address.evaluate(0xffff, 0xffff)
        == eon::MillenniumDosVideoFunctionSixEgaAddressOutcome{
            0xffff, 0xffff, 0x03ef, 0x3faf, 0x0000, 0x03}));
    using EgaRegisterSelect = eon::MillenniumDosVideoFunctionSixEgaRegisterSelectSession;
    EgaRegisterSelect ega_register_select(ega_bytes, 0x3210, 0xfff8, 0x4000, 0x0100);
    const eon::MillenniumDosVideoFunctionSixEgaByteRead ega_attribute_boundary{
        1, 0x08be, 0x3210, 0x000a, 0};
    assert(ega_register_select.byte_boundary()
        && ega_register_select.byte_boundary()->sequence == ega_attribute_boundary.sequence
        && ega_register_select.byte_boundary()->instruction_address
            == ega_attribute_boundary.instruction_address
        && ega_register_select.byte_boundary()->es == ega_attribute_boundary.es
        && ega_register_select.byte_boundary()->offset == ega_attribute_boundary.offset);
    ega_register_select.observe_attribute_byte({1, 0x08be, 0x3210, 0x000a, 0x01});
    assert(ega_register_select.flags_boundary()
        && ega_register_select.flags_boundary()->instruction_address == 0x08c4
        && ega_register_select.flags_boundary()->ss == 0x4000
        && ega_register_select.flags_boundary()->offset == 0x00fe);
    ega_register_select.observe_flags_push({2, 0x08c4, 0x4000, 0x00fe, 0x0202});
    assert(ega_register_select.state()
            == eon::MillenniumDosVideoFunctionSixEgaRegisterSelectState::port_write_boundary
        && ega_register_select.outcome()
        && ega_register_select.outcome()->port_write_sequence == 3
        && ega_register_select.outcome()->port_write_instruction_address == 0x08ce
        && ega_register_select.outcome()->port == 0x03ce
        && ega_register_select.outcome()->port_value == 0x0803
        && ega_register_select.outcome()->flags_push.value == 0x0202);
    EgaRegisterSelect ega_register_zero(ega_bytes, 0x3210, 0, 0x4000, 0);
    ega_register_zero.observe_attribute_byte({1, 0x08be, 0x3210, 0x0012, 0});
    ega_register_zero.observe_flags_push({2, 0x08c4, 0x4000, 0xfffe, 0x0246});
    assert(ega_register_zero.outcome()
        && ega_register_zero.outcome()->port_value == 0x0003);
    EgaRegisterSelect ega_register_reject(ega_bytes, 0x3210, 0, 0x4000, 0x0100);
    ega_register_reject.observe_attribute_byte({1, 0x08be, 0x3210, 0x0012, 0});
    expect_rejected([&] {
        ega_register_reject.observe_flags_push({2, 0x08c4, 0x4000, 0x00fe, 0x0202});
    });
    eon::MillenniumDosVideoFunctionSixEgaPrepareSession ega_prepare(
        ega_bytes, *ega_register_select.outcome(), 0x3210, 0xfff8,
        0x3210, 0x2345, 0x4000, 0x0100);
    const std::array<eon::MillenniumDosVideoFunctionSixEgaMemoryRead, 9> ega_prepare_reads{{
        {4,0x08cf,0x3210,0x0004,eon::MillenniumDosVideoFunctionSixEgaReadWidth::word,20,0},
        {5,0x08d9,0x3210,0xfff8,eon::MillenniumDosVideoFunctionSixEgaReadWidth::far_pointer,0xfff8,0x5000},
        {6,0x08dc,0x5000,0xfffc,eon::MillenniumDosVideoFunctionSixEgaReadWidth::word,0x0100,0},
        {7,0x08df,0x5000,0xfffa,eon::MillenniumDosVideoFunctionSixEgaReadWidth::word,7,0},
        {8,0x08eb,0x5000,0xfff8,eon::MillenniumDosVideoFunctionSixEgaReadWidth::word,9,0},
        {9,0x08f3,0x3210,0x0002,eon::MillenniumDosVideoFunctionSixEgaReadWidth::word,12,0},
        {10,0x08fb,0x5000,0xfffe,eon::MillenniumDosVideoFunctionSixEgaReadWidth::word,0x6000,0},
        {11,0x0900,0x3210,0xfffe,eon::MillenniumDosVideoFunctionSixEgaReadWidth::word,18,0},
        {12,0x0904,0x3210,0x0000,eon::MillenniumDosVideoFunctionSixEgaReadWidth::word,22,0}}};
    for (const auto& read : ega_prepare_reads) ega_prepare.observe_read(read);
    assert((ega_prepare.outcome()
        && ega_prepare.outcome()->call_instruction_address == 0x0908
        && ega_prepare.outcome()->source_buffer_offset == 0x0100
        && ega_prepare.outcome()->source_segment == 0x6000
        && ega_prepare.outcome()->source_height == 9
        && ega_prepare.outcome()->source_width == 7
        && ega_prepare.outcome()->width_groups == 2
        && ega_prepare.outcome()->image_byte_count_low == 18
        && ega_prepare.outcome()->bp_source_row_offset == 0x011d
        && ega_prepare.outcome()->stack_writes[0]
            == eon::MillenniumDosVideoFunctionSixEgaStackWrite{0x08f2,0x4000,0x00fc,2}
        && ega_prepare.outcome()->stack_writes[1]
            == eon::MillenniumDosVideoFunctionSixEgaStackWrite{0x08fb,0x4000,0x00fa,0x6000}
        && ega_prepare.outcome()->cs_byte_count_write
            == eon::MillenniumDosVideoFunctionSixEgaWordWrite{0x08ed,0x3210,0x01c3,18}
        && ega_prepare.outcome()->address_helper_ax_input == 18
        && ega_prepare.outcome()->address_helper_di_input == 22));
    eon::MillenniumDosVideoFunctionSixEgaPrepareSession ega_prepare_reject(
        ega_bytes, *ega_register_select.outcome(), 0x3210, 0xfff8,
        0x3210, 0x2345, 0x4000, 0x0100);
    ega_prepare_reject.observe_read(ega_prepare_reads[0]);
    expect_rejected([&] {
        ega_prepare_reject.observe_read({5,0x08d9,0x3210,0xfff8,
            eon::MillenniumDosVideoFunctionSixEgaReadWidth::far_pointer,0xfff9,0x5000});
    });
    eon::MillenniumDosVideoFunctionSixEgaAddressCallSession ega_address_call(
        ega_bytes, *ega_prepare.outcome());
    assert((ega_address_call.call_boundary()
        && *ega_address_call.call_boundary()
            == eon::MillenniumDosVideoFunctionSixEgaAddressCallStackEffect{
                13,0x0908,0x4000,0x00f8,0x090b}));
    ega_address_call.observe_call_push({13,0x0908,0x4000,0x00f8,0x090b});
    assert((ega_address_call.ret_boundary()
        && *ega_address_call.ret_boundary()
            == eon::MillenniumDosVideoFunctionSixEgaAddressCallStackEffect{
                14,0x029a,0x4000,0x00f8,0x090b}));
    ega_address_call.observe_helper_ret({14,0x029a,0x4000,0x00f8,0x090b});
    assert(ega_address_call.outcome()
        && ega_address_call.outcome()->registers.final_ax == 0x0325
        && ega_address_call.outcome()->registers.final_di == 0x05a5
        && ega_address_call.outcome()->final_sp == 0x00fa);
    using EgaLookup = eon::MillenniumDosVideoFunctionSixEgaLookupSession;
    using EgaLookupEffect = eon::MillenniumDosVideoFunctionSixEgaLookupStackEffect;
    using EgaLookupByte = eon::MillenniumDosVideoFunctionSixEgaLookupByteRead;
    using EgaLookupWord = eon::MillenniumDosVideoFunctionSixEgaLookupRead;
    EgaLookup ega_lookup(ega_bytes, 0x0013, 0xabcd, 0x1234, {0x5000}, 0x4000, 0x0100);
    assert((ega_lookup.call_boundary() && *ega_lookup.call_boundary()
        == EgaLookupEffect{1,0x0917,0x4000,0x00fe,0x091a}));
    ega_lookup.observe_call_push({1,0x0917,0x4000,0x00fe,0x091a});
    assert((ega_lookup.threshold_boundary() && *ega_lookup.threshold_boundary()
        == EgaLookupByte{2,0x0678,{0x5000},0x008a,0}));
    ega_lookup.observe_byte_read({2,0x0678,{0x5000},0x008a,0x20});
    assert((ega_lookup.stack_boundary() && *ega_lookup.stack_boundary()
        == EgaLookupEffect{3,0x067e,0x4000,0x00fc,0xabcd}));
    ega_lookup.observe_bx_push({3,0x067e,0x4000,0x00fc,0xabcd});
    assert((ega_lookup.xlat_boundary() && *ega_lookup.xlat_boundary()
        == EgaLookupByte{4,0x0682,{0x5000},0x00a1,0}));
    ega_lookup.observe_byte_read({4,0x0682,{0x5000},0x00a1,0xff});
    assert((ega_lookup.table_boundary() && *ega_lookup.table_boundary()
        == EgaLookupWord{5,0x068e,{0x5000},0x006a,0}));
    ega_lookup.observe_table_read({5,0x068e,{0x5000},0x006a,0x4321});
    ega_lookup.observe_table_read({6,0x0690,{0x5000},0x006c,0x8765});
    ega_lookup.observe_stack_effect({7,0x0693,0x4000,0x00fc,0xabcd});
    ega_lookup.observe_stack_effect({8,0x0694,0x4000,0x00fe,0x091a});
    assert(ega_lookup.outcome()
        && ega_lookup.outcome()->table_offset == 0x006a
        && ega_lookup.outcome()->final_ax == 0x4321
        && ega_lookup.outcome()->final_dx == 0x8765
        && ega_lookup.outcome()->final_bx == 0xabcd
        && ega_lookup.outcome()->final_sp == 0x0100
        && ega_lookup.outcome()->carry);
    EgaLookup ega_lookup_overflow(
        ega_bytes, 0x0013, 0x2222, 0x3333, {0x5000}, 0x4000, 0x0100);
    ega_lookup_overflow.observe_call_push({1,0x0917,0x4000,0x00fe,0x091a});
    ega_lookup_overflow.observe_byte_read({2,0x0678,{0x5000},0x008a,0x20});
    ega_lookup_overflow.observe_bx_push({3,0x067e,0x4000,0x00fc,0x2222});
    ega_lookup_overflow.observe_byte_read({4,0x0682,{0x5000},0x00a1,0x01});
    assert(ega_lookup_overflow.table_boundary()
        && ega_lookup_overflow.table_boundary()->offset == 0x0072);
    // A positive XLAT result plus $6e does not wrap and clears CF.
    ega_lookup_overflow.observe_table_read({5,0x068e,{0x5000},0x0072,0});
    ega_lookup_overflow.observe_table_read({6,0x0690,{0x5000},0x0074,0});
    ega_lookup_overflow.observe_stack_effect({7,0x0693,0x4000,0x00fc,0x2222});
    ega_lookup_overflow.observe_stack_effect({8,0x0694,0x4000,0x00fe,0x091a});
    assert(ega_lookup_overflow.outcome() && !ega_lookup_overflow.outcome()->carry);
    using EgaAlignment = eon::MillenniumDosVideoFunctionSixEgaAlignmentSession;
    using EgaAlignmentRead = eon::MillenniumDosVideoFunctionSixEgaAlignmentRead;
    EgaAlignment ega_alignment(ega_bytes, *ega_lookup_overflow.outcome(), 0x3210, 0xfff8,
        0x3210, 0x0200);
    assert((ega_alignment.boundary() && *ega_alignment.boundary()
        == EgaAlignmentRead{9,0x091e,0x3210,0x0000,0}));
    ega_alignment.observe_read({9,0x091e,0x3210,0x0000,5});
    ega_alignment.observe_read({10,0x0930,0x3210,0x0008,2});
    ega_alignment.observe_read({11,0x0944,0x3210,0x0004,9});
    const eon::MillenniumDosVideoFunctionSixEgaAlignmentByteWrite ega_first_mask{
        0x092d,0x3210,0x01c5,0x3f};
    const eon::MillenniumDosVideoFunctionSixEgaAlignmentByteWrite ega_second_mask{
        0x0941,0x3210,0x01c6,0xfc};
    assert(ega_alignment.outcome()
        && ega_alignment.outcome()->endpoint
            == eon::MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary
        && ega_alignment.outcome()->next_instruction_address == 0x0959
        && ega_alignment.outcome()->final_di == 0x0200
        && ega_alignment.outcome()->first_mask_write
        && *ega_alignment.outcome()->first_mask_write == ega_first_mask
        && ega_alignment.outcome()->second_mask_write
        && *ega_alignment.outcome()->second_mask_write == ega_second_mask);
    EgaAlignment ega_unaligned(ega_bytes, *ega_lookup_overflow.outcome(), 0x3210, 0xfff8,
        0x3210, 0xffff);
    ega_unaligned.observe_read({9,0x091e,0x3210,0x0000,5});
    ega_unaligned.observe_read({10,0x0930,0x3210,0x0008,2});
    ega_unaligned.observe_read({11,0x0944,0x3210,0x0004,8});
    assert(ega_unaligned.outcome()
        && ega_unaligned.outcome()->endpoint
            == eon::MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::unaligned_route
        && ega_unaligned.outcome()->next_instruction_address == 0x0a5d
        && ega_unaligned.outcome()->final_di == 0xffff);
    EgaAlignment ega_carry(ega_bytes, *ega_lookup.outcome(), 0x3210, 0xfff8,
        0x3210, 0x1234);
    assert(ega_carry.state() == eon::MillenniumDosVideoFunctionSixEgaAlignmentState::complete
        && ega_carry.outcome()
        && ega_carry.outcome()->endpoint
            == eon::MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::carry_cleanup
        && ega_carry.outcome()->next_instruction_address == 0x09ec
        && ega_carry.outcome()->stack_adjustment == 8
        && !ega_carry.boundary());
    EgaLookup ega_lookup_failure(
        ega_bytes, 0x0020, 0x4444, 0x5555, {0x5000}, 0x4000, 0x0100);
    ega_lookup_failure.observe_call_push({1,0x0917,0x4000,0x00fe,0x091a});
    ega_lookup_failure.observe_byte_read({2,0x0678,{0x5000},0x008a,0x20});
    assert((ega_lookup_failure.stack_boundary() && *ega_lookup_failure.stack_boundary()
        == EgaLookupEffect{3,0x0696,0x4000,0x00fe,0x091a}));
    ega_lookup_failure.observe_stack_effect({3,0x0696,0x4000,0x00fe,0x091a});
    assert(ega_lookup_failure.outcome() && ega_lookup_failure.outcome()->carry
        && ega_lookup_failure.outcome()->final_sp == 0x0100
        && ega_lookup_failure.outcome()->table_reads.empty());
    FunctionSixClipSession ega_clip(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640,
        descriptor_es, descriptor_bx);
    const eon::MillenniumDosVideoFunctionSixClipBoundary ega_first_clip_read{
        1,0x08a6,descriptor_es,0x0008};
    assert(ega_clip.state() == FunctionSixClipState::awaiting_width
        && ega_clip.boundary()
        && *ega_clip.boundary() == ega_first_clip_read);
    expect_rejected([&] {
        ega_clip.observe_word_read({1,0x08a6,descriptor_es,0x0007,100});
    });
    ega_clip.observe_word_read({1,0x08a6,descriptor_es,0x0008,100});
    const eon::MillenniumDosVideoFunctionSixClipBoundary ega_second_clip_read{
        2,0x08b0,descriptor_es,0x0000};
    assert(ega_clip.boundary()
        && *ega_clip.boundary() == ega_second_clip_read);
    ega_clip.observe_word_read({2,0x08b0,descriptor_es,0x0000,250});
    const eon::MillenniumDosVideoFunctionSixWordWrite ega_expected_clip_write{
        0x08ba,descriptor_es,0x0008,100,70};
    assert(ega_clip.state() == FunctionSixClipState::prefix_boundary
        && ega_clip.outcome()
        && ega_clip.outcome()->endpoint
            == eon::MillenniumDosVideoFunctionSixClipEndpoint::caller_driven_prefix
        && ega_clip.outcome()->instruction_address == 0x08be
        && ega_clip.outcome()->clipped_value == 70
        && ega_clip.outcome()->write
        && *ega_clip.outcome()->write == ega_expected_clip_write);

    FunctionSixClipSession ega_empty(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640,
        descriptor_es, 0x1340);
    ega_empty.observe_word_read({1,0x08a6,descriptor_es,0x1350,0x8000});
    assert(ega_empty.state() == FunctionSixClipState::ret_boundary
        && ega_empty.outcome()
        && ega_empty.outcome()->instruction_address == 0x08a5
        && !ega_empty.outcome()->clipped_value
        && !ega_empty.outcome()->write);

    FunctionSixClipSession mcga_clip(mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga,
        descriptor_es, descriptor_bx);
    const eon::MillenniumDosVideoFunctionSixClipBoundary mcga_first_clip_read{
        1,0x0708,descriptor_es,0x0000};
    assert(mcga_clip.state() == FunctionSixClipState::awaiting_clip_limit
        && mcga_clip.boundary()
        && *mcga_clip.boundary() == mcga_first_clip_read);
    mcga_clip.observe_word_read({1,0x0708,descriptor_es,0x0000,280});
    mcga_clip.observe_word_read({2,0x070c,descriptor_es,0x0008,100});
    const eon::MillenniumDosVideoFunctionSixClipBoundary mcga_final_clip_read{
        3,0x0716,descriptor_es,0x0008};
    assert(mcga_clip.outcome() == std::nullopt
        && mcga_clip.boundary()
        && *mcga_clip.boundary() == mcga_final_clip_read);
    mcga_clip.observe_word_read({3,0x0716,descriptor_es,0x0008,40});
    const eon::MillenniumDosVideoFunctionSixWordWrite mcga_expected_clip_write{
        0x0712,descriptor_es,0x0008,100,40};
    assert(mcga_clip.state() == FunctionSixClipState::prefix_boundary
        && mcga_clip.outcome()
        && mcga_clip.outcome()->instruction_address == 0x071d
        && mcga_clip.outcome()->clipped_value == 40
        && mcga_clip.outcome()->write
        && *mcga_clip.outcome()->write == mcga_expected_clip_write);

    using McgaTableSession = eon::MillenniumDosVideoFunctionSixMcgaTableSession;
    using McgaTableState = eon::MillenniumDosVideoFunctionSixMcgaTableState;
    static_assert(!std::is_same_v<eon::MillenniumDosVideoDataSegment,
        eon::MillenniumDosVideoCodeSegment>);
    const eon::MillenniumDosVideoDataSegment mcga_ds{0x4567};
    McgaTableSession mcga_table(mcga_bytes, descriptor_es, descriptor_bx, mcga_ds);
    assert(mcga_table.state() == McgaTableState::awaiting_descriptor_byte);
    expect_rejected([&] {
        mcga_table.observe_descriptor_byte_read({1,0x071d,descriptor_es,0x0009,0x12});
    });
    assert(mcga_table.state() == McgaTableState::awaiting_descriptor_byte);
    mcga_table.observe_descriptor_byte_read({1,0x071d,descriptor_es,0x000a,0x42});
    const eon::MillenniumDosVideoFunctionSixMcgaTableByteBoundary mcga_table_boundary{
        2,0x0728,mcga_ds,0x00f2};
    assert(mcga_table.state() == McgaTableState::awaiting_table_byte
        && mcga_table.descriptor_read()
            == (eon::MillenniumDosVideoFunctionSixMcgaDescriptorByteRead{
                1,0x071d,descriptor_es,0x000a,0x42})
        && mcga_table.table_boundary() == mcga_table_boundary);
    expect_rejected([&] {
        mcga_table.observe_table_byte_read({2,0x0728,{0x4568},0x00f2,0xa5});
    });
    expect_rejected([&] {
        mcga_table.observe_table_byte_read({2,0x0729,mcga_ds,0x00f2,0xa5});
    });
    assert(mcga_table.state() == McgaTableState::awaiting_table_byte);
    mcga_table.observe_table_byte_read({2,0x0728,mcga_ds,0x00f2,0xa5});
    assert(mcga_table.state() == McgaTableState::complete
        && mcga_table.table_read()
            == (eon::MillenniumDosVideoFunctionSixMcgaTableByteRead{
                2,0x0728,mcga_ds,0x00f2,0xa5})
        && mcga_table.store()
            == (eon::MillenniumDosVideoFunctionSixMcgaDataByteStore{
                0x072a,mcga_ds,0x07b9,0xa5}));
    expect_rejected([&] {
        mcga_table.observe_table_byte_read({3,0x0728,mcga_ds,0x00f2,0xa5});
    });
    expect_rejected([&] {
        McgaTableSession unsupported(std::span<const std::uint8_t>(mcga_bytes).subspan(1), descriptor_es,
            descriptor_bx, mcga_ds);
    });

    McgaTableSession mcga_table_wrapped(mcga_bytes, descriptor_es, 0xfff8, mcga_ds);
    mcga_table_wrapped.observe_descriptor_byte_read({1,0x071d,descriptor_es,0x000a,0xff});
    assert(mcga_table_wrapped.table_boundary().di == 0x01af);

    using McgaPointerSession = eon::MillenniumDosVideoFunctionSixMcgaPointerSetupSession;
    using McgaPointerState = eon::MillenniumDosVideoFunctionSixMcgaPointerSetupState;
    const eon::MillenniumDosVideoStackSegment mcga_ss{0x2222};
    McgaPointerSession mcga_pointer_setup(mcga_bytes, descriptor_es, 0x0200, mcga_ds,
        mcga_ss, 0x1000);
    assert(mcga_pointer_setup.state() == McgaPointerState::awaiting_descriptor_pointer_offset
        && mcga_pointer_setup.pushed_ds()
            == (eon::MillenniumDosVideoFunctionSixMcgaStackWordWrite{
                0x072d,mcga_ss,0x0ffe,mcga_ds.value}));
    expect_rejected([&] {
        mcga_pointer_setup.observe_descriptor_pointer_offset({1,0x072f,descriptor_es,0x0200,0x1000});
    });
    assert(mcga_pointer_setup.state() == McgaPointerState::awaiting_descriptor_pointer_offset);
    mcga_pointer_setup.observe_descriptor_pointer_offset({1,0x072e,descriptor_es,0x0200,0x1000});
    expect_rejected([&] {
        mcga_pointer_setup.observe_descriptor_pointer_segment({2,0x072e,descriptor_es,0x0203,0x3000});
    });
    mcga_pointer_setup.observe_descriptor_pointer_segment({2,0x072e,descriptor_es,0x0202,0x3000});
    expect_rejected([&] {
        mcga_pointer_setup.observe_source_header_word({3,0x0731,mcga_ds,0x1002,0x1234});
    });
    mcga_pointer_setup.observe_source_header_word({3,0x0731,{0x3000},0x1002,0x1234});
    mcga_pointer_setup.observe_nested_pointer_offset({4,0x0736,{0x3000},0x1004,0xff00});
    mcga_pointer_setup.observe_nested_pointer_segment({5,0x0736,{0x3000},0x1006,0x4000});
    expect_rejected([&] {
        mcga_pointer_setup.observe_stack_pop({6,0x0739,{0x2223},0x0ffe,0x4567});
    });
    mcga_pointer_setup.observe_stack_pop({6,0x0739,mcga_ss,0x0ffe,mcga_ds.value});
    assert(mcga_pointer_setup.state() == McgaPointerState::complete
        && mcga_pointer_setup.outcome()
        && *mcga_pointer_setup.outcome()
            == (eon::MillenniumDosVideoFunctionSixMcgaPointerSetupOutcome{
                mcga_ds,0x1000,
                {1,0x072e,descriptor_es,0x0200,0x1000},
                {2,0x072e,descriptor_es,0x0202,0x3000},
                {3,0x0731,{0x3000},0x1002,0x1234},
                {4,0x0736,{0x3000},0x1004,0xff00},
                {5,0x0736,{0x3000},0x1006,0x4000},
                {6,0x0739,mcga_ss,0x0ffe,0x4567},
                0x4000,0xff00,0x1234,0x1234,0x4567}));

    McgaPointerSession mcga_pointer_wrapped(mcga_bytes, descriptor_es, 0x0200, mcga_ds,
        mcga_ss, 0x0000);
    mcga_pointer_wrapped.observe_descriptor_pointer_offset({1,0x072e,descriptor_es,0x0200,0xfff9});
    mcga_pointer_wrapped.observe_descriptor_pointer_segment({2,0x072e,descriptor_es,0x0202,0x3000});
    mcga_pointer_wrapped.observe_source_header_word({3,0x0731,{0x3000},0xfffb,0x1234});
    expect_rejected([&] {
        mcga_pointer_wrapped.observe_nested_pointer_offset({4,0x0736,{0x3000},0xfffd,0x4000});
    });
    McgaPointerSession mcga_header_wrapped(mcga_bytes, descriptor_es, 0x0200, mcga_ds,
        mcga_ss, 0x1000);
    mcga_header_wrapped.observe_descriptor_pointer_offset({1,0x072e,descriptor_es,0x0200,0xfffd});
    mcga_header_wrapped.observe_descriptor_pointer_segment({2,0x072e,descriptor_es,0x0202,0x3000});
    expect_rejected([&] {
        mcga_header_wrapped.observe_source_header_word({3,0x0731,{0x3000},0xffff,0x1234});
    });
    expect_rejected([&] {
        McgaPointerSession wrapped_descriptor(mcga_bytes, descriptor_es, 0xfffd, mcga_ds,
            mcga_ss, 0x1000);
    });

    // The original targets intentionally differ in signed versus unsigned
    // clipping after 16-bit subtraction wraps. Do not normalize this into a
    // host-side geometric rule.
    FunctionSixClipSession ega_wrapped(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640,
        descriptor_es, 0x1000);
    ega_wrapped.observe_word_read({1,0x08a6,descriptor_es,0x1010,100});
    ega_wrapped.observe_word_read({2,0x08b0,descriptor_es,0x1008,400});
    assert(ega_wrapped.outcome() && ega_wrapped.outcome()->clipped_value == 0xffb0
        && ega_wrapped.outcome()->write && ega_wrapped.outcome()->write->value == 0xffb0);
    FunctionSixClipSession mcga_wrapped(mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga,
        descriptor_es, 0x1000);
    mcga_wrapped.observe_word_read({1,0x0708,descriptor_es,0x1008,400});
    mcga_wrapped.observe_word_read({2,0x070c,descriptor_es,0x1010,100});
    mcga_wrapped.observe_word_read({3,0x0716,descriptor_es,0x1010,100});
    assert(mcga_wrapped.outcome() && mcga_wrapped.outcome()->clipped_value == 0xffb0
        && !mcga_wrapped.outcome()->write);

    using Function31Session = eon::MillenniumDosVideoFunction31Session;
    using Function31State = eon::MillenniumDosVideoFunction31State;
    Function31Session ega_function_31(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640);
    assert(ega_function_31.state() == Function31State::awaiting_local_state_read
        && !ega_function_31.outcome());
    expect_rejected([&] {
        ega_function_31.observe_local_state_read({0,0x0235,0x1234,0x008a,0x37});
    });
    expect_rejected([&] {
        ega_function_31.observe_local_state_read({1,0x0235,0x1234,0x008c,0x37});
    });
    assert(ega_function_31.state() == Function31State::awaiting_local_state_read
        && !ega_function_31.outcome());
    const eon::MillenniumDosVideoFunction31LocalRead ega_function_31_read{
        1,0x0235,0x1234,0x008a,0x37};
    ega_function_31.observe_local_state_read(ega_function_31_read);
    const eon::MillenniumDosVideoFunction31Outcome ega_function_31_outcome{
        0x023a,ega_function_31_read,0x0437};
    assert(ega_function_31.state() == Function31State::ret_boundary
        && ega_function_31.outcome() == ega_function_31_outcome);
    expect_rejected([&] { ega_function_31.observe_local_state_read(ega_function_31_read); });

    Function31Session mcga_function_31(mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga);
    const eon::MillenniumDosVideoFunction31LocalRead mcga_function_31_read{
        1,0x024c,0x5678,0x00ac,0xab};
    mcga_function_31.observe_local_state_read(mcga_function_31_read);
    const eon::MillenniumDosVideoFunction31Outcome mcga_function_31_outcome{
        0x0251,mcga_function_31_read,0x01ab};
    assert(mcga_function_31.state() == Function31State::ret_boundary
        && mcga_function_31.outcome() == mcga_function_31_outcome);

    using Function13Session = eon::MillenniumDosVideoFunction13Session;
    using Function13State = eon::MillenniumDosVideoFunction13State;
    Function13Session ega_function_13(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640);
    const eon::MillenniumDosVideoFunction13Boundary ega_first_poll{0x0d3a,0x03da};
    assert(ega_function_13.state() == Function13State::awaiting_retrace_clear
        && ega_function_13.next_sequence() == 1
        && ega_function_13.boundary() == ega_first_poll);
    expect_rejected([&] { ega_function_13.observe_status({1,0x0d3b,0x03da,0}); });
    expect_rejected([&] { ega_function_13.observe_status({1,0x0d3a,0x03d8,0}); });
    assert(ega_function_13.reads().empty() && ega_function_13.next_sequence() == 1);
    ega_function_13.observe_status({1,0x0d3a,0x03da,0x08});
    ega_function_13.observe_status({2,0x0d3a,0x03da,0x09});
    assert(ega_function_13.state() == Function13State::awaiting_retrace_clear
        && ega_function_13.boundary() == ega_first_poll);
    ega_function_13.observe_status({3,0x0d3a,0x03da,0x01});
    const eon::MillenniumDosVideoFunction13Boundary ega_second_poll{0x0d3f,0x03da};
    assert(ega_function_13.state() == Function13State::awaiting_retrace_set
        && ega_function_13.boundary() == ega_second_poll);
    ega_function_13.observe_status({4,0x0d3f,0x03da,0x00});
    assert(ega_function_13.state() == Function13State::awaiting_retrace_set
        && ega_function_13.boundary() == ega_second_poll);
    ega_function_13.observe_status({5,0x0d3f,0x03da,0x08});
    const auto ega_retrace = ega_function_13.outcome();
    assert(ega_function_13.state() == Function13State::ret_boundary
        && !ega_function_13.boundary() && ega_retrace
        && ega_retrace->ret_instruction_address == 0x0d44
        && ega_retrace->reads.size() == 5 && ega_function_13.next_sequence() == 6);
    expect_rejected([&] { ega_function_13.observe_status({6,0x0d3f,0x03da,0x08}); });

    Function13Session mcga_function_13(mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga);
    const eon::MillenniumDosVideoFunction13Boundary mcga_first_poll{0x0908,0x03da};
    assert(mcga_function_13.boundary() == mcga_first_poll);
    mcga_function_13.observe_status({1,0x0908,0x03da,0});
    mcga_function_13.observe_status({2,0x090d,0x03da,0x08});
    const auto mcga_retrace = mcga_function_13.outcome();
    assert(mcga_function_13.state() == Function13State::ret_boundary
        && mcga_retrace && mcga_retrace->ret_instruction_address == 0x0912
        && mcga_retrace->reads.size() == 2);

    using Function13Interrupt = eon::MillenniumDosVideoFunction13InterruptSession;
    using Function13InterruptState = eon::MillenniumDosVideoFunction13InterruptState;
    Function13Interrupt ega_interrupt(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640, 0x2345);
    expect_rejected([&] { ega_interrupt.observe_interrupt_request({1,0x0127,0x0006,0x0129,0x4567,0x0202}); });
    assert(ega_interrupt.state() == Function13InterruptState::awaiting_interrupt_request
        && ega_interrupt.next_sequence() == 1);
    ega_interrupt.observe_interrupt_request({1,0x0127,0x0013,0x0129,0x4567,0x0202});
    assert(ega_interrupt.boundary() == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d3a});
    ega_interrupt.observe_port_read({2,0x0d3a,0x03da,0x00});
    ega_interrupt.observe_port_read({3,0x0d3f,0x03da,0x08});
    assert(ega_interrupt.state() == Function13InterruptState::iret_boundary
        && ega_interrupt.boundary() == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0012});
    ega_interrupt.execute_iret(4,0x0012);
    const auto ega_interrupt_outcome = ega_interrupt.outcome();
    assert(ega_interrupt.state() == Function13InterruptState::returned
        && ega_interrupt_outcome && ega_interrupt_outcome->ax == 0x0008
        && ega_interrupt_outcome->dx == 0x03da && ega_interrupt_outcome->di == 0x0026
        && ega_interrupt_outcome->ds == 0x2345
        && ega_interrupt_outcome->return_ip == 0x0129
        && ega_interrupt_outcome->return_cs == 0x4567
        && ega_interrupt_outcome->return_flags == 0x0202);

    Function13Interrupt mcga_interrupt(mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga, 0x3456);
    mcga_interrupt.observe_interrupt_request({1,0x0127,0x0013,0x0129,0x5678,0x0302});
    mcga_interrupt.observe_port_read({2,0x0908,0x03da,0x00});
    mcga_interrupt.observe_port_read({3,0x090d,0x03da,0x08});
    assert(mcga_interrupt.state() == Function13InterruptState::awaiting_mcga_postlude_byte
        && mcga_interrupt.boundary() == eon::MillenniumDosVideoFunction13InterruptBoundary{0x001a});
    expect_rejected([&] { mcga_interrupt.observe_mcga_postlude_byte({4,0x001a,0x9999,0x01e5,0}); });
    assert(mcga_interrupt.next_sequence() == 4);
    mcga_interrupt.observe_mcga_postlude_byte({4,0x001a,0x3456,0x01e5,0});
    assert(mcga_interrupt.state() == Function13InterruptState::iret_boundary
        && mcga_interrupt.boundary() == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0020});
    mcga_interrupt.execute_iret(5,0x0020);
    const auto mcga_interrupt_outcome = mcga_interrupt.outcome();
    assert(mcga_interrupt_outcome && mcga_interrupt_outcome->ax == 0x0008
        && mcga_interrupt_outcome->ds == 0x3456
        && mcga_interrupt_outcome->return_ip == 0x0129
        && mcga_interrupt_outcome->return_cs == 0x5678
        && mcga_interrupt_outcome->return_flags == 0x0302
        && mcga_interrupt_outcome->memory_effects.size() == 1
        && mcga_interrupt_outcome->memory_effects.front()
            == (eon::MillenniumDosVideoFunction13DriverByteEffect{0x0012,0x3456,0x01e4,0}));

    Function13Interrupt mcga_callback(mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga, 0x3456);
    mcga_callback.observe_interrupt_request({1,0x0127,0x0013,0x0129,0x5678,0x0302});
    mcga_callback.observe_port_read({2,0x0908,0x03da,0x00});
    mcga_callback.observe_port_read({3,0x090d,0x03da,0x08});
    mcga_callback.observe_mcga_postlude_byte({4,0x001a,0x3456,0x01e5,1});
    assert(mcga_callback.state() == Function13InterruptState::callback_boundary
        && mcga_callback.boundary() == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d22}
        && !mcga_callback.outcome());
    expect_rejected([&] { mcga_callback.execute_iret(5,0x0020); });
    expect_rejected([&] { mcga_callback.observe_mcga_callback_read({5,0x0d22,0x9999,0x0c88,0,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte}); });
    expect_rejected([&] { mcga_callback.observe_mcga_callback_read({5,0x0d23,0x3456,0x0c88,0,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte}); });
    assert(mcga_callback.next_sequence() == 5 && mcga_callback.callback_reads().empty());
    mcga_callback.observe_mcga_callback_read({5,0x0d22,0x3456,0x0c88,1,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    assert(mcga_callback.state() == Function13InterruptState::callback_local_boundary
        && mcga_callback.boundary() == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0c94}
        && mcga_callback.callback_reads().size() == 1);
    expect_rejected([&] { mcga_callback.observe_mcga_callback_counter({7,0x0c9a,0x3456,0x0c92,1,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word}); });
    expect_rejected([&] { mcga_callback.observe_mcga_callback_counter({6,0x0c9a,0x3456,0x0c90,1,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word}); });
    assert(mcga_callback.next_sequence() == 6 && mcga_callback.callback_reads().size() == 1
        && mcga_callback.callback_driver_effects().empty()
        && mcga_callback.callback_driver_word_effects().empty());
    mcga_callback.observe_mcga_callback_counter({6,0x0c9a,0x3456,0x0c92,1,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback.state() == Function13InterruptState::callback_local_boundary
        && mcga_callback.boundary() == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d10}
        && mcga_callback.callback_driver_word_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13DriverWordEffect>{{0x0d11,0x3456,0x0c92,0}}));
    assert(mcga_callback.callback_driver_effects()
        == (std::vector<eon::MillenniumDosVideoFunction13DriverByteEffect>{
            {0x0c94,0x3456,0x01e4,1},
            {0x0d04,0x3456,0x01e4,0},
            {0x0d0a,0x3456,0x01e5,0}}));
    expect_rejected([&] { mcga_callback.execute_iret(7,0x0020); });
    mcga_callback.execute_mcga_callback_return(7,0x0d10);
    assert(mcga_callback.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0024});
    mcga_callback.execute_iret(8,0x0024);
    assert(mcga_callback.state() == Function13InterruptState::returned);

    Function13Interrupt mcga_callback_empty_counter(mcga_bytes,
        eon::MillenniumDosVideoDriverKind::mcga, 0x3456);
    mcga_callback_empty_counter.observe_interrupt_request({1,0x0127,0x0013,0x0129,0x5678,0x0302});
    mcga_callback_empty_counter.observe_port_read({2,0x0908,0x03da,0x00});
    mcga_callback_empty_counter.observe_port_read({3,0x090d,0x03da,0x08});
    mcga_callback_empty_counter.observe_mcga_postlude_byte({4,0x001a,0x3456,0x01e5,1});
    mcga_callback_empty_counter.observe_mcga_callback_read({5,0x0d22,0x3456,0x0c88,1,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_empty_counter.observe_mcga_callback_counter({6,0x0c9a,0x3456,0x0c92,0,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback_empty_counter.state() == Function13InterruptState::callback_local_boundary
        && mcga_callback_empty_counter.boundary()
            == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0ca2}
        && mcga_callback_empty_counter.callback_driver_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13DriverByteEffect>{{0x0c94,0x3456,0x01e4,1}})
        && mcga_callback_empty_counter.callback_driver_word_effects().empty());
    auto mcga_short_driver = mcga_bytes;
    mcga_short_driver.resize(0x0ca9);
    expect_rejected([&] {
        Function13Interrupt unsupported(mcga_short_driver,
            eon::MillenniumDosVideoDriverKind::mcga, 0x3456);
    });
    auto mcga_altered_driver = mcga_bytes;
    mcga_altered_driver[0x0ca2] ^= 0x01;
    expect_rejected([&] {
        Function13Interrupt unsupported(mcga_altered_driver,
            eon::MillenniumDosVideoDriverKind::mcga, 0x3456);
    });
    expect_rejected([&] { mcga_callback_empty_counter.execute_mcga_callback_register_saves(
        {7,0x0ca3,0x4000,0x1010,0x1111,0x2222,0x3333,0x4444,0x5555,0x6666,0x7777,0x8888,0x9999}); });
    assert(mcga_callback_empty_counter.next_sequence() == 7
        && mcga_callback_empty_counter.callback_stack_effects().empty());
    mcga_callback_empty_counter.execute_mcga_callback_register_saves(
        {7,0x0ca2,0x4000,0x1010,0x1111,0x2222,0x3333,0x4444,0x5555,0x6666,0x7777,0x8888,0x9999});
    assert(mcga_callback_empty_counter.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0caa}
        && mcga_callback_empty_counter.callback_stack_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13CallbackStackWordEffect>{
                {0x0ca2,0x4000,0x100e,0x1111},
                {0x0ca3,0x4000,0x100c,0x2222},
                {0x0ca4,0x4000,0x100a,0x3333},
                {0x0ca5,0x4000,0x1008,0x4444},
                {0x0ca6,0x4000,0x1006,0x5555},
                {0x0ca7,0x4000,0x1004,0x6666},
                {0x0ca8,0x4000,0x1002,0x7777},
                {0x0ca9,0x4000,0x1000,0x8888}}));
    expect_rejected([&] { mcga_callback_empty_counter.observe_mcga_callback_zero_counter_pointer(
        {8,0x0cab,0x3456,0x0c8c,0x6000,0xfffe}); });
    expect_rejected([&] { mcga_callback_empty_counter.observe_mcga_callback_zero_counter_pointer(
        {8,0x0caa,0x9999,0x0c8c,0x6000,0xfffe}); });
    assert(mcga_callback_empty_counter.next_sequence() == 8
        && mcga_callback_empty_counter.callback_far_pointer_reads().empty()
        && mcga_callback_empty_counter.callback_stack_effects().size() == 8);
    mcga_callback_empty_counter.observe_mcga_callback_zero_counter_pointer(
        {8,0x0caa,0x3456,0x0c8c,0x6000,0xfffe});
    assert(mcga_callback_empty_counter.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0cb0}
        && mcga_callback_empty_counter.callback_far_pointer_reads()
            == (std::vector<eon::MillenniumDosVideoFunction13McgaCallbackFarPointerRead>{
                {8,0x0caa,0x3456,0x0c8c,0x6000,0xfffe}})
        && mcga_callback_empty_counter.callback_register_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect>{
                {0x0caa,eon::MillenniumDosVideoFunction13McgaCallbackRegister::es,0x6000},
                {0x0caa,eon::MillenniumDosVideoFunction13McgaCallbackRegister::di,0xfffe}})
        && mcga_callback_empty_counter.callback_stack_effects().back()
            == (eon::MillenniumDosVideoFunction13CallbackStackWordEffect{
                0x0caf,0x4000,0x0ffe,0xfffe}));
    Function13Interrupt mcga_callback_wrap_counter(mcga_bytes,
        eon::MillenniumDosVideoDriverKind::mcga, 0x3456);
    mcga_callback_wrap_counter.observe_interrupt_request({1,0x0127,0x0013,0x0129,0x5678,0x0302});
    mcga_callback_wrap_counter.observe_port_read({2,0x0908,0x03da,0x00});
    mcga_callback_wrap_counter.observe_port_read({3,0x090d,0x03da,0x08});
    mcga_callback_wrap_counter.observe_mcga_postlude_byte({4,0x001a,0x3456,0x01e5,1});
    mcga_callback_wrap_counter.observe_mcga_callback_read({5,0x0d22,0x3456,0x0c88,1,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_wrap_counter.observe_mcga_callback_counter({6,0x0c9a,0x3456,0x0c92,0xffff,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback_wrap_counter.callback_driver_word_effects()
        == (std::vector<eon::MillenniumDosVideoFunction13DriverWordEffect>{{0x0d11,0x3456,0x0c92,0xfffe}})
        && mcga_callback_wrap_counter.boundary()
            == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d10});

    Function13Interrupt mcga_callback_zero(mcga_bytes,
        eon::MillenniumDosVideoDriverKind::mcga, 0x3456);
    mcga_callback_zero.observe_interrupt_request({1,0x0127,0x0013,0x0129,0x5678,0x0302});
    mcga_callback_zero.observe_port_read({2,0x0908,0x03da,0x00});
    mcga_callback_zero.observe_port_read({3,0x090d,0x03da,0x08});
    mcga_callback_zero.observe_mcga_postlude_byte({4,0x001a,0x3456,0x01e5,1});
    mcga_callback_zero.observe_mcga_callback_read({5,0x0d22,0x3456,0x0c88,0,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    assert(mcga_callback_zero.state() == Function13InterruptState::awaiting_mcga_callback_word
        && mcga_callback_zero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d2d});
    expect_rejected([&] {
        mcga_callback_zero.observe_mcga_callback_read({6,0x0d2d,0x3456,0x0d18,0,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    });
    assert(mcga_callback_zero.next_sequence() == 6
        && mcga_callback_zero.callback_reads().size() == 1);
    mcga_callback_zero.observe_mcga_callback_read({6,0x0d2d,0x3456,0x0d18,0,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback_zero.state() == Function13InterruptState::callback_local_boundary
        && mcga_callback_zero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d10});
    mcga_callback_zero.execute_mcga_callback_return(7,0x0d10);
    mcga_callback_zero.execute_iret(8,0x0024);
    assert(mcga_callback_zero.state() == Function13InterruptState::returned);

    Function13Interrupt mcga_callback_nonzero(mcga_bytes,
        eon::MillenniumDosVideoDriverKind::mcga, 0x3456);
    mcga_callback_nonzero.observe_interrupt_request({1,0x0127,0x0013,0x0129,0x5678,0x0302});
    mcga_callback_nonzero.observe_port_read({2,0x0908,0x03da,0x00});
    mcga_callback_nonzero.observe_port_read({3,0x090d,0x03da,0x08});
    mcga_callback_nonzero.observe_mcga_postlude_byte({4,0x001a,0x3456,0x01e5,1});
    mcga_callback_nonzero.observe_mcga_callback_read({5,0x0d22,0x3456,0x0c88,0,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_nonzero.observe_mcga_callback_read({6,0x0d2d,0x3456,0x0d18,1,
        eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback_nonzero.state() == Function13InterruptState::callback_local_boundary
        && mcga_callback_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d35});
    expect_rejected([&] { mcga_callback_nonzero.execute_mcga_callback_alternate_flag(7,0x0d36); });
    assert(mcga_callback_nonzero.next_sequence() == 7
        && mcga_callback_nonzero.callback_driver_effects().empty());
    mcga_callback_nonzero.execute_mcga_callback_alternate_flag(7,0x0d35);
    assert(mcga_callback_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d3b}
        && mcga_callback_nonzero.callback_driver_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13DriverByteEffect>{{0x0d35,0x3456,0x01e4,1}}));
    expect_rejected([&] { mcga_callback_nonzero.execute_mcga_callback_register_saves(
        {8,0x0d3c,0x4000,0x0008,0x1111,0x2222,0x3333,0x4444,0x5555,0x6666,0x7777,0x8888,0x9999}); });
    assert(mcga_callback_nonzero.next_sequence() == 8
        && mcga_callback_nonzero.callback_stack_effects().empty());
    mcga_callback_nonzero.execute_mcga_callback_register_saves(
        {8,0x0d3b,0x4000,0x0008,0x1111,0x2222,0x3333,0x4444,0x5555,0x6666,0x7777,0x8888,0x9999});
    assert(mcga_callback_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d44}
        && mcga_callback_nonzero.callback_stack_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13CallbackStackWordEffect>{
                {0x0d3b,0x4000,0x0006,0x1111},
                {0x0d3c,0x4000,0x0004,0x2222},
                {0x0d3d,0x4000,0x0002,0x3333},
                {0x0d3e,0x4000,0x0000,0x4444},
                {0x0d3f,0x4000,0xfffe,0x5555},
                {0x0d40,0x4000,0xfffc,0x6666},
                {0x0d41,0x4000,0xfffa,0x7777},
                {0x0d42,0x4000,0xfff8,0x8888},
                {0x0d43,0x4000,0xfff6,0x9999}}));
    expect_rejected([&] { mcga_callback_nonzero.observe_mcga_callback_alternate_cx_read(
        {9,0x0d44,0x3456,0x0d1a,1,eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word}); });
    assert(mcga_callback_nonzero.next_sequence() == 9
        && mcga_callback_nonzero.callback_reads().size() == 2
        && mcga_callback_nonzero.callback_register_effects().empty());
    auto mcga_callback_repeated_loop = mcga_callback_nonzero;
    mcga_callback_nonzero.observe_mcga_callback_alternate_cx_read(
        {9,0x0d44,0x3456,0x0d18,1,eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d49}
        && mcga_callback_nonzero.callback_register_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect>{
                {0x0d44,eon::MillenniumDosVideoFunction13McgaCallbackRegister::cx,1}}));
    expect_rejected([&] { mcga_callback_nonzero.observe_mcga_callback_alternate_pointer(
        {10,0x0d49,0x3456,0x0d1c,0x2000,0xfffc}); });
    assert(mcga_callback_nonzero.next_sequence() == 10
        && mcga_callback_nonzero.callback_far_pointer_reads().empty());
    mcga_callback_nonzero.observe_mcga_callback_alternate_pointer(
        {10,0x0d49,0x3456,0x0d1a,0x2000,0xfffc});
    assert(mcga_callback_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d4e}
        && mcga_callback_nonzero.callback_register_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect>{
                {0x0d44,eon::MillenniumDosVideoFunction13McgaCallbackRegister::cx,1},
                {0x0d49,eon::MillenniumDosVideoFunction13McgaCallbackRegister::ds,0x2000},
                {0x0d49,eon::MillenniumDosVideoFunction13McgaCallbackRegister::si,0xfffc}}));
    auto mcga_callback_alternate_nonzero = mcga_callback_nonzero;
    mcga_callback_repeated_loop.observe_mcga_callback_alternate_cx_read(
        {9,0x0d44,0x3456,0x0d18,2,eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    mcga_callback_repeated_loop.observe_mcga_callback_alternate_pointer(
        {10,0x0d49,0x3456,0x0d1a,0x2000,0xfffc});
    mcga_callback_repeated_loop.observe_mcga_callback_alternate_indirect_word(
        {11,0x0d4e,0x2000,0x0004,1});
    mcga_callback_repeated_loop.execute_mcga_callback_loop_iteration(12,0x0dad);
    assert(mcga_callback_repeated_loop.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d4e}
        && mcga_callback_repeated_loop.callback_memory_word_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13McgaCallbackMemoryWordEffect>{{
                0x0dad,0x2000,0x0004,0}})
        && mcga_callback_repeated_loop.callback_register_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0db3,eon::MillenniumDosVideoFunction13McgaCallbackRegister::cx,1}));
    mcga_callback_repeated_loop.observe_mcga_callback_alternate_indirect_word(
        {13,0x0d4e,0x2000,0x0010,0});
    assert(mcga_callback_repeated_loop.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d54});
    expect_rejected([&] { mcga_callback_nonzero.observe_mcga_callback_alternate_indirect_word(
        {11,0x0d4e,0x2000,0x0005,0}); });
    assert(mcga_callback_nonzero.next_sequence() == 11
        && mcga_callback_nonzero.callback_indirect_word_reads().empty());
    mcga_callback_nonzero.observe_mcga_callback_alternate_indirect_word(
        {11,0x0d4e,0x2000,0x0004,0});
    mcga_callback_alternate_nonzero.observe_mcga_callback_alternate_indirect_word(
        {11,0x0d4e,0x2000,0x0004,1});
    assert(mcga_callback_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d54}
        && mcga_callback_nonzero.callback_indirect_word_reads()
            == (std::vector<eon::MillenniumDosVideoFunction13McgaCallbackIndirectWordRead>{
                {11,0x0d4e,0x2000,0x0004,0}})
        && mcga_callback_alternate_nonzero.boundary()
            == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0dad});
    expect_rejected([&] { mcga_callback_nonzero.observe_mcga_callback_alternate_video_pointer(
        {12,0x0d54,0x3456,0x0d1c,0x3000,0x4100}); });
    assert(mcga_callback_nonzero.next_sequence() == 12
        && mcga_callback_nonzero.callback_register_effects().size() == 3);
    mcga_callback_nonzero.observe_mcga_callback_alternate_video_pointer(
        {12,0x0d54,0x3456,0x0d1e,0x3000,0xfffa});
    assert(mcga_callback_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d59}
        && mcga_callback_nonzero.callback_far_pointer_reads()
            == (std::vector<eon::MillenniumDosVideoFunction13McgaCallbackFarPointerRead>{
                {10,0x0d49,0x3456,0x0d1a,0x2000,0xfffc},
                {12,0x0d54,0x3456,0x0d1e,0x3000,0xfffa}})
        && mcga_callback_nonzero.callback_register_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect>{
                {0x0d44,eon::MillenniumDosVideoFunction13McgaCallbackRegister::cx,1},
                {0x0d49,eon::MillenniumDosVideoFunction13McgaCallbackRegister::ds,0x2000},
                {0x0d49,eon::MillenniumDosVideoFunction13McgaCallbackRegister::si,0xfffc},
                {0x0d54,eon::MillenniumDosVideoFunction13McgaCallbackRegister::es,0x3000},
                {0x0d54,eon::MillenniumDosVideoFunction13McgaCallbackRegister::di,0xfffa}}));
    auto mcga_callback_selector_zero = mcga_callback_nonzero;
    auto mcga_callback_selector_one = mcga_callback_nonzero;
    auto mcga_callback_selector_three = mcga_callback_nonzero;
    auto mcga_callback_selector_four = mcga_callback_nonzero;
    expect_rejected([&] { mcga_callback_nonzero.observe_mcga_callback_alternate_selector_byte(
        {13,0x0d59,0x2001,0xfffc,2,eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte}); });
    assert(mcga_callback_nonzero.next_sequence() == 13
        && mcga_callback_nonzero.callback_reads().size() == 3);
    const auto observe_selector_byte = [](auto& session, const std::uint16_t value) {
        session.observe_mcga_callback_alternate_selector_byte(
            {13,0x0d59,0x2000,0xfffc,value,
                eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    };
    observe_selector_byte(mcga_callback_nonzero,2);
    observe_selector_byte(mcga_callback_selector_zero,0);
    observe_selector_byte(mcga_callback_selector_one,1);
    observe_selector_byte(mcga_callback_selector_three,3);
    observe_selector_byte(mcga_callback_selector_four,4);
    assert(mcga_callback_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0dcb}
        && mcga_callback_selector_zero.boundary()
            == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0dad}
        && mcga_callback_selector_one.boundary()
            == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0dcd}
        && mcga_callback_selector_three.boundary()
            == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0dcb}
        && mcga_callback_selector_four.boundary()
            == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0dad}
        && mcga_callback_nonzero.callback_register_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0d59,eon::MillenniumDosVideoFunction13McgaCallbackRegister::al,2}));
    mcga_callback_nonzero.execute_mcga_callback_copy_route(14,0x0dcb);
    assert(mcga_callback_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e46});
    auto mcga_callback_copy = mcga_callback_selector_three;
    mcga_callback_copy.execute_mcga_callback_copy_route(14,0x0dcb);
    const auto trace_epilogue = std::getenv("EON_TRACE_MCGA_EPILOGUE");
    if (trace_epilogue != nullptr) {
        const auto start = mcga_bytes.data() + 0x0e8f;
        std::uint64_t h = 14695981039346656037ULL;
        for (std::size_t i = 0; i < 13; ++i) {
            h = (h ^ start[i]) * 1099511628211ULL;
        }
        static_cast<void>(h);
    }
    expect_rejected([&] { mcga_callback_copy.observe_mcga_callback_copy_height(
        {16,0x0e49,0x2000,0xfffe,0xff,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte}); });
    expect_rejected([&] { mcga_callback_copy.observe_mcga_callback_copy_height(
        {15,0x0e49,0x2000,0xffff,0xff,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte}); });
    assert(mcga_callback_copy.next_sequence() == 15
        && mcga_callback_copy.callback_reads().size() == 4);
    mcga_callback_copy.observe_mcga_callback_copy_height(
        {15,0x0e49,0x2000,0xfffe,0xff,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    expect_rejected([&] { mcga_callback_copy.observe_mcga_callback_copy_width(
        {16,0x0e55,0x2000,0xfffd,2,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word}); });
    mcga_callback_copy.observe_mcga_callback_copy_width(
        {16,0x0e55,0x2000,0xfffd,2,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    expect_rejected([&] { mcga_callback_copy.observe_mcga_callback_copy_limit(
        {17,0x0e62,0x2000,0x0003,0x0040,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word}); });
    mcga_callback_copy.observe_mcga_callback_copy_limit(
        {17,0x0e62,0x2000,0x0002,0x0040,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    const auto& copy_registers = mcga_callback_copy.callback_register_effects();
    assert(mcga_callback_copy.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e71}
        && mcga_callback_copy.next_sequence() == 18
        && mcga_callback_copy.callback_reads().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackRead{17,0x0e62,0x2000,0x0002,0x0040,
                eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word})
        && copy_registers[copy_registers.size() - 1]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e6f,eon::MillenniumDosVideoFunction13McgaCallbackRegister::ds,0x3000})
        && copy_registers[copy_registers.size() - 2]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e6d,eon::MillenniumDosVideoFunction13McgaCallbackRegister::ax,0x3000})
        && copy_registers[copy_registers.size() - 3]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e6b,eon::MillenniumDosVideoFunction13McgaCallbackRegister::di,0x0906})
        && copy_registers[copy_registers.size() - 4]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e67,eon::MillenniumDosVideoFunction13McgaCallbackRegister::di,0x0900})
        && copy_registers[copy_registers.size() - 5]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e65,eon::MillenniumDosVideoFunction13McgaCallbackRegister::si,0x0000})
        && copy_registers[copy_registers.size() - 6]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e62,eon::MillenniumDosVideoFunction13McgaCallbackRegister::dx,0x0040})
        && copy_registers[copy_registers.size() - 7]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e60,eon::MillenniumDosVideoFunction13McgaCallbackRegister::di,0x0000})
        && copy_registers[copy_registers.size() - 8]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e5e,eon::MillenniumDosVideoFunction13McgaCallbackRegister::ax,0x0006})
        && copy_registers[copy_registers.size() - 9]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e5c,eon::MillenniumDosVideoFunction13McgaCallbackRegister::ax,0x0004})
        && copy_registers[copy_registers.size() - 10]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e5a,eon::MillenniumDosVideoFunction13McgaCallbackRegister::dx,0x0002})
        && copy_registers[copy_registers.size() - 11]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e58,eon::MillenniumDosVideoFunction13McgaCallbackRegister::ax,0x0002})
        && copy_registers[copy_registers.size() - 12]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e55,eon::MillenniumDosVideoFunction13McgaCallbackRegister::al,0x0002})
        && copy_registers[copy_registers.size() - 13]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e53,eon::MillenniumDosVideoFunction13McgaCallbackRegister::cx,0x0300}));
    auto mcga_callback_copy_overflow = mcga_callback_copy;
    mcga_callback_copy_overflow.observe_mcga_callback_copy_source_byte(
        {18,0x0e71,0x3000,0x0600,2,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_copy_overflow.observe_mcga_callback_copy_destination_word(
        {19,0x0e77,0x3000,0x0906,0xffff,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback_copy_overflow.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e7f}
        && mcga_callback_copy_overflow.callback_register_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e77,eon::MillenniumDosVideoFunction13McgaCallbackRegister::ax,1}));

    auto mcga_callback_copy_direct = mcga_callback_copy;
    mcga_callback_copy_direct.observe_mcga_callback_copy_source_byte(
        {18,0x0e71,0x3000,0x0600,0x10,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_copy_direct.observe_mcga_callback_copy_destination_word(
        {19,0x0e77,0x3000,0x0906,0x10,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback_copy_direct.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e8b});
    mcga_callback_copy_direct.execute_mcga_callback_copy_store(20,0x0e8b);
    assert(mcga_callback_copy_direct.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e71}
        && mcga_callback_copy_direct.callback_memory_word_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackMemoryWordEffect{
                0x0e8b,0x3000,0x0906,0x0020})
        && mcga_callback_copy_direct.callback_register_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e8d,eon::MillenniumDosVideoFunction13McgaCallbackRegister::cx,0x02ff}));

    auto mcga_callback_copy_complete = mcga_callback_selector_three;
    mcga_callback_copy_complete.execute_mcga_callback_copy_route(14,0x0dcb);
    mcga_callback_copy_complete.observe_mcga_callback_copy_height(
        {15,0x0e49,0x2000,0xfffe,0,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_copy_complete.observe_mcga_callback_copy_width(
        {16,0x0e55,0x2000,0xfffd,0,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_copy_complete.observe_mcga_callback_copy_limit(
        {17,0x0e62,0x2000,0x0002,1,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    std::uint64_t copy_sequence = 18;
    std::uint16_t copy_si = 0xfffa;
    std::uint16_t copy_di = 0x08fa;
    for (std::uint16_t pixel = 0; pixel < 3; ++pixel) {
        mcga_callback_copy_complete.observe_mcga_callback_copy_source_byte(
            {copy_sequence++,0x0e71,0x3000,
                static_cast<std::uint16_t>(copy_si + 0x0600U),0,
                eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
        mcga_callback_copy_complete.observe_mcga_callback_copy_destination_word(
            {copy_sequence++,0x0e77,0x3000,copy_di,0,
                eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
        mcga_callback_copy_complete.execute_mcga_callback_copy_store(copy_sequence++,0x0e8b);
        copy_si = static_cast<std::uint16_t>(copy_si + 1U);
        copy_di = static_cast<std::uint16_t>(copy_di + 2U);
    }
    assert(mcga_callback_copy_complete.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e8f}
        && mcga_callback_copy_complete.next_sequence() == 27
        && mcga_callback_copy_complete.callback_memory_word_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackMemoryWordEffect{
                0x0e8b,0x3000,0x08fe,0})
        && mcga_callback_copy_complete.callback_register_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e8d,eon::MillenniumDosVideoFunction13McgaCallbackRegister::cx,0}));
    auto mcga_callback_copy_epilogue_nonzero = mcga_callback_copy_complete;
    mcga_callback_copy_epilogue_nonzero.observe_mcga_callback_epilogue_stack_read(
        {27,0x0e8f,0x6000,0xfffa,0x2000});
    mcga_callback_copy_epilogue_nonzero.observe_mcga_callback_epilogue_stack_read(
        {28,0x0e90,0x6000,0xfffc,0x4000});
    mcga_callback_copy_epilogue_nonzero.observe_mcga_callback_epilogue_descriptor(
        {29,0x0e91,0x4000,0x200a,2,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback_copy_epilogue_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e99}
        && mcga_callback_copy_epilogue_nonzero.callback_memory_byte_effects().empty());
    mcga_callback_copy_epilogue_nonzero.execute_mcga_callback_epilogue_jump(30,0x0e99);
    assert(mcga_callback_copy_epilogue_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d6a});
    auto mcga_callback_epilogue_wrapped_stack = mcga_callback_copy_complete;
    mcga_callback_epilogue_wrapped_stack.observe_mcga_callback_epilogue_stack_read(
        {27,0x0e8f,0x6000,0xfffe,0x2000});
    mcga_callback_epilogue_wrapped_stack.observe_mcga_callback_epilogue_stack_read(
        {28,0x0e90,0x6000,0x0000,0x4000});
    mcga_callback_epilogue_wrapped_stack.observe_mcga_callback_epilogue_descriptor(
        {29,0x0e91,0x4000,0x200a,2,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback_epilogue_wrapped_stack.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e99}
        && mcga_callback_epilogue_wrapped_stack.callback_stack_effects().back()
            == (eon::MillenniumDosVideoFunction13CallbackStackWordEffect{
                0x0e90,0x6000,0x0000,0x4000}));
    expect_rejected([&] { mcga_callback_copy_complete.observe_mcga_callback_epilogue_stack_read(
        {26,0x0e8f,0x6000,0xfffa,0x2000}); });
    mcga_callback_copy_complete.observe_mcga_callback_epilogue_stack_read(
        {27,0x0e8f,0x6000,0xfffa,0x2000});
    expect_rejected([&] { mcga_callback_copy_complete.observe_mcga_callback_epilogue_stack_read(
        {28,0x0e90,0x6000,0xfffe,0x4000}); });
    mcga_callback_copy_complete.observe_mcga_callback_epilogue_stack_read(
        {28,0x0e90,0x6000,0xfffc,0x4000});
    mcga_callback_copy_complete.observe_mcga_callback_epilogue_descriptor(
        {29,0x0e91,0x4000,0x200a,1,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback_copy_complete.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e96}
        && mcga_callback_copy_complete.callback_memory_word_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackMemoryWordEffect{
                0x0e91,0x4000,0x200a,0}));
    mcga_callback_copy_complete.execute_mcga_callback_epilogue_clear(30,0x0e96);
    mcga_callback_copy_complete.execute_mcga_callback_epilogue_jump(31,0x0e99);
    assert(mcga_callback_copy_complete.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d6a}
        && mcga_callback_copy_complete.callback_memory_byte_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackMemoryByteEffect{
                0x0e96,0x4000,0x2000,0}));

    auto mcga_callback_palette_index = mcga_callback_copy_complete;
    mcga_callback_palette_index.observe_mcga_callback_palette_descriptor_count(
        {32,0x0d6a,0x4000,0x2002,2,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_palette_index.observe_mcga_callback_palette_descriptor_index(
        {33,0x0d6d,0x4000,0x2003,0,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_palette_index.execute_mcga_callback_palette_prefix(34,0x0d79);
    mcga_callback_palette_index.observe_mcga_callback_palette_source_index(
        {35,0x0d7c,0x4000,0x2001,7,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d82}
        && mcga_callback_palette_index.callback_register_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0d7c,eon::MillenniumDosVideoFunction13McgaCallbackRegister::al,7})
        && mcga_callback_palette_index.callback_register_effects()[
            mcga_callback_palette_index.callback_register_effects().size() - 3]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0d79,eon::MillenniumDosVideoFunction13McgaCallbackRegister::cx,3})
        && mcga_callback_palette_index.callback_memory_byte_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackMemoryByteEffect{
                0x0d6d,0x4000,0x2003,1})
        && mcga_callback_palette_index.callback_register_effects()[
            mcga_callback_palette_index.callback_register_effects().size() - 2]
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0d7f,eon::MillenniumDosVideoFunction13McgaCallbackRegister::dx,0x03c8}));
    expect_rejected([&] { mcga_callback_palette_index.observe_mcga_callback_palette_retrace(
        {36,0x0d94,0x03da,1}); });
    mcga_callback_palette_index.execute_mcga_callback_palette_out(36,0x0d82);
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d94}
        && mcga_callback_palette_index.callback_port_writes()
            == (std::vector<eon::MillenniumDosVideoFunction13McgaCallbackPortWrite>{
                {36,0x0d82,0x03c8,7}}));
    mcga_callback_palette_index.observe_mcga_callback_palette_retrace({37,0x0d94,0x03da,0});
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d94});
    mcga_callback_palette_index.observe_mcga_callback_palette_retrace({38,0x0d94,0x03da,1});
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d87}
        && mcga_callback_palette_index.callback_port_reads()
            == (std::vector<eon::MillenniumDosVideoFunction13PortRead>{
                {37,0x0d94,0x03da,0},{38,0x0d94,0x03da,1}}));
    expect_rejected([&] { mcga_callback_palette_index.observe_mcga_callback_palette_source_pointer(
        {39,0x0d87,0x3456,0x0d1c,0x5000,0x0100}); });
    mcga_callback_palette_index.observe_mcga_callback_palette_source_pointer(
        {39,0x0d87,0x3456,0x0d1e,0x5000,0x0100});
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d9b}
        && mcga_callback_palette_index.callback_register_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0d8c,eon::MillenniumDosVideoFunction13McgaCallbackRegister::si,0x0115}));
    expect_rejected([&] { mcga_callback_palette_index.observe_mcga_callback_palette_source_byte(
        {40,0x0d9b,0x5000,0x0116,0xaa,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte}); });
    mcga_callback_palette_index.observe_mcga_callback_palette_source_byte(
        {40,0x0d9b,0x5000,0x0115,0xaa,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_palette_index.execute_mcga_callback_palette_data_out(41,0x0d9c);
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d9d}
        && mcga_callback_palette_index.callback_port_writes().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackPortWrite{
                41,0x0d9c,0x03c9,0xaa}));
    mcga_callback_palette_index.observe_mcga_callback_palette_source_byte(
        {42,0x0d9d,0x5000,0x0116,0xbb,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_palette_index.execute_mcga_callback_palette_data_out(43,0x0d9e);
    mcga_callback_palette_index.observe_mcga_callback_palette_source_byte(
        {44,0x0d9f,0x5000,0x0117,0xcc,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_palette_index.execute_mcga_callback_palette_data_out(45,0x0da0);
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0da1}
        && mcga_callback_palette_index.callback_port_writes().size() == 4);
    mcga_callback_palette_index.execute_mcga_callback_palette_loop(46,0x0da1);
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d9b}
        && mcga_callback_palette_index.callback_register_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0da1,eon::MillenniumDosVideoFunction13McgaCallbackRegister::cx,2}));
    std::uint64_t palette_sequence = 47;
    std::uint16_t palette_source_offset = 0x0118;
    for (int row = 0; row < 2; ++row) {
        for (int component = 0; component < 3; ++component) {
            const auto read_ip = static_cast<std::uint16_t>(0x0d9b + 2 * component);
            mcga_callback_palette_index.observe_mcga_callback_palette_source_byte(
                {palette_sequence++,read_ip,0x5000,palette_source_offset++,
                    static_cast<std::uint16_t>(0x20 + row * 3 + component),
                    eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
            mcga_callback_palette_index.execute_mcga_callback_palette_data_out(
                palette_sequence++,static_cast<std::uint16_t>(read_ip + 1));
        }
        mcga_callback_palette_index.execute_mcga_callback_palette_loop(palette_sequence++,0x0da1);
    }
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0da3});
    mcga_callback_palette_index.observe_mcga_callback_palette_stack_read(
        {palette_sequence++,0x0da3,0x7000,0x1000,0x2222});
    mcga_callback_palette_index.observe_mcga_callback_palette_stack_read(
        {palette_sequence++,0x0da4,0x7000,0x1002,0x3333});
    mcga_callback_palette_index.observe_mcga_callback_palette_descriptor_word(
        {palette_sequence++,0x0da5,0x3333,0x2226,0x0007,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    mcga_callback_palette_index.observe_mcga_callback_palette_loop_count_stack(
        {palette_sequence++,0x0dac,0x7000,0x1004,1});
    mcga_callback_palette_index.execute_mcga_callback_palette_descriptor_loop(
        palette_sequence++,0x0dad);
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0db5}
        && mcga_callback_palette_index.callback_memory_word_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackMemoryWordEffect{
                0x0dad,0x3333,0x222a,7}));
    for (std::uint16_t pop = 0; pop < 9; ++pop) {
        if (pop == 0) {
            expect_rejected([&] { mcga_callback_palette_index.observe_mcga_callback_return_stack_read(
                {palette_sequence,0x0db5,0x7000,0x1008,0xa0}); });
        }
        mcga_callback_palette_index.observe_mcga_callback_return_stack_read(
            {palette_sequence++,static_cast<std::uint16_t>(0x0db5 + pop),
                0x7000,static_cast<std::uint16_t>(0x1006 + 2 * pop),
                static_cast<std::uint16_t>(0xa0 + pop)});
    }
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0dbe});
    mcga_callback_palette_index.execute_mcga_callback_return_flag_clear(palette_sequence++,0x0dbe);
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0dca}
        && mcga_callback_palette_index.callback_driver_effects().end()[-2]
            == (eon::MillenniumDosVideoFunction13DriverByteEffect{0x0dbe,0x3456,0x01e4,0})
        && mcga_callback_palette_index.callback_driver_effects().back()
            == (eon::MillenniumDosVideoFunction13DriverByteEffect{0x0dc4,0x3456,0x01e5,0}));
    expect_rejected([&] { mcga_callback_palette_index.execute_iret(palette_sequence,0x0024); });
    mcga_callback_palette_index.execute_mcga_callback_return(palette_sequence++,0x0dca);
    assert(mcga_callback_palette_index.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0024});
    mcga_callback_palette_index.execute_iret(palette_sequence++,0x0024);
    assert(mcga_callback_palette_index.state() == Function13InterruptState::returned
        && mcga_callback_palette_index.outcome()
        && mcga_callback_palette_index.outcome()->return_ip == 0x0129);

    auto mcga_callback_palette_wrap = mcga_callback_copy_complete;
    mcga_callback_palette_wrap.observe_mcga_callback_palette_descriptor_count(
        {32,0x0d6a,0x4000,0x2002,1,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_palette_wrap.observe_mcga_callback_palette_descriptor_index(
        {33,0x0d6d,0x4000,0x2003,1,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    assert(mcga_callback_palette_wrap.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d75});
    mcga_callback_palette_wrap.execute_mcga_callback_palette_descriptor_clear(34,0x0d75);
    mcga_callback_palette_wrap.execute_mcga_callback_palette_prefix(35,0x0d79);
    mcga_callback_palette_wrap.observe_mcga_callback_palette_source_index(
        {36,0x0d7c,0x4000,0x2001,9,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    assert(mcga_callback_palette_wrap.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0d82}
        && mcga_callback_palette_wrap.callback_memory_byte_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackMemoryByteEffect{
                0x0d75,0x4000,0x2003,0}));

    mcga_callback_copy.observe_mcga_callback_copy_source_byte(
        {18,0x0e71,0x3000,0x0600,0x70,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_copy.observe_mcga_callback_copy_destination_word(
        {19,0x0e77,0x3000,0x0906,0x10,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::word});
    assert(mcga_callback_copy.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e7f});
    expect_rejected([&] { mcga_callback_copy.observe_mcga_callback_copy_density_byte(
        {20,0x0e7f,0x3000,0x02ff,3,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte}); });
    assert(mcga_callback_copy.next_sequence() == 20
        && mcga_callback_copy.callback_memory_byte_effects().empty());
    mcga_callback_copy.observe_mcga_callback_copy_density_byte(
        {20,0x0e7f,0x3000,0x0300,3,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    mcga_callback_copy.observe_mcga_callback_copy_current_byte(
        {21,0x0e83,0x3000,0x0000,0xfe,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    assert(mcga_callback_copy.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e83}
        && mcga_callback_copy.callback_memory_byte_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackMemoryByteEffect{
                0x0e83,0x3000,0x0000,1}));
    mcga_callback_copy.observe_mcga_callback_copy_current_byte(
        {22,0x0e83,0x3000,0x0000,1,
            eon::MillenniumDosVideoFunction13McgaCallbackReadWidth::byte});
    assert(mcga_callback_copy.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e8b}
        && mcga_callback_copy.callback_memory_byte_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackMemoryByteEffect{
                0x0e83,0x3000,0x0000,4}));
    mcga_callback_copy.execute_mcga_callback_copy_store(23,0x0e8b);
    assert(mcga_callback_copy.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0e71}
        && mcga_callback_copy.callback_memory_word_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackMemoryWordEffect{
                0x0e8b,0x3000,0x0906,0x0000})
        && mcga_callback_copy.callback_register_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0e8d,eon::MillenniumDosVideoFunction13McgaCallbackRegister::cx,0x02ff}));
    mcga_callback_alternate_nonzero.execute_mcga_callback_loop_iteration(12,0x0dad);
    assert(mcga_callback_alternate_nonzero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0db5}
        && mcga_callback_alternate_nonzero.callback_memory_word_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13McgaCallbackMemoryWordEffect>{{
                0x0dad,0x2000,0x0004,0}})
        && mcga_callback_alternate_nonzero.callback_register_effects().back()
            == (eon::MillenniumDosVideoFunction13McgaCallbackRegisterEffect{
                0x0db3,eon::MillenniumDosVideoFunction13McgaCallbackRegister::cx,0}));
    mcga_callback_selector_zero.execute_mcga_callback_loop_iteration(14,0x0dad);
    assert(mcga_callback_selector_zero.boundary()
        == eon::MillenniumDosVideoFunction13InterruptBoundary{0x0db5}
        && mcga_callback_selector_zero.callback_memory_word_effects()
            == (std::vector<eon::MillenniumDosVideoFunction13McgaCallbackMemoryWordEffect>{{
                0x0dad,0x2000,0x0004,0xffff}}));

    using Session = eon::MillenniumDosVideoFunctionZeroSession;
    using State = eon::MillenniumDosVideoFunctionZeroState;
    using Result = eon::MillenniumDosVideoFunctionZeroBiosResult;
    using Endpoint = eon::MillenniumDosVideoFunctionZeroEndpoint;

    Session ega_unknown(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640, 0xff);
    auto boundary = ega_unknown.boundary();
    assert(boundary && boundary->kind
        == eon::MillenniumDosVideoFunctionZeroBoundaryKind::cached_mode_query
        && boundary->instruction_address == 0x1d6
        && boundary->ax == 0x0f00 && boundary->ax_known_mask == 0xff00);
    const Result ega_query{1,0x1d6,0x10,0x560e,0x1234,0x5678,0x9abc,0x0202};
    const auto pre_rejection_state = ega_unknown.state();
    expect_rejected([&] { ega_unknown.observe_bios_result(
        Result{2,0x1d6,0x10,0x560e,0x1234,0x5678,0x9abc,0x0202}); });
    assert(ega_unknown.state() == pre_rejection_state && ega_unknown.next_sequence() == 1
        && ega_unknown.bios_results().empty() && !ega_unknown.cache_write());
    expect_rejected([&] { ega_unknown.observe_bios_result(
        Result{1,0x1d6,0x11,0x560e,0,0,0,0}); });
    ega_unknown.observe_bios_result(ega_query);
    const eon::MillenniumDosVideoFunctionZeroLocalWrite ega_cache_write{0x1d8,0x8c,0x0e};
    assert(ega_unknown.cache_write() == ega_cache_write);
    boundary = ega_unknown.boundary();
    assert(boundary && boundary->kind == eon::MillenniumDosVideoFunctionZeroBoundaryKind::set_mode
        && boundary->instruction_address == 0x1de && boundary->ax == 0x000e
        && boundary->ax_known_mask == 0xffff);
    ega_unknown.observe_bios_result(Result{2,0x1de,0x10,0xaaaa,1,2,3,4});
    boundary = ega_unknown.boundary();
    assert(boundary && boundary->kind
        == eon::MillenniumDosVideoFunctionZeroBoundaryKind::verify_mode_query
        && boundary->instruction_address == 0x1e2
        && boundary->ax == 0x0faa && boundary->ax_known_mask == 0xffff);
    const Result ega_verified{3,0x1e2,0x10,0x700e,0x1357,0x2468,0x9876,0x0202};
    ega_unknown.observe_bios_result(ega_verified);
    assert(ega_unknown.state() == State::mode_match_continuation_boundary
        && !ega_unknown.boundary());
    const auto ega_outcome = ega_unknown.outcome();
    assert(ega_outcome && ega_outcome->endpoint == Endpoint::mode_match_continuation
        && ega_outcome->instruction_address == 0x1eb
        && ega_outcome->verify_result == ega_verified
        && ega_outcome->ax_after_local_effect == ega_verified.ax
        && !ega_outcome->ax_is_routine_return);
    expect_rejected([&] { ega_unknown.observe_bios_result(ega_verified); });
    ega_unknown.advance_success_postlude_prefix();
    const auto ega_postlude = ega_unknown.postlude_prefix_outcome();
    const eon::MillenniumDosVideoFunctionZeroLocalWrite ega_postlude_write{0x1eb,0x0192,0};
    assert(ega_postlude
        && ega_postlude->endpoint
            == eon::MillenniumDosVideoFunctionZeroPostludeEndpoint::ega_pre_push
        && ega_postlude->instruction_address == 0x1fd
        && ega_postlude->ax == ega_verified.ax && ega_postlude->bx == 0x72
        && ega_postlude->cx == 4 && ega_postlude->si == 4 && !ega_postlude->di
        && ega_postlude->local_write == ega_postlude_write);
    expect_rejected([&] { ega_unknown.advance_success_postlude_prefix(); });
    ega_unknown.advance_ega_success_stack_prefix(0x2000, 0x0100);
    const auto ega_stack = ega_unknown.ega_stack_outcome();
    assert(ega_stack
        && ega_stack->endpoint
            == eon::MillenniumDosVideoFunctionZeroEgaStackEndpoint::ega_vga_out
        && ega_stack->instruction_address == 0x0207
        && ega_stack->ss == 0x2000 && ega_stack->sp_before == 0x0100
        && ega_stack->sp_after == 0x00fe && ega_stack->pushed_value == 4
        && ega_stack->si == 3 && ega_stack->ax == 0xff08
        && ega_stack->bx == 0x0072 && ega_stack->cx == 4
        && ega_stack->dx == 0x03ce && !ega_stack->zero_flag);
    expect_rejected([&] { ega_unknown.advance_ega_success_stack_prefix(0x2000, 0x0100); });

    Session ega_multi_count(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640, 0xff);
    ega_multi_count.observe_bios_result(Result{1,0x1d6,0x10,0x560e,0,0,0,0});
    ega_multi_count.observe_bios_result(Result{2,0x1de,0x10,0x000e,0,0,0,0});
    ega_multi_count.observe_bios_result(Result{3,0x1e2,0x10,0x700e,0,4,0,0});
    ega_multi_count.advance_success_postlude_prefix();
    ega_multi_count.advance_ega_success_stack_prefix(0x2000, 0x0100);
    ega_multi_count.advance_ega_multi_count_loop(0x4567);
    const auto ega_loop = ega_multi_count.ega_loop_outcome();
    assert((ega_multi_count.state() == State::mode_success_ega_loop_recorded
        && ega_loop && ega_loop->instruction_address == 0x022e
        && ega_loop->ds == 0x4567 && ega_loop->es == 0xac00
        && ega_loop->ax == 0 && ega_loop->bx == 0x007e
        && ega_loop->cx == 0 && ega_loop->dx == 0xb000 && ega_loop->si == 0
        && ega_loop->di == 0x1f40
        && ega_loop->ss == 0x2000 && ega_loop->sp_before == 0x0100
        && ega_loop->sp_after == 0x00fe
        && ega_loop->port_write
            == eon::MillenniumDosVideoFunctionZeroEgaPortWriteIntent{0x0207,0x03ce,0xff08}
        && ega_loop->writes.size() == 18
        && ega_multi_count.ega_stack_outcome()->endpoint
            == eon::MillenniumDosVideoFunctionZeroEgaStackEndpoint::ega_loop_pop
        && ega_multi_count.ega_stack_outcome()->instruction_address == 0x022e));
    assert((ega_loop->writes[0]
        == eon::MillenniumDosVideoFunctionZeroEgaWriteIntent{0x020d,0x4567,0x008e,1,0}));
    assert((ega_loop->writes[1]
        == eon::MillenniumDosVideoFunctionZeroEgaWriteIntent{0x0212,0x4567,0x0091,1,3}));
    assert((ega_loop->writes[2]
        == eon::MillenniumDosVideoFunctionZeroEgaWriteIntent{0x0218,0x4567,0x0072,2,0}));
    assert((ega_loop->writes[4]
        == eon::MillenniumDosVideoFunctionZeroEgaWriteIntent{0x021a,0x4567,0x0075,1,0xa4}));
    assert((ega_loop->writes[5]
        == eon::MillenniumDosVideoFunctionZeroEgaWriteIntent{0x0225,0xa400,0,0x1f40,0}));
    assert((ega_loop->writes[7]
        == eon::MillenniumDosVideoFunctionZeroEgaWriteIntent{0x0212,0x4567,0x0090,1,2}));
    assert((ega_loop->writes[11]
        == eon::MillenniumDosVideoFunctionZeroEgaWriteIntent{0x0225,0xa800,0,0x1f40,0}));
    assert((ega_loop->writes[13]
        == eon::MillenniumDosVideoFunctionZeroEgaWriteIntent{0x0212,0x4567,0x008f,1,1}));
    assert((ega_loop->writes[17]
        == eon::MillenniumDosVideoFunctionZeroEgaWriteIntent{0x0225,0xac00,0,0x1f40,0}));
    expect_rejected([&] { ega_multi_count.advance_ega_multi_count_loop(0x4567); });
    ega_multi_count.advance_ega_success_pop_prefix();
    const auto ega_multi_pop = ega_multi_count.ega_stack_outcome();
    assert(ega_multi_count.state() == State::mode_success_pop_prefix_recorded
        && ega_multi_pop
        && ega_multi_pop->endpoint
            == eon::MillenniumDosVideoFunctionZeroEgaStackEndpoint::ega_local_store
        && ega_multi_pop->instruction_address == 0x022f
        && ega_multi_pop->pushed_value == 4 && ega_multi_pop->ax == 4
        && ega_multi_pop->sp_before == 0x0100 && ega_multi_pop->sp_after == 0x0100);
    ega_multi_count.advance_ega_success_store_prefix(0x4567);
    const auto ega_multi_ret = ega_multi_count.ega_stack_outcome();
    assert((ega_multi_count.state() == State::mode_success_store_prefix_recorded
        && ega_multi_ret
        && ega_multi_ret->endpoint == eon::MillenniumDosVideoFunctionZeroEgaStackEndpoint::ega_ret
        && ega_multi_ret->instruction_address == 0x0234 && ega_multi_ret->ax == 0x0404
        && ega_multi_ret->ds == 0x4567
        && ega_multi_ret->local_write
            == eon::MillenniumDosVideoFunctionZeroLocalWrite{0x022f,0x008a,4}));
    expect_rejected([&] {
        ega_multi_count.observe_ega_near_return({4,0x0234,0x2000,0x00fe,0x5678});
    });
    expect_rejected([&] {
        ega_multi_count.observe_ega_near_return({5,0x0235,0x2000,0x0100,0x5678});
    });
    assert(ega_multi_count.state() == State::mode_success_store_prefix_recorded
        && ega_multi_count.next_sequence() == 4 && !ega_multi_count.ega_return_outcome());
    ega_multi_count.observe_ega_near_return({4,0x0234,0x2000,0x0100,0x5678});
    const auto ega_near_ret = ega_multi_count.ega_return_outcome();
    assert(ega_multi_count.state() == State::mode_success_returned_boundary
        && ega_multi_count.next_sequence() == 5
        && ega_near_ret
        && ega_near_ret->observation.return_ip == 0x5678
        && ega_near_ret->observation.ss == 0x2000
        && ega_near_ret->observation.sp == 0x0100
        && ega_near_ret->sp_after == 0x0102
        && ega_multi_count.ega_stack_outcome()->endpoint
            == eon::MillenniumDosVideoFunctionZeroEgaStackEndpoint::ega_returned);
    expect_rejected([&] {
        ega_multi_count.observe_ega_near_return({5,0x0234,0x2000,0x0100,0x5678});
    });

    Session ega_wrapped_ret(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640, 0xff);
    ega_wrapped_ret.observe_bios_result(Result{1,0x1d6,0x10,0x560e,0,0,0,0});
    ega_wrapped_ret.observe_bios_result(Result{2,0x1de,0x10,0x000e,0,0,0,0});
    ega_wrapped_ret.observe_bios_result(Result{3,0x1e2,0x10,0x700e,0,4,0,0});
    ega_wrapped_ret.advance_success_postlude_prefix();
    ega_wrapped_ret.advance_ega_success_stack_prefix(0x2000,0xfffe);
    ega_wrapped_ret.advance_ega_multi_count_loop(0x4567);
    ega_wrapped_ret.advance_ega_success_pop_prefix();
    ega_wrapped_ret.advance_ega_success_store_prefix(0x4567);
    ega_wrapped_ret.observe_ega_near_return({4,0x0234,0x2000,0xfffe,0x5678});
    const auto ega_wrapped_near_ret = ega_wrapped_ret.ega_return_outcome();
    assert(ega_wrapped_near_ret
        && ega_wrapped_near_ret->observation.sp == 0xfffe
        && ega_wrapped_near_ret->sp_after == 0x0000
        && ega_wrapped_ret.ega_stack_outcome()->sp_after == 0x0000
        && ega_wrapped_ret.state() == State::mode_success_returned_boundary);

    Session ega_zero_count(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640, 0xff);
    ega_zero_count.observe_bios_result(Result{1,0x1d6,0x10,0x560e,0,0,0,0});
    ega_zero_count.observe_bios_result(Result{2,0x1de,0x10,0x000e,0,0,0,0});
    ega_zero_count.observe_bios_result(Result{3,0x1e2,0x10,0x700e,0,0,0,0});
    ega_zero_count.advance_success_postlude_prefix();
    ega_zero_count.advance_ega_success_stack_prefix(0x2000, 0x0100);
    expect_rejected([&] { ega_zero_count.advance_ega_multi_count_loop(0x4567); });
    assert(ega_zero_count.state() == State::mode_success_stack_prefix_recorded
        && !ega_zero_count.ega_loop_outcome()
        && ega_zero_count.ega_stack_outcome()->si == 0xffff);

    Session ega_single_count(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640, 0xff);
    ega_single_count.observe_bios_result(Result{1,0x1d6,0x10,0x560e,0,0,0,0});
    ega_single_count.observe_bios_result(Result{2,0x1de,0x10,0x000e,0,0,0,0});
    ega_single_count.observe_bios_result(Result{3,0x1e2,0x10,0x000e,0,1,0,0});
    ega_single_count.advance_success_postlude_prefix();
    ega_single_count.advance_ega_success_stack_prefix(0x1000, 1);
    const auto ega_single_stack = ega_single_count.ega_stack_outcome();
    assert(ega_single_stack
        && ega_single_stack->endpoint
            == eon::MillenniumDosVideoFunctionZeroEgaStackEndpoint::ega_single_count_pop
        && ega_single_stack->instruction_address == 0x022e
        && ega_single_stack->sp_before == 1 && ega_single_stack->sp_after == 0xffff
        && ega_single_stack->pushed_value == 1 && ega_single_stack->si == 0
        && ega_single_stack->zero_flag);
    ega_single_count.advance_ega_success_pop_prefix();
    const auto ega_single_pop = ega_single_count.ega_stack_outcome();
    assert(ega_single_count.state() == State::mode_success_pop_prefix_recorded
        && ega_single_pop
        && ega_single_pop->endpoint
            == eon::MillenniumDosVideoFunctionZeroEgaStackEndpoint::ega_local_store
        && ega_single_pop->instruction_address == 0x022f
        && ega_single_pop->sp_before == 1 && ega_single_pop->sp_after == 1
        && ega_single_pop->pushed_value == 1 && ega_single_pop->ax == 1);
    expect_rejected([&] { ega_single_count.advance_ega_success_pop_prefix(); });
    ega_single_count.advance_ega_success_store_prefix(0x4567);
    const auto ega_single_ret = ega_single_count.ega_stack_outcome();
    const eon::MillenniumDosVideoFunctionZeroLocalWrite ega_single_write{0x022f,0x008a,1};
    assert(ega_single_count.state() == State::mode_success_store_prefix_recorded
        && ega_single_ret
        && ega_single_ret->endpoint
            == eon::MillenniumDosVideoFunctionZeroEgaStackEndpoint::ega_ret
        && ega_single_ret->instruction_address == 0x0234
        && ega_single_ret->ax == 0x0401 && ega_single_ret->ds == 0x4567
        && ega_single_ret->local_write == ega_single_write
        && ega_single_ret->sp_after == ega_single_ret->sp_before);
    expect_rejected([&] { ega_single_count.advance_ega_success_store_prefix(0x4567); });

    Session ega_known(ega_bytes, eon::MillenniumDosVideoDriverKind::ega640, 0x0e);
    assert(ega_known.state() == State::awaiting_set_mode_result && !ega_known.cache_write()
        && ega_known.boundary()->instruction_address == 0x1de);
    ega_known.observe_bios_result(Result{1,0x1de,0x10,0x000e,0,0,0,0});
    ega_known.observe_bios_result(Result{2,0x1e2,0x10,0x1234,0x5678,0x9abc,0xdef0,0x0202});
    const auto ega_mismatch = ega_known.outcome();
    assert(ega_mismatch && ega_mismatch->endpoint == Endpoint::mode_mismatch_ret_boundary
        && ega_mismatch->instruction_address == 0x1ea
        && ega_mismatch->verify_result.ax == 0x1234
        && ega_mismatch->ax_after_local_effect == 0 && !ega_mismatch->ax_is_routine_return);
    expect_rejected([&] { ega_known.advance_success_postlude_prefix(); });
    expect_rejected([&] { ega_known.advance_ega_success_stack_prefix(0, 0); });

    Session mcga_unknown(mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga, 0xff);
    assert(mcga_unknown.boundary()->instruction_address == 0x1f4);
    mcga_unknown.observe_bios_result(Result{1,0x1f4,0x10,0x0013,0,0,0,0});
    const eon::MillenniumDosVideoFunctionZeroLocalWrite mcga_cache_write{0x1f6,0xae,0x13};
    assert(mcga_unknown.cache_write() == mcga_cache_write);
    mcga_unknown.observe_bios_result(Result{2,0x1fc,0x10,0x0013,0,0,0,0});
    mcga_unknown.observe_bios_result(Result{3,0x200,0x10,0x8813,0,0,0,0});
    const auto mcga_match = mcga_unknown.outcome();
    assert(mcga_match && mcga_match->endpoint == Endpoint::mode_match_continuation
        && mcga_match->instruction_address == 0x209
        && mcga_match->verify_result.ax == 0x8813 && !mcga_match->ax_is_routine_return);
    mcga_unknown.advance_success_postlude_prefix();
    const auto mcga_postlude = mcga_unknown.postlude_prefix_outcome();
    assert(mcga_postlude
        && mcga_postlude->endpoint
            == eon::MillenniumDosVideoFunctionZeroPostludeEndpoint::mcga_int92_request
        && mcga_postlude->instruction_address == 0x021f
        && mcga_postlude->ax == 1 && mcga_postlude->bx == 0xfa00
        && mcga_postlude->cx == 0 && mcga_postlude->si == 0xffff
        && mcga_postlude->di == 0x0084 && mcga_postlude->interrupt_number == 0x92
        && !mcga_postlude->local_write);

    Session mcga_single_count(mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga, 0x13);
    mcga_single_count.observe_bios_result(Result{1,0x1fc,0x10,0x0013,0,1,0,0});
    mcga_single_count.observe_bios_result(Result{2,0x0200,0x10,0x0013,0,1,0,0});
    mcga_single_count.advance_success_postlude_prefix();
    const auto mcga_single_postlude = mcga_single_count.postlude_prefix_outcome();
    assert(mcga_single_postlude
        && mcga_single_postlude->endpoint
            == eon::MillenniumDosVideoFunctionZeroPostludeEndpoint::mcga_single_count_branch
        && mcga_single_postlude->instruction_address == 0x023d
        && mcga_single_postlude->ax == 0x0013 && mcga_single_postlude->cx == 1
        && mcga_single_postlude->si == 0 && mcga_single_postlude->di == 0x0084
        && mcga_single_postlude->interrupt_number == 0);

    Session mcga_known(mcga_bytes, eon::MillenniumDosVideoDriverKind::mcga, 0x13);
    mcga_known.observe_bios_result(Result{1,0x1fc,0x10,0xbeef,0,0,0,0});
    mcga_known.observe_bios_result(Result{2,0x200,0x10,0xabcd,0,0,0,0});
    const auto mcga_mismatch = mcga_known.outcome();
    assert(mcga_mismatch && mcga_mismatch->endpoint == Endpoint::mode_mismatch_ret_boundary
        && mcga_mismatch->instruction_address == 0x208
        && mcga_mismatch->verify_result.ax == 0xabcd
        && mcga_mismatch->ax_after_local_effect == 0 && !mcga_mismatch->ax_is_routine_return);

    expect_rejected([&] {
        Session unsupported(mcga_bytes, eon::MillenniumDosVideoDriverKind::ega640, 0xff);
    });
}
