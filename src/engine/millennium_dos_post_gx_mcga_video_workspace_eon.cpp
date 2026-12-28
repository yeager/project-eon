#include "engine/millennium_dos_post_gx_mcga_video_workspace_eon.hpp"
#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {
MillenniumDosPostGxMcgaVideoWorkspace execute_millennium_dos_post_gx_mcga_video_workspace(
    const std::span<const std::uint8_t> bytes, const MillenniumDosPostGxFinalVideoReturnCheckpoint& previous,
    const MillenniumDosVideoDriverEonCheckpoint& driver, const MillenniumDosParagraphAllocation& scratch,
    const NativeRuntimeMemory& memory) {
    if (!previous.generation || !previous.game_segment || previous.driver_boundary != 0xb67
        || previous.next_address != 0xb67 || !previous.eon_owned || previous.original_interrupt_observed
        || driver.driver_kind != MillenniumDosVideoDriverKind::mcga || !driver.load_segment
        || previous.driver_segment != driver.load_segment || !driver.eon_owned_vector_installed
        || !driver.exact_leaf_hash_admitted || scratch.generation != previous.generation
        || !scratch.allocation_id || scratch.paragraph_count != 0x100 || !scratch.segment
        || scratch.provenance != MillenniumDosParagraphProvenance::native_compatibility_arena
        || bytes.size() != 4366 || to_hex(sha256(bytes))
            != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        throw std::runtime_error("MCGA workspace lacks admitted source or scratch");
    const auto base = static_cast<std::uint32_t>(scratch.segment) * 16U;
    const auto overlaps = [&](std::uint16_t segment, std::uint32_t size) {
        const auto start = static_cast<std::uint32_t>(segment) * 16U;
        return base < start + size && start < base + 4096U;
    };
    if (base < 0x500 || base + 4096U > 0x100000U || overlaps(previous.game_segment, 65536)
        || overlaps(driver.load_segment, 4366)) throw std::runtime_error("MCGA workspace overlaps code");
    const auto byte = [&](std::uint16_t seg, std::uint16_t off) {
        const auto value = memory.read_dos_owned_byte(seg, off);
        if (!value) throw std::runtime_error("MCGA workspace byte is not owned");
        return *value;
    };
    const auto word = [&](std::uint16_t seg, std::uint16_t off) {
        if (off == 0xffffU) throw std::runtime_error("MCGA workspace word wraps");
        return static_cast<std::uint16_t>(byte(seg, off) | (unsigned(byte(seg, off + 1U)) << 8U));
    };
    for (unsigned i = 0; i < 0x35; ++i)
        if (byte(driver.load_segment, static_cast<std::uint16_t>(0xb67U + i)) != bytes[0xb67U + i])
            throw std::runtime_error("MCGA workspace code differs from source");
    // The wrapper's INT enters the dispatcher. Its CALL [DI+$32] at
    // $0e pushes $12 onto the owned Eon stack, below the interrupt frame.
    // AX=$1a doubles to DI=$34, selecting the $66 table word.
    for (unsigned i = 0; i < 0x12; ++i)
        if (byte(driver.load_segment, static_cast<std::uint16_t>(i)) != bytes[i])
            throw std::runtime_error("MCGA dispatcher code differs from source");
    if (bytes[0x0e] != 0xff || bytes[0x0f] != 0x95 || bytes[0x10] != 0x32 || bytes[0x11] != 0
        || byte(driver.load_segment, 0x66) != 0x67 || byte(driver.load_segment, 0x67) != 0x0b)
        throw std::runtime_error("MCGA dispatcher does not own the handler call");
    const auto g = previous.game_segment;
    // ES is restored by the game wrapper. BX was preserved by the
    // admitted $5b82 caller and the intervening MCGA $21 path.
    const auto length = word(g, 0xd50d); // ES:[BX+2], BX=$d50b
    const auto aligned = (static_cast<std::uint32_t>(length) * 3U + 1U) & ~1U;
    if (aligned > 0x7f6U || aligned == 0) throw std::runtime_error("MCGA workspace length exceeds scratch");
    MillenniumDosPostGxMcgaVideoWorkspace result;
    result.generation = previous.generation;
    result.driver_segment = driver.load_segment;
    result.scratch_segment = scratch.segment;
    result.game_segment = previous.game_segment;
    result.workspace_sp = static_cast<std::uint16_t>(0xfecU - 2U * aligned);
    result.aligned_length = static_cast<std::uint16_t>(aligned);
    result.source_offset = word(g, 0xd511);
    result.source_segment = word(g, 0xd513);
    result.bx = static_cast<std::uint16_t>(byte(g, 0xd50b)
        | (static_cast<unsigned>(byte(g, 0xd50f)) << 8U));
    result.effects = {"millennium-mcga-workspace-" + std::to_string(previous.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](std::uint16_t seg, std::uint16_t off, MemoryTransferElementWidth width, unsigned value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, off}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(driver.load_segment, 0x9c6, MemoryTransferElementWidth::byte, 0);
    // $b6c saves the incoming SP. This scratch stack models CALL/wrapper/
    // interrupt/dispatch frames using the same 20-byte policy as the copy.
    put(driver.load_segment, 0x9bc, MemoryTransferElementWidth::word, 0x0fec);
    put(driver.load_segment, 0x1e4, MemoryTransferElementWidth::byte, 1);
    put(driver.load_segment, 0xb5c, MemoryTransferElementWidth::word, length);
    // Only the near CALL word is materialized. The interrupt frame above
    // it remains outside this model.
    put(scratch.segment, 0xfec, MemoryTransferElementWidth::word, 0x12);
    // Non-null source goes through the clearing loop after $b9c.
    if (!result.source_offset && !result.source_segment)
        throw std::runtime_error("MCGA workspace null-source branch is outside this step");
    return result;
}

MillenniumDosPostGxMcgaVideoWorkspace clear_millennium_dos_post_gx_mcga_workspace(
    const std::span<const std::uint8_t> bytes, const MillenniumDosPostGxMcgaVideoWorkspace& previous,
    const NativeRuntimeMemory& memory, const bool direction_flag) {
    if (!previous.generation || !previous.driver_segment || !previous.scratch_segment || !previous.game_segment
        || previous.next_address != 0xb9c || direction_flag || !previous.aligned_length
        || (previous.aligned_length & 1U) || previous.aligned_length > 0x7f6
        || previous.workspace_sp != 0xfecU - 2U * previous.aligned_length
        || (!previous.source_segment && !previous.source_offset)
        || bytes.size() != 4366 || to_hex(sha256(bytes))
            != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        throw std::runtime_error("MCGA clear lacks admitted workspace or forward direction");
    const auto base = static_cast<std::uint32_t>(previous.scratch_segment) * 16U;
    const auto driver_base = static_cast<std::uint32_t>(previous.driver_segment) * 16U;
    const auto game_base = static_cast<std::uint32_t>(previous.game_segment) * 16U;
    if (base < 0x500 || base + 4096U > 0x100000U
        || (base < driver_base + bytes.size() && driver_base < base + 4096U)
        || (base < game_base + 65536U && game_base < base + 4096U))
        throw std::runtime_error("MCGA clear scratch overlaps driver or address boundary");
    for (unsigned i = 0xb9c; i < 0xbbd; ++i) {
        const auto value = memory.read_dos_owned_byte(previous.driver_segment, static_cast<std::uint16_t>(i));
        if (!value || *value != bytes[i]) throw std::runtime_error("MCGA clear code is not owned");
    }
    const auto saved_lo = memory.read_dos_owned_byte(previous.driver_segment, 0x9bc);
    const auto saved_hi = memory.read_dos_owned_byte(previous.driver_segment, 0x9bd);
    if (!saved_lo || !saved_hi || (*saved_lo | (unsigned(*saved_hi) << 8U)) != 0xfec)
        throw std::runtime_error("MCGA clear saved stack differs");
    auto result = previous;
    result.next_address = 0xbbd;
    result.effects = {"millennium-mcga-workspace-clear-" + std::to_string(previous.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    // Both REP STOSB operations clear contiguous rows. Their temporary
    // PUSH/POP CX also writes the word immediately below the first row.
    const auto put = [&](const std::uint16_t offset, const MemoryTransferElementWidth width, const unsigned value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, previous.scratch_segment, offset},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto length_lo = memory.read_dos_owned_byte(previous.driver_segment, 0xb5c);
    const auto length_hi = memory.read_dos_owned_byte(previous.driver_segment, 0xb5d);
    if (!length_lo || !length_hi) throw std::runtime_error("MCGA clear length is not owned");
    const auto length = static_cast<unsigned>(*length_lo) | (static_cast<unsigned>(*length_hi) << 8U);
    const auto count = length * 3U;
    if (!length || ((count + 1U) & ~1U) != previous.aligned_length)
        throw std::runtime_error("MCGA clear length differs from workspace");
    put(static_cast<std::uint16_t>(previous.workspace_sp - 2U), MemoryTransferElementWidth::word, count);
    for (unsigned row = 0; row < 2; ++row)
        for (unsigned i = 0; i < count; ++i)
            put(static_cast<std::uint16_t>(previous.workspace_sp + row * previous.aligned_length + i),
                MemoryTransferElementWidth::byte, 0);
    return result;
}

MillenniumDosPostGxMcgaVideoWorkspace accumulate_millennium_dos_post_gx_mcga_workspace(
    const std::span<const std::uint8_t> bytes, const MillenniumDosPostGxMcgaVideoWorkspace& previous,
    const NativeRuntimeMemory& memory) {
    if (!previous.generation || !previous.game_segment || !previous.driver_segment || !previous.scratch_segment
        || previous.next_address != 0xbbd || !previous.aligned_length || (previous.aligned_length & 1U)
        || previous.aligned_length > 0x7f6 || previous.workspace_sp != 0xfecU - 2U * previous.aligned_length
        || (!previous.source_segment && !previous.source_offset) || bytes.size() != 4366
        || to_hex(sha256(bytes)) != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        throw std::runtime_error("MCGA accumulation lacks admitted workspace");
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        const auto value = memory.read_dos_owned_byte(segment, offset);
        if (!value) throw std::runtime_error("MCGA accumulation byte is not owned");
        return *value;
    };
    for (unsigned i = 0xbbd; i < 0xbef; ++i)
        if (byte(previous.driver_segment, static_cast<std::uint16_t>(i)) != bytes[i])
            throw std::runtime_error("MCGA accumulation code differs");
    if (byte(previous.driver_segment, 0x9c6) != 0)
        throw std::runtime_error("MCGA accumulation counter differs");
    const auto length = unsigned(byte(previous.driver_segment, 0xb5c))
        | (unsigned(byte(previous.driver_segment, 0xb5d)) << 8U);
    const auto count = length * 3U;
    if (!length || ((count + 1U) & ~1U) != previous.aligned_length)
        throw std::runtime_error("MCGA accumulation length differs");
    const auto base = std::uint32_t(previous.scratch_segment) * 16U;
    const auto source = std::uint32_t(previous.source_segment) * 16U + previous.source_offset;
    if (base < 0x500 || base + 4096U > 0x100000U || source + count > 0x100000U
        || unsigned(previous.source_offset) + count > 0x10000U
        || (source < base + 4096U && base < source + count))
        throw std::runtime_error("MCGA accumulation source overlaps scratch or wraps");
    const auto modulus = static_cast<std::uint8_t>(previous.bx >> 8U);
    auto result = previous;
    result.next_address = 0xbef;
    result.effects = {"millennium-mcga-workspace-accumulate-" + std::to_string(previous.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    for (unsigned i = 0; i < count; ++i) {
        const auto high = static_cast<std::uint16_t>(previous.workspace_sp + i);
        const auto dest = static_cast<std::uint16_t>(high + previous.aligned_length);
        if (byte(previous.scratch_segment, dest) != 0)
            throw std::runtime_error("MCGA accumulation requires cleared scratch");
        if (!modulus) continue;
        const auto input = byte(previous.source_segment, static_cast<std::uint16_t>(previous.source_offset + i));
        // The loop subtracts BH while AL > BH, incrementing the paired
        // scratch byte once per subtraction. Initial AL is zero after clear.
        const auto carry = input ? (unsigned(input) - 1U) / modulus : 0U;
        const auto remainder = unsigned(input) - carry * modulus;
        if (byte(previous.scratch_segment, high) != 0)
            throw std::runtime_error("MCGA accumulation high scratch is not cleared");
        const auto put = [&](std::uint16_t offset, unsigned value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, previous.scratch_segment, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
        };
        put(high, remainder);
        put(dest, carry);
    }
    result.accumulation_bh = modulus ? modulus : 1;
    result.accumulation_ah = modulus ? modulus : 1;
    return result;
}

MillenniumDosPostGxMcgaVideoWorkspace finish_millennium_dos_post_gx_mcga_empty_dac(
    const std::span<const std::uint8_t> bytes, const MillenniumDosPostGxMcgaVideoWorkspace& previous,
    const NativeRuntimeMemory& memory) {
    if (!previous.generation || !previous.game_segment || !previous.driver_segment || !previous.scratch_segment
        || previous.next_address != 0xbef || previous.accumulation_ah != 1
        || previous.accumulation_bh != 1 || (previous.bx >> 8U) != 0
        || bytes.size() != 4366 || to_hex(sha256(bytes)) !=
            "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        throw std::runtime_error("MCGA empty DAC path lacks admitted default workspace");
    const auto byte = [&](std::uint16_t offset) {
        const auto value = memory.read_dos_owned_byte(previous.driver_segment, offset);
        if (!value) throw std::runtime_error("MCGA DAC state is not owned");
        return *value;
    };
    for (unsigned i = 0xbef; i < 0xc68; ++i)
        if (byte(static_cast<std::uint16_t>(i)) != bytes[i])
            throw std::runtime_error("MCGA DAC code differs");
    if (byte(0x9c7) || byte(0x9c6))
        throw std::runtime_error("MCGA DAC branch requires additional device policy");
    // $bef selects the DAC arm. XCHG at $c06 makes AL the original BL.
    // The index OUT at $c07 precedes retrace polling and the AH test.
    // Stop before the port write, which requires an owned VGA policy.
    auto result = previous;
    result.next_address = 0xc07;
    result.effects = {};
    return result;
}

bool select_millennium_dos_post_gx_mcga_dac_index(
    const MillenniumDosPostGxMcgaVideoWorkspace& previous, MillenniumDosPostGxMcgaDacPolicy& policy) {
    if (!previous.generation || previous.next_address != 0xc07 || previous.accumulation_ah != 1
        || previous.accumulation_bh != 1 || (previous.bx >> 8U) != 0)
        return false;
    return policy.select_index(previous.generation, 0xc07, 0x3c8, static_cast<std::uint8_t>(previous.bx));
}

bool apply_millennium_dos_post_gx_mcga_zero_dac(
    const MillenniumDosPostGxMcgaVideoWorkspace& w, const NativeRuntimeMemory& memory,
    MillenniumDosPostGxMcgaDacPolicy& policy) {
    if (!w.generation || policy.generation != w.generation || policy.pending
        || !policy.index || *policy.index != static_cast<std::uint8_t>(w.bx)
        || w.next_address != 0xc82 || w.accumulation_ah != 1 || w.accumulation_bh != 1
        || (w.bx >> 8U) || !w.aligned_length || !w.scratch_segment) return false;
    const auto lo=memory.read_dos_owned_byte(w.driver_segment,0xb5c);
    const auto hi=memory.read_dos_owned_byte(w.driver_segment,0xb5d);
    if (!lo || !hi) return false;
    const unsigned count=*lo | (unsigned(*hi)<<8U);
    if (!count || count*3U>w.aligned_length
        || unsigned(w.workspace_sp)+w.aligned_length+count*3U>0xfecU) return false;
    // $c51 falls through to $c5b when $9c6 is zero. $c60 selects
    // the cleared workspace, then $c62..$c67 emit each RGB triple.
    for (unsigned i=0;i<count*3U;++i)
        if (memory.read_dos_owned_byte(w.scratch_segment,
            static_cast<std::uint16_t>(w.workspace_sp+w.aligned_length+i)) != 0) return false;
    for (unsigned i=0;i<count;++i)
        policy.black_entries[static_cast<std::uint8_t>(*policy.index+i)]=true;
    return true;
}

MillenniumDosPostGxMcgaVideoWorkspace resume_millennium_dos_post_gx_mcga_empty_dac(
    const MillenniumDosPostGxMcgaVideoWorkspace& previous, MillenniumDosPostGxMcgaDacPolicy& policy,
    const std::uint64_t retrace_tick) {
    if (!previous.generation || previous.next_address != 0xc07 || previous.accumulation_ah != 1
        || previous.accumulation_bh != 1 || (previous.bx >> 8U) != 0)
        throw std::runtime_error("MCGA DAC continuation is detached");
    auto next_policy = policy;
    if ((!next_policy.pending && !select_millennium_dos_post_gx_mcga_dac_index(previous, next_policy))
        || next_policy.generation != previous.generation
        || next_policy.index != static_cast<std::uint8_t>(previous.bx)
        || !next_policy.retrace(previous.generation, retrace_tick))
        throw std::runtime_error("MCGA DAC requires a fresh owned retrace");
    auto result = previous;
    // At $c18 AH=1 selects $c51. The zero saved counter branches to
    // $c82 after the retrace. No RGB component OUT is executed.
    result.next_address = 0xc82;
    result.effects = {};
    policy = next_policy;
    return result;
}

MillenniumDosPostGxMcgaVideoWorkspace return_millennium_dos_post_gx_mcga_handler(
    const std::span<const std::uint8_t> bytes, const MillenniumDosPostGxMcgaVideoWorkspace& previous,
    const NativeRuntimeMemory& memory) {
    if (!previous.generation || !previous.driver_segment || !previous.scratch_segment
        || previous.next_address != 0xc82 || previous.accumulation_ah != 1
        || previous.accumulation_bh != 1 || (previous.bx >> 8U) != 0
        || bytes.size() != 4366 || to_hex(sha256(bytes)) !=
            "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        throw std::runtime_error("MCGA handler return lacks admitted default DAC state");
    const auto byte = [&](std::uint16_t offset) {
        const auto value = memory.read_dos_owned_byte(previous.driver_segment, offset);
        if (!value) throw std::runtime_error("MCGA handler return byte is not owned");
        return *value;
    };
    for (unsigned i = 0xc82; i < 0xc88; ++i)
        if (byte(static_cast<std::uint16_t>(i)) != bytes[i])
            throw std::runtime_error("MCGA handler return code differs");
    const auto sp = static_cast<std::uint16_t>(byte(0x9bc) | (unsigned(byte(0x9bd)) << 8U));
    if (sp != 0xfec) throw std::runtime_error("MCGA handler saved SP differs");
    auto result = previous;
    // MOV SP,CS:[9bc] precedes RET.
    result.next_address = 0xc87;
    result.effects = {};
    return result;
}

MillenniumDosPostGxMcgaVideoWorkspace resume_millennium_dos_post_gx_mcga_dispatcher(
    const std::span<const std::uint8_t> bytes, const MillenniumDosPostGxMcgaVideoWorkspace& previous,
    const NativeRuntimeMemory& memory) {
    if (!previous.generation || !previous.driver_segment || !previous.scratch_segment
        || previous.next_address != 0xc87 || bytes.size() != 4366 || to_hex(sha256(bytes)) !=
            "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        throw std::runtime_error("MCGA dispatcher return lacks admitted handler state");
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        const auto value = memory.read_dos_owned_byte(segment, offset);
        if (!value) throw std::runtime_error("MCGA dispatcher return byte is not owned");
        return *value;
    };
    for (unsigned i = 0xc82; i <= 0xc87; ++i)
        if (byte(previous.driver_segment, static_cast<std::uint16_t>(i)) != bytes[i])
            throw std::runtime_error("MCGA handler return code differs");
    for (unsigned i = 0x0e; i <= 0x20; ++i)
        if (byte(previous.driver_segment, static_cast<std::uint16_t>(i)) != bytes[i])
            throw std::runtime_error("MCGA dispatcher continuation differs");
    const auto saved_sp = static_cast<std::uint16_t>(byte(previous.driver_segment, 0x9bc)
        | (unsigned(byte(previous.driver_segment, 0x9bd)) << 8U));
    const auto return_ip = static_cast<std::uint16_t>(byte(previous.scratch_segment, saved_sp)
        | (unsigned(byte(previous.scratch_segment, static_cast<std::uint16_t>(saved_sp + 1U))) << 8U));
    if (saved_sp != 0xfec || return_ip != 0x12)
        throw std::runtime_error("MCGA dispatcher return stack differs");
    auto result = previous;
    // RET consumes the owned near-call word. The dispatcher's next
    // instruction clears its busy byte, then requires the interrupt frame.
    result.next_address = return_ip;
    result.effects = {};
    return result;
}

MillenniumDosPostGxMcgaInterruptFrame prepare_millennium_dos_post_gx_mcga_interrupt_frame(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> driver,
    const MillenniumDosPostGxMcgaVideoWorkspace& workspace, const MillenniumDosParagraphAllocation& scratch,
    const NativeRuntimeMemory& memory) {
    if (!workspace.generation || !workspace.game_segment || !workspace.driver_segment
        || workspace.next_address != 0xb9c || scratch.generation != workspace.generation
        || !scratch.allocation_id || scratch.segment != workspace.scratch_segment
        || scratch.paragraph_count != 0x100
        || scratch.provenance != MillenniumDosParagraphProvenance::native_compatibility_arena
        || game.size() != 54391 || to_hex(sha256(game)) !=
            "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || driver.size() != 4366 || to_hex(sha256(driver)) !=
            "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        throw std::runtime_error("MCGA interrupt frame lacks admitted caller");
    const auto match = [&](std::uint16_t segment, std::uint16_t offset, std::span<const std::uint8_t> source) {
        for (std::size_t i = 0; i < source.size(); ++i) {
            const auto v = memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(offset + i));
            if (!v || *v != source[i]) return false;
        }
        return true;
    };
    // CALL $124 at $d528 returns to $d52b. The wrapper saves
    // DS/SI/DI/BP/ES, then INT $91 returns to $12b. These are symbolic
    // register saves. The driver receives the owned vector and stack.
    const auto call = game.subspan(0xd528U - 0x100U, 3);
    const auto displacement = static_cast<std::uint16_t>(call[1] | (unsigned(call[2]) << 8U));
    const auto vector = [&](std::uint16_t offset) { return memory.read_dos_owned_byte(0, offset); };
    if (call[0] != 0xe8 || static_cast<std::uint16_t>(0xd52bU + displacement) != 0x124
        || !match(workspace.game_segment, 0xd528, call)
        || !match(workspace.game_segment, 0x124, game.subspan(0x24, 13))
        || !match(workspace.driver_segment, 0, driver.first(0x25))
        || !vector(0x244) || !vector(0x245) || !vector(0x246) || !vector(0x247)
        || *vector(0x244) || *vector(0x245)
        || (*vector(0x246) | (unsigned(*vector(0x247)) << 8U)) != workspace.driver_segment)
        throw std::runtime_error("MCGA interrupt frame caller or vector differs");
    const auto flag = memory.read_dos_owned_byte(workspace.driver_segment, 0x1e5);
    if (!flag || *flag) throw std::runtime_error("MCGA interrupt callback is not the zero branch");
    MillenniumDosPostGxMcgaInterruptFrame frame;
    frame.generation_ = workspace.generation;
    frame.stack_segment_ = scratch.segment;
    frame.game_segment_ = workspace.game_segment;
    frame.driver_segment_ = workspace.driver_segment;
    return frame;
}

MillenniumDosPostGxMcgaInterruptReturn return_millennium_dos_post_gx_mcga_interrupt(
    const MillenniumDosPostGxMcgaInterruptFrame& frame, const MillenniumDosPostGxMcgaVideoWorkspace& workspace,
    const NativeRuntimeMemory& memory) {
    if (!frame.generation_ || frame.generation_ != workspace.generation || frame.stack_segment_ != workspace.scratch_segment
        || frame.game_segment_ != workspace.game_segment || frame.driver_segment_ != workspace.driver_segment
        || workspace.next_address != frame.next_address_)
        throw std::runtime_error("MCGA interrupt return is detached from its symbolic frame");
    const auto busy = memory.read_dos_owned_byte(frame.driver_segment_, 0x1e4);
    const auto callback = memory.read_dos_owned_byte(frame.driver_segment_, 0x1e5);
    if (!busy || *busy != 1 || !callback || *callback)
        throw std::runtime_error("MCGA interrupt return requires the owned zero-callback branch");
    MillenniumDosPostGxMcgaInterruptReturn result;
    result.checkpoint = workspace;
    // $12 clears busy, $18 compares the callback flag, $20 IRET
    // resumes $12b. Wrapper POPs restore the saved symbolic registers;
    // its RET at $130 resumes the admitted $d52b caller.
    result.checkpoint.next_address = 0xd52b;
    result.checkpoint.effects = {};
    result.effects = {"millennium-mcga-interrupt-return-" + std::to_string(frame.generation_)
        + "-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, frame.driver_segment_, 0x1e4},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}}};
    result.wrapper_registers_restored = result.flags_restored = true;
    return result;
}
}
