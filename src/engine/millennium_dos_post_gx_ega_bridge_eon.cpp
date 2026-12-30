#include "engine/millennium_dos_post_gx_ega_bridge_eon.hpp"

#include "data/sha256.hpp"
#include "engine/millennium_dos_map_high_gx_geometry.hpp"
#include "engine/millennium_dos_base_status_gx.hpp"
#include "engine/millennium_dos_energy_gx.hpp"
#include "engine/millennium_dos_research_status_sprite_geometry.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

#include <bit>
#include <stdexcept>
#include <tuple>

namespace eon {
namespace {
bool overlaps(const std::uint32_t a, const std::uint32_t size_a,
    const std::uint32_t b, const std::uint32_t size_b) {
    return a < b + size_b && b < a + size_a;
}
}

MillenniumDosPostGxEgaBridgeResult MillenniumDosPostGxEgaBridgeEon::execute(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> driver_bytes,
    const MillenniumDosVideoDriverEonCheckpoint& driver,
    const MillenniumDosPostGxCallerPreparationCheckpoint& caller,
    const MillenniumDosPostGxRecordRenderCheckpoint& render,
    const MillenniumDosParagraphAllocation& scratch, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxEgaBridgeResult result;
    const auto high = caller.research_status ? std::nullopt
        : millennium_dos_map_or_base_status_gx_geometry(caller.index);
    const auto research = caller.research_status
        ? millennium_dos_research_status_sprite_geometry(caller.index) : std::nullopt;
    const bool probe = render.base_direct && (caller.index == 0x7c || caller.index == 0x7d);
    const auto energy = caller.energy_direct ? millennium_dos_energy_gx_geometry(caller.index) : std::nullopt;
    const auto reject = [&result](const char* reason) { result.error = reason; return result; };
    if (!caller.generation || !caller.game_segment || !caller.eon_owned
        || caller.original_execution_observed || caller.index != render.index || caller.energy_direct != render.energy_direct
        || caller.research_status != render.research_status
        || (caller.research_status && (!research || caller.energy_direct))
        || (caller.energy_direct && !energy)
        || (caller.index > 11 && caller.index != 12 && caller.index != 13 && caller.index != 14 && caller.index != 15
            && caller.index != 0x6e && caller.index != 0x65 && caller.index != 0x71
            && (caller.index < 40 || caller.index > 55) && !high && !energy && !research) || caller.ax != 6
        || caller.next_call != 0x5b82 || caller.next_target != 0x0124
        || render.generation != caller.generation || render.game_segment != caller.game_segment
        || !render.eon_owned || render.original_execution_observed
        || render.next_address != ((energy || probe || research) ? 0x5b08 : 0x5b3a)
        || !((caller.index == 0 && render.width == 33 && render.height == 240 && render.plane_stride == 1980)
            || (((caller.index >= 1 && caller.index <= 15) || caller.index == 0x6e) && render.width == 167
                && render.height == 320 && render.plane_stride == 13360)
            || (caller.index == 0x71 && render.width == 167 && render.height == 320 && render.plane_stride == 13360)
            || (caller.index == 0x65 && render.width == 97 && render.height == 288 && render.plane_stride == 6984)
            || ((caller.index >= 40 && caller.index <= 55)
                && render.width == 7 && render.height == 85 && render.plane_stride == 154)
            || (energy && render.width == energy->rows && render.height == energy->columns
                && render.plane_stride == energy->plane_stride())
            || (high && render.width == high->rows && render.height == high->columns
                && render.plane_stride == high->plane_stride())
            || (research && render.width == research->rows && render.height == research->columns
                && render.plane_stride == research->plane_stride()))
        || !render.decoded_segment || !render.planar_segment
        || driver.driver_kind != MillenniumDosVideoDriverKind::ega640 || !driver.load_segment
        || !driver.exact_leaf_hash_admitted || !driver.driver_bytes_loaded
        || !driver.eon_owned_vector_installed || driver.interrupt_number != 0x91
        || driver.vector_segment != driver.load_segment || driver.vector_offset != 0
        || scratch.generation != caller.generation || !scratch.allocation_id || !scratch.segment
        || scratch.paragraph_count != 0x100
        || scratch.provenance != MillenniumDosParagraphProvenance::native_compatibility_arena
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
    {
        result.error = "EGA bridge is detached from the owned caller, render or scratch allocation"
            " index=" + std::to_string(caller.index) + "/" + std::to_string(render.index)
            + " geometry=" + std::to_string(render.width) + "x" + std::to_string(render.height)
            + "/" + std::to_string(render.plane_stride)
            + " caller=" + std::to_string(caller.ax) + "/" + std::to_string(caller.next_call)
            + "/" + std::to_string(caller.next_target)
            + " scratch=" + std::to_string(scratch.generation) + "/" + std::to_string(scratch.paragraph_count)
            + " generation=" + std::to_string(caller.generation) + "/" + std::to_string(render.generation);
        return result;
    }

    const auto scratch_linear = static_cast<std::uint32_t>(scratch.segment) * 16U;
    const auto intersects = [&](const std::uint16_t segment, const std::uint32_t size) {
        return overlaps(scratch_linear, 4096U, static_cast<std::uint32_t>(segment) * 16U, size);
    };
    if (scratch_linear < 0x500U || scratch_linear + 4096U > 0x100000U
        || intersects(caller.game_segment, 65536U) || intersects(driver.load_segment, 4632U)
        || intersects(render.decoded_segment, 65536U) || intersects(render.planar_segment, 64016U))
        return reject("EGA bridge scratch allocation overlaps owned media or game state");

    try {
        const auto profile = parse_millennium_dos_video_driver(driver_bytes,
            MillenniumDosVideoDriverKind::ega640);
        if (profile.function_six_address != 0x08a6)
            return reject("EGA function-six entry differs from its admitted profile");
        const auto byte = [&](const std::uint16_t segment, const std::uint16_t offset) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
            if (!value) throw std::runtime_error("EGA bridge requires initialized owned byte "
                + std::to_string(segment) + ":" + std::to_string(offset));
            return *value;
        };
        const auto word = [&](const std::uint16_t segment, const std::uint16_t offset) {
            if (offset == 0xffffU) throw std::runtime_error("EGA bridge word wraps");
            return static_cast<std::uint16_t>(byte(segment, offset)
                | (static_cast<unsigned>(byte(segment, static_cast<std::uint16_t>(offset + 1U))) << 8U));
        };
        const auto match = [&](const std::uint16_t segment, const std::span<const std::uint8_t> image,
            const std::uint16_t address, const std::size_t file_offset, const std::size_t size) {
            if (file_offset + size > image.size()) return false;
            for (std::size_t i = 0; i < size; ++i)
                if (byte(segment, static_cast<std::uint16_t>(address + i)) != image[file_offset + i])
                    return false;
            return true;
        };
        const auto game_segment = caller.game_segment;
        const auto driver_segment = driver.load_segment;
        const auto descriptor = static_cast<std::uint16_t>(research
            ? 0x5916U + 4U * (caller.index - 0x7dU) : probe
            ? (caller.index == 0x7c ? 0x5902U : 0x5906U) : energy
            ? (caller.index == 0x89 ? 0x5ae9U : 0x5aedU) : 0x55b0U + caller.index * 6U);
        if ((caller.index == 11 && (word(game_segment, descriptor) != 0
                || word(game_segment, static_cast<std::uint16_t>(descriptor + 2U)) != 33
                || word(game_segment, static_cast<std::uint16_t>(descriptor + 4U)) != 3
                || word(game_segment, 0x4109) != 3))
            || ((caller.index == 12 || caller.index == 13) && (word(game_segment, descriptor) != 0
                || word(game_segment, static_cast<std::uint16_t>(descriptor + 2U)) != 33
                || word(game_segment, static_cast<std::uint16_t>(descriptor + 4U)) != 1
                || word(game_segment, 0x4109) != 1))
            || (caller.index == 0x6e && (word(game_segment, descriptor) != 0
                || word(game_segment, static_cast<std::uint16_t>(descriptor + 2U)) != 33
                || word(game_segment, static_cast<std::uint16_t>(descriptor + 4U)) != 2
                || word(game_segment, 0x4109) != 2))
            || ((caller.index == 0x65 || caller.index == 0x71) && (word(game_segment, descriptor) != (caller.index == 0x65 ? 16 : 0)
                || word(game_segment, static_cast<std::uint16_t>(descriptor + 2U)) != (caller.index == 0x65 ? 35 : 33)
                || word(game_segment, static_cast<std::uint16_t>(descriptor + 4U)) != 1
                || word(game_segment, 0x4109) != 1))
            || (energy && (word(game_segment, descriptor) != energy->x
                || word(game_segment, static_cast<std::uint16_t>(descriptor + 2U)) != energy->y
                || word(game_segment, 0x4109) != 3))
            || (high && (word(game_segment, descriptor) != high->x
                || word(game_segment, static_cast<std::uint16_t>(descriptor + 2U)) != high->y
                || (!probe && word(game_segment, static_cast<std::uint16_t>(descriptor + 4U)) != 0)))
            || (research && (word(game_segment, descriptor) != research->x
                || word(game_segment, static_cast<std::uint16_t>(descriptor + 2U)) != research->y))
            || word(0, 0x0244) != 0 || word(0, 0x0246) != driver_segment
            || !match(game_segment, game, 0x0124, 0x24, 13)
            || !match(game_segment, game, 0x5b3a, 0x5a3a, 0x4b)
            || !match(driver_segment, driver_bytes, 0, 0, 0x13)
            || !match(driver_segment, driver_bytes, 0x027a, 0x027a, 0x21)
            || !match(driver_segment, driver_bytes, 0x0678, 0x0678, 0x1f)
            || !match(driver_segment, driver_bytes, 0x08a6, 0x08a6, 0xb3)
            || word(game_segment, 0x4354) != 0x4348 || word(game_segment, 0x4356) != game_segment
            || word(game_segment, 0x4348) != render.width || word(game_segment, 0x434a) != render.height
            || word(game_segment, 0x434c) != 0 || word(game_segment, 0x434e) != render.planar_segment
            || word(game_segment, 0x435a) != word(game_segment, static_cast<std::uint16_t>(descriptor + 2U))
            || word(game_segment, 0x435c) != word(game_segment, descriptor)
            || word(game_segment, 0x4364) != render.height
            || byte(game_segment, 0x55ae) != 0 || byte(driver_segment, 0x008a) != 1)
            return reject("EGA bridge code, vector or descriptor differs from owned state");

        // Both admitted descriptors fit within the function-six clipping bounds.

        // A separate 4 KiB scratch allocation supplies the host stack. The
        // caller CALL, wrapper's five pushes, INT frame and dispatch CALL
        // consume twenty bytes. No original BP or stack depth is asserted.
        constexpr std::uint16_t scratch_sp = 0x1000;
        constexpr std::uint16_t entry_sp = scratch_sp - 20U;
        MillenniumDosVideoFunctionSixEgaRegisterSelectSession select(
            driver_bytes, game_segment, 0x4354, scratch.segment, entry_sp);
        auto attribute = *select.byte_boundary();
        attribute.value = byte(attribute.es, attribute.offset);
        select.observe_attribute_byte(attribute);
        // OR AH,AH defines arithmetic flags. IF is set by the ISR's STI,
        // DF is cleared by CLD, and undefined AF is zero by Eon policy.
        auto flags = *select.flags_boundary();
        flags.value = static_cast<std::uint16_t>(0x0202U
            | (attribute.value == 0 ? 0x40U : 0U)
            | (attribute.value & 0x80U)
            | ((std::popcount(attribute.value) & 1) == 0 ? 4U : 0U));
        select.observe_flags_push(flags);
        const auto selected = *select.outcome();
        MillenniumDosVideoFunctionSixEgaPrepareSession prepare(driver_bytes, selected,
            game_segment, 0x4354, driver_segment, driver_segment, scratch.segment, entry_sp);
        while (const auto boundary = prepare.boundary()) {
            auto read = *boundary;
            read.value = word(read.segment, read.offset);
            if (read.width == MillenniumDosVideoFunctionSixEgaReadWidth::far_pointer)
                read.far_segment = word(read.segment, static_cast<std::uint16_t>(read.offset + 2U));
            prepare.observe_read(read);
        }
        const auto prepared = *prepare.outcome();
        if (prepared.source_segment != render.planar_segment || prepared.source_buffer_offset != 0
            || prepared.source_height != render.width || prepared.source_width != render.height)
            return reject("EGA bridge prepared source differs from the owned render");
        MillenniumDosVideoFunctionSixEgaAddressCallSession address(driver_bytes, prepared);
        address.observe_call_push(*address.call_boundary());
        address.observe_helper_ret(*address.ret_boundary());
        const auto address_call = *address.outcome();
        const auto ax = static_cast<std::uint16_t>((address_call.registers.final_ax & 0xff00U)
            | byte(game_segment, 0x4358));
        MillenniumDosVideoFunctionSixEgaLookupSession lookup(driver_bytes, ax, 0x4354,
            prepared.multiply_stride_high, {driver_segment}, scratch.segment,
            static_cast<std::uint16_t>(entry_sp - 8U));
        lookup.observe_call_push(*lookup.call_boundary());
        auto threshold = *lookup.threshold_boundary();
        threshold.value = byte(threshold.ds.value, threshold.offset);
        lookup.observe_byte_read(threshold);
        if (lookup.state() == MillenniumDosVideoFunctionSixEgaLookupState::awaiting_bx_push) {
            lookup.observe_bx_push(*lookup.stack_boundary());
            auto xlat = *lookup.xlat_boundary();
            xlat.value = byte(xlat.ds.value, xlat.offset);
            lookup.observe_byte_read(xlat);
            while (const auto table = lookup.table_boundary()) {
                auto read = *table;
                read.value = word(read.ds.value, read.offset);
                lookup.observe_table_read(read);
            }
            lookup.observe_stack_effect(*lookup.stack_boundary());
        }
        lookup.observe_stack_effect(*lookup.stack_boundary());
        const auto looked_up = *lookup.outcome();
        MillenniumDosVideoFunctionSixEgaAlignmentSession alignment(driver_bytes, looked_up,
            game_segment, 0x4354, driver_segment, address_call.registers.final_di);
        while (const auto boundary = alignment.boundary()) {
            auto read = *boundary;
            read.value = byte(read.es, read.offset);
            alignment.observe_read(read);
        }
        if (research && alignment.outcome()->endpoint
                == MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary
            && !research->aligned())
            return reject("Research aligned EGA route with partial first mask is unsupported");
        result.outcome = MillenniumDosPostGxEgaBridgeOutcome{caller.generation, game_segment,
            driver_segment, scratch, scratch_sp, entry_sp, selected, prepared, address_call,
            looked_up, *alignment.outcome(), true, false, std::nullopt, render.width, std::nullopt};
        if (alignment.outcome()->endpoint == MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::unaligned_route) {
            auto scratch_memory = memory;
            NativeRuntimeEffectBatch frame{"millennium-record-unaligned-frame", true, {}};
            const auto put = [&](const std::uint16_t segment, const std::uint16_t offset,
                                 const MemoryTransferElementWidth width, const std::uint16_t value) {
                frame.effects.push_back({frame.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, segment, offset}, width,
                    NativeRuntimeByteOrder::little_endian, value});
            };
            const auto sp = looked_up.final_sp;
            put(scratch.segment, sp, MemoryTransferElementWidth::word, word(game_segment, 0x4364));
            put(scratch.segment, sp + 2U, MemoryTransferElementWidth::word, prepared.source_segment);
            put(scratch.segment, sp + 4U, MemoryTransferElementWidth::word, prepared.width_groups);
            put(scratch.segment, sp + 6U, MemoryTransferElementWidth::word, selected.flags_push.value);
            put(driver_segment, 0x01c3, MemoryTransferElementWidth::word, prepared.image_byte_count_low);
            put(driver_segment, 0x01c5, MemoryTransferElementWidth::byte, alignment.outcome()->first_mask_write->value);
            put(driver_segment, 0x01c6, MemoryTransferElementWidth::byte, alignment.outcome()->second_mask_write->value);
            const auto applied = scratch_memory.apply(frame);
            if (!applied.accepted) throw std::runtime_error(applied.error);
            result.outcome->sprite_unaligned = MillenniumDosEgaUnalignedEntrySession::derive(
                driver_bytes, scratch_memory, driver_segment, game_segment, 0x4354, scratch.segment,
                sp, looked_up.final_dx, alignment.outcome()->final_di, looked_up.final_ax,
                selected.flags_push.value, prepared, *alignment.outcome(), true, true);
        }
        return result;
    } catch (const std::exception& exception) {
        result.outcome.reset();
        result.error = exception.what();
        return result;
    }
}

