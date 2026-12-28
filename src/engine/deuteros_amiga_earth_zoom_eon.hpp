#pragma once

#include "engine/deuteros_amiga_earth_zoom_pixels_eon.hpp"
#include "engine/deuteros_amiga_new_shuttle_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthZoomPixelsEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    // The pixel projection does not establish the descriptor and palette
    // services or the caller's subsequent $325b8 return.
    std::uint32_t stop_before_address = 0x2f926;
};

// Project only the source-bound scratch and display transfers of $2f88e.
// The caller remains responsible for the other library and return effects.
[[nodiscard]] inline DeuterosAmigaEarthZoomPixelsEon
project_deuteros_amiga_earth_zoom_pixels(const DeuterosAmigaNewShuttleEon& action,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthZoomPixelsEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    const auto matches = [&memory](std::uint32_t at, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(at, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!action.accepted || action.original_execution_observed || !action.generation
        || action.generation != graphics.generation || !action.host_event_count
        || action.stop_before_address != 0x32444 || graphics.display_byte_count != 0x7d00
        || graphics.display_base > 0x1000000U - 0x7d00U
        || (graphics.display_base < 0x2d3c0U && graphics.display_base + 0x7d00U > 0x256c0U)
        || !matches(0x32444, 0x22, "8a96900d14110ccdcbea29194333035979f2a0e46a89faadd68fe3fbd190ad26")
        || !matches(0x2f88e, 0xb4, "4ae51d920ca1326da7becbbf8e290f713d6f17f3f9594cdcd7539b7aa1606015")
        || !matches(0x2f6aa, 0x46, "743210e694e758932f36944a7e4ccb2a52f6885b2aa1e3d2facf862b30c70068")
        || !matches(0x2f6f0, 0x3e, "8df0c26aaaebae5f04a67af4cb099f5b1569582893129e6fcbc06cd535531e80")
        || !matches(0x2f72e, 0x6e, "d5762b5dabeaa7a580130b7916f077f7a44d3fde5f0f5a373f0ee508a1b8369d")
        || !matches(0x2e1ae, 0x6a, "1fc371bcc5e13fc37556c7f2e5e45ab2337ee2d15ac12981ccee748eed87dc3c")
        || !matches(0x2f79c, 0x4c, "912a7e9ebad3d67ae7632e952b6b11889d6b4fcd224b5eeb0896c6f8f0e417d1")
        || !matches(0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(0x41c72, 0x1d0, "2da98198508e0b825a55dc08377507d59100485f90849a6042b69b04d430952b")
        || !matches(0x41d44, 0xfe, "2735ba17fe828ae742140ae0e56eb04f6888887780b181d23745e38a6ad39351")
        || !matches(0x41698, 14, "5a4cccb656bc23bc40f19374a5b540b92ac4040731091671290ebd1aa598f2d1")
        || !matches(0x4128e, 14, "41ce1f1460bc0a17fef8abc87ac49f6b18dbd8fb17391b5649b9dfe5f68b5099")
        || !matches(0x41326, 14, "7b1a1be3572945aba3a7dbcbcd897528f8621ba5428a39b8a11984dd6d3ea72d")
        || !matches(0x412c4, 14, "59cdb242336d29f87784947d7206f52e9636c1e3b8d35134884fa2b9f8b947f4")
        || !matches(0x42412, 6, "72183667e31be53bacb6115493f0a7a0af6b17820561d9e18604f79e56800958")
        || !matches(0x41fc8, 6, "2041dc5100d465bc5c52a1b9a813de71116d011d5eb0122832d06c194389e79d")
        || !matches(0x41fb0, 6, "bdcb226f57915bdb4ac7fa7ac52cc176fe982fb4971a46d511460c717ce4f09c")
        || !matches(0x75582, 6303, "0e996dcf5a3f8f2aa3e1de00b51eb9f832d7fa8c9995f2ae4bd66d4bc339e071")
        || !matches(0x44f10, 2272, "5f6b3702ac56c7992142db83dec8366aacaa704c615b7e254af843f9e94dfc50")
        || !matches(0x43940, 1152, "4dddf0c6780f091edd65387aa3818ac8c5ccc54a537124d0c65d68198f450ff1"))
        return fail("Earth zoom pixels lack their owned action, source or display");
    const auto scratch_before = memory.read_linear_range(0x256c0, 0x7d00);
    const auto display_before = memory.read_linear_range(graphics.display_base, 0x7d00);
    const auto first = memory.read_linear_range(0x75582, 6303);
    const auto second = memory.read_linear_range(0x44f10, 2272);
    const auto third = memory.read_linear_range(0x43940, 1152);
    if (!scratch_before || !display_before || !first || !second || !third)
        return fail("Earth zoom pixel buffers are unowned");
    auto scratch = *scratch_before;
    auto display = *display_before;
    const std::array<std::span<const std::uint8_t>, 3> sprites{*first, *second, *third};
    if (!deuteros_amiga_earth_zoom_detail::reconstruct(scratch, display, sprites))
        return fail("Earth zoom sprite geometry differs");
    NativeRuntimeEffectBatch effects{"deuteros-earth-zoom-pixels-" + std::to_string(action.generation)
        + "-" + std::to_string(action.host_event_count), true, {}};
    const auto publish = [&effects](std::uint32_t base, const auto& before, const auto& after) {
        for (std::size_t i = 0; i < after.size(); ++i) if (before[i] != after[i])
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, base + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, after[i]});
    };
    publish(0x256c0, *scratch_before, scratch);
    publish(graphics.display_base, *display_before, display);
    if (!effects.effects.empty()) {
        const auto applied = memory.apply(effects);
        if (!applied.accepted) return fail(applied.error);
    }
    out.generation = action.generation; out.host_event_count = action.host_event_count;
    out.eon_rendered = out.accepted = true;
    return out;
}

} // namespace eon
