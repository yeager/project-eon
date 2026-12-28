#include "engine/deuteros_amiga_title_planar_command_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_owned_title_selector.hpp"

#include "data/sha256.hpp"
#include "game_text_localization.hpp"

#include <array>
#include <limits>
#include <ranges>
#include <optional>
#include <stdexcept>

namespace eon {
namespace {

constexpr std::uint32_t stream_address = 0x1cc82;
constexpr std::uint32_t dispatcher_address = 0x1fb9a;
constexpr std::size_t dispatcher_size = 24;
constexpr std::uint32_t interpreter_address = 0x1fa00;
constexpr std::size_t interpreter_size = 236;
constexpr std::uint32_t zero_route_address = 0x1fc22;
constexpr std::size_t zero_route_size = 0x7a;

std::optional<std::uint32_t> read_be32(
    const NativeRuntimeMemory& memory, const std::uint32_t address) {
    const auto bytes = memory.read_linear_range(address, 4);
    if (!bytes) return std::nullopt;
    return (static_cast<std::uint32_t>((*bytes)[0]) << 24U)
        | (static_cast<std::uint32_t>((*bytes)[1]) << 16U)
        | (static_cast<std::uint32_t>((*bytes)[2]) << 8U)
        | static_cast<std::uint32_t>((*bytes)[3]);
}

std::optional<std::uint16_t> read_be16(
    const NativeRuntimeMemory& memory, const std::uint32_t address) {
    const auto bytes = memory.read_linear_range(address, 2);
    if (!bytes) return std::nullopt;
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>((*bytes)[0]) << 8U)
        | static_cast<std::uint16_t>((*bytes)[1]));
}

bool matches_hash(const NativeRuntimeMemory& memory, const std::uint32_t address,
    const std::size_t size, const std::string_view expected) {
    const auto bytes = memory.read_linear_range(address, size);
    return bytes && to_hex(sha256(*bytes)) == expected;
}

// $1fc5e..$1fc74 combines the font row with the background and
// foreground mask words. Verify the actual pixels, including zero bits.
std::optional<std::uint8_t> prompt_glyph_byte(const NativeRuntimeMemory& memory,
    const std::uint8_t glyph, const std::uint32_t row, const std::uint32_t plane) {
    if (glyph < 0x20 || glyph >= 0x90 || row >= 8 || plane >= 4) return std::nullopt;
    const auto font = memory.read_linear_range(0x1f46e + (glyph - 0x20U) * 8U + row, 1);
    const auto background = read_be16(memory, 0x1f8ec + plane * 2U);
    const auto foreground = read_be16(memory, 0x1f964 + plane * 2U);
    if (!font || !background || !foreground) return std::nullopt;
    return static_cast<std::uint8_t>(
        (static_cast<std::uint8_t>(*background) & static_cast<std::uint8_t>(~(*font)[0]))
        | (static_cast<std::uint8_t>(*foreground) & (*font)[0]));
}

} // namespace

static DeuterosAmigaTitleGlyphEonResult render_owned_title_glyph(
    std::uint8_t glyph_code, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& branch);

DeuterosAmigaTitleGlyphEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_initializer_glyph(
    const DeuterosAmigaTitleTableDispatchEonResult& dispatch,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch) {
    if (!dispatch.accepted || dispatch.target != 0x1ecb9 || dispatch.translated_byte != 0x54
        || dispatch.next_helper != 0x1fbe6) {
        DeuterosAmigaTitleGlyphEonResult result;
        result.error = "Deuteros title glyph requires the owned initializer dispatch";
        return result;
    }
    return render_owned_title_glyph(*dispatch.translated_byte, graphics, branch);
}

DeuterosAmigaTitleGlyphEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_prompt_glyph(
    const DeuterosAmigaTitlePromptDispatch& prompt,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch) {
    const auto verified = evaluate_deuteros_amiga_title_prompt_dispatch(branch);
    if (!verified || !prompt.glyph || prompt.stream_address != verified->stream_address
        || prompt.opcode != 0xe3 || prompt.stop_before != 0x1fadc
        || prompt.glyph != verified->glyph || prompt.glyph_address != verified->glyph_address
        || prompt.second_glyph != verified->second_glyph || *prompt.glyph != 0x61
        || !matches_hash(branch, 0x1fbe6, 0x3c,
            "cbddd93eb43c498079e7e2175f8f7d6178c357aa6b5241631e717f9037cff414")
        || !matches_hash(branch, 0x1f676, 8,
            "2add34a5fbea87fa2fa1b273f737d7ac5debf65b0c7391e9f046d736c9d4fdab")) {
        DeuterosAmigaTitleGlyphEonResult result;
        result.error = "Deuteros prompt glyph lacks the owned dispatch";
        return result;
    }
    const auto mode = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c});
    const auto helper_mode = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    if (!mode || *mode || !helper_mode || *helper_mode) {
        DeuterosAmigaTitleGlyphEonResult result;
        result.error = "Deuteros prompt glyph mode is not owned zero";
        return result;
    }
    return render_owned_title_glyph(*prompt.glyph, graphics, branch);
}

DeuterosAmigaTitlePromptPairEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_prompt_pair(
    const DeuterosAmigaTitlePromptDispatch& prompt,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch) {
    DeuterosAmigaTitlePromptPairEonResult result;
    if (prompt.second_glyph != 0x72 || !matches_hash(branch, 0x1f6fe, 8,
            "68a883018d160ab5e3b659523464b7c2350f660b37253592ff43630d39d18403")) {
        result.error = "Deuteros second prompt glyph is not owned";
        return result;
    }
    auto memory = branch;
    result.glyphs[0] = advance_prompt_glyph(prompt, graphics, memory);
    if (!result.glyphs[0].accepted) { result.error = result.glyphs[0].error; return result; }
    // $1fae0 reads the second literal byte, then $1fae2 calls the same helper.
    result.glyphs[1] = render_owned_title_glyph(*prompt.second_glyph, graphics, memory);
    if (!result.glyphs[1].accepted) { result.error = result.glyphs[1].error; return result; }
    branch = std::move(memory);
    result.accepted = true;
    return result;
}

DeuterosAmigaTitlePromptPrefixEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_pre_copy_prompt_prefix(
    const DeuterosAmigaTitlePromptDispatch& prompt,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch) {
    DeuterosAmigaTitlePromptPrefixEonResult result;
    const auto verified = evaluate_deuteros_amiga_title_prompt_dispatch(branch);
    const auto base = read_be32(branch, 0x1f168);
    const auto mode = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    if (!verified || prompt.stream_address != 0x1e4a1 || prompt.opcode != 0x16
        || verified->stream_address != prompt.stream_address || verified->opcode != prompt.opcode
        || !graphics.generation || graphics.display_byte_count != 0x7d00
        || !base || *base != graphics.display_base || !mode || *mode != 0
        || !branch.read_linear_range(graphics.display_base, graphics.display_byte_count)
        || !matches_hash(branch, 0x1e4a1, 9,
            "b95ddc4809302c350a8d33d1ccb27993987278df2d63803ea0ab09d013bfad54")
        || !matches_hash(branch, 0x1fb00, 0x3a,
            "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches_hash(branch, 0x1f9b8, 0x32,
            "9f6f4dc026adaa266becb8fb004645645a0de0fae4a799020afc5d4a370523b1")
        || !matches_hash(branch, 0x1f964, 8,
            "12a3ae445661ce5dee78d0650d33362dec29c4f82af05e7e57fb595bbbacf0ca")
        || !matches_hash(branch, 0x1f8ec, 8,
            "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || !matches_hash(branch, 0x1f4f6, 8,
            "e67bd11651d7de0d24612a3a3716a4a44a3a694d992312ca2a44fedecd76a38e")) {
        result.error = "Deuteros pre-copy prompt position lacks owned source or display";
        return result;
    }
    // $1fb00 adds the row/column offset to the low word of the display base.
    constexpr std::uint32_t offset = 0x14U * 4U * 0x28U + 0x0eU;
    result.destination = (*base & 0xffff0000U) | ((*base + offset) & 0xffffU);
    if (result.destination < graphics.display_base
        || static_cast<std::uint64_t>(result.destination)
            >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count) {
        result.error = "Deuteros pre-copy prompt position is outside the owned display";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-amiga-pre-copy-prompt-position-"
        + std::to_string(graphics.generation), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                               std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    // $1fa00 clears the interpreter mode. $16 sets position, $10 and $11
    // select the masks, and $07 saves the position before the literal glyph.
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f974, MemoryTransferElementWidth::longword, result.destination);
    // $10 $0f selects the foreground mask, $11 $00 the background mask.
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f964);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    add(0x1f978, MemoryTransferElementWidth::longword, result.destination);
    auto memory = branch;
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.first_glyph = render_owned_title_glyph(0x31, graphics, memory);
    if (!result.first_glyph.accepted) { result.error = result.first_glyph.error; return result; }
    result.next_command = 0x1e4aa;
    branch = std::move(memory);
    result.accepted = true;
    return result;
}

DeuterosAmigaTitlePromptSpacingEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_pre_copy_prompt_spacing(
    const DeuterosAmigaTitlePromptPrefixEonResult& prefix,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch) {
    DeuterosAmigaTitlePromptSpacingEonResult result;
    const auto base = read_be32(branch, 0x1f168);
    const auto cursor = read_be32(branch, 0x1f974);
    const auto saved = read_be32(branch, 0x1f978);
    const auto mode1 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c});
    const auto mode2 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    if (!prefix.accepted || !prefix.first_glyph.accepted || prefix.next_command != 0x1e4aa
        || !graphics.generation || graphics.display_byte_count != 0x7d00
        || !base || *base != graphics.display_base
        || prefix.destination != ((*base & 0xffff0000U) | ((*base + 0xc8eU) & 0xffffU))
        || !cursor || *cursor != prefix.destination + 1U
        || prefix.first_glyph.pointer_after != *cursor || !saved || *saved != prefix.destination
        || !mode1 || *mode1 != 0 || !mode2 || *mode2 != 0
        || read_be32(branch, 0x1f96c) != std::optional<std::uint32_t>{0x1f964}
        || read_be32(branch, 0x1f970) != std::optional<std::uint32_t>{0x1f8ec}
        || read_be32(branch, 0x1f99c) != std::optional<std::uint32_t>{0x1f46e}
        || read_be32(branch, 0x1f9a0) != std::optional<std::uint32_t>{1}
        || !matches_hash(branch, 0x1e4a1, 12,
            "36fbb8051caf791daef22272a2589fff8afc77a7dfa10aa66222fec5991dde94")
        || !matches_hash(branch, 0x1f4f6, 8,
            "e67bd11651d7de0d24612a3a3716a4a44a3a694d992312ca2a44fedecd76a38e")
        || !matches_hash(branch, 0x1f53e, 8,
            "f5abef6cca656d9d1044cb0fa5577b14d8ddf2649834011f0db96579a955ca81")
        || !matches_hash(branch, 0x1f46e, 8,
            "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")) {
        result.error = "Deuteros prompt spacing lacks the owned prefix and cursor";
        return result;
    }
    // Revalidate the first glyph's actual display writes before continuing.
    for (std::size_t i = 0; i < prefix.first_glyph.addresses.size(); ++i) {
        const auto address = static_cast<std::uint64_t>(prefix.destination)
            + (i / 4U) * 0x28U + (i % 4U) * 0x1f40U;
        const auto mask = prompt_glyph_byte(branch, '1',
            static_cast<std::uint32_t>(i / 4U), static_cast<std::uint32_t>(i % 4U));
        const auto value = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address});
        if (address < graphics.display_base
            || address >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count
            || !mask || !value || prefix.first_glyph.addresses[i] != address
            || prefix.first_glyph.values[i] != *value
            || *value != *mask) {
            result.error = "Deuteros prompt prefix display is no longer owned";
            return result;
        }
    }
    auto memory = branch;
    result.glyphs[0] = render_owned_title_glyph(0x3a, graphics, memory);
    if (!result.glyphs[0].accepted) { result.error = result.glyphs[0].error; return result; }
    result.glyphs[1] = render_owned_title_glyph(0x20, graphics, memory);
    if (!result.glyphs[1].accepted) { result.error = result.glyphs[1].error; return result; }
    result.next_command = 0x1e4ac;
    branch = std::move(memory);
    result.accepted = true;
    return result;
}

DeuterosAmigaTitlePromptLabelEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_pre_copy_prompt_label(
    const DeuterosAmigaTitlePromptSpacingEonResult& spacing, const AdmittedGameText& label,
    const std::string_view selected_language, const Translator& translator,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch) {
    DeuterosAmigaTitlePromptLabelEonResult result;
    const auto base = read_be32(branch, 0x1f168);
    const auto cursor = read_be32(branch, 0x1f974);
    const auto saved = read_be32(branch, 0x1f978);
    const auto mode1 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c});
    const auto mode2 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    if (!spacing.accepted || spacing.next_command != 0x1e4ac
        || !spacing.glyphs[0].accepted || !spacing.glyphs[1].accepted
        || label.id != "deuteros.amiga.language.english" || label.source_offset != 496812
        || label.source_size != 7 || !graphics.generation || graphics.display_byte_count != 0x7d00
        || !base || *base != graphics.display_base || !saved
        || *saved != ((*base & 0xffff0000U) | ((*base + 0xc8eU) & 0xffffU))
        || !cursor || *cursor != *saved + 3U
        || spacing.glyphs[0].pointer_after != *saved + 2U
        || spacing.glyphs[1].pointer_after != *cursor
        || !mode1 || *mode1 != 0 || !mode2 || *mode2 != 0
        || read_be32(branch, 0x1f96c) != std::optional<std::uint32_t>{0x1f964}
        || read_be32(branch, 0x1f970) != std::optional<std::uint32_t>{0x1f8ec}
        || read_be32(branch, 0x1f99c) != std::optional<std::uint32_t>{0x1f46e}
        || read_be32(branch, 0x1f9a0) != std::optional<std::uint32_t>{1}
        || !matches_hash(branch, 0x1e4a1, 0x13,
            "fc0c3ec9d8fb8eac7936bf19b5fd18f2dcdf926c88c9e8c9eea7e48ebf9e13c1")
        || !matches_hash(branch, 0x1f46e, 0x2f8,
            "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")) {
        result.error = "Deuteros localized prompt lacks the owned source, cursor or font";
        return result;
    }
    // Check the three preceding glyphs against their font and mask bytes.
    constexpr std::string_view prefix = "1: ";
    for (std::uint32_t character = 0; character < 3; ++character) {
        for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = static_cast<std::uint64_t>(*saved) + character
                + row * 0x28U + plane * 0x1f40U;
            const auto mask = prompt_glyph_byte(branch,
                static_cast<std::uint8_t>(prefix[character]), row, plane);
            const auto pixel = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address});
            if (address < graphics.display_base
                || address >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count
                || !mask || !pixel || *pixel != *mask) {
                result.error = "Deuteros localized prompt prefix display is no longer owned";
                return result;
            }
            if (character != 0) {
                const auto& glyph = spacing.glyphs[character - 1U];
                const auto index = row * 4U + plane;
                if (glyph.addresses[index] != address || glyph.values[index] != *pixel) {
                    result.error = "Deuteros localized prompt spacing is no longer owned";
                    return result;
                }
            }
        }
    }
    try {
        const auto localized = localize_admitted_game_text(
            Game::deuteros, Platform::amiga, label, selected_language, translator);
        result.text_key = localized.id;
        // Keep the original lowercase spelling for the original English
        // presentation. Other locales use the same validated catalog mapping.
        result.displayed_text = canonical_launcher_language(selected_language) == "en"
            ? localized.original_text : localized.displayed_text;
    } catch (const std::runtime_error& error) {
        result.error = error.what();
        return result;
    }
    result.destination = *cursor;
    result.next_command = 0x1e4b3; // Original $08 follows the seven source bytes.
    if (result.displayed_text.empty() || result.displayed_text.size() > 23
        || !std::ranges::all_of(result.displayed_text, [](const unsigned char c) {
            return c >= 0x20 && c <= 0x7e;
        })) {
        result.error = "Deuteros localized prompt exceeds the owned ASCII font or row";
        return result;
    }
    auto memory = branch;
    for (const char character : result.displayed_text) {
        const auto glyph = static_cast<std::uint8_t>(static_cast<unsigned char>(character));
        const auto rendered = render_owned_title_glyph(glyph, graphics, memory);
        if (!rendered.accepted) { result.error = rendered.error; return result; }
        result.pointer_after = rendered.pointer_after;
    }
    branch = std::move(memory);
    result.accepted = true;
    return result;
}

DeuterosAmigaTitlePromptLabelEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_next_pre_copy_prompt_label(
    const DeuterosAmigaTitlePromptLabelEonResult& previous,
    const AdmittedGameText& previous_label, const AdmittedGameText& label,
    const std::string_view selected_language, const Translator& translator,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch) {
    struct Row {
        std::string_view key;
        std::size_t source_offset;
        std::uint32_t header, label, next;
    };
    constexpr std::array<Row, 3> rows{{
        {"deuteros.amiga.language.english", 496812, 0x1e4a9, 0x1e4ac, 0x1e4b3},
        {"deuteros.amiga.language.french", 496823, 0x1e4b4, 0x1e4b7, 0x1e4bf},
        {"deuteros.amiga.language.german", 496835, 0x1e4c0, 0x1e4c3, 0x1e4ca}
    }};
    DeuterosAmigaTitlePromptLabelEonResult result;
    const std::size_t index = previous_label.id == rows[0].key ? 1U
        : previous_label.id == rows[1].key ? 2U : 0U;
    const auto base = read_be32(branch, 0x1f168);
    const auto saved = read_be32(branch, 0x1f978);
    const auto cursor = read_be32(branch, 0x1f974);
    const auto mode1 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c});
    const auto mode2 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    if (!index || !previous.accepted || previous.text_key != previous_label.id
        || previous_label.source_offset != rows[index - 1U].source_offset
        || label.id != rows[index].key || label.source_offset != rows[index].source_offset
        || previous.next_command != rows[index - 1U].next
        || !graphics.generation || graphics.display_byte_count != 0x7d00
        || !base || *base != graphics.display_base || !saved || !cursor
        || *saved != (((*base & 0xffff0000U) | ((*base + 0xc8eU) & 0xffffU))
            + static_cast<std::uint32_t>(index - 1U) * 0x140U)
        || previous.destination != *saved + 3U
        || *cursor != previous.destination + previous.displayed_text.size()
        || previous.pointer_after != *cursor || !mode1 || *mode1 != 0 || !mode2 || *mode2 != 0
        || read_be32(branch, 0x1f96c) != std::optional<std::uint32_t>{0x1f964}
        || read_be32(branch, 0x1f970) != std::optional<std::uint32_t>{0x1f8ec}
        || read_be32(branch, 0x1f99c) != std::optional<std::uint32_t>{0x1f46e}
        || read_be32(branch, 0x1f9a0) != std::optional<std::uint32_t>{1}
        || !matches_hash(branch, 0x1e4a1, 0x2a,
            "ea42045c0917f99083ccfe79e02a9df47ee605fb7e975ca9431f8d00c9990cd0")
        || !matches_hash(branch, 0x1fa6a, 0x3a,
            "c9f17dec1938ce97f335145ae2a2808e3d304a7cc79d4a704deaae0401968bc8")
        || !matches_hash(branch, 0x1f46e, 0x2f8,
            "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")) {
        result.error = "Deuteros next prompt row lacks the owned source, cursor or font";
        return result;
    }
    try {
        const auto localize = [&](const AdmittedGameText& token) {
            const auto text = localize_admitted_game_text(
                Game::deuteros, Platform::amiga, token, selected_language, translator);
            return canonical_launcher_language(selected_language) == "en"
                ? text.original_text : text.displayed_text;
        };
        if (previous.displayed_text != localize(previous_label)) {
            result.error = "Deuteros preceding prompt locale does not match";
            return result;
        }
        result.displayed_text = localize(label);
        result.text_key = label.id;
    } catch (const std::runtime_error& error) {
        result.error = error.what();
        return result;
    }
    if (result.displayed_text.empty() || result.displayed_text.size() > 23
        || !std::ranges::all_of(result.displayed_text, [](const unsigned char c) {
            return c >= 0x20 && c <= 0x7e;
        })) {
        result.error = "Deuteros localized prompt exceeds the owned ASCII font or row";
        return result;
    }
    // Recheck the complete preceding row, including its number and punctuation.
    const auto previous_text = std::to_string(index) + ": " + previous.displayed_text;
    for (std::size_t character = 0; character < previous.displayed_text.size() + 3U; ++character) {
        for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = static_cast<std::uint64_t>(*saved) + character
                + row * 0x28U + plane * 0x1f40U;
            const auto mask = prompt_glyph_byte(branch,
                static_cast<std::uint8_t>(previous_text[character]), row, plane);
            const auto pixel = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address});
            if (address < graphics.display_base
                || address >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count
                || !mask || !pixel || *pixel != *mask) {
                result.error = "Deuteros preceding prompt row is no longer owned";
                return result;
            }
        }
    }
    // $08 takes the saved row cursor, adds $140, and stores both cursor cells.
    const auto next_saved = *saved + 0x140U;
    result.destination = next_saved + 3U;
    result.next_command = rows[index].next;
    const auto header = branch.read_linear_range(rows[index].header, 3);
    if (!header || (*header)[0] != static_cast<std::uint8_t>('1' + index)
        || (*header)[1] != ':' || (*header)[2] != ' ') {
        result.error = "Deuteros next prompt header is not owned";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-amiga-prompt-row-" + std::to_string(index)
        + "-" + std::to_string(graphics.generation), true, {}};
    for (const auto address : {0x1f978U, 0x1f974U})
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, next_saved});
    auto memory = branch;
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    for (const auto glyph : *header) {
        const auto rendered = render_owned_title_glyph(glyph, graphics, memory);
        if (!rendered.accepted) { result.error = rendered.error; return result; }
    }
    for (const char character : result.displayed_text) {
        const auto glyph = static_cast<std::uint8_t>(static_cast<unsigned char>(character));
        const auto rendered = render_owned_title_glyph(glyph, graphics, memory);
        if (!rendered.accepted) { result.error = rendered.error; return result; }
        result.pointer_after = rendered.pointer_after;
    }
    branch = std::move(memory);
    result.accepted = true;
    return result;
}

DeuterosAmigaTitlePromptReturnEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::finish_pre_copy_prompt(
    const DeuterosAmigaTitlePromptLabelEonResult& last, const AdmittedGameText& last_label,
    const std::string_view selected_language, const Translator& translator,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& branch) {
    DeuterosAmigaTitlePromptReturnEonResult result;
    const auto base = read_be32(branch, 0x1f168);
    const auto saved = read_be32(branch, 0x1f978);
    const auto cursor = read_be32(branch, 0x1f974);
    const auto mode1 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c});
    const auto mode2 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    const auto terminator = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1e4ca});
    if (!last.accepted || last.text_key != "deuteros.amiga.language.german"
        || last_label.id != last.text_key || last_label.source_offset != 496835
        || last.next_command != result.interpreter_terminator || !graphics.generation
        || graphics.display_byte_count != 0x7d00 || !base || *base != graphics.display_base
        || !saved || *saved != (((*base & 0xffff0000U) | ((*base + 0xc8eU) & 0xffffU)) + 0x280U)
        || !cursor || last.destination != *saved + 3U
        || *cursor != last.destination + last.displayed_text.size() || last.pointer_after != *cursor
        || !mode1 || *mode1 != 0 || !mode2 || *mode2 != 0 || !terminator || *terminator != 0
        || read_be32(branch, 0x1f96c) != std::optional<std::uint32_t>{0x1f964}
        || read_be32(branch, 0x1f970) != std::optional<std::uint32_t>{0x1f8ec}
        || !matches_hash(branch, 0x1e4a1, 0x2a,
            "ea42045c0917f99083ccfe79e02a9df47ee605fb7e975ca9431f8d00c9990cd0")
        || !matches_hash(branch, 0x389a6, 0x3c,
            "6444e5bb6191a9050f24dbb807bed67bb1952fcca1300b59aaefab8cab5d81b4")
        || !matches_hash(branch, 0x1fb9a, 0x18,
            "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches_hash(branch, 0x1fa00, 236,
            "9f3ee558ee309d4f8b5f73ee11ac085fa9d11510c7536180ee515f40b01546ef")
        || !matches_hash(branch, 0x1f238, 0x22,
            "9c0ffcff9d88feedca2b8079b14f5a32fb51dac94bee60e1c477c746e7c6c4f0")) {
        result.error = "Deuteros prompt return lacks the owned terminator or caller";
        return result;
    }
    try {
        const auto text = localize_admitted_game_text(
            Game::deuteros, Platform::amiga, last_label, selected_language, translator);
        const auto& expected = canonical_launcher_language(selected_language) == "en"
            ? text.original_text : text.displayed_text;
        if (last.displayed_text != expected) {
            result.error = "Deuteros final prompt locale does not match";
            return result;
        }
    } catch (const std::runtime_error& error) {
        result.error = error.what();
        return result;
    }
    const auto final_text = std::string("3: ") + last.displayed_text;
    for (std::size_t character = 0; character < final_text.size(); ++character) {
        for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto address = static_cast<std::uint64_t>(*saved) + character
                + row * 0x28U + plane * 0x1f40U;
            const auto mask = prompt_glyph_byte(branch,
                static_cast<std::uint8_t>(final_text[character]), row, plane);
            const auto pixel = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address});
            if (address < graphics.display_base
                || address >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count
                || !mask || !pixel || *pixel != *mask) {
                result.error = "Deuteros final prompt display is no longer owned";
                return result;
            }
        }
    }
    // The zero opcode returns from $1fa00. $1fbae restores D0 and
    // $1fbb0 returns to $389b0, before the first queue poll. No key is consumed.
    result.accepted = true;
    return result;
}

DeuterosAmigaTitlePromptClearEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::clear_pre_copy_prompt(
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaTitlePromptClearEonResult result;
    const auto selector = read_be16(memory, 0x12fd8);
    const auto table = read_be16(memory, 0x1c70c);
    const auto base = read_be32(memory, 0x1f168);
    if (!graphics.generation || graphics.display_byte_count != 0x7d00
        || !selector || *selector < 1 || *selector > 3 || !table || *table != 0x166e
        || read_be32(memory, 0x1f97c) != std::optional<std::uint32_t>{0x1c482}
        || !base || *base != graphics.display_base
        || read_be32(memory, 0x1f96c) != std::optional<std::uint32_t>{0x1f964}
        || read_be32(memory, 0x1f970) != std::optional<std::uint32_t>{0x1f8ec}
        || !matches_hash(memory, 0x1daf0, 38,
            "60f87a10dabfe6b25a76e30172cf97e90285b109557ca52b7ba32a0ff81bdde6")
        || !matches_hash(memory, 0x389a6, 0x3c,
            "6444e5bb6191a9050f24dbb807bed67bb1952fcca1300b59aaefab8cab5d81b4")
        || !matches_hash(memory, 0x1f46e, 8,
            "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc"))
        return {false, "Deuteros prompt clear lacks its owned selector, stream or display"};

    // $145 selects $1daf0. $16 reads column $0e, row $14.
    // The three runs contain 10, 11 and 10 spaces, separated by $08.
    auto next = memory;
    const auto first = (*base & 0xffff0000U) | ((*base + 0xc8eU) & 0xffffU);
    constexpr std::array<unsigned, 3> widths{10, 11, 10};
    for (std::size_t row = 0; row < widths.size(); ++row) {
        const auto position = first + static_cast<std::uint32_t>(row) * 0x140U;
        NativeRuntimeEffectBatch cursor{"deuteros-clear-prompt-row-" + std::to_string(row)
            + "-" + std::to_string(graphics.generation), true, {}};
        for (const auto cell : {0x1f974U, 0x1f978U})
            cursor.effects.push_back({cursor.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, cell},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                position});
        if (!next.apply(cursor).accepted)
            return {false, "Deuteros prompt clear cursor rejected"};
        for (unsigned column = 0; column < widths[row]; ++column) {
            const auto glyph = render_owned_title_glyph(' ', graphics, next);
            if (!glyph.accepted) return {false, glyph.error};
        }
    }
    memory = std::move(next);
    result.accepted = true;
    return result;
}

static DeuterosAmigaTitleGlyphEonResult render_owned_title_glyph(
    const std::uint8_t glyph_code, const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    NativeRuntimeMemory& branch) {
    DeuterosAmigaTitleGlyphEonResult result;
    if (glyph_code < 0x20 || glyph_code >= 0x90 || graphics.display_byte_count != 0x7d00
        || graphics.display_base > 0xffffffU - graphics.display_byte_count
        || !matches_hash(branch, 0x1fc22, 0xe8,
            "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")) {
        result.error = "Deuteros title glyph requires the owned zero-mode render route"; return result;
    }
    const auto pattern = read_be32(branch, 0x1f99c);
    const auto destination = read_be32(branch, 0x1f974);
    const auto first = read_be32(branch, 0x1f970);
    const auto second = read_be32(branch, 0x1f96c);
    const auto delta = read_be32(branch, 0x1f9a0);
    if (!pattern || *pattern != 0x1f46e || !destination || !first || !second || !delta || *delta != 1) {
        result.error = "Deuteros title glyph state is not owned"; return result;
    }
    const auto glyph = branch.read_linear_range(*pattern + (glyph_code - 0x20U) * 8U, 8);
    if (!glyph) { result.error = "Deuteros title glyph bytes are not owned"; return result; }
    // The prompt clear legitimately redraws a previously rendered cell.
    // Bind the effect identity to this memory revision as well as its cursor.
    NativeRuntimeEffectBatch batch{"deuteros-amiga-title-detached-glyph-"
        + std::to_string(*destination) + "-" + std::to_string(branch.revision()), true, {}};
    for (std::uint32_t row = 0; row < 8; ++row) for (std::uint32_t plane = 0; plane < 4; ++plane) {
        const auto address = static_cast<std::uint64_t>(*destination) + row * 0x28U + plane * 0x1f40U;
        const auto a = read_be16(branch, *first + plane * 2U);
        const auto b = read_be16(branch, *second + plane * 2U);
        if (!a || !b || address < graphics.display_base
            || address >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count) {
            result.error = "Deuteros title glyph source or destination is outside owned display"; return result;
        }
        const auto value = static_cast<std::uint8_t>((*a & static_cast<std::uint8_t>(~(*glyph)[row]))
            | (*b & (*glyph)[row]));
        const auto index = row * 4U + plane;
        result.addresses[index] = static_cast<std::uint32_t>(address);
        result.values[index] = value;
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    }
    result.pointer_after = *destination + *delta;
    batch.effects.push_back({batch.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, result.pointer_after});
    const auto applied = branch.apply(batch);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.accepted = true;
    return result;
}

DeuterosAmigaTitlePromptLabelEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_localized_initializer_title(
    const DeuterosAmigaTitleInitializerEonCheckpoint& candidate, const AdmittedGameText& title,
    const std::string_view selected_language, const Translator& translator,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& branch) {
    DeuterosAmigaTitlePromptLabelEonResult result;
    const bool english = candidate.command_stream_address == 0x1d6b7;
    const auto source = english ? 0x1ecb9U : 0x1ecb6U;
    if (!candidate.eon_initializer_dispatch_completed || candidate.generation != graphics.generation
        || (!english && candidate.command_stream_address != 0x1d807)
        || candidate.initializer_dispatch_target != source
        || candidate.pending_glyph_source != source || candidate.pending_glyph_code != 0x54
        || candidate.stop_before_address != 0x1ff50 || candidate.unresolved_call_target != 0x1fbe6
        || title.id != "deuteros.amiga.title.the-sun" || title.source_offset != 0x184b4
        || title.source_size != 5 || title.original_text != "THE SUN"
        || !matches_hash(branch, source, 5,
            "8090d5d4a5801ab1dcc06e9a009cf4c37d15a85b0d6a2cd82e850464dd960557")
        || !matches_hash(branch, 0x1fede, 16,
            "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a")
        || !matches_hash(branch, 0x1feee, 16,
            "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
        || !matches_hash(branch, 0x1f46e, 0x2f8,
            "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438")
        || read_be32(branch, 0x1f974) != std::optional{candidate.pending_glyph_destination}
        || read_be32(branch, 0x1f970) != std::optional<std::uint32_t>{0x1f8ec}
        || read_be32(branch, 0x1f96c) != std::optional<std::uint32_t>{0x1f94c}
        || read_be32(branch, 0x1f99c) != std::optional<std::uint32_t>{0x1f46e}
        || read_be32(branch, 0x1f9a0) != std::optional<std::uint32_t>{1}
        || branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c}) != std::optional<std::uint8_t>{0}
        || branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e}) != std::optional<std::uint8_t>{0}) {
        result.error = "Deuteros localized initializer title lacks its owned source or cursor";
        return result;
    }
    try {
        const auto text = localize_admitted_game_text(
            Game::deuteros, Platform::amiga, title, selected_language, translator);
        result.text_key = text.id;
        result.displayed_text = text.displayed_text;
    } catch (const std::runtime_error& error) {
        result.error = error.what();
        return result;
    }
    if (result.displayed_text.empty() || result.displayed_text.size() > 24
        || !std::ranges::all_of(result.displayed_text, [](const unsigned char c) {
            return c >= 0x20 && c <= 0x7e;
        })) {
        result.error = "Deuteros localized initializer title exceeds the owned ASCII font or row";
        return result;
    }
    auto memory = branch;
    result.destination = candidate.pending_glyph_destination;
    result.next_command = source + 5U; // The low zero nibble terminates this title.
    for (const char character : result.displayed_text) {
        const auto glyph = render_owned_title_glyph(static_cast<std::uint8_t>(character), graphics, memory);
        if (!glyph.accepted) { result.error = glyph.error; return result; }
        result.pointer_after = glyph.pointer_after;
    }
    branch = std::move(memory);
    result.accepted = true;
    return result;
}

DeuterosAmigaTitleTableDispatchEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_initializer_table_dispatch(
    const DeuterosAmigaTitlePlanarRunEonCheckpoint& run, const NativeRuntimeMemory& branch) {
    DeuterosAmigaTitleTableDispatchEonResult result;
    if (!run.generation || !run.detached_eon_candidate || run.original_action_acceptance_observed
        || !run.initializer_dispatcher_return_reached || run.initializer_table_dispatched
        || run.initializer_next_d0 != 0xa0U
        || !matches_hash(branch, 0x1ff08, 48,
            "c350ba9939287210c6b0a0d875261584edd03595948154414a0c4521b7884714")) {
        result.error = "Deuteros title table dispatch requires the owned initializer return";
        return result;
    }
    const auto offset = read_be16(branch, 0x1e882U + (run.initializer_next_d0 & 0xffU) * 2U);
    if (!offset || *offset != 0x0437U) {
        result.error = "Deuteros title dispatch table word is not owned"; return result;
    }
    const auto target = static_cast<std::int64_t>(0x1e882) + static_cast<std::int16_t>(*offset);
    if (target < 0 || target > 0xffffff) {
        result.error = "Deuteros title dispatch target is outside native memory"; return result;
    }
    const auto command = branch.read_byte({NativeRuntimeAddressSpace::linear,
        std::nullopt, static_cast<std::uint32_t>(target)});
    if (!command || *command != 0xd1U
        || !matches_hash(branch, 0x1fbe6, 0x3c,
            "cbddd93eb43c498079e7e2175f8f7d6178c357aa6b5241631e717f9037cff414")) {
        result.error = "Deuteros title dispatch operation is not owned"; return result;
    }
    result.target = static_cast<std::uint32_t>(target);
    // A4 points to command data. The helper reads bytes at A4, so odd
    // addresses are valid here. The high nibble selects the first route.
    result.data_byte = *command;
    result.first_nibble = static_cast<std::uint8_t>(*command >> 4U);
    result.second_nibble = static_cast<std::uint8_t>(*command & 15U);
    result.operation = result.first_nibble;
    result.next_instruction = result.first_nibble == 1 ? 0x1ff56U : 0x1ff42U;
    const auto mode = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    const auto helper_mode = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c});
    if (!mode || *mode != 0 || !helper_mode || *helper_mode != 0 || result.first_nibble != 0x0dU) {
        result.error = "Deuteros title dispatch mode is outside the admitted route"; return result;
    }
    const auto translated = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt,
        0x1fedeU + result.first_nibble});
    if (!translated) { result.error = "Deuteros title translation byte is not owned"; return result; }
    result.translated_byte = static_cast<std::uint8_t>(*translated - 0x20U);
    result.next_helper = 0x1fbe6;
    result.accepted = true;
    return result;
}

DeuterosAmigaTitlePlanarCommandEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance(
    const DeuterosAmigaTitleInitializerEonCheckpoint& candidate,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const NativeRuntimeMemory& active_memory,
    NativeRuntimeMemory& detached_branch_memory) {
    DeuterosAmigaTitlePlanarCommandEonResult result;
    const auto reject = [&result](const char* reason) {
        result.error = reason;
        return result;
    };

    if (&active_memory == &detached_branch_memory || candidate.generation == 0
        || candidate.generation != graphics.generation
        || !candidate.title_action_candidate || candidate.selected_selector_index != 7
        || candidate.selected_selector_identity != 0x04
        || candidate.selected_action_target != 0x20cfe
        || !candidate.eon_command_candidate || !candidate.eon_branch_only
        || candidate.merged_into_observed_guest_state || candidate.original_command_bytes_observed
        || candidate.title_action_call_executed || candidate.gameplay_action_selection
        || candidate.command_stream_address != stream_address
        || candidate.command_stream_bytes != 11
        || candidate.command_stream_sha256 != command_stream_sha256
        || candidate.command_opcode != 0x20
        || candidate.command_opcode_address != stream_address
        || candidate.command_call_address != 0x1fac2
        || candidate.command_call_target != 0x1fbe6
        || candidate.stop_before_address != 0x1fac2
        || candidate.unresolved_call_target != 0x1fbe6) {
        return reject("Deuteros planar command requires the generation-matched detached index-7 opcode-$20 candidate");
    }
    if (!matches_hash(detached_branch_memory, dispatcher_address, dispatcher_size,
            dispatcher_sha256)
        || !matches_hash(detached_branch_memory, interpreter_address, interpreter_size,
            interpreter_sha256)
        || !matches_hash(detached_branch_memory, zero_route_address, zero_route_size,
            zero_route_sha256)) {
        return reject("Deuteros planar command source spans do not match the admitted hashes");
    }
    const auto stream = detached_branch_memory.read_linear_range(stream_address, 11);
    if (!stream || to_hex(sha256(*stream)) != command_stream_sha256 || (*stream)[0] != 0x20) {
        return reject("Deuteros planar command stream is not the admitted opcode-$20 source");
    }

    // The title display is the boot View's plane buffer, independently of
    // the Eon-private library token allocation.
    if (graphics.allocation_base > 0x00ffffffU - 0x8000U
        || (graphics.display_base != 0xab00 && graphics.display_base != 0x8ab00)
        || graphics.display_byte_count != 0x7d00 || graphics.allocation_byte_count != 0x8000
        || read_be32(detached_branch_memory, 0x12e42) != graphics.display_base
        || read_be32(detached_branch_memory, 0x1f168) != graphics.display_base
        || graphics.display_base > std::numeric_limits<std::uint32_t>::max() - 0x6200U) {
        return reject("Deuteros planar command display allocation is not the bounded generation-owned range");
    }
    const auto display = detached_branch_memory.read_linear_range(
        graphics.display_base, graphics.display_byte_count);
    if (!display) return reject("Deuteros planar command display range is not initialized in the detached branch");

    const auto mode1 = detached_branch_memory.read_byte(
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c});
    const auto mode2 = detached_branch_memory.read_byte(
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    const auto pattern = read_be32(detached_branch_memory, 0x1f99c);
    const auto destination = read_be32(detached_branch_memory, 0x1f974);
    const auto second_words = read_be32(detached_branch_memory, 0x1f96c);
    const auto first_words = read_be32(detached_branch_memory, 0x1f970);
    const auto delta = read_be32(detached_branch_memory, 0x1f9a0);
    if (!mode1 || !mode2 || *mode1 != 0 || *mode2 != 0
        || !pattern || *pattern != 0x1f46e || !destination
        || *destination != graphics.display_base || !second_words || *second_words != 0x1f8ec
        || !first_words || *first_words != 0x1f8ec || !delta || *delta != 1) {
        return reject("Deuteros planar command mode or source pointer cells do not match the owned zero-mode inputs");
    }
    const auto glyphs = detached_branch_memory.read_linear_range(*pattern, 8);
    if (!glyphs || !std::ranges::all_of(*glyphs, [](const auto value) { return value == 0; })) {
        return reject("Deuteros opcode-$20 glyph source is not the admitted eight zero bytes");
    }

    result.checkpoint.generation = candidate.generation;
    result.checkpoint.pointer_before = *destination;
    result.checkpoint.pointer_delta = *delta;
    result.checkpoint.pointer_after = *destination + *delta;
    if (static_cast<std::uint64_t>(result.checkpoint.pointer_after)
        > static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count) {
        return reject("Deuteros planar command pointer advance leaves the display allocation");
    }

    result.effects = {"deuteros-amiga-title-planar-command-eon-"
        + std::to_string(candidate.generation), true, {}};
    result.effects.effects.reserve(34);
    // The local interpreter begins with CLR.B $1f98c. Preserve that exact
    // local effect explicitly before entering the verified zero/zero route.
    result.effects.effects.push_back({1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
    for (std::uint32_t row = 0; row < 8; ++row) {
        const auto glyph = (*glyphs)[row];
        for (std::uint32_t plane = 0; plane < 4; ++plane) {
            const auto first = read_be16(detached_branch_memory, *first_words + plane * 2U);
            const auto second = read_be16(detached_branch_memory, *second_words + plane * 2U);
            if (!first || !second) {
                return reject("Deuteros planar mask source word is outside initialized detached memory");
            }
            const auto first_low = static_cast<std::uint8_t>(*first & 0xffU);
            const auto second_low = static_cast<std::uint8_t>(*second & 0xffU);
            const auto value = static_cast<std::uint8_t>(
                (first_low & static_cast<std::uint8_t>(~glyph)) | (second_low & glyph));
            const auto offset = row * 0x28U + plane * 0x1f40U;
            const auto address = *destination + offset;
            if (address < graphics.display_base
                || address >= graphics.display_base + graphics.display_byte_count) {
                return reject("Deuteros planar command destination escapes the display allocation");
            }
            const auto index = row * 4U + plane;
            result.checkpoint.write_addresses[index] = address;
            result.checkpoint.write_values[index] = value;
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
        }
    }
    result.effects.effects.push_back({result.effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
        result.checkpoint.pointer_after});

    auto next_memory = detached_branch_memory;
    const auto applied = next_memory.apply(result.effects);
    if (!applied.accepted) return reject("Deuteros detached planar command effects were rejected");
    detached_branch_memory = std::move(next_memory);
    result.accepted = true;
    return result;
}

DeuterosAmigaTitlePlanarRunEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_repeated_opcode(
    const DeuterosAmigaTitlePlanarCommandEonCheckpoint& first,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const NativeRuntimeMemory& active_memory, NativeRuntimeMemory& branch) {
    DeuterosAmigaTitlePlanarRunEonResult result;
    const auto reject = [&result](const char* reason) { result.error = reason; return result; };
    if (&active_memory == &branch || !first.generation || first.generation != graphics.generation
        || !first.detached_eon_candidate || first.original_action_acceptance_observed
        || first.gameplay_action_selection || first.command_address != 0x1cc82
        || first.opcode != 0x20 || first.pointer_delta != 1
        || first.pointer_after != first.pointer_before + 1U
        || graphics.display_byte_count != 0x7d00
        || graphics.display_base > std::numeric_limits<std::uint32_t>::max() - graphics.display_byte_count)
        return reject("Deuteros repeated command is detached from the first planar write");
    if (!matches_hash(branch, dispatcher_address, dispatcher_size, dispatcher_sha256)
        || !matches_hash(branch, interpreter_address, interpreter_size, interpreter_sha256)
        || !matches_hash(branch, zero_route_address, zero_route_size, zero_route_sha256))
        return reject("Deuteros repeated command code differs from its admitted spans");
    const auto stream = branch.read_linear_range(0x1cc82, 11);
    const auto pointer = read_be32(branch, 0x1f974);
    const auto delta = read_be32(branch, 0x1f9a0);
    const auto mode1 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c});
    const auto mode2 = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    const auto pattern = read_be32(branch, 0x1f99c);
    const auto first_masks = read_be32(branch, 0x1f970);
    const auto second_masks = read_be32(branch, 0x1f96c);
    const auto glyph = branch.read_linear_range(0x1f46e, 8);
    if (!stream || to_hex(sha256(*stream)) != command_stream_sha256
        || !pointer || *pointer != first.pointer_after || !delta || *delta != 1
        || !mode1 || *mode1 != 0 || !mode2 || *mode2 != 0
        || !pattern || *pattern != 0x1f46e || !first_masks || *first_masks != 0x1f8ec
        || !second_masks || *second_masks != 0x1f8ec || !glyph
        || !std::ranges::all_of(*glyph, [](auto byte) { return byte == 0; })
        || !std::ranges::all_of(std::span(*stream).first(9), [](auto byte) { return byte == 0x20; })
        || (*stream)[9] != 0x08 || (*stream)[10] != 0)
        return reject("Deuteros repeated command stream or mode differs from the admitted route");
    NativeRuntimeEffectBatch effects{"deuteros-amiga-title-planar-run-"
        + std::to_string(first.generation), true, {}};
    for (std::size_t i = 0; i < first.write_addresses.size(); ++i) {
        const auto address = first.write_addresses[i];
        const auto expected = static_cast<std::uint64_t>(first.pointer_before)
            + (i / 4U) * 0x28U + (i % 4U) * 0x1f40U;
        if (address != expected)
            return reject("Deuteros first planar destination differs from the admitted stride");
        const auto value = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address});
        const auto mask = read_be16(branch, *first_masks
            + static_cast<std::uint32_t>((i % 4U) * 2U));
        if (!value || *value != first.write_values[i] || !mask
            || static_cast<std::uint8_t>(*mask) != first.write_values[i])
            return reject("Deuteros first planar result is no longer owned");
        for (std::uint32_t step = 1; step < 9; ++step) {
            const auto destination = static_cast<std::uint64_t>(address) + step;
            if (destination < graphics.display_base
                || destination >= static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count)
                return reject("Deuteros repeated command leaves the display allocation");
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, destination},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, *value});
        }
    }
    const auto after = first.pointer_before + 9U;
    effects.effects.push_back({effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, after});
    auto memory = branch;
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject("Deuteros repeated planar effects were rejected");
    result.checkpoint.generation = first.generation;
    result.checkpoint.pointer_before = first.pointer_before;
    result.checkpoint.pointer_after = after;
    result.checkpoint.command_count = 9;
    result.checkpoint.next_opcode = (*stream)[9];
    branch = std::move(memory);
    result.accepted = true;
    return result;
}

DeuterosAmigaTitleCommandEightEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_command_eight(
    const DeuterosAmigaTitlePlanarRunEonCheckpoint& run,
    const NativeRuntimeMemory& active_memory, NativeRuntimeMemory& branch) {
    DeuterosAmigaTitleCommandEightEonResult result;
    const auto reject = [&result](const char* reason) { result.error = reason; return result; };
    if (&active_memory == &branch || !run.generation || !run.detached_eon_candidate
        || run.original_action_acceptance_observed || run.command_count != 9
        || run.first_command != stream_address || run.next_command != stream_address + 9
        || run.next_opcode != 8 || run.pointer_after != run.pointer_before + 9U)
        return reject("Deuteros command eight requires the detached nine-command run");
    if (!matches_hash(branch, dispatcher_address, dispatcher_size, dispatcher_sha256)
        || !matches_hash(branch, interpreter_address, interpreter_size, interpreter_sha256)
        || !matches_hash(branch, stream_address, 11, command_stream_sha256))
        return reject("Deuteros command eight source differs from the admitted title");
    const auto mode = branch.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    const auto pointer = read_be32(branch, 0x1f978);
    const auto destination = read_be32(branch, 0x1f974);
    if (!mode || *mode != 0 || !pointer || !destination || *destination != run.pointer_after)
        return reject("Deuteros command eight zero-mode inputs are not owned");
    result.pointer_before = *pointer;
    result.pointer_after = *pointer + 0x140U;
    NativeRuntimeEffectBatch effects{"deuteros-amiga-title-command-eight-"
        + std::to_string(run.generation), true, {}};
    for (const auto address : {0x1f978U, 0x1f974U})
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
            result.pointer_after});
    auto memory = branch;
    if (!memory.apply(effects).accepted) return reject("Deuteros command eight effects were rejected");
    branch = std::move(memory);
    result.accepted = true;
    return result;
}

DeuterosAmigaTitleCommandEndEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::finish_command_stream(
    const DeuterosAmigaTitlePlanarRunEonCheckpoint& run, const NativeRuntimeMemory& branch) {
    DeuterosAmigaTitleCommandEndEonResult result;
    if (!run.generation || !run.detached_eon_candidate || run.original_action_acceptance_observed
        || !run.command_eight_applied || run.command_end_reached || run.command_count != 9
        || run.next_command != stream_address + 9 || run.next_opcode != 8
        || run.command_eight_pointer_after != run.command_eight_pointer_before + 0x140U
        || !matches_hash(branch, dispatcher_address, dispatcher_size, dispatcher_sha256)
        || !matches_hash(branch, interpreter_address, interpreter_size, interpreter_sha256)
        || !matches_hash(branch, stream_address, 11, command_stream_sha256)) {
        result.error = "Deuteros command end lacks the admitted detached command sequence";
        return result;
    }
    const auto terminal = branch.read_byte({NativeRuntimeAddressSpace::linear,
        std::nullopt, result.command_address});
    if (!terminal || *terminal != 0 || read_be32(branch, 0x1f978)
            != std::optional{run.command_eight_pointer_after}
        || read_be32(branch, 0x1f974) != std::optional{run.command_eight_pointer_after}) {
        result.error = "Deuteros command end or pointer effects are not owned";
        return result;
    }
    // The zero opcode returns through the interpreter and dispatcher. The
    // next caller is an unresolved external boundary, so no return is assumed.
    result.accepted = true;
    return result;
}

DeuterosAmigaTitleInitializerDispatcherReturnEonResult
DeuterosAmigaTitlePlanarCommandEonCompatibilityService::advance_initializer_dispatcher_return(
    const DeuterosAmigaTitleInitializerEonCheckpoint& initializer,
    const DeuterosAmigaTitlePlanarRunEonCheckpoint& run, const NativeRuntimeMemory& branch) {
    DeuterosAmigaTitleInitializerDispatcherReturnEonResult result;
    if (!initializer.generation || initializer.generation != run.generation
        || !initializer.title_action_candidate || !initializer.eon_branch_only
        || initializer.merged_into_observed_guest_state || initializer.original_command_bytes_observed
        || initializer.title_action_call_executed || initializer.gameplay_action_selection
        || initializer.selected_selector_index != 7 || initializer.selected_selector_identity != 4
        || initializer.selected_action_target != 0x20cfe || !initializer.eon_command_candidate
        || initializer.command_stream_address != stream_address || initializer.command_stream_bytes != 11
        || initializer.command_stream_sha256 != command_stream_sha256
        || initializer.command_opcode != 0x20 || initializer.command_opcode_address != stream_address
        || initializer.command_call_address != 0x1fac2 || initializer.command_call_target != 0x1fbe6
        || initializer.local_return_address != 0x20d04) {
        result.error = "Deuteros dispatcher return requires the detached initializer route";
        return result;
    }
    // Revalidate the terminal opcode even when the coordinator has already
    // recorded that it reached this boundary.
    auto terminal_run = run;
    terminal_run.command_end_reached = false;
    const auto end = finish_command_stream(terminal_run, branch);
    const auto selector = read_be16(branch, 0x13006);
    const auto base = read_be32(branch, 0x1f97c);
    const auto table_word = read_be16(branch, 0x1c674);
    if (!end.accepted) { result.error = end.error; return result; }
    if (!selector || *selector != 0) { result.error = "Initializer selector is not owned zero"; return result; }
    if (!base || *base != 0x1c482 || !table_word || *table_word != 0x0800) {
        result.error = "Initializer dispatcher table is not owned"; return result;
    }
    if (!matches_hash(branch, 0x20e18, 0x52,
            "6de68afbef20846f036e9a3a886a275306820fa0c4081fdba060f7d1499a8992")) {
        result.error = "Initializer code is not owned";
        return result;
    }
    // $1fbae restores the original D0 longword, then RTS returns to
    // $20e70. MOVE.W immediately replaces the low word and ADDI.W adds $a0.
    result.restored_d0 = 0xf9;
    result.next_d0 = (result.restored_d0 & 0xffff0000U) | ((*selector + 0xa0U) & 0xffffU);
    result.accepted = true;
    return result;
}

} // namespace eon
