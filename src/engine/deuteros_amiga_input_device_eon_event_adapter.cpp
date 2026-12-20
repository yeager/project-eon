#include "engine/deuteros_amiga_input_device_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <array>
#include <utility>

namespace eon {
namespace {

[[nodiscard]] std::optional<std::uint16_t> read_word(
    const NativeRuntimeMemory& memory, const std::uint32_t address) {
    const auto high = memory.read_byte({NativeRuntimeAddressSpace::linear,
        std::nullopt, address});
    const auto low = memory.read_byte({NativeRuntimeAddressSpace::linear,
        std::nullopt, address + 1U});
    if (!high || !low) return std::nullopt;
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(*high) << 8U) | *low);
}

[[nodiscard]] NativeRuntimeWriteEffect byte_write(
    const std::size_t order, const std::uint32_t address, const std::uint8_t value) {
    return {order, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value};
}

[[nodiscard]] NativeRuntimeWriteEffect word_write(
    const std::size_t order, const std::uint32_t address, const std::uint16_t value) {
    return {order, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, value};
}

// Eon host policy: physical US-QWERTY positions to the Amiga rawkey codes
// used by this callback's 0x00..0x4f translation-table route. This is not a
// recovered locale or user-control mapping.
[[nodiscard]] std::optional<std::uint16_t> amiga_rawkey_for_scancode(
    const std::uint16_t scancode) {
    constexpr std::array<std::uint16_t, 26> letters{
        0x20,0x35,0x33,0x22,0x12,0x23,0x24,0x25,0x17,0x26,0x27,0x28,0x37,
        0x36,0x18,0x19,0x10,0x13,0x21,0x14,0x16,0x34,0x11,0x32,0x15,0x31};
    if (scancode >= 4 && scancode <= 29) return letters[scancode - 4];
    if (scancode >= 30 && scancode <= 39)
        return static_cast<std::uint16_t>(scancode - 29); // 1..9, then 0=$0a
    switch (scancode) {
    case 53: return 0x00; // Grave
    case 45: return 0x0b; // Minus
    case 46: return 0x0c; // Equals
    case 49: return 0x0d; // Backslash
    case 47: return 0x1a; // Left bracket
    case 48: return 0x1b; // Right bracket
    case 51: return 0x29; // Semicolon
    case 52: return 0x2a; // Apostrophe
    case 54: return 0x38; // Comma
    case 55: return 0x39; // Period
    case 56: return 0x3a; // Slash
    case 42: return 0x41; // Backspace
    case 43: return 0x42; // Tab
    case 41: return 0x45; // Escape
    case 44: return 0x40; // Space
    case 40: return 0x44; // Return
    case 82: return 0x4c; // Up -> AK_UP
    case 81: return 0x4d; // Down -> AK_DN
    case 80: return 0x4f; // Left -> AK_LF
    case 79: return 0x4e; // Right -> AK_RT
    default: return std::nullopt;
    }
}

} // namespace

