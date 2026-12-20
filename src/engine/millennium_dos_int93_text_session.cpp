#include "engine/millennium_dos_int93_text_session.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosInt93TextSession::MillenniumDosInt93TextSession(
    const std::span<const std::uint8_t> driver, const MillenniumDosTextDriverKind kind,
    MillenniumDosInt93InstallationObservation installation)
    : profile_(parse_millennium_dos_text_driver(driver, kind)),
      driver_bytes_(driver.begin(), driver.end()),
      driver_segment_(installation.loaded_driver_segment) {
    if (installation.loaded_driver_sha256 != profile_.sha256
        || installation.vector_segment != driver_segment_
        || installation.vector_offset != 0) {
        throw std::runtime_error("Millennium DOS INT 93h installation observation mismatch");
    }
}

MillenniumDosInt93TextOutcome MillenniumDosInt93TextSession::observe_call(
    const MillenniumDosInt93CallObservation& observation) {
    if (observation.sequence == 0 || observation.sequence <= last_sequence_
        || observation.ah >= profile_.handler_offsets.size()
        || observation.handler_segment != driver_segment_
        || observation.handler_offset != profile_.handler_offsets[observation.ah]) {
        throw std::runtime_error("Millennium DOS INT 93h handler observation mismatch");
    }

    MillenniumDosInt93TextOutcome outcome{
        .sequence = observation.sequence,
        .handler_offset = observation.handler_offset};
    const auto word_write = [&](const std::uint16_t offset, const std::uint16_t value) {
        outcome.writes.push_back({driver_segment_, offset, 2, value});
    };
    const auto byte_write = [&](const std::uint16_t offset, const std::uint8_t value) {
        outcome.writes.push_back({driver_segment_, offset, 1, value});
    };
    switch (observation.ah) {
    case 0:
    case 6:
        // Both hash-bound table entries target the shared RET at $0026.
        break;
    case 3:
        word_write(0x0020, observation.dx);
        break;
    case 4:
        byte_write(0x0024, observation.al);
        if (profile_.kind == MillenniumDosTextDriverKind::ega6) {
            word_write(0x0688, static_cast<std::uint16_t>(0x0608U
                + 8U * static_cast<std::uint16_t>(observation.al)));
        }
        break;
    case 5:
        byte_write(0x0025, observation.al);
        if (profile_.kind == MillenniumDosTextDriverKind::ega6) {
            word_write(0x068a, static_cast<std::uint16_t>(0x0608U
                + 8U * static_cast<std::uint16_t>(observation.al)));
        }
        break;
    case 7:
        word_write(0x0022, observation.current_cursor_word);
        break;
    case 8: {
        const auto next_page = static_cast<std::uint16_t>(
            observation.saved_page_word + profile_.page_stride);
        word_write(0x0022, next_page);
        word_write(0x0020, next_page);
        break;
    }
    case 9:
        word_write(0x0020, observation.saved_page_word);
        break;
    default:
        throw std::runtime_error("Unsupported Millennium DOS INT 93h text operation");
    }
    last_sequence_ = observation.sequence;
    return outcome;
}

