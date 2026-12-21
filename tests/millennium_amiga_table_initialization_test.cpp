#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_table_initialization.hpp"
#include "engine/millennium_amiga_display_initialization.hpp"
#include "engine/millennium_amiga_display_owned_return.hpp"

#include <filesystem>
#include <stdexcept>

int main(int argc, char** argv) {
    if (argc != 2) throw std::runtime_error("Expected media directory");
    const auto archive = eon::ZipArchive::open_verified(
        std::filesystem::path(argv[1]) / "Millennium 2.2 (1989)(Software Studios)[cr Defjam - CCS - Spreadpoint].zip",
        "ec0424445d494809d2661492e289af71b056a429dde13b053a472ccc8347d4dd");
    const auto image = archive.extract_asset_by_sha256(
        "8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c");
    if (!image) throw std::runtime_error("Missing verified media");
    const eon::AmigaAdf disk(*image);
    const auto stage = disk.bytes(0x6e000, 0x24200);
    const auto result = eon::millennium_amiga_table_initialization(stage, 0x49f12, 0x49408, 0);
    const auto repeated = eon::millennium_amiga_table_initialization(stage, 0x49f12, 0x49408, 255);
    if (!result || !result->initialized || !result->write_flag || result->source_end != 0x64dd2
        || result->return_instruction != 0x49f50 || result->rows[0].destination != 0x49b36
        || result->rows[4].destination != 0x49b66 || !repeated || repeated->write_flag
        || repeated->return_instruction != 0x49f50
        || eon::millennium_amiga_table_initialization(stage, 0x49f12, 0, 0))
        throw std::runtime_error("Table initialization mismatch");
    const auto display = eon::millennium_amiga_display_initialization(stage, 0x49458, 0x49408, 0, 0);
    if (!display || display->next_instruction != 0x494da || display->pointer_word != 0x774
        || display->width != 0x20 || display->bitplane_pointers[0] != 0x49b8c
        || eon::millennium_amiga_display_initialization(stage, 0x49458, 0, 0, 0))
        throw std::runtime_error("Display initialization mismatch");
    // Controlled owned-frame fixture, not an observed original stack.
    std::array<std::uint8_t, 56> frame{};
    const auto put = [&](unsigned at, std::uint32_t value) {
        for (unsigned i = 0; i < 4; ++i) frame[at+i] = value >> (24U-i*8U);
    };
    put(0, 0x49410);
    for (unsigned i = 0; i < 12; ++i) put(4+i*4, i+100);
    put(52, 0x4255e);
    const auto returned = eon::millennium_amiga_display_owned_return(stage, 0x494da, 0x49408, 0x80000, frame);
    if (!returned || returned->next_instruction != 0x4255e || returned->next_target != 0x41f0e
        || returned->next_sp != 0x80038 || returned->registers[11] != 111)
        throw std::runtime_error("Display stack return mismatch");
    put(52, 0);
    if (eon::millennium_amiga_display_owned_return(stage, 0x494da, 0x49408, 0x80000, frame))
        throw std::runtime_error("Detached display stack accepted");
}