DeuterosAmigaInputDeviceEonResult
DeuterosAmigaInputDeviceEonCompatibilityService::submit_host_event(
    const DeuterosAmigaInputDeviceEonHostEvent& host_event,
    const std::span<const std::uint8_t> original_source_table,
    NativeRuntimeMemory& memory) {
    if (checkpoint_.state != DeuterosAmigaInputDeviceEonState::handler_registered
        || !checkpoint_.eon_handler_registered) {
        return reject("Deuteros Eon input event arrived before handler registration");
    }
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    using Disposition = DeuterosAmigaInputDeviceEonHostEventDisposition;
    const bool mouse_button_event = host_event.kind == Kind::mouse_button_down
        || host_event.kind == Kind::mouse_button_up;
    if (host_event.repeated
        || ((host_event.kind == Kind::physical_key_down || host_event.kind == Kind::physical_key_up)
            && !amiga_rawkey_for_scancode(host_event.physical_scancode))
        || (mouse_button_event && host_event.mouse_button != 1 && host_event.mouse_button != 3)) {
        auto ignored = DeuterosAmigaInputDeviceEonResult{true, {}, checkpoint_,
            Disposition::ignored_by_eon_mapping, 0, std::nullopt,
            std::nullopt, std::nullopt, std::nullopt, std::nullopt,
            std::nullopt};
        ignored.disposition = Disposition::ignored_by_eon_mapping;
        return ignored;
    }

    DeuterosAmigaInputDeviceEonInputEvent input_event;
    std::vector<NativeRuntimeWriteEffect> writes;
    auto disposition = Disposition::callback_returned_without_queue;
    std::optional<std::uint8_t> queued_byte;
    std::uint16_t pending_count_after = 0;
    std::uint32_t stop_before = 0;
    const auto sequence = next_host_event_sequence_;
    if (host_event.kind == Kind::physical_key_down || host_event.kind == Kind::physical_key_up) {
        const auto rawkey = *amiga_rawkey_for_scancode(host_event.physical_scancode);
        const bool released = host_event.kind == Kind::physical_key_up;
        input_event = {1, static_cast<std::uint16_t>(rawkey | (released ? 0x80U : 0U)),
            static_cast<std::uint16_t>(host_event.eon_qualifier & 0x0007U), 0, 0};
        const auto pending_count = read_word(memory, profile_.callback_pending_word_address);
        if (!pending_count) return reject("Deuteros Eon rawkey queue count is not owned");
        if (profile_.callback_source_table_byte_count != original_source_table.size()
            || to_hex(sha256(original_source_table)) != profile_.callback_source_table_sha256) {
            return reject("Deuteros Eon rawkey source table is not the verified original table");
        }
        writes.push_back(byte_write(1, profile_.callback_event_mirror_address, 1));
        writes.push_back(word_write(2, 0x1ee0e, input_event.qualifier));
        if (!released && input_event.code < 0x50 && *pending_count < profile_.callback_pending_limit) {
            const auto producer = evaluate_deuteros_amiga_title_callback_producer(
                profile_, {input_event.code, input_event.qualifier, *pending_count},
                original_source_table);
            const auto destination = producer.destination_address + producer.destination_offset;
            writes.push_back(byte_write(3, destination, producer.queued_byte));
            writes.push_back(word_write(4, profile_.callback_pending_word_address,
                producer.pending_count_after));
            queued_byte = producer.queued_byte;
            pending_count_after = producer.pending_count_after;
            disposition = Disposition::queued_rawkey;
        } else {
            pending_count_after = *pending_count;
        }
        stop_before = profile_.callback_address + 0xfaU;
    } else {
        input_event.event_class = 2;
        if (mouse_button_event) {
            input_event.code = static_cast<std::uint16_t>(host_event.mouse_button == 1 ? 0x68 : 0x69);
            if (host_event.kind == Kind::mouse_button_up) input_event.code |= 0x80U;
            input_event.qualifier = static_cast<std::uint16_t>(host_event.eon_qualifier & 0x6000U);
        } else if (host_event.kind == Kind::mouse_motion) {
            input_event.code = 0x00ff;
            input_event.qualifier = static_cast<std::uint16_t>(host_event.eon_qualifier & 0x6000U);
            input_event.mouse_x = host_event.mouse_x;
            input_event.mouse_y = host_event.mouse_y;
        } else {
            auto ignored = DeuterosAmigaInputDeviceEonResult{true, {}, checkpoint_,
                Disposition::ignored_by_eon_mapping, 0, std::nullopt,
                std::nullopt, std::nullopt, std::nullopt, std::nullopt,
                std::nullopt};
            ignored.disposition = Disposition::ignored_by_eon_mapping;
            return ignored;
        }
        const auto gate = memory.read_byte({NativeRuntimeAddressSpace::linear,
            std::nullopt, profile_.callback_second_event_gate_address});
        if (!gate) return reject("Deuteros Eon rawmouse callback gate is not owned");
        const auto callback = evaluate_deuteros_amiga_title_callback_second_event(
            profile_, {(*gate == 0), input_event.code, input_event.qualifier,
                input_event.mouse_x, input_event.mouse_y});
        writes.push_back(byte_write(1, profile_.callback_event_mirror_address, 2));
        if (callback.copied_words_written) {
            writes.push_back(word_write(2,
                profile_.callback_second_event_copy_destinations[0],
                callback.copied_word_values[0]));
            writes.push_back(word_write(3,
                profile_.callback_second_event_copy_destinations[1],
                callback.copied_word_values[1]));
            disposition = Disposition::stopped_before_unknown_service;
            stop_before = profile_.callback_second_event_service_address;
        } else if (callback.transformed_word_written) {
            writes.push_back(word_write(2, profile_.callback_second_event_transform_destination_address,
                callback.transformed_word_value));
            disposition = Disposition::wrote_rawmouse_state;
            stop_before = callback.next_address;
        } else {
            stop_before = callback.next_address;
        }
    }

    NativeRuntimeEffectBatch batch{
        "deuteros-amiga-input-device-eon-event-" + std::to_string(checkpoint_.generation)
            + "-" + std::to_string(sequence), true, std::move(writes)};
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    ++next_host_event_sequence_;
    ++checkpoint_.host_event_count;
    checkpoint_.sdl_event_mapping_installed = true;
    if (disposition == Disposition::queued_rawkey) ++checkpoint_.rawkey_queue_write_count;
    if (disposition == Disposition::wrote_rawmouse_state) ++checkpoint_.rawmouse_state_write_count;
    if (disposition == Disposition::stopped_before_unknown_service)
        ++checkpoint_.unknown_service_stop_count;
    checkpoint_.last_event_class = input_event.event_class;
    checkpoint_.last_event_code = input_event.code;
    checkpoint_.last_event_qualifier = input_event.qualifier;
    // Button messages carry a code and qualifier, whereas the callback's
    // coordinate copy belongs to the $ff motion message. Preserve the last
    // observed position across button transitions.
    if (host_event.kind == Kind::mouse_motion) {
        checkpoint_.last_mouse_x = input_event.mouse_x;
        checkpoint_.last_mouse_y = input_event.mouse_y;
    }
    if (input_event.event_class == 1) checkpoint_.pending_rawkey_count = pending_count_after;
    checkpoint_.stop_before_address = stop_before;
    auto result = DeuterosAmigaInputDeviceEonResult{true, {}, checkpoint_,
        Disposition::ignored_by_eon_mapping, 0, std::nullopt,
        std::nullopt, std::nullopt, std::nullopt, std::nullopt,
        std::nullopt};
    result.disposition = disposition;
    result.callback_stop_address = stop_before;
    result.queued_byte = queued_byte;
    return result;
}

} // namespace eon
