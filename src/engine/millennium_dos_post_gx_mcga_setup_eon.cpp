#include "engine/millennium_dos_post_gx_mcga_setup_eon.hpp"

#include <stdexcept>
#include <map>
#include <algorithm>
#include "data/sha256.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

namespace eon {

MillenniumDosPostGxMcgaPrefix execute_millennium_dos_post_gx_mcga_sprite_prefix(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxSequenceCheckpoint& caller, const std::uint16_t driver_segment,
    const MillenniumDosParagraphAllocation& scratch, const NativeRuntimeMemory& memory) {
    if (!caller.generation || !caller.game_segment || !caller.eon_owned || caller.original_execution_observed
        || (caller.next_instruction != 0x6b0f && caller.next_instruction != 0x5d7f)
        || caller.next_target != 0x124 || caller.ax != 6 || caller.helper_segment != caller.game_segment
        || caller.helper_offset != 0x6a62 || !driver_segment || scratch.generation != caller.generation
        || !scratch.allocation_id || !scratch.segment || scratch.paragraph_count != 0x100
        || scratch.provenance != MillenniumDosParagraphProvenance::native_compatibility_arena
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        throw std::runtime_error("MCGA sprite lacks owned caller or scratch");
    static_cast<void>(parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::mcga));
    const auto base = static_cast<std::uint32_t>(scratch.segment) * 16U;
    const auto overlaps = [&](std::uint16_t segment, std::uint32_t size) {
        const auto start = static_cast<std::uint32_t>(segment) * 16U;
        return base < start + size && start < base + 4096U;
    };
    if (base < 0x500U || base + 4096U > 0x100000U
        || overlaps(caller.game_segment, 65536U) || overlaps(driver_segment, 4366U))
        throw std::runtime_error("MCGA sprite scratch overlaps owned code");
    const auto byte = [&](std::uint16_t seg, std::uint16_t off) {
        const auto value = memory.read_dos_owned_byte(seg, off);
        if (!value) throw std::runtime_error("MCGA sprite byte is not owned");
        return *value;
    };
    const auto word = [&](std::uint16_t seg, std::uint16_t off) {
        if (off == 0xffffU) throw std::runtime_error("MCGA sprite word wraps");
        return static_cast<std::uint16_t>(byte(seg, off) | (unsigned(byte(seg, off + 1U)) << 8U));
    };
    const auto match = [&](std::uint16_t seg, unsigned offset, std::span<const std::uint8_t> image) {
        for (unsigned i = 0; i < image.size(); ++i)
            if (byte(seg, static_cast<std::uint16_t>(offset + i)) != image[i])
                throw std::runtime_error("MCGA sprite code differs");
    };
    const auto g = caller.game_segment;
    if (word(0, 0x244) || word(0, 0x246) != driver_segment || byte(g, 0xda05) != 1)
        throw std::runtime_error("MCGA sprite vector or mode differs");
    const unsigned call = caller.next_instruction;
    match(g, 0x124, game.subspan(0x24, 13));
    match(g, call - 3U, game.subspan(call - 0x103U, 6));
    match(driver_segment, 0x705, driver.subspan(0x705, 0x6a));
    const auto width = word(g, 0x6a72);
    const auto available = static_cast<std::uint16_t>(0x140U - word(g, 0x6a6a));
    const auto clipped = std::min(width, available);
    if (!clipped || clipped >= 0x8000U) throw std::runtime_error("MCGA sprite clipping route is empty");
    const auto mode = byte(driver_segment, static_cast<std::uint16_t>(0xb0U + byte(g, 0x6a74)));
    MillenniumDosPostGxMcgaPrefix result;
    result.generation = caller.generation; result.game_segment = g; result.driver_segment = driver_segment;
    result.return_ip = static_cast<std::uint16_t>(call + 3U);
    result.effects = {"millennium-mcga-sprite-prefix-" + std::to_string(caller.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t seg, std::uint16_t off, MemoryTransferElementWidth width, unsigned value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, off}, width, NativeRuntimeByteOrder::little_endian, value});
    };
    if (clipped != width) put(g, 0x6a72, MemoryTransferElementWidth::word, clipped);
    put(driver_segment, 0x7b9, MemoryTransferElementWidth::byte, mode);
    auto private_memory = memory;
    const auto applied = private_memory.apply(result.effects);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    // The setup overwrites SI, DI and DX before using them.
    result.setup = execute_millennium_dos_post_gx_mcga_setup(driver,
        {6, 0x6a62, driver_segment, 0, 0, 0, g, g, scratch.segment, 0xfec}, private_memory);
    return result;
}

