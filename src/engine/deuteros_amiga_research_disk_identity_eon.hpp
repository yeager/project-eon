#pragma once

#include "data/amiga_adf.hpp"
#include "data/sha256.hpp"
#include "engine/deuteros_amiga_research_special_resume_eon.hpp"

namespace eon {

// The caller selects the mounted unit-0 image. The borrowed bytes must remain
// immutable and alive for the lifetime of this admitted media view.
class DeuterosResearchMountedDiskEon {
public:
    [[nodiscard]] static std::optional<DeuterosResearchMountedDiskEon> admit(std::span<const std::uint8_t> bytes) {
        if (bytes.size() != AmigaAdf::standard_size) return std::nullopt;
        const auto hash = to_hex(sha256(bytes));
        if (hash == "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38")
            return DeuterosResearchMountedDiskEon(bytes, false);
        if (hash == "99909db1e190be02e049084743af44f00e331be6bf2d97b4831ada5fe4c30b4a")
            return DeuterosResearchMountedDiskEon(bytes, true);
        return std::nullopt;
    }
    [[nodiscard]] bool data_disk() const noexcept { return data_disk_; }
    [[nodiscard]] std::span<const std::uint8_t> first_track() const { return bytes_.first(0x1600); }
    [[nodiscard]] std::optional<std::span<const std::uint8_t>> range(
        std::size_t offset, std::size_t size) const noexcept {
        if (offset > bytes_.size() || size > bytes_.size() - offset) return std::nullopt;
        return bytes_.subspan(offset, size);
    }
private:
    DeuterosResearchMountedDiskEon(std::span<const std::uint8_t> bytes, bool data)
        : bytes_(bytes), data_disk_(data) {}
    std::span<const std::uint8_t> bytes_;
    bool data_disk_;
};

struct DeuterosResearchDiskIdentityEon {
    bool accepted = false, matched = false, eon_read_completed = false;
    bool original_doio_observed = false, original_input_observed = false;
    std::string error;
    std::uint32_t signature = 0, stop_before_address = 0;
};

// $37d6e calls $3880a. Each visit reads the explicitly mounted unit-0
// track. A mismatch stops before the original prompt, without mounting
// another disk or manufacturing an input event.
[[nodiscard]] inline DeuterosResearchDiskIdentityEon
advance_deuteros_research_disk_identity(
    const DeuterosResearchSpecialResumeEon& previous, std::uint64_t generation,
    const DeuterosResearchMountedDiskEon& mounted, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchDiskIdentityEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!previous.accepted || previous.original_execution_observed || previous.stop_before_address != 0x37e18
        || (previous.project != 13 && previous.project != 25) || !generation
        || read(memory, 0x206a0, 4) != 0x205e4 || read(memory, 0x206a4, 4) != 0x256c0
        || !matches(memory, 0x37e18, 4, "787e212bae1a8ab60449c9628402a89cb4516d419502e9028a37b7eff788df20")
        || !matches(memory, 0x37d6e, 0x40, "b6ee17d9f4fdab58daa4a259d8ad33d8a5f2d81df307d15e174d35b7073320aa")
        || !matches(memory, 0x3880a, 0x30, "a7eeedc94422f981a0d10ce6dba93c0e3bbb0b2cf46da1bb53373714c4d8255f")
        || !matches(memory, 0x209a2, 0x30, "cd0fc5130ffd061e7ef935147773a7e6d0f83d8a2b59c7732893f407bde643b0")
        || !matches(memory, 0x208a4, 0x1c, "4567a7d0e0aa7885550613818ce3035b4d9260334d686a25f8982f00610af83c")
        || !matches(memory, 0x208c0, 0x42, "6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d")
        || !matches(memory, 0x20902, 0x64, "0e1972c887f8c8f010c37f16ca77926e92a839d36f0b7fc741e43832158262a3")
        || !matches(memory, 0x207f0, 0x22, "f67b8ebc511a6b2916688759c5baccb008288a27c4d45d04b59c0789f7f4e687"))
        return reject("Deuteros Research disk identity lacks its owned caller, request or code");
    const auto track = mounted.first_track();
    const auto signature = (std::uint32_t{track[0x3fc]} << 24U) | (std::uint32_t{track[0x3fd]} << 16U)
        | (std::uint32_t{track[0x3fe]} << 8U) | track[0x3ff];
    if (signature != (mounted.data_disk() ? 0x8b632804U : 0x4452f018U))
        return reject("Deuteros Research disk signature differs from the admitted image");
    NativeRuntimeEffectBatch effects{"deuteros-research-disk-identity-" + std::to_string(generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t at, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t i = 0; i < track.size(); ++i) add(0x256c0U + i, Width::byte, track[i]);
    add(0x20600, Width::word, 9); add(0x20602, Width::byte, 0); add(0x20603, Width::byte, 0);
    add(0x20608, Width::longword, 0); add(0x2060c, Width::longword, 0x256c0);
    add(0x20610, Width::longword, 0); add(0x206a8, Width::longword, signature);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.signature = signature; result.matched = signature == 0x8b632804U;
    result.stop_before_address = result.matched ? 0x37d74 : 0x3881a;
    result.eon_read_completed = result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