MillenniumDosPostGxEgaBridgeResult MillenniumDosPostGxEgaBridgeEon::execute_sprite(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> driver_bytes,
    const MillenniumDosVideoDriverEonCheckpoint& driver,
    const MillenniumDosPostGxSequenceCheckpoint& caller,
    const MillenniumDosParagraphAllocation& scratch, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxEgaBridgeResult result;
    const auto reject = [&result](const char* reason) { result.error = reason; return result; };
    if (!caller.generation || !caller.game_segment || !caller.eon_owned || caller.original_execution_observed
        || (caller.next_instruction != 0x6b0f && caller.next_instruction != 0x5d7f)
        || caller.next_target != 0x0124 || caller.ax != 6
        || caller.helper_segment != caller.game_segment || caller.helper_offset != 0x6a62
        || driver.driver_kind != MillenniumDosVideoDriverKind::ega640 || !driver.load_segment
        || !driver.exact_leaf_hash_admitted || !driver.driver_bytes_loaded
        || !driver.eon_owned_vector_installed || driver.interrupt_number != 0x91
        || driver.vector_segment != driver.load_segment || driver.vector_offset != 0
        || scratch.generation != caller.generation || !scratch.allocation_id || !scratch.segment
        || scratch.paragraph_count != 0x100
        || scratch.provenance != MillenniumDosParagraphProvenance::native_compatibility_arena
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Sprite EGA bridge is detached from its caller or driver");
    const auto scratch_linear = static_cast<std::uint32_t>(scratch.segment) * 16U;
    if (scratch_linear < 0x500U || scratch_linear + 4096U > 0x100000U
        || overlaps(scratch_linear, 4096U, static_cast<std::uint32_t>(caller.game_segment) * 16U, 65536U)
        || overlaps(scratch_linear, 4096U, static_cast<std::uint32_t>(driver.load_segment) * 16U, 4632U))
        return reject("Sprite EGA scratch overlaps owned code");
    try {
        static_cast<void>(parse_millennium_dos_video_driver(driver_bytes, MillenniumDosVideoDriverKind::ega640));
        const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
            const auto value = memory.read_dos_owned_byte(segment, offset);
            if (!value) throw std::runtime_error("Sprite EGA input is not owned");
            return *value;
        };
        const auto word = [&](std::uint16_t segment, std::uint16_t offset) {
            if (offset == 0xffffU) throw std::runtime_error("Sprite EGA word wraps");
            return static_cast<std::uint16_t>(byte(segment, offset)
                | (static_cast<unsigned>(byte(segment, offset + 1U)) << 8U));
        };
        const auto game_segment = caller.game_segment, driver_segment = driver.load_segment;
        if (word(0, 0x0244) != 0 || word(0, 0x0246) != driver_segment || byte(driver_segment, 0x008a) != 1)
            return reject("Sprite EGA vector or driver state differs");
        for (const auto& [segment, address, image, offset, size] : {
            std::tuple{game_segment, 0x0124U, game, 0x24U, 13U},
            std::tuple{game_segment, caller.next_instruction == 0x5d7f ? 0x5d7cU : 0x6b0cU,
                game, caller.next_instruction == 0x5d7f ? 0x5c7cU : 0x6a0cU, 6U},
            std::tuple{driver_segment, 0U, driver_bytes, 0U, 0x13U},
            std::tuple{driver_segment, 0x027aU, driver_bytes, 0x027aU, 0x21U},
            std::tuple{driver_segment, 0x0678U, driver_bytes, 0x0678U, 0x1fU},
            std::tuple{driver_segment, 0x08a6U, driver_bytes, 0x08a6U, 0xb3U}})
            for (unsigned i = 0; i < size; ++i)
                if (byte(segment, static_cast<std::uint16_t>(address + i)) != image[offset + i])
                    return reject("Sprite EGA caller or driver code changed");
        // A separate 4 KiB scratch allocation supplies the host stack. The
        // caller CALL, wrapper's five pushes, INT frame and dispatch CALL
        // consume twenty bytes. No original BP or stack depth is asserted.
        constexpr std::uint16_t scratch_sp = 0x1000;
        constexpr std::uint16_t entry_sp = scratch_sp - 20U;
        MillenniumDosVideoFunctionSixEgaRegisterSelectSession select(
            driver_bytes, game_segment, 0x6a62, scratch.segment, entry_sp);
        auto attribute = *select.byte_boundary();
        attribute.value = byte(attribute.es, attribute.offset);
        select.observe_attribute_byte(attribute);
        // OR AH,AH defines arithmetic flags. IF is set by the ISR's STI,
        // DF is cleared by CLD, and undefined AF is zero by Eon policy.
        auto flags = *select.flags_boundary();
        flags.value = static_cast<std::uint16_t>(0x0202U
            | (attribute.value == 0 ? 0x40U : 0U)
            | (attribute.value & 0x80U)
            | ((std::popcount(attribute.value) & 1) == 0 ? 4U : 0U));
        select.observe_flags_push(flags);
        const auto selected = *select.outcome();
        MillenniumDosVideoFunctionSixEgaPrepareSession prepare(driver_bytes, selected,
            game_segment, 0x6a62, driver_segment, driver_segment, scratch.segment, entry_sp);
        while (const auto boundary = prepare.boundary()) {
            auto read = *boundary;
            read.value = word(read.segment, read.offset);
            if (read.width == MillenniumDosVideoFunctionSixEgaReadWidth::far_pointer)
                read.far_segment = word(read.segment, static_cast<std::uint16_t>(read.offset + 2U));
            prepare.observe_read(read);
        }
        const auto prepared = *prepare.outcome();
        MillenniumDosVideoFunctionSixEgaAddressCallSession address(driver_bytes, prepared);
        address.observe_call_push(*address.call_boundary());
        address.observe_helper_ret(*address.ret_boundary());
        const auto address_call = *address.outcome();
        const auto ax = static_cast<std::uint16_t>((address_call.registers.final_ax & 0xff00U)
            | byte(game_segment, 0x6a66));
        MillenniumDosVideoFunctionSixEgaLookupSession lookup(driver_bytes, ax, 0x6a62,
            prepared.multiply_stride_high, {driver_segment}, scratch.segment,
            static_cast<std::uint16_t>(entry_sp - 8U));
        lookup.observe_call_push(*lookup.call_boundary());
        auto threshold = *lookup.threshold_boundary();
        threshold.value = byte(threshold.ds.value, threshold.offset);
        lookup.observe_byte_read(threshold);
        if (lookup.state() == MillenniumDosVideoFunctionSixEgaLookupState::awaiting_bx_push) {
            lookup.observe_bx_push(*lookup.stack_boundary());
            auto xlat = *lookup.xlat_boundary();
            xlat.value = byte(xlat.ds.value, xlat.offset);
            lookup.observe_byte_read(xlat);
            while (const auto table = lookup.table_boundary()) {
                auto read = *table;
                read.value = word(read.ds.value, read.offset);
                lookup.observe_table_read(read);
            }
            lookup.observe_stack_effect(*lookup.stack_boundary());
        }
        lookup.observe_stack_effect(*lookup.stack_boundary());
        const auto looked_up = *lookup.outcome();
        MillenniumDosVideoFunctionSixEgaAlignmentSession alignment(driver_bytes, looked_up,
            game_segment, 0x6a62, driver_segment, address_call.registers.final_di);
        while (const auto boundary = alignment.boundary()) {
            auto read = *boundary;
            read.value = byte(read.es, read.offset);
            alignment.observe_read(read);
        }
        result.outcome = MillenniumDosPostGxEgaBridgeOutcome{caller.generation, game_segment,
            driver_segment, scratch, scratch_sp, entry_sp, selected, prepared, address_call,
            looked_up, *alignment.outcome(), true, false, std::nullopt, word(game_segment, 0x6a70), std::nullopt};
        if (alignment.outcome()->endpoint
            == MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary) {
            const auto flags_word = selected.flags_push.value;
            const auto branch_byte = (flags_word & 0x40U)
                ? std::optional<std::uint8_t>{byte(driver_segment, 0x0193)} : std::nullopt;
            const auto& masks = *alignment.outcome();
            MillenniumDosVideoFunctionSixEgaSetupSession setup(driver_bytes, masks, prepared,
                looked_up.final_dx, looked_up.final_sp, word(game_segment, 0x6a72),
                prepared.source_segment, prepared.width_groups, flags_word, flags_word, branch_byte,
                masks.first_mask_write->value, masks.second_mask_write->value);
            result.outcome->sprite_setup = setup.outcome();
        } else if (alignment.outcome()->endpoint
            == MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::unaligned_route) {
            // Materialize pending words in an isolated Eon scratch frame.
            auto scratch_memory = memory;
            NativeRuntimeEffectBatch frame{"millennium-sprite-unaligned-frame", true, {}};
            const auto put = [&](const std::uint16_t segment, const std::uint16_t offset,
                                 const MemoryTransferElementWidth width, const std::uint16_t value) {
                frame.effects.push_back({frame.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, segment, offset}, width,
                    NativeRuntimeByteOrder::little_endian, value});
            };
            const auto sp = looked_up.final_sp;
            put(scratch.segment, sp, MemoryTransferElementWidth::word, word(game_segment, 0x6a72));
            put(scratch.segment, static_cast<std::uint16_t>(sp + 2U), MemoryTransferElementWidth::word,
                prepared.source_segment);
            put(scratch.segment, static_cast<std::uint16_t>(sp + 4U), MemoryTransferElementWidth::word,
                prepared.width_groups);
            put(scratch.segment, static_cast<std::uint16_t>(sp + 6U), MemoryTransferElementWidth::word,
                selected.flags_push.value);
            put(driver_segment, 0x01c3, MemoryTransferElementWidth::word, prepared.image_byte_count_low);
            put(driver_segment, 0x01c5, MemoryTransferElementWidth::byte, alignment.outcome()->first_mask_write->value);
            put(driver_segment, 0x01c6, MemoryTransferElementWidth::byte, alignment.outcome()->second_mask_write->value);
            const auto applied = scratch_memory.apply(frame);
            if (!applied.accepted) throw std::runtime_error(applied.error);
            result.outcome->sprite_unaligned = MillenniumDosEgaUnalignedEntrySession::derive(
                driver_bytes, scratch_memory, driver_segment, game_segment, 0x6a62, scratch.segment,
                sp, looked_up.final_dx, alignment.outcome()->final_di, looked_up.final_ax,
                selected.flags_push.value, prepared, *alignment.outcome(), true);
        }
        return result;
    } catch (const std::exception& exception) {
        result.outcome.reset();
        result.error = exception.what();
        return result;
    }
}

} // namespace eon