MillenniumDosPostGxMcgaPrefix execute_millennium_dos_post_gx_mcga_prefix(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxCallerPreparationCheckpoint& caller, const std::uint16_t driver_segment,
    const MillenniumDosParagraphAllocation& scratch, const NativeRuntimeMemory& memory) {
    static_cast<void>(parse_millennium_dos_video_driver(driver, MillenniumDosVideoDriverKind::mcga));
    if (game.size() != 54391 || to_hex(sha256(game))
        != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || !caller.generation || !caller.game_segment || caller.index >= 180 || caller.ax != 6
        || caller.next_call != 0x5b82 || caller.next_target != 0x0124 || !caller.eon_owned
        || caller.original_execution_observed || !driver_segment || scratch.generation != caller.generation
        || !scratch.allocation_id || !scratch.segment || scratch.paragraph_count != 0x100
        || scratch.provenance != MillenniumDosParagraphProvenance::native_compatibility_arena)
        throw std::runtime_error("MCGA prefix is detached from its caller or scratch");
    const auto byte = [&](std::uint16_t seg, std::uint16_t off) {
        const auto v = memory.read_dos_owned_byte(seg, off);
        if (!v) throw std::runtime_error("MCGA prefix byte is not owned");
        return *v;
    };
    const auto word = [&](std::uint16_t seg, std::uint16_t off) {
        if (off == 0xffffU) throw std::runtime_error("MCGA prefix word wraps");
        return static_cast<std::uint16_t>(byte(seg, off) | (unsigned(byte(seg, off + 1U)) << 8U));
    };
    const auto check = [&](std::uint16_t seg, std::span<const std::uint8_t> image,
        std::uint16_t addr, std::size_t offset, std::size_t count) {
        if (offset > image.size() || count > image.size() - offset) return false;
        for (std::size_t i = 0; i < count; ++i)
            if (byte(seg, static_cast<std::uint16_t>(addr + i)) != image[offset + i]) return false;
        return true;
    };
    const auto g = caller.game_segment, d = driver_segment;
    const auto start = static_cast<std::uint32_t>(scratch.segment) * 16U;
    const auto overlaps = [&](std::uint16_t segment, std::uint32_t size) {
        const auto base = static_cast<std::uint32_t>(segment) * 16U;
        return start < base + size && base < start + 4096U;
    };
    if (start < 0x500U || start + 4096U > 0x100000U || overlaps(g, 65536U)
        || overlaps(d, 4366U)) throw std::runtime_error("MCGA scratch overlaps owned code");
    if (word(0, 0x244) != 0 || word(0, 0x246) != d)
        throw std::runtime_error("MCGA vector differs");
    if (!check(g, game, 0x5b3a, 0x5a3a, 0x4b) || !check(g, game, 0x124, 0x24, 13))
        throw std::runtime_error("MCGA caller code differs");
    if (!check(d, driver, 0, 0, 0x13) || !check(d, driver, 0x705, 0x705, 0x6a))
        throw std::runtime_error("MCGA driver code differs");
    if (byte(g, 0x55ae) != 0) throw std::runtime_error("MCGA flag differs");
    const auto width = word(g, 0x4364);
    const auto available = static_cast<std::uint16_t>(0x140U - word(g, 0x435c));
    const auto clipped = available < width ? available : width;
    auto private_memory = memory;
    MillenniumDosPostGxMcgaPrefix result;
    result.generation = caller.generation;
    result.game_segment = g;
    result.driver_segment = d;
    result.effects = {"millennium-mcga-prefix-" + std::to_string(caller.generation)
        + "-" + std::to_string(caller.index) + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t seg, std::uint16_t off, MemoryTransferElementWidth w, unsigned value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, off}, w,
            NativeRuntimeByteOrder::little_endian, value});
    };
    if (clipped != width) put(g, 0x4364, MemoryTransferElementWidth::word, clipped);
    const auto mode_index = byte(g, 0x4366);
    const auto mode = byte(d, static_cast<std::uint16_t>(0xb0U + mode_index));
    put(d, 0x7b9, MemoryTransferElementWidth::byte, mode);
    const auto descriptor_segment = word(g, 0x4356);
    const auto descriptor_offset = word(g, 0x4354);
    const auto header_offset = descriptor_offset;
    const auto header_segment = descriptor_segment;
    const auto di = word(header_segment, static_cast<std::uint16_t>(header_offset + 2U));
    const auto si = word(header_segment, static_cast<std::uint16_t>(header_offset + 4U));
    const auto ds = word(header_segment, static_cast<std::uint16_t>(header_offset + 6U));
    if (clipped == 0 || clipped >= 0x8000U) throw std::runtime_error("MCGA empty or signed clipping route");
    const auto applied = private_memory.apply(result.effects);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    result.setup = execute_millennium_dos_post_gx_mcga_setup(driver,
        {di, 0x4354, d, 0, si, di, ds, g, scratch.segment, 0x0fec}, private_memory);
    return result;
}

MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome
execute_millennium_dos_post_gx_mcga_setup(const std::span<const std::uint8_t> driver,
    const MillenniumDosVideoFunctionSixMcgaRegisterSnapshot registers,
    const NativeRuntimeMemory& memory) {
    using State = MillenniumDosVideoFunctionSixMcgaRegisterSetupState;
    MillenniumDosVideoFunctionSixMcgaRegisterSetupSession session(driver, registers);
    std::uint64_t sequence = 0;
    const auto read = [&](std::uint16_t offset) {
        const auto value = memory.read_dos_owned_byte(registers.es, offset);
        if (!value) throw std::runtime_error("MCGA descriptor byte is not owned");
        return *value;
    };
    while (!session.outcome()) {
        std::uint16_t instruction = 0, field = 0;
        bool byte = false;
        switch (session.state()) {
        case State::awaiting_signed_multiply_operand: instruction = 0x073d; field = 0x0a; break;
        case State::awaiting_ax_addend: instruction = 0x0741; field = 0x0c; break;
        case State::awaiting_ah_byte: instruction = 0x0747; field = 6; byte = true; break;
        case State::awaiting_position_addend: instruction = 0x0755; field = 8; break;
        case State::awaiting_width_word: instruction = 0x0759; field = 0x10; break;
        case State::awaiting_height_word: instruction = 0x0764; field = 0x0e; break;
        case State::awaiting_final_byte: instruction = 0x076b; field = 4; byte = true; break;
        case State::before_helper_call:
            throw std::runtime_error("MCGA setup ended without an outcome");
        }
        const auto wide_offset = static_cast<std::uint32_t>(registers.bx) + field;
        if (wide_offset > (byte ? 0xffffU : 0xfffeU))
            throw std::runtime_error("MCGA descriptor read wraps");
        const auto offset = static_cast<std::uint16_t>(wide_offset);
        if (byte) {
            session.observe_byte_read({++sequence, instruction, registers.es, offset, read(offset)});
        } else {
            const auto value = static_cast<std::uint16_t>(read(offset)
                | (static_cast<unsigned>(read(static_cast<std::uint16_t>(offset + 1U))) << 8U));
            session.observe_word_read({++sequence, instruction, registers.es, offset, value});
        }
    }
    return *session.outcome();
}

