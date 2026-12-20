#pragma once

#include "engine/deuteros_amiga_production_second_view_eon.hpp"

namespace eon {

struct DeuterosAmigaProductionThirdViewEon {
    bool accepted = false, eon_decoded = false, original_execution_observed = false;
    bool high_branch = false, glyph_rendered = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t source = 0, source_end = 0, destination = 0, output_bytes = 0;
    std::uint32_t stop_before_address = 0;
    std::array<std::uint32_t, 4> packet_families{};
};

// $24c7e tests the owned pointer word. The clear-bit path first draws
// one glyph through $41ad2, then calls command $3e. The set-bit path
// retains D0=$41 and calls that distinct descriptor directly.
[[nodiscard]] inline DeuterosAmigaProductionThirdViewEon
advance_deuteros_amiga_production_third_view(const DeuterosAmigaProductionSecondViewEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaProductionThirdViewEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_decoded || previous.original_execution_observed
        || !previous.selection_sequence || !previous.host_event_count || !graphics.generation
        || previous.generation != graphics.generation || previous.source != 0x52f08
        || previous.source_end != 0x53851 || previous.output_bytes != 3192
        || previous.stop_before_address != 0x24c7e || previous.destination != graphics.display_base + 0x2a2U
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !graphics.library_token || read(memory, 0x12fec, 4) != graphics.library_token
        || read(memory, 0x1f168, 4) != graphics.display_base || read(memory, 0x19d1e, 4) != 0x19dc6
        || !matches(memory, 0x24c7e, 0x24, "86ad013e3a1b13b028ea4532dc7a4aa0b9bc40ca39910e46da4b8005138b54c2")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f"))
        return reject("Deuteros Production third view lacks its owned caller, pointer or graphics");
    const auto pointer_word = read(memory, 0x19dc6, 2);
    if (!pointer_word) return reject("Deuteros Production third view pointer word is unowned");
    const bool high = (*pointer_word & 0x8000U) != 0;
    if (high) {
        if (!matches(memory, 0x41628, 14, "c69bcd5ff910cdc50879017b3cbc1b07c420cda394c92a0597b649b51a97679f")
            || !matches(memory, 0x4215e, 4, "c153ea112845b0d4bab296420b27884e6cd66c348d62b978a605f34d9e40cf19")
            || !matches(memory, 0x41d44, 0xfe, "2735ba17fe828ae742140ae0e56eb04f6888887780b181d23745e38a6ad39351"))
            return reject("Deuteros Production high third descriptor differs");
    } else {
        if (!matches(memory, 0x415fe, 14, "0303cc5485d3532694e387642844390a0a51793c8261737d15ba2315950afb9e")
            || !matches(memory, 0x42252, 4, "32622dd35acf678d029d34dc161b289b3ed09127b0114fce548ecfe562d41084")
            || !matches(memory, 0x41c72, 0xd2, "02e41d3b42066c4e9f317683f7318420e2cd8f8e9f4ee070869bcd131edf58d1")
            || !matches(memory, 0x41ad2, 0x52, "9e9b3cee697306856f8dbe7da484f25f59709298770717d7c6c3176a79b889bf")
            || read(memory, 0x4207e, 4) != 0x1fedc)
            return reject("Deuteros Production low third descriptor or glyph service differs");
    }
    const std::uint32_t source_address = high ? 0x6ef4aU : 0x740aeU;
    const std::size_t source_size = high ? 1224U : 939U;
    const auto source = memory.read_linear_range(source_address, source_size);
    if (!source || to_hex(sha256(*source)) != (high
            ? "c1463c048533bbeef47ed01a4d0cdfed08c6d74ad618baff7cb12aa0e0aa0892"
            : "aff52397d7cb6f789499453a7607e3ad72ada051bdd5c2cfc46fd2e770a7ad4d")
        || (*source)[0] != 0 || (*source)[1] != 32 || (*source)[2] != (high ? 0x80 : 0)
        || (*source)[3] != 29)
        return reject("Deuteros Production third stream differs or is unowned");
    std::vector<std::uint8_t> glyph;
    if (!high) {
        for (std::uint32_t row = 0; row < 16; ++row) {
            const auto bytes = memory.read_linear_range(0x6360aU + row * 0x40U, 12);
            if (!bytes) return reject("Deuteros Production third glyph is unowned");
            glyph.insert(glyph.end(), bytes->begin(), bytes->end());
        }
        if (to_hex(sha256(glyph)) != "56446ff0a19e89cd82918cacf5d3830aa81343dee9f34d7495da76e13020e48c")
            return reject("Deuteros Production third glyph differs from its source");
    }
    constexpr std::size_t output_size = 1856;
    std::vector<std::uint8_t> output;
    output.reserve(output_size);
    std::array<std::uint32_t, 4> families{};
    std::size_t cursor = 4;
    while (output.size() < output_size) {
        if (cursor >= source->size()) return reject("Deuteros Production third packet is truncated");
        const auto control = (*source)[cursor++];
        const auto family = static_cast<unsigned>(control) >> 6U;
        ++families[family];
        std::uint32_t count = control & 0x3fU;
        std::uint8_t first = 0, second = 0;
        if (family == 0) {
            count = control ? control : 256U;
            while (count-- && output.size() < output_size) {
                if (cursor + 2U > source->size()) return reject("Deuteros Production third literal is truncated");
                output.push_back((*source)[cursor++]); output.push_back((*source)[cursor++]);
            }
            continue;
        }
        if (family == 1) {
            if (cursor >= source->size()) return reject("Deuteros Production third fill is truncated");
            count = count ? count : 65536U;
            first = second = (*source)[cursor++];
        } else {
            if (family == 2) {
                if (cursor >= source->size()) return reject("Deuteros Production third count is truncated");
                count = (count << 8U) | (*source)[cursor++];
            }
            count = count ? count : 65536U;
            if (cursor + 2U > source->size()) return reject("Deuteros Production third pair is truncated");
            second = (*source)[cursor++]; first = (*source)[cursor++];
        }
        while (count-- && output.size() < output_size) {
            output.push_back(first); output.push_back(second);
        }
    }
    if (cursor != source->size() || families != (high ? std::array<std::uint32_t, 4>{52, 48, 2, 0}
            : std::array<std::uint32_t, 4>{72, 51, 0, 71})
        || to_hex(sha256(output)) != (high
            ? "a590b06405191a123e1dad81bd816222cbde2d9de0356dabf25300099b331209"
            : "e35f9a6b47c864d461e5245214d366b6d2b22ac41741a54cfdb3c8bb42d98a2a"))
        return reject("Deuteros Production third view differs from the admitted stream");
    NativeRuntimeEffectBatch effects{"deuteros-production-third-view-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    if (!high) {
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t col = 0; col < 3; ++col)
                for (std::uint32_t plane = 0; plane < 4; ++plane)
                    add(graphics.display_base + 0x198dU + row * 0x28U + col + plane * 0x1f40U,
                        MemoryTransferElementWidth::byte, glyph[row * 12U + col * 4U + plane]);
    }
    add(0x410c8, MemoryTransferElementWidth::word, 32);
    // The high decoder masks the height flag before storing $410ca again.
    add(0x410ca, MemoryTransferElementWidth::word, 29);
    add(0x410cc, MemoryTransferElementWidth::word, 8);
    add(0x410ce, MemoryTransferElementWidth::word, 29);
    const auto destination = graphics.display_base + 0x1800U;
    for (std::uint32_t word = 0; word < output_size / 2U; ++word) {
        const auto address = destination + (word / (8U * 29U)) * 0x1f40U
            + ((word / 8U) % 29U) * 0x28U + (word % 8U) * 2U;
        add(address, MemoryTransferElementWidth::byte, output[word * 2U]);
        add(address + 1U, MemoryTransferElementWidth::byte, output[word * 2U + 1U]);
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.host_event_count = previous.host_event_count;
    result.source = source_address;
    result.source_end = source_address + static_cast<std::uint32_t>(source_size);
    result.destination = destination;
    result.output_bytes = output_size;
    result.stop_before_address = 0x24ca2;
    result.packet_families = families;
    result.high_branch = high;
    result.glyph_rendered = !high;
    result.eon_decoded = result.accepted = true;
    return result;
}

} // namespace eon
