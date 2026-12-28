#pragma once

#include "engine/deuteros_amiga_earth_zoom_eon.hpp"
#include "engine/deuteros_amiga_mode_six_view_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthZoomReturnEon {
    bool accepted = false, eon_rendered = false, original_execution_observed = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
};

// $32444's Earth branch calls $325b8 and $31aec after the map transfer.
// $319e8 restores the saved mode-6 rectangle and redraws the selected
// Earth shuttle and cursor. Stop before the text service at $31b46.
[[nodiscard]] inline DeuterosAmigaEarthZoomReturnEon
project_deuteros_amiga_earth_zoom_return_prefix(const DeuterosAmigaEarthZoomPixelsEon& pixels,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosAmigaEarthZoomReturnEon out;
    const auto fail = [&out](std::string error) { out.error = std::move(error); return out; };
    if (!pixels.accepted || !pixels.eon_rendered || pixels.original_execution_observed
        || pixels.stop_before_address != 0x2f926 || !pixels.generation
        || pixels.generation != graphics.generation || !pixels.host_event_count
        || graphics.display_byte_count != 0x7d00
        || graphics.display_base > 0x1000000U - 0x7d00U
        || (graphics.display_base < 0x2d3c0U && graphics.display_base + 0x7d00U > 0x256c0U)
        || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x19d28, 4) != 0x19e04 || read(memory, 0x19e04, 2) != 1
        || read(memory, 0x19e06, 1) != 1 || read(memory, 0x19e08, 1) != 0
        || read(memory, 0x31870, 1) != 0
        || read(memory, 0x22d34, 2) != 6 || read(memory, 0x1c33a, 1) != 1
        || read(memory, 0x3f752, 1) != 0 || !read(memory, 0x3f7be, 2)
        || !matches(memory, 0x2f926, 0x1c, "2520bd58542ff5903efc4fd347aa506227096cb18d39f17e9be0b29555fb3fcc")
        || !matches(memory, 0x2d3c0, 0x1e, "3cdf846af6f4dfe00808e1d180d60a87bf2f963694488dbb52201e0a3f0508fd")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3f894, 14, "46ef0fcc32bbae1ca48636354b983bed3052f5c12f7f2179998f6f6382b7cf03")
        || !matches(memory, 0x32444, 0x22, "8a96900d14110ccdcbea29194333035979f2a0e46a89faadd68fe3fbd190ad26")
        || !matches(memory, 0x325b8, 0x106, "0c4cabc4c0e98e124c44121e23d25183a3a14ef9a90a21d4950a604525137f22")
        || !matches(memory, 0x31aec, 0x2dc, "47fd92187aa6c4bcbd27256a03f39904fb770b566bd2c1c0ca82162db8a8d3fc")
        || !matches(memory, 0x319e8, 0x36, "eb678ae4f882f19540eaef1ff902e3c1fc2f4910ee7baa66db03082a6f80223f")
        || !matches(memory, 0x31a20, 0xcc, "60bc251e0cf6dde186653fbd8552d139d7af4deae5ef47e0226845a500678bea")
        || !matches(memory, 0x31894, 0x4e, "c75968dde29fd235331d77f5dce10495147eebd007923dbe7ed41bfd674aeb47")
        || !matches(memory, 0x41ad2, 0xe2, "997921993d9540d1fe783816fd03d4e8fee96335b5edff06714bb32551aa30c5")
        || !matches(memory, 0x41eb0, 0x82, "96e344839df3e0fc7b2106541b7fea45de269e0c14e5d592a4ad3debbfe7448f")
        || !matches(memory, 0x411be, 0xd0, "b0ecf3726b51298d0e2806f61554fd1de4d86fcf06049e1b4f16fce033d84a5a")
        || !matches(memory, 0x41170, 0x46, "e80ab60d5c0f7022c6f63b16a13b7bd6cf034e9401544d0ceb4038ca0c7c3056")
        || !matches(memory, 0x41124, 6, "b951014113f7892e729e8fc6e610f56bbb04ccafc85003c108fdc01d6d83dd88")
        || !matches(memory, 0x41166, 1, "4bf5122f344554c53bde2ebb8cd2b7e3d1600ad631c385a5d7cce23c7785459a")
        || !matches(memory, 0x416a6, 14, "89f40a2d11d8e6df055542269813e662d23c4df5afbeb2b1450587ada1e010a9")
        || !matches(memory, 0x625fe, 972, "508387331cc5de4f3c6ad0e8cb394246e89b94e41e63d1ce018ca18af73608d1")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41644, 14, "1f3d7a03c6cf921c06e97d8375fc3cf16098953e177c9481838d7f530154d889"))
        return fail("Earth zoom return lacks its owned Earth state or source");
    const auto heading = deuteros_amiga_mode_six_decode(memory, 0x6f412, 290,
        "944d0f66e57e51025384b8097ffacf9cb29c1118a1011be424ea46e1cf778a96", 24, 12);
    const auto shuttle = deuteros_amiga_mode_six_decode(memory, 0x74e32, 451,
        "a5ce52fe279b00396aa7ab3534303a3fbeeb175c5a0a7afe2ac61e1220c37a61", 20, 16);
    const auto saved = memory.read_linear_range(0x2ccc0, 0x700);
    const auto icon = memory.read_linear_range(0x625fe, 972);
    const auto before = memory.read_linear_range(graphics.display_base, 0x7d00);
    if (!heading || !shuttle || to_hex(sha256(*heading)) !=
            "9cd19c700ef4a95e66f7d5d884b2cb78d98a20586d7e8853acd14a8bf17afdcd"
        || !saved || !icon || !before)
        return fail("Earth zoom return snapshot or heading is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-earth-zoom-return-"
        + std::to_string(pixels.generation) + "-" + std::to_string(pixels.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // $2f926 restores display stride. $3fbf8 queues palette descriptor 11
    // for slots 2 and 3 when the palette service is enabled.
    const auto queued = memory.read_linear_range(0x3f894, 14);
    const auto pending = read(memory, 0x3f7be, 2);
    if (!queued || !pending) return fail("Earth zoom palette queue is unowned");
    add(0x1f98e, W::word, 0); add(0x1f994, W::longword, 40);
    add(0x1f998, W::longword, 0x1f40); add(0x3f7be, W::word, *pending | 12U);
    for (unsigned i = 0; i < 14; ++i) {
        add(0x3f7deU + i, W::byte, (*queued)[i]);
        add(0x3f7ecU + i, W::byte, (*queued)[i]);
    }
    // $32452/$41170 selects palette 12 before the map. The last
    // $41bb4 in the verified map transfer leaves A4 at $43dbe.
    const auto palette = memory.read_linear_range(0x41124, 6);
    const auto palette_mode = read(memory, 0x41166, 1);
    if (!palette || !palette_mode) return fail("Earth zoom palette is unowned");
    add(0x202b8, W::byte, *palette_mode);
    add(0x1ed2e, W::longword, (std::uint32_t{(*palette)[0]} << 24U)
        | (std::uint32_t{(*palette)[1]} << 16U) | (std::uint32_t{(*palette)[2]} << 8U) | (*palette)[3]);
    add(0x1ed32, W::word, (std::uint32_t{(*palette)[4]} << 8U) | (*palette)[5]);
    add(0x365d0, W::byte, 0); add(0x3187a, W::byte, 0); add(0x31876, W::byte, 0);
    add(0x222b6, W::longword, 0x21850); add(0x19d30, W::longword, 0x1a376);
    add(0x3186c, W::word, 0x83); add(0x3187c, W::longword, 0x43dbe);
    add(0x2d9d8, W::longword, 0x000c0010); add(0x2d9dc, W::longword, 0x001c000f);
    // $2da52 copies the packed 28 x 16 x 4 saved rectangle to display.
    auto display = *before;
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned y = 0; y < 16; ++y)
        for (unsigned x = 0; x < 28; ++x)
            display[plane * 0x1f40U + (16U + y) * 40U + 12U + x] = (*saved)[(plane * 16U + y) * 28U + x];
    // $41ad2 copies the selected shuttle icon from the raw sprite sheet.
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned y = 0; y < 16; ++y)
        for (unsigned x = 0; x < 3; ++x)
            display[plane * 0x1f40U + (16U + y) * 40U + 10U + x] = (*icon)[y * 64U + x * 4U + plane];
    // $41bb4 writes $b9 to the work area, then $41eb0 overlays its
    // nonzero four-plane pixels onto the display.
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned y = 0; y < 16; ++y)
        for (unsigned x = 0; x < 10; ++x)
            add(0x256c0U + plane * 0x1f40U + y * 40U + x, W::byte,
                (*shuttle)[(plane * 16U + y) * 10U + x]);
    for (unsigned y = 0; y < 16; ++y) for (unsigned x = 0; x < 10; ++x) {
        std::uint8_t mask = 0;
        for (unsigned plane = 0; plane < 4; ++plane) mask |= (*shuttle)[(plane * 16U + y) * 10U + x];
        for (unsigned plane = 0; plane < 4; ++plane) {
            auto& dst = display[plane * 0x1f40U + (16U + y) * 40U + 14U + x];
            const auto src = (*shuttle)[(plane * 16U + y) * 10U + x];
            dst = static_cast<std::uint8_t>((dst | mask) & (src | static_cast<std::uint8_t>(~mask)));
        }
    }
    // $31894 changes color 7 to 15 in the 3-byte by 16-row cursor.
    add(0x31878, W::byte, 0); add(0x416a6, W::word, 0xb9);
    add(0x411b6, W::word, 14); add(0x411b8, W::word, 16);
    add(0x411ba, W::word, 16); add(0x411bc, W::word, 3);
    for (unsigned y = 0; y < 16; ++y) for (unsigned x = 0; x < 3; ++x) {
        std::uint8_t mask = display[(16U + y) * 40U + 14U + x];
        for (unsigned plane = 1; plane < 4; ++plane) {
            const auto value = display[plane * 0x1f40U + (16U + y) * 40U + 14U + x];
            mask &= plane == 3 ? static_cast<std::uint8_t>(~value) : value;
        }
        display[3U * 0x1f40U + (16U + y) * 40U + 14U + x] |= mask;
    }
    // $41bb4, descriptor $43, uses the verified heading stream.
    for (unsigned plane = 0; plane < 4; ++plane) for (unsigned y = 0; y < 12; ++y)
        for (unsigned x = 0; x < 12; ++x)
            display[plane * 0x1f40U + (170U + y) * 40U + 20U + x] = (*heading)[(plane * 12U + y) * 12U + x];
    for (std::size_t i = 0; i < display.size(); ++i)
        if (display[i] != (*before)[i]) add(graphics.display_base + static_cast<std::uint32_t>(i), W::byte, display[i]);
    add(0x410c8, W::word, 24); add(0x410ca, W::word, 0x800c);
    add(0x410cc, W::word, 6); add(0x410ce, W::word, 12);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return fail(applied.error);
    out.generation = pixels.generation; out.host_event_count = pixels.host_event_count;
    out.stop_before_address = 0x31b46; out.eon_rendered = out.accepted = true;
    return out;
}

} // namespace eon
