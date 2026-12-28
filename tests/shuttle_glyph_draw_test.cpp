#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/deuteros_amiga_shuttle_glyph_draw_eon.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    assert(argc == 2);
    auto zip = eon::ZipArchive::open_verified(std::filesystem::path(argv[1]) /
        "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).zip",
        "7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533");
    auto image = zip.extract_asset_by_sha256("6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38");
    assert(image);
    eon::AmigaAdf disk(*image);
    auto stage = disk.bytes(0x6e000, 0x6ca00);
    eon::NativeRuntimeMemory memory;
    eon::NativeRuntimeEffectBatch batch{"fixture", true, {}};
    auto add = [&](unsigned at, unsigned value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, at},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, value});
    };
    for (auto [addr, len] : {std::pair{0x41f32U, 0x74U}, std::pair{0x41eb0U, 0x82U},
            std::pair{0x41a30U, 0x38U}, std::pair{0x41b24U, 0x2aU},
            std::pair{0x420a6U, 4U}, std::pair{0x69674U, 0x120U}})
        for (unsigned i = 0; i < len; ++i) add(addr + i, stage[addr + i - 0x13000]);
    add(0x1f168, 0); add(0x1f169, 9); add(0x1f16a, 0); add(0x1f16b, 0);
    for (unsigned i = 0; i < 0x7d00; ++i) add(0x90000 + i, 0);
    for (unsigned p = 0; p < 4; ++p)
        for (unsigned row = 0; row < 12; ++row)
            for (unsigned col = 0; col < 4; ++col)
                add(0x256c0 + p * 0x1f40 + row * 40 + col, 0);
    assert(memory.apply(batch).accepted);
    assert(!eon::draw_deuteros_shuttle_glyph_eon(memory, 3, 206, 160, "bad"));
    assert(!eon::draw_deuteros_shuttle_glyph_eon(memory, 0, 289, 160, "bad"));
    assert(eon::draw_deuteros_shuttle_glyph_eon(memory, 0, 206, 160, "glyph"));
    assert(!eon::draw_deuteros_shuttle_glyph_eon(memory, 0, 206, 160, "glyph"));
    // Hash the same four-plane 4-byte × 12-row region as the CPU verifier.
    std::vector<std::uint8_t> region;
    for (unsigned p = 0; p < 4; ++p)
        for (unsigned row = 0; row < 12; ++row) {
            auto bytes = memory.read_linear_range(0x90000 + 160 * 40 + 24 + p * 0x1f40 + row * 40, 4);
            assert(bytes);
            region.insert(region.end(), bytes->begin(), bytes->end());
        }
    assert(eon::to_hex(eon::sha256(region)) ==
        "bdf2df83381b501638dd6a386e147d5fef8ac4005a22e98eab6907ecba310191");
    // Missing source must leave the entire transaction unchanged.
    const auto checksum = memory.checksum();
    assert(!eon::draw_deuteros_shuttle_glyph_eon(memory, 0, 206, 160, "glyph"));
    assert(memory.checksum() == checksum);
}
