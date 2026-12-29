#pragma once

#include "engine/deuteros_amiga_shuttle_planet_text_eon.hpp"

namespace eon {

// $30694 restores the stream pointer saved by $30664. The $c9 stream
// contains a position command, a colour command, text and a second position.
struct DeuterosShuttleFuelEon {
    std::uint32_t stop_before = 0, position = 0, source_offset = 0, source_size = 0;
    std::string_view text_key;
    std::uint32_t crew_position = 0, crew_value_position = 0;
    std::string_view crew_key;
    std::uint32_t crew_source_offset = 0, crew_source_size = 0;
    std::uint32_t status_position = 0, status_source_offset = 0, status_source_size = 0;
    std::string_view status_key;
    std::uint32_t status_label_position = 0, status_label_source_offset = 0, status_label_source_size = 0;
    std::string_view status_label_key;
    std::uint32_t cargo_position = 0, cargo_source_offset = 0, cargo_source_size = 0;
    std::uint32_t free_position = 0, free_source_offset = 0, free_source_size = 0;
    std::string_view cargo_key, free_key;
    std::uint32_t eta_position = 0, eta_source_offset = 0;
    std::string_view eta_key;
    std::uint32_t duration_position = 0;
    std::array<char, 11> duration_glyphs{};
};

[[nodiscard]] inline bool deuteros_shuttle_fuel_admitted_language(std::uint32_t language) {
    return language == 0x0c33 || language == 0x0d0c || language == 0x0d22;
}

[[nodiscard]] inline std::optional<DeuterosShuttleFuelEon>
advance_deuteros_shuttle_fuel_eon(NativeRuntimeMemory& memory, std::uint32_t record,
    const DeuterosShuttlePlanetTextEon& name, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto language = read(memory, 0x1c5da, 2);
    const bool en = language == 0xc33, fr = language == 0xd0c, de = language == 0xd22;
    const auto display = read(memory, 0x1f168, 4);
    const auto stream = en ? 0x1d37cU : fr ? 0x1d468U : 0x1d4b9U;
    if (identity.empty() || !(en || fr || de) || name.stop_before != 0x30694
        || record < 0x1a376 || record >= 0x1a376 + 16 * 0x18 || (record - 0x1a376) % 0x18
        || read(memory, 0x19d30, 4) != record || read(memory, record + 2, 2) != 1
        || read(memory, record + 0xc, 1) != 0 || !display || *display < 0x70000U
        || *display > 0x1000000U - 0x7d00U || read(memory, 0x1f974, 4) != name.position + name.glyph_count
        || read(memory, 0x305ba, 2) != read(memory, 0x1c2c6, 2)
        || read(memory, 0x305ba, 2) != 50 || read(memory, 0x1f98c, 1) != 1
        || read(memory, 0x1f98e, 1) != 1 || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f964 || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1c614, 2) != (en ? 0xee8U : fr ? 0xfd4U : 0x1025U))
        return std::nullopt;
    for (const auto& [at, count, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x30694, 0x24, "1314aadacaf2adc0d18219b6eba27e89b0f5304361887e60b36dc0d26729a6fd"},
        {0x1f9f6, 0xa, "09f064934c7b1f243d1889420eddf16bc8fde118f901333d0febf6ab57f3c948"},
        {0x1fa06, 0x6a, "022836e4c5c407f80c56a1dbd4b61a4dbdeca327385a533a2e58c0e1fbf351ba"},
        {0x1fabc, 0x30, "6b52c1d39e6644a7e014860b7afe7484f72f5eebfd47ef04766a6c53224edb61"},
        {0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"},
        {0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5"},
        {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"},
        {0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"}})
        if (!matches(memory, at, count, hash)) return std::nullopt;
    const auto bytes = memory.read_linear_range(stream, de ? 22U : 19U + unsigned(fr));
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto foreground = memory.read_linear_range(0x1f94c, 8);
    if (!bytes || !font || !foreground
        || to_hex(sha256(*bytes)) != (en ? "78dada5247b65c38d3eff131055b148f31f67844119e3695fc6f8317bd7f9a84"
            : fr ? "6f19b85ec3855ec3cb6c2a423cf06726756728bf456e3ecb8efee6f653cd608d"
            : "d1f7116c9ec95d14880b733f63423a94ee1e95cbeff5cca5c2848408a097e369"))
        return std::nullopt;
    // Both $16 commands use row*160 + column for the non-scrolling display.
    const auto first = *display + 9U * 160U + 2U;
    const auto last = *display + 9U * 160U + (de ? 11U : fr ? 8U : 7U);
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    for (unsigned x = 0; x < (de ? 13U : fr ? 11U : 10U); ++x) for (unsigned y = 0; y < 8; ++y)
        for (unsigned p = 0; p < 4; ++p) {
            const auto at = first + x + y * 40U + p * 0x1f40U;
            const auto old = read(memory, at, 1);
            if (!old) return std::nullopt;
            const auto ch = (*bytes)[5U + x];
            const auto bits = (*font)[(ch - 0x20U) * 8U + y];
            add(at, W::byte, (*old & static_cast<std::uint8_t>(~bits)) | ((*foreground)[p * 2U + 1U] & bits));
        }
    add(0x1f96c, W::longword, 0x1f94c);
    add(0x1f974, W::longword, last);
    const auto field = read(memory, record + 6, 1);
    if (!field) return std::nullopt;
    const auto stop = *field >= 50U ? 0x306b8U : 0x306acU;
    // The below-limit path saves D0 and selects colour $e before $306b8.
    // Leave that subroutine to the next continuation.
    if (!memory.apply(batch).accepted) return std::nullopt;
    return DeuterosShuttleFuelEon{stop, first, en ? 0x78381U : fr ? 0x143ebU : 0x16cbcU, de ? 9U : 5U,
        en ? "deuteros.amiga.shuttle-view.fuel" : fr ? "deuteros.amiga.shuttle-view.fuel-french"
            : "deuteros.amiga.shuttle-view.fuel-german"};
}

} // namespace eon
