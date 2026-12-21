#pragma once

#include "engine/deuteros_amiga_production_third_view_eon.hpp"
#include "engine/deuteros_amiga_production_status_types.hpp"
#include "engine/deuteros_amiga_production_order_eon.hpp"

namespace eon {

// $24baa subtracts in a word, $24bac multiplies unsigned, and
// $24bb6 adds the signed low word to A4, including the zero-index case.
[[nodiscard]] constexpr std::uint32_t deuteros_production_capacity_address(std::uint32_t pointer_word) {
    const auto index = static_cast<std::uint16_t>(pointer_word - 1U);
    const auto displacement = static_cast<std::uint16_t>(static_cast<std::uint32_t>(index) * 8U);
    return displacement & 0x8000U ? 0x197c2U - (0x10000U - displacement) : 0x197c2U + displacement;
}

// $24ca2 checks the pending panel before $24cba selects the status
// routine. The clear-bit routine scans the index table in source order.
// Resolve only up to the first service call; no graphics service is simulated.
[[nodiscard]] inline DeuterosAmigaProductionStatusPrefixEon
advance_deuteros_amiga_production_status_prefix(const DeuterosAmigaProductionThirdViewEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory,
    const DeuterosAmigaProductionOrderReceiptEon* order = nullptr) {
    using namespace deuteros_action_button_detail;
    using Boundary = DeuterosAmigaProductionStatusBoundaryEon;
    DeuterosAmigaProductionStatusPrefixEon result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.accepted || !previous.eon_decoded || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation
        || !previous.selection_sequence || !previous.host_event_count || previous.stop_before_address != 0x24ca2
        || previous.output_bytes != 1856 || previous.destination != graphics.display_base + 0x1800U
        || graphics.display_byte_count != 0x7d00 || read(memory, 0x1f168, 4) != graphics.display_base)
        return reject("Deuteros Production status lacks its owned previous view or display");
    if (order && (!order->accepted || !order->eon_applied || order->original_execution_observed
        || order->generation != graphics.generation || !order->selection_sequence || !order->host_event_count
        || order->stop_before_address != 0x24ca2 || (order->ordered_project != 5 && order->ordered_project != 6)
        || (order->ordered_team != 1 && order->ordered_team != 2)
        || read(memory, 0x19dc6, 2) != order->ordered_team || read(memory, 0x19dc9, 1) != order->ordered_project
        || ![&] {
            const auto progress = read(memory, 0x19dc8, 1);
            const auto packed = read(memory, 0x19decU + (order->ordered_project - 1U) / 2U, 1);
            if (!progress || !packed) return false;
            const auto saved = deuteros_production_saved_progress(order->ordered_project, *packed);
            return *progress == (saved ? saved : 1U) && (!saved || (order->ordered_project == 6 && saved <= 3));
        }() || read(memory, 0x222be, 1) != 1))
        return reject("Deuteros Production status lacks its owned order return");
    if (!matches(memory, 0x24ca2, 0x38, "3655ae9c442fe9e18ebee73ce1721ccdd5bb2a4a9d06fce59da9e66d0f3cf773"))
        return reject("Deuteros Production status caller $24ca2 differs or is unowned");
    if (!matches(memory, 0x24b60, 0x7c, "30f37b1dc3fc13afde23b427fefa34663cfc3cf10cc6b93a2e432ca5ff4d50fe"))
        return reject("Deuteros Production low status routine $24b60 differs or is unowned");
    constexpr std::string_view high_status_sha256 = "e313f6dd8c2f34cd2f6fb5ca3ab557f03549826bbbccef10a7b1657b93cd86af";
    static_assert(high_status_sha256.size() == 64);
    if (!matches(memory, 0x24bdc, 0x64, high_status_sha256))
        return reject("Deuteros Production high status routine $24bdc differs or is unowned");
    if (!matches(memory, 0x24b20, 0x40, "ecc05690d70dc3725bcc09453445d6799e9da576aecea46eaeda5492582c9e2c"))
        return reject("Deuteros Production status coordinate table $24b20 differs or is unowned");
    const auto pending = read(memory, 0x24e61, 1);
    if (!pending) return reject("Deuteros Production panel flag is unowned");
    result.generation = previous.generation;
    result.selection_sequence = order ? order->selection_sequence : previous.selection_sequence;
    result.host_event_count = order ? order->host_event_count : previous.host_event_count;
    if (*pending) {
        result.boundary = Boundary::pending_panel;
        result.stop_before_address = 0x24caa;
    } else {
        const auto pointer = read(memory, 0x19d1e, 4);
        if (!pointer || *pointer != 0x19dc6)
            return reject("Deuteros Production status pointer differs or is unowned");
        const auto word = read(memory, *pointer, 2);
        if (!word) return reject("Deuteros Production status pointer word is unowned");
        result.status_pointer = *pointer;
        if (*word & 0x8000U) {
            // $24be2 calls the high-branch palette service before the scan.
            result.boundary = Boundary::high_palette;
            result.stop_before_address = 0x24be2;
        } else {
            for (std::uint32_t slot = 0; slot < 32; ++slot) {
                const auto index = read(memory, 0x19e12U + slot * 2U, 2);
                if (!index) return reject("Deuteros Production status index is unowned");
                if (!*index) continue;
                if (*index > 32U) return reject("Deuteros Production status index exceeds the admitted records");
                const auto record = 0x19e54U + (*index - 1U) * 0x28U;
                const auto progress = read(memory, record + 2U, 1);
                if (!progress) return reject("Deuteros Production status progress is unowned");
                if (*progress < 100U) continue;
                const auto identity = read(memory, record, 1);
                if (!identity) return reject("Deuteros Production status identity is unowned");
                std::uint8_t color = 14;
                if (*identity != 0xffU) {
                    color = 12;
                    const auto kind = read(memory, record + 1U, 1);
                    if (!kind) return reject("Deuteros Production status kind is unowned");
                    bool matching_kind = !*kind;
                    if (*kind) {
                        const auto selected_kind = read(memory, 0x19d22, 1);
                        if (!selected_kind) return reject("Deuteros Production selected kind is unowned");
                        matching_kind = *kind == *selected_kind;
                    }
                    if (matching_kind) {
                        const auto capacity = read(memory, deuteros_production_capacity_address(*word), 1);
                        const auto required = read(memory, record + 3U, 1);
                        if (!capacity || !required)
                            return reject("Deuteros Production status capacity is unowned");
                        // $24bbe uses signed byte comparison (BGE).
                        color = (*required & 0x80U) || ((*capacity & 7U) >= *required) ? 10 : 13;
                    }
                }
                const auto coordinate = read(memory, 0x24b20, 2);
                if (!coordinate) return reject("Deuteros Production status coordinate is unowned");
                result.boundary = Boundary::first_color;
                result.stop_before_address = 0x24bc6;
                result.record = record;
                result.record_index = static_cast<std::uint16_t>(*index);
                result.coordinate = static_cast<std::uint16_t>(*coordinate);
                result.color_command = color;
                break;
            }
            if (result.boundary != Boundary::first_color) {
                // No eligible record: $24bda returns to the numeric caller.
                result.boundary = Boundary::numeric_caller;
                result.stop_before_address = 0x24cda;
            }
        }
    }
    result.eon_resolved = result.accepted = true;
    return result;
}

} // namespace eon