MillenniumDosVideoFunctionSixMcgaHelperOutcome execute_millennium_dos_mcga_function_six_helper(
    const std::span<const std::uint8_t> driver,
    const MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome& setup,
    const NativeRuntimeMemory& memory) {
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        const auto value = memory.read_dos_owned_byte(segment, offset);
        if (!value) throw std::runtime_error("MCGA caller byte is not owned");
        return *value;
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t offset) {
        if (offset == 0xffffU) throw std::runtime_error("MCGA caller word wraps");
        return static_cast<std::uint16_t>(byte(segment, offset)
            | (static_cast<unsigned>(byte(segment, offset + 1U)) << 8U));
    };
    const auto& r = setup.final_registers;
    MillenniumDosVideoFunctionSixMcgaHelperSession helper(driver, r.ax, r.bx, r.dx,
        {r.ds}, {r.ss}, static_cast<std::uint16_t>(r.sp - 2U));
    std::uint64_t seq = 0;
    helper.observe_threshold({++seq, 0x0666, {r.ds}, 0x00ac, byte(r.ds, 0x00ac)});
    if (helper.state() == MillenniumDosVideoFunctionSixMcgaHelperState::awaiting_table_word_zero) {
        const auto offset = static_cast<std::uint16_t>((r.ax & 0x80U
            ? 0xff00U | (r.ax & 0xffU) : r.ax & 0xffU) * 4U + 0x80U);
        helper.observe_table_word({++seq, 0x0678, {r.ds}, offset, word(r.ds, offset)});
        const auto next = static_cast<std::uint16_t>(offset + 2U);
        helper.observe_table_word({++seq, 0x067a, {r.ds}, next, word(r.ds, next)});
        helper.observe_stack_word({++seq, 0x067d, {r.ss},
            static_cast<std::uint16_t>(r.sp - 4U), r.bx});
    }
    helper.observe_stack_word({++seq,
        static_cast<std::uint16_t>(helper.state() == MillenniumDosVideoFunctionSixMcgaHelperState::awaiting_ret
            && helper.stack_writes().empty() ? 0x0680 : 0x067e),
        {r.ss}, static_cast<std::uint16_t>(r.sp - 2U), 0x0772});
    if (!helper.outcome()) throw std::runtime_error("MCGA helper did not return");
    return *helper.outcome();
}

MillenniumDosVideoFunctionSixMcgaCallerOutcome execute_millennium_dos_post_gx_mcga_caller(
    const std::span<const std::uint8_t> driver,
    const MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome& setup,
    const NativeRuntimeMemory& memory, const std::uint16_t return_ip, const bool direction_flag) {
    const auto helper = execute_millennium_dos_mcga_function_six_helper(driver, setup, memory);
    return execute_millennium_dos_mcga_function_six_return(
        driver, setup, helper, memory, return_ip, direction_flag);
}

MillenniumDosVideoFunctionSixMcgaCallerOutcome execute_millennium_dos_mcga_function_six_return(
    const std::span<const std::uint8_t> driver,
    const MillenniumDosVideoFunctionSixMcgaRegisterSetupOutcome& setup,
    const MillenniumDosVideoFunctionSixMcgaHelperOutcome& helper,
    const NativeRuntimeMemory& memory, const std::uint16_t return_ip, const bool direction_flag) {
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        const auto value = memory.read_dos_owned_byte(segment, offset);
        if (!value) throw std::runtime_error("MCGA caller byte is not owned");
        return *value;
    };
    const auto& r = setup.final_registers;
    const auto& initial = setup.initial_registers;
    MillenniumDosVideoFunctionSixMcgaCallerSession caller(driver, setup, helper, direction_flag);
    std::uint64_t seq = 0;
    if (helper.carry) {
        caller.observe_stack_read({++seq, 0x07a0, {initial.ss}, initial.sp, return_ip});
    } else {
        constexpr std::uint16_t pops[]{0x0778, 0x0779, 0x077a, 0x077b, 0x077c};
        for (std::size_t i = 0; i < 5; ++i) {
            const auto& push = setup.stack_writes.at(4U - i);
            caller.observe_stack_read({++seq, pops[i], {initial.ss}, push.offset, push.value});
        }
        caller.observe_mode_byte({++seq, 0x077f, r.ds, 0x07b9, byte(r.ds, 0x07b9)}, driver);
        if (caller.state() == MillenniumDosVideoFunctionSixMcgaCallerState::awaiting_copy_return) {
            const auto endpoint = (setup.stack_writes.at(1).value & 1U) == 0 ? 0x079cU : 0x07b4U;
            caller.observe_stack_read({++seq, static_cast<std::uint16_t>(endpoint),
                {initial.ss}, initial.sp, return_ip});
        }
    }
    if (!caller.outcome()) throw std::runtime_error("MCGA copy return requires explicit loop endpoint");
    return *caller.outcome();
}

