#pragma once

#include "engine/deuteros_amiga_title_disk_identity_eon.hpp"

namespace eon {

struct DeuterosAmigaTitleWorkspaceLoadEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t destination = 0, second_destination = 0;
    std::uint32_t bytes = 0, guard_bytes_written = 0, track_count = 0;
    std::uint32_t stop_before_address = 0x389a4;
    std::string first_sha256, second_sha256, combined_sha256;
    bool eon_loaded = false, original_doio_observed = false;
};

struct DeuterosAmigaTitleWorkspaceLoadEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaTitleWorkspaceLoadEonCheckpoint checkpoint;
};

// $38968 and $38980 read 24 and 11 full tracks. The source's total is
// one track larger than its AllocMem request. The Eon-only guard is
// reserved with the workspace before any bytes are written.
[[nodiscard]] inline DeuterosAmigaTitleWorkspaceLoadEonResult
advance_deuteros_amiga_title_workspace_load(
    const DeuterosAmigaTitleWorkspaceEonCheckpoint& workspace,
    const DeuterosAmigaTitleDiskIdentityEonCheckpoint& identity,
    DeuterosAmigaTrackdiskEonCompatibilityService& device, NativeRuntimeMemory& memory) {
    DeuterosAmigaTitleWorkspaceLoadEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto pointer = memory.read_linear_range(0x12fdc, 4);
    std::uint32_t pointer_value = 0;
    if (pointer) for (const auto byte : *pointer) pointer_value = (pointer_value << 8U) | byte;
    if (!workspace.eon_reserved || !workspace.generation || workspace.generation != identity.generation
        || !identity.eon_unit_zero_remounted || !device.title_data_mounted_in_unit_zero()
        || workspace.allocation_bytes != 0x2ec00 || workspace.reserved_bytes != 0x30200
        || workspace.eon_guard_bytes != 0x1600 || !pointer
        || pointer_value != workspace.allocation_address
        || static_cast<std::uint64_t>(pointer_value) + workspace.reserved_bytes > 0x1000000
        || !matches(0x38968, 0x3e, "f11fc02c477cada1993f0abd714a99777f95799cc639c8aee2532582b5d2447c")
        || !matches(0x208c0, 0x42, "6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d")
        || !matches(0x20902, 0x64, "0e1972c887f8c8f010c37f16ca77926e92a839d36f0b7fc741e43832158262a3"))
        return reject("Deuteros workspace load lacks its owned source, mount or reservation");
    // The entire reserved range must still be free of initialized bytes.
    const auto snapshot = memory.checkpoint();
    const NativeRuntimeLocation start{NativeRuntimeAddressSpace::linear, std::nullopt, pointer_value};
    const auto first = std::lower_bound(snapshot.initialized_bytes.begin(),
        snapshot.initialized_bytes.end(), start,
        [](const NativeRuntimeMemoryCell& cell, const NativeRuntimeLocation& location) {
            return cell.location < location;
        });
    if (first != snapshot.initialized_bytes.end()
        && first->location.address_space == NativeRuntimeAddressSpace::linear
        && !first->location.segment
        && first->location.offset < static_cast<std::uint64_t>(pointer_value) + workspace.reserved_bytes)
        return reject("Deuteros workspace load would overwrite another allocation");
    auto next_device = device;
    std::vector<std::uint8_t> payload;
    payload.reserve(0x30200);
    std::span<const std::uint8_t> last_track;
    for (std::uint32_t i = 0; i < 35; ++i) {
        const auto offset = i < 24 ? 0xbb000U + i * 0x1600U
            : 0x29400U + (i - 24U) * 0x1600U;
        const auto read = next_device.read_title_workspace_track({0x20934, -0x1c8, 0x20938,
            0x205e4, 0x8002, 0, offset, 0x256c0, 0x1600});
        if (!read.accepted || read.bytes.size() != 0x1600)
            return reject("Deuteros workspace track read was rejected");
        payload.insert(payload.end(), read.bytes.begin(), read.bytes.end());
        last_track = read.bytes;
    }
    constexpr std::string_view first_hash =
        "359dcca2678b74eff176baa37c38276c9a86fe0c2e6207f238770e4d7df183ab";
    constexpr std::string_view second_hash =
        "2ea2449fbbb83cb14933e9abc06a0b37f4e9ea75f9d9303899a4fe83e2a4aec4";
    constexpr std::string_view total_hash =
        "90d6384cb645e2d61a05e4a353e614985e871377ab0efcbba492b045b9824770";
    const auto bytes = std::span<const std::uint8_t>(payload);
    if (bytes.size() != 0x30200 || to_hex(sha256(bytes.first(0x21000))) != first_hash
        || to_hex(sha256(bytes.subspan(0x21000))) != second_hash
        || to_hex(sha256(bytes)) != total_hash)
        return reject("Deuteros workspace source extents do not match Disk 2");
    NativeRuntimeEffectBatch effects{"deuteros-title-workspace-load-"
        + std::to_string(workspace.generation), true, {}};
    effects.effects.reserve(bytes.size() + last_track.size() + 6);
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::size_t i = 0; i < bytes.size(); ++i)
        add(pointer_value + static_cast<std::uint32_t>(i), MemoryTransferElementWidth::byte, bytes[i]);
    // The final track remains in the source's scratch buffer.
    for (std::size_t i = 0; i < last_track.size(); ++i)
        add(0x256c0U + static_cast<std::uint32_t>(i), MemoryTransferElementWidth::byte, last_track[i]);
    add(0x12fe0, MemoryTransferElementWidth::longword, pointer_value + 0x21000U);
    add(0x20600, MemoryTransferElementWidth::word, 9);
    add(0x20602, MemoryTransferElementWidth::byte, 0);
    add(0x20608, MemoryTransferElementWidth::longword, 0);
    add(0x2060c, MemoryTransferElementWidth::longword, 0x256c0);
    add(0x20610, MemoryTransferElementWidth::longword, 0x37000);
    auto next_memory = memory;
    const auto applied = next_memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint.generation = workspace.generation;
    result.checkpoint.destination = pointer_value;
    result.checkpoint.second_destination = pointer_value + 0x21000;
    result.checkpoint.bytes = 0x30200;
    result.checkpoint.guard_bytes_written = 0x1600;
    result.checkpoint.track_count = 35;
    result.checkpoint.first_sha256 = first_hash;
    result.checkpoint.second_sha256 = second_hash;
    result.checkpoint.combined_sha256 = total_hash;
    result.checkpoint.eon_loaded = true;
    device = std::move(next_device);
    memory = std::move(next_memory);
    result.accepted = true;
    return result;
}

} // namespace eon
