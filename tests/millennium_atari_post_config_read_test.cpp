#include "engine/millennium_atari_post_config_read.hpp"
#include "data/fat12.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto image = eon::extract_verified_asset_by_sha256(argv[1],
        "0056e9fe1bae35ba61660a4b563772e4037e8a6390d1f579ec160044e80a1d69",
        "3f090651ee586cf32a3f37f41b748ba36c78799e7bf761b66ddca2352579afe7");
    if (!image) return 77;
    const eon::Fat12Disk disk{std::span<const std::uint8_t>(*image)};
    const auto* module_entry = disk.find("MILL22B.INF");
    const auto* data_entry = disk.find("MILL22E.INF");
    assert(module_entry && data_entry);
    const auto module = disk.read(*module_entry);
    auto payload = disk.read(*data_entry);
    eon::NativeRuntimeMemory memory;
    eon::NativeRuntimeEffectBatch setup{"test-source-code-and-caller", true, {}};
    const auto byte = [&](std::uint32_t address, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {eon::NativeRuntimeAddressSpace::linear, std::nullopt, address},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::big_endian, value});
    };
    for (const auto& range : std::array<std::pair<std::uint32_t, unsigned>, 3>{{
            {0x2343a, 0x3e}, {0x12004, 0x1a}, {0x12038, 0x12}}})
        for (unsigned i = 0; i < range.second; ++i)
            byte(range.first + i, module[range.first - 0x11e00 + i]);
    const auto word = [&](std::uint32_t address, std::uint32_t value, unsigned size) {
        for (unsigned i = 0; i < size; ++i)
            byte(address + i, static_cast<std::uint8_t>(value >> ((size - i - 1U) * 8U)));
    };
    word(0x12056, 2, 2);
    word(0x12430, 0x2d226, 4);
    word(0x12434, 0x2d4a6, 4);
    word(0x1cad6, 0x1c6be, 4);
    assert(memory.apply(setup).accepted);
    auto plan = eon::plan_millennium_atari_post_config_read(module, payload, memory, "test-read");
    assert(plan.header_value == 0x49ca8 && plan.final_read_bytes == 0x49ca8);
    assert(plan.return_pc == 0x1c6be && plan.return_a7 == 0x1cada);
    assert(memory.apply(plan.effects).accepted);
    assert(memory.read_linear_range(0x23008, 4)
        == std::optional(std::vector<std::uint8_t>(payload.begin(), payload.begin() + 4)));
    const auto result = memory.read_linear_range(0x2d226, payload.size() - 4);
    assert(result && std::equal(result->begin(), result->end(), payload.begin() + 4));
    assert(memory.read_linear_range(0x1cace, 8)
        == std::optional(std::vector<std::uint8_t>{0, 0x3e, 0, 2, 0, 2, 0x34, 0x76}));
    payload[100] ^= 1U;
    bool rejected = false;
    try { static_cast<void>(eon::plan_millennium_atari_post_config_read(module, payload, memory, "bad")); }
    catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);
    payload[100] ^= 1U;
    rejected = false;
    try { static_cast<void>(eon::plan_millennium_atari_post_config_read(module, payload,
        eon::NativeRuntimeMemory{}, "missing-caller")); }
    catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);
}
