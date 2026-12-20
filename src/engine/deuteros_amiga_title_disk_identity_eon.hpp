#pragma once

#include "engine/deuteros_amiga_title_workspace_eon.hpp"

namespace eon {

struct DeuterosAmigaTitleDiskIdentityEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t request_address = 0x205e4;
    std::uint32_t scratch_address = 0x256c0;
    std::uint32_t initial_signature = 0, mounted_signature = 0;
    std::uint32_t stop_before_address = 0x38818;
    bool mismatch_detected = false;
    bool eon_unit_zero_remounted = false;
    bool unit_one_preserved = false;
    bool original_prompt_observed = false;
    bool original_key_observed = false;
};

struct DeuterosAmigaTitleDiskIdentityEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaTitleDiskIdentityEonCheckpoint checkpoint;
};

// The original retries $3880a after prompting for a disk. Eon's explicit
// virtual-media policy mounts the independently admitted Disk 2 on unit 0
// when the checked signature mismatches. It creates no key observation.
[[nodiscard]] inline DeuterosAmigaTitleDiskIdentityEonResult
advance_deuteros_amiga_title_disk_identity(
    const DeuterosAmigaTitleWorkspaceEonCheckpoint& workspace,
    DeuterosAmigaTrackdiskEonCompatibilityService& device, NativeRuntimeMemory& memory) {
    DeuterosAmigaTitleDiskIdentityEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto pointer = [&memory](std::uint32_t address) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, 4);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!workspace.eon_reserved || !workspace.generation
        || workspace.stop_before_address != 0x38964
        || device.title_data_mounted_in_unit_zero()
        || pointer(0x206a0) != std::optional<std::uint32_t>{0x205e4}
        || pointer(0x206a4) != std::optional<std::uint32_t>{0x256c0}
        || !matches(0x38964, 4, "2cd37ae3bca2f17277142dae65603c96073fb9b1aa8f7a659d976a4e98540722")
        || !matches(0x3880a, 0x30, "a7eeedc94422f981a0d10ce6dba93c0e3bbb0b2cf46da1bb53373714c4d8255f")
        || !matches(0x209a2, 0x30, "cd0fc5130ffd061e7ef935147773a7e6d0f83d8a2b59c7732893f407bde643b0")
        || !matches(0x208a4, 0x1c, "4567a7d0e0aa7885550613818ce3035b4d9260334d686a25f8982f00610af83c")
        || !matches(0x208c0, 0x42, "6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d")
        || !matches(0x20902, 0x64, "0e1972c887f8c8f010c37f16ca77926e92a839d36f0b7fc741e43832158262a3")
        || !matches(0x207f0, 0x22, "f67b8ebc511a6b2916688759c5baccb008288a27c4d45d04b59c0789f7f4e687"))
        return reject("Deuteros disk identity lacks the owned caller, request or scratch pointer");

    auto next_device = device;
    auto next_memory = memory;
    constexpr std::array<std::string_view, 2> hashes{
        "9e5a1d4adeef66026f1d299607122502266c463ad2806a7c23c394f2630c64c9",
        "63a0bd22e277824cfc767a73d7f99e9bec5fccf4da12fa2379f2bc83268568c1"};
    std::array<std::uint32_t, 2> signatures{};
    for (std::size_t attempt = 0; attempt < 2; ++attempt) {
        if (attempt == 1 && !next_device.mount_title_data_in_unit_zero_by_signature())
            return reject("Deuteros unit-0 virtual disk mount was rejected");
        const auto read = next_device.read_title_signature_track(0x205e4);
        if (!read.accepted || read.bytes.size() != 0x1600 || to_hex(sha256(read.bytes)) != hashes[attempt])
            return reject("Deuteros signature track differs from admitted media");
        for (std::size_t i = 0x3fc; i < 0x400; ++i)
            signatures[attempt] = (signatures[attempt] << 8U) | read.bytes[i];
        NativeRuntimeEffectBatch effects{"deuteros-title-signature-"
            + std::to_string(workspace.generation) + "-" + std::to_string(attempt), true, {}};
        const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                    std::uint32_t value) {
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
                NativeRuntimeByteOrder::big_endian, value});
        };
        for (std::uint32_t i = 0; i < read.bytes.size(); ++i)
            add(0x256c0 + i, MemoryTransferElementWidth::byte, read.bytes[i]);
        // $209ca stores the signature. The final $207f0 cleanup leaves
        // command 9 and zero length in the same unit-0 request.
        add(0x206a8, MemoryTransferElementWidth::longword, signatures[attempt]);
        add(0x20600, MemoryTransferElementWidth::word, 9);
        add(0x20602, MemoryTransferElementWidth::byte, 0);
        add(0x20608, MemoryTransferElementWidth::longword, 0);
        add(0x2060c, MemoryTransferElementWidth::longword, 0x256c0);
        add(0x20610, MemoryTransferElementWidth::longword, 0);
        const auto applied = next_memory.apply(effects);
        if (!applied.accepted) return reject("Deuteros signature staging was rejected");
    }
    if (signatures[0] != 0x4452f018 || signatures[1] != 0x8b632804)
        return reject("Deuteros signature branch differs from the recovered disks");
    result.checkpoint.generation = workspace.generation;
    result.checkpoint.initial_signature = signatures[0];
    result.checkpoint.mounted_signature = signatures[1];
    result.checkpoint.mismatch_detected = true;
    result.checkpoint.eon_unit_zero_remounted = true;
    result.checkpoint.unit_one_preserved = true;
    device = std::move(next_device);
    memory = std::move(next_memory);
    result.accepted = true;
    return result;
}

} // namespace eon
