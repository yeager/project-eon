#include "engine/millennium_dos_virtual_vga_eon_palette_block.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <string_view>

namespace eon {
namespace {

constexpr std::string_view title_sha =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr std::string_view loaded_palette_sha =
    "b6dd34314102e429fdd98390b1fda27d3ea94d16bfcefa2983e3e319a2a20eae";
constexpr std::string_view local_return_sha =
    "82a8f977cb2d26c2699e362afb25e7472edc50abc5359152327a765d54322215";
constexpr std::string_view complete_palette_path_sha =
    "06323277c5dc901ffa5fa711f7e85ba1f4b27c71552f84440c5f4ba1f285b91e";
constexpr std::string_view caller_sha =
    "a5fce4d8258dbba13b076c3291f3c4dac5b866d6a7d97c17357880618dd08024";

bool hash_span(const std::span<const std::uint8_t> bytes,
    const std::size_t offset, const std::size_t length,
    const std::string_view expected) {
    return offset <= bytes.size() && length <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, length))) == expected;
}

} // namespace

MillenniumDosVirtualVgaEonPaletteBlockResult
MillenniumDosVirtualVgaEonPaletteBlockService::execute(
    const std::span<const std::uint8_t> exact_title_bytes,
    const std::span<const std::uint8_t> loaded_palette_bytes,
    const MillenniumDosTitleLibraryReadEonCheckpoint& library_read,
    const MillenniumDosVirtualVgaEonCheckpoint& virtual_vga) const {
    MillenniumDosVirtualVgaEonPaletteBlockResult result;
    auto& out = result.checkpoint;
    const auto fail = [&](const char* message) {
        result.error = message;
        return result;
    };

    out.generation = library_read.generation;
    out.title_segment = library_read.title_segment;
    out.es = library_read.title_segment;
    const bool title_admitted = exact_title_bytes.size() == 7022
        && to_hex(sha256(exact_title_bytes)) == title_sha
        && hash_span(exact_title_bytes, 0x0ec8, 22, local_return_sha)
        && hash_span(exact_title_bytes, 0x0e6b, 116, complete_palette_path_sha)
        && hash_span(exact_title_bytes, 0x1aec, 3, caller_sha);
    const bool request_admitted = library_read.generation != 0
        && library_read.selected_mode == 1
        && library_read.driver_kind == MillenniumDosVideoDriverKind::mcga
        && library_read.title_segment != 0
        && library_read.next_boundary
        && library_read.next_boundary->instruction_address == 0x0fd8
        && library_read.next_boundary->return_address == 0x0fda
        && library_read.next_boundary->interrupt_number == 0x10
        && library_read.next_boundary->ax == 0x1012
        && library_read.next_boundary->bx == 0
        && library_read.next_boundary->cx == 0x00ff
        && library_read.next_boundary->dx == 0x014c
        && library_read.next_boundary->es == library_read.title_segment
        && library_read.next_boundary->ds == library_read.title_segment
        && library_read.eon_handle == 1
        && library_read.exact_title_library_hash_admitted
        && library_read.exact_title_palette_path_hash_admitted
        && !library_read.original_dos_observed && !library_read.original_bios_observed
        && !library_read.observer_api_advanced;
    const bool vga_admitted = virtual_vga.generation == library_read.generation
        && virtual_vga.function_zero_complete
        && virtual_vga.current_mode == 0x13
        && !virtual_vga.original_bios_observed
        && !virtual_vga.sdl_renderer_attached;
    if (!title_admitted || !request_admitted || !vga_admitted
        || loaded_palette_bytes.size() != 0x300
        || to_hex(sha256(loaded_palette_bytes)) != loaded_palette_sha) {
        return fail("Eon VGA palette block requires the exact MCGA request, loaded palette, and local return span");
    }

    std::array<bool, 0x300> source_bytes_admitted{};
    for (const auto& write : library_read.memory_writes) {
        if (write.segment == library_read.title_segment
            && write.offset >= 0x014c && write.offset < 0x044c
            && write.width == MillenniumDosTitleFileEonWriteWidth::byte) {
            const auto index = static_cast<std::size_t>(write.offset - 0x014c);
            if (source_bytes_admitted[index]
                || write.value != loaded_palette_bytes[index]) {
                return fail("Eon VGA palette bytes differ from the loaded Eon title memory");
            }
            source_bytes_admitted[index] = true;
        }
    }
    if (!std::ranges::all_of(source_bytes_admitted, [](const bool value) { return value; }))
        return fail("Eon VGA palette source is incomplete in the owned title segment");

    out.exact_request_admitted = true;
    out.exact_loaded_palette_admitted = true;
    out.exact_local_return_admitted = true;
    out.writes.reserve(255);
    for (std::size_t index = 0; index < 255; ++index) {
        const auto source = index * 3U;
        const MillenniumDosVirtualVgaEonPaletteBlockColor color{
            loaded_palette_bytes[source], loaded_palette_bytes[source + 1U],
            loaded_palette_bytes[source + 2U]};
        if (color.red > 63U || color.green > 63U || color.blue > 63U)
            return fail("Eon VGA palette block contains a non-RGB6 component");
        out.palette[index] = color;
        out.writes.push_back({static_cast<std::uint8_t>(index),
            static_cast<std::uint16_t>(0x014cU + source), color});
    }
    out.local_register_effects = {{{0x0fdb, library_read.title_segment},
        {0x0fdd, library_read.title_segment}}};
    out.eon_palette_updated = true;
    out.local_return_executed = true;
    out.original_bios_observed = false;
    out.observer_api_advanced = false;
    out.sdl_renderer_applied = false;
    result.accepted = true;
    return result;
}

} // namespace eon