MillenniumDosInt93EgaDrawOutcome MillenniumDosInt93TextSession::observe_ega_draw(
    const MillenniumDosInt93EgaDrawObservation& observation) {
    if (profile_.kind != MillenniumDosTextDriverKind::ega6
        || observation.sequence == 0 || observation.sequence <= last_sequence_
        || (observation.ah != 1 && observation.ah != 2)
        || observation.handler_segment != driver_segment_
        || observation.handler_offset != profile_.handler_offsets[observation.ah]) {
        throw std::runtime_error("Millennium DOS EG6 draw call identity mismatch");
    }

    MillenniumDosInt93EgaDrawOutcome outcome{
        .sequence = observation.sequence,
        .cursor_before = observation.cursor_word,
        .cursor_after = observation.cursor_word};
    if (observation.al < 0x20U) {
        outcome.control_character_skipped = true;
        last_sequence_ = observation.sequence;
        return outcome;
    }

    if (observation.graphics_controller_mode != 0
        || observation.graphics_controller_enable_set_reset != 0
        || observation.graphics_controller_data_rotate != 0
        || observation.graphics_controller_bit_mask != 0xffU) {
        throw std::runtime_error("Millennium DOS EG6 draw lacks the hash-bound EGA mode-$0e write contract");
    }

    const auto glyph_index = static_cast<std::uint16_t>(observation.al < 0x80U
        ? observation.al - 0x20U : observation.al - 0x25U);
    const auto glyph_offset = static_cast<std::uint16_t>(0x0058U + glyph_index * 16U);
    const bool outside_driver = static_cast<std::size_t>(glyph_offset) + 16U > profile_.byte_size;
    if (outside_driver != observation.owned_glyph_words.has_value()
        || observation.cursor_word > 15'438U) {
        throw std::runtime_error("Millennium DOS EG6 draw exceeds the admitted glyph or EGA plane");
    }
    const auto glyph_word = [&](std::size_t row) {
        if (observation.owned_glyph_words) return (*observation.owned_glyph_words)[row];
        const auto offset = static_cast<std::size_t>(glyph_offset) + row * 2U;
        return static_cast<std::uint16_t>(driver_bytes_[offset]
            | (static_cast<unsigned>(driver_bytes_[offset + 1U]) << 8U));
    };
    outcome.glyph_offset = glyph_offset;
    outcome.cursor_after = static_cast<std::uint16_t>(observation.cursor_word + 2U);
    outcome.driver_writes.push_back({driver_segment_, 0x0020, 2, outcome.cursor_after});

    const auto append_port = [&](const std::uint16_t port, const std::uint8_t value) {
        outcome.port_writes.push_back({port, value});
    };
    if (observation.ah == 1) {
        for (std::size_t row = 0; row < 8; ++row) {
            const auto raw_word = glyph_word(row);
            const auto source_mask = static_cast<std::uint16_t>(
                (raw_word << 8U) | (raw_word >> 8U));
            const auto row_offset = static_cast<std::uint16_t>(
                observation.cursor_word + row * 0x50U);
            for (std::size_t plane = 0; plane < 4; ++plane) {
                append_port(0x03c4, 0x02);
                append_port(0x03c5, static_cast<std::uint8_t>(1U << plane));
                const auto foreground = observation.foreground_plane_words[plane];
                const auto background = observation.background_plane_words[plane];
                const auto value = static_cast<std::uint16_t>(
                    (foreground & source_mask)
                    | (background & static_cast<std::uint16_t>(~source_mask)));
                outcome.plane_writes.push_back({static_cast<std::uint8_t>(plane),
                    row_offset, value});
            }
        }
    } else {
        append_port(0x03ce, 0x04);
        append_port(0x03c4, 0x02);
        append_port(0x03c5, 0x01);
        append_port(0x03cf, 0x00);
        for (std::size_t plane = 0; plane < 4; ++plane) {
            const auto mask = static_cast<std::uint8_t>(1U << plane);
            if (plane != 0) {
                append_port(0x03c5, mask);
                append_port(0x03cf, 0x00);
            }
            const auto color_mask = observation.foreground_plane_words[plane];
            for (std::size_t row = 0; row < 8; ++row) {
                const auto raw_word = glyph_word(row);
                const auto glyph_mask = static_cast<std::uint16_t>(
                    (raw_word << 8U) | (raw_word >> 8U));
                const auto existing = observation.read_plane0_words[row];
                const auto value = static_cast<std::uint16_t>(
                    (existing & static_cast<std::uint16_t>(~glyph_mask))
                    | (color_mask & glyph_mask));
                outcome.plane_writes.push_back({static_cast<std::uint8_t>(plane),
                    static_cast<std::uint16_t>(observation.cursor_word + row * 0x50U), value});
            }
        }
    }
    append_port(0x03c4, 0x02);
    append_port(0x03c5, 0x0f);
    last_sequence_ = observation.sequence;
    return outcome;
}

} // namespace eon