MillenniumDosPostGxMcgaCaller execute_millennium_dos_post_gx_mcga_next(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxMcgaPrefix& prefix, const NativeRuntimeMemory& memory) {
    if (!prefix.generation || !prefix.game_segment || !prefix.driver_segment
        || prefix.setup.initial_registers.cx != prefix.driver_segment
        || prefix.setup.initial_registers.es != prefix.game_segment
        || prefix.setup.initial_registers.sp != 0x0fec || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        throw std::runtime_error("MCGA caller is detached from prefix");
    // CALL $0124 at $5b82 returns to $5b85. The wrapper and dispatcher
    // restore their own frames before the function-six near RET.
    const auto ip = prefix.return_ip;
    auto outcome = execute_millennium_dos_post_gx_mcga_caller(driver, prefix.setup, memory, ip, false);
    return {prefix.generation, prefix.game_segment, prefix.driver_segment, std::move(outcome), prefix.return_ip};
}

MillenniumDosPostGxMcgaCopy execute_millennium_dos_post_gx_mcga_copy(
    const std::span<const std::uint8_t> driver, const MillenniumDosPostGxMcgaCaller& caller,
    NativeRuntimeMemory& memory) {
    if (!caller.generation || !caller.game_segment || !caller.driver_segment)
        throw std::runtime_error("MCGA copy lacks caller provenance");
    auto private_memory = memory;
    const auto return_ip = caller.return_ip;
    if (caller.outcome.caller_return_ip && *caller.outcome.caller_return_ip != return_ip)
        throw std::runtime_error("MCGA copy return differs from its owned caller");
    if (return_ip != 0x5b85 && return_ip != 0x6b12 && return_ip != 0x5d82)
        throw std::runtime_error("MCGA copy lacks an admitted return");
    MillenniumDosPostGxMcgaCopy result{caller.generation, caller.game_segment,
        caller.driver_segment, return_ip, 0, false};
    const auto& outcome = caller.outcome;
    if (outcome.copy_loop) {
        if (outcome.caller_return_ip != return_ip)
            throw std::runtime_error("MCGA copy return differs from caller");
        const auto copied = execute_millennium_dos_video_function_six_mcga_copy_loop(driver,
            *outcome.copy_loop, MillenniumDosRealModeAddressMapping::unwrapped_21_bit,
            private_memory, "millennium-mcga-copy-" + std::to_string(caller.generation)
                + "-" + std::to_string(memory.revision()));
        if (!copied.accepted) throw std::runtime_error(copied.error);
        result.bytes_written = copied.byte_write_count;
    } else if (outcome.overlay_registers) {
        const auto copied = execute_millennium_dos_post_gx_mcga_overlay(driver, outcome, private_memory,
            "millennium-mcga-overlay-" + std::to_string(caller.generation)
                + "-" + std::to_string(memory.revision()), return_ip);
        result.overlay = true;
        for (const auto& row : copied.loop.rows) result.bytes_written += row.byte_count;
    } else if (outcome.instruction_boundary != 0x07a0 || outcome.caller_return_ip != return_ip) {
        throw std::runtime_error("MCGA copy endpoint is unsupported");
    }
    memory = std::move(private_memory);
    return result;
}

MillenniumDosVideoFunctionSixMcgaOverlayCallOutcome execute_millennium_dos_post_gx_mcga_overlay(
    const std::span<const std::uint8_t> driver,
    const MillenniumDosVideoFunctionSixMcgaCallerOutcome& caller,
    NativeRuntimeMemory& memory, std::string batch_id, const std::uint16_t owned_return_ip) {
    using State = MillenniumDosVideoFunctionSixMcgaOverlayState;
    if (batch_id.empty() || !caller.overlay_registers || !caller.mode_read || owned_return_ip == 0)
        throw std::runtime_error("MCGA overlay requires owned registers and caller return");
    // The branch outcome has no return IP yet. The caller must attach its
    // separately owned return word before invoking this adapter.
    const auto& regs = *caller.overlay_registers;
    MillenniumDosVideoFunctionSixMcgaOverlayCallSession session(driver, caller);
    struct Write { std::uint16_t segment, offset; std::uint8_t value; };
    std::map<std::uint32_t, Write> writes;
    const auto key = [](std::uint16_t segment, std::uint16_t offset) {
        const auto address = (static_cast<std::uint32_t>(segment) << 4U) + offset;
        if (address >= 0x100000U) throw std::runtime_error("MCGA overlay requires unwrapped DOS address");
        return address;
    };
    const auto read = [&](std::uint16_t segment, std::uint16_t offset) {
        const auto address = key(segment, offset);
        if (const auto it = writes.find(address); it != writes.end()) return it->second.value;
        if (address >= 0xa0000U && address < 0xb0000U) {
            if (const auto bus = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
                return *bus;
        }
        const auto value = memory.read_dos_owned_byte(segment, offset);
        if (!value) throw std::runtime_error("MCGA overlay byte is not owned at "
            + std::to_string(segment) + ":" + std::to_string(offset));
        return *value;
    };
    auto si = regs.si, di = regs.di, sp = regs.sp, cx = regs.ax;
    auto rows = regs.bp;
    auto seq = caller.mode_read->sequence;
    while (session.state() != State::complete) {
        sp = static_cast<std::uint16_t>(sp - 2U);
        session.observe_stack_write({++seq, 0x07b6, regs.ss, sp, cx});
        writes.insert_or_assign(key(regs.ss, sp), Write{regs.ss, sp, static_cast<std::uint8_t>(cx)});
        const auto high = static_cast<std::uint16_t>(sp + 1U);
        writes.insert_or_assign(key(regs.ss, high), Write{regs.ss, high, static_cast<std::uint8_t>(cx >> 8U)});
        auto count = cx ? static_cast<std::uint32_t>(cx) : 65536U;
        while (count--) {
            const auto source = read(regs.ds, si);
            session.observe_source_read({++seq, 0x07b7, regs.ds, si, source});
            si = static_cast<std::uint16_t>(si + (regs.direction_flag ? 0xffffU : 1U));
            const auto dest = read(regs.es, di);
            session.observe_destination_read({++seq, 0x07b8, regs.es, di, dest});
            const auto value = static_cast<std::uint8_t>(source | dest);
            session.observe_destination_write({++seq, 0x07b8, regs.es, di, value});
            writes.insert_or_assign(key(regs.es, di), Write{regs.es, di, value});
            di = static_cast<std::uint16_t>(di + 1U);
        }
        di = static_cast<std::uint16_t>(di + regs.dx);
        si = static_cast<std::uint16_t>(si + regs.bx);
        const auto popped = static_cast<std::uint16_t>(read(regs.ss, sp)
            | (static_cast<unsigned>(read(regs.ss, static_cast<std::uint16_t>(sp + 1U))) << 8U));
        session.observe_stack_read({++seq, 0x07c2, regs.ss, sp, popped});
        cx = popped;
        sp = static_cast<std::uint16_t>(sp + 2U);
        if (--rows == 0) break;
    }
    session.observe_caller_return({++seq, 0x07c6, regs.ss, regs.sp, owned_return_ip});
    NativeRuntimeEffectBatch batch{std::move(batch_id), true, {}};
    for (const auto& [address, write] : writes) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, write.segment, write.offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, write.value});
        if (address >= 0xa0000U && address < 0xb0000U) {
            if (write.segment != 0xa000U) {
                batch.effects.push_back({batch.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::dos_segmented, 0xa000, address - 0xa0000U},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, write.value});
            }
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, write.value});
        }
    }
    auto result = *session.outcome();
    const auto applied = memory.apply(batch);
    if (!applied.accepted) throw std::runtime_error(applied.error);
    return result;
}

} // namespace eon
