#include "engine/millennium_atari_config_consumer_session.hpp"
#include "engine/millennium_atari_post_config_rts_policy.hpp"
#include "data/sha256.hpp"

#include <array>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace eon {

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::admit_eon_second_config_read(const NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (!c.eon_game_init_palette_complete || c.eon_second_config_read
        || c.state != State::game_init_second_config_callback_stack_boundary
        || !c.game_init_second_config_callback_dispatched || !c.game_init_second_config_return_derived
        || !c.gemdos_61_result_observed || !c.gemdos_63_result_observed || !c.gemdos_62_result_observed
        || c.gemdos_61_result_d0 != 1 || c.gemdos_63_result_d0 != 18428 || c.gemdos_62_result_d0 != 0
        || c.game_init_second_config_callback_pc != 0x2ab9c)
        return {false, "Millennium Atari second Eon read is unavailable"};
    const auto data = memory.read_linear_range(0x2c24a, 18428);
    if (!data || to_hex(sha256(*data)) != "de0a95d3e4659a305b3e55b3417a7648127b41866de0a0ca344a81c66979dbc0")
        return {false, "Millennium Atari second Eon read does not match the disk"};
    checkpoint_.eon_second_config_read = true;
    // The compatibility service supplied these results. No original TOS
    // result was observed.
    checkpoint_.gemdos_61_result_observed = false;
    checkpoint_.gemdos_63_result_observed = false;
    checkpoint_.gemdos_62_result_observed = false;
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_supexec_stack(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (!c.eon_second_config_read || c.eon_second_callback_stack_owned
        || c.state != State::game_init_second_config_callback_stack_boundary
        || c.game_init_second_config_callback_pc != 0x2ab9c || c.game_init_a6 != 0xffc66
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari second Supexec stack is unavailable"};
    const auto code = memory.read_linear_range(0x2ab9c, 10);
    const auto movem = memory.read_linear_range(0x2aba2, 4);
    if (!code || to_hex(sha256(*code)) != "bf2df1c7cbf0afe41c691100b3535ca99427b2aeab780d6af53b061d0d52dee1"
        || !movem || to_hex(sha256(*movem)) != "2e7b0e9804e8e67ad7e7a9e220bf58fcc129d53515cf1724904a7af4c5a4ac3f")
        return {false, "Millennium Atari second Supexec callback changed"};
    // Eon owns a separate supervisor stack. The opaque return slot at
    // $f57fc is left unknown. A6 is the carried, source-derived register.
    constexpr std::uint32_t saved_at = 0xf57f8;
    for (std::uint32_t i = 0; i < 8; ++i)
        if (memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, saved_at + i}))
            return {false, "Millennium Atari second Supexec stack is already owned"};
    const NativeRuntimeEffectBatch batch{"millennium-atari-eon-second-supexec-stack", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, saved_at},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, c.game_init_a6}}};
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_second_callback_stack_owned = true;
    next.eon_supervisor_a7 = saved_at;
    next.eon_callback_saved_a6 = c.game_init_a6;
    next.eon_callback_a6 = 0x2ab2c;
    next.game_init_second_config_callback_pc = 0x2aba2;
    next.state = State::game_init_second_config_callback_movem_boundary;
    next.local_instruction_count += 2;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_supexec_movem(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_callback_movem_boundary
        || !c.eon_second_callback_stack_owned || c.game_init_second_config_callback_pc != 0x2aba2
        || c.eon_callback_a6 != 0x2ab2c || c.eon_supervisor_a7 != 0xf57f8
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari second Supexec MOVEM is unavailable"};
    const auto code = memory.read_linear_range(0x2aba2, 12);
    const auto saved = memory.read_linear_range(c.eon_supervisor_a7, 4);
    if (!code || to_hex(sha256(*code)) != "6161655ee5fdf36f73ffe48d682125c260046f471b52b97a94a8ff2b98c7e3dd"
        || !saved || (*saved)[0] != 0 || (*saved)[1] != 0x0f
        || (*saved)[2] != 0xfc || (*saved)[3] != 0x66
        || c.eon_callback_saved_a6 != 0xffc66)
        return {false, "Millennium Atari second Supexec MOVEM source changed"};
    // MOVEM stores the pre-instruction A7. The following MOVE replaces
    // the A6 slot with the value popped from the Eon supervisor stack.
    // D0-D7/A0-A5 are unowned and must remain unknown.
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-second-supexec-movem", true, {}};
    batch.invalidate_linear_ranges.push_back({0x2ab2c, 56});
    const auto write_long = [&batch](std::uint32_t address, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, value});
    };
    write_long(0x2ab64, c.eon_callback_saved_a6);
    write_long(0x2ab68, c.eon_supervisor_a7);
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_callback_a6 = 0x2ab6c;
    next.eon_supervisor_a7 += 4;
    next.game_init_second_config_callback_pc = 0x2abae;
    next.state = State::game_init_second_config_vector_read_boundary;
    next.local_instruction_count += 3;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_return(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_trace_entry_boundary || !c.eon_illegal_trace_enabled
        || c.eon_illegal_trace_pc != 0x2abe4 || c.eon_supervisor_a7 != 0xf57f6
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari trace return is unavailable"};
    const auto branch = memory.read_linear_range(0x2abe4, 4);
    const auto handler = memory.read_linear_range(0x2ac92, 0x2c);
    const auto encrypted = memory.read_linear_range(0x2ab98, 4);
    const auto pointer = memory.read_linear_range(0x2ab94, 4);
    const auto vector = memory.read_linear_range(0x24, 4);
    const auto as_long = [](const auto& bytes) {
        std::uint32_t value = 0;
        for (const auto byte : bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!branch || to_hex(sha256(*branch)) != "1276f94fab7a7ed9a8cd25469b4c4922dc2f29d811e90ea8966986692f56e75d"
        || !handler || to_hex(sha256(*handler)) != "2a7961aeb579f4fc56fc04f8d0a3e272005cd32c15107db372ca11d94542d736"
        || !encrypted || to_hex(sha256(*encrypted)) != "3025427854cf8dfad214204eeaf93359c4b299dff46ecd176e5d26a39517fb32"
        || !pointer || as_long(*pointer) != 0x2abe4 || !vector || as_long(*vector) != 0x2ac92
        || (*branch)[0] != 0x60 || (*branch)[1] != 0x00)
        return {false, "Millennium Atari trace return source changed"};
    // BRA.W uses the PC after its opcode as the displacement base.
    const auto displacement = static_cast<std::int32_t>(((*branch)[2] << 8U) | (*branch)[3]);
    const auto signed_displacement = displacement >= 0x8000 ? displacement - 0x10000 : displacement;
    const auto destination = static_cast<std::uint32_t>(0x2abe6 + signed_displacement);
    const auto target = memory.read_linear_range(destination, 4);
    const auto key = destination >= 4 ? memory.read_linear_range(destination - 4, 4) : std::nullopt;
    if (destination != 0x2abf4 || !target || !key
        || to_hex(sha256(*target)) != "0f16fb5cbc982ff22cd4548ed31033d42cb000f78ea1b0bda0b6d0e368df176a"
        || to_hex(sha256(*key)) != "da0e85fb0927298ffbd8484245322957a760b6263923be10d70a5d0738990fbe")
        return {false, "Millennium Atari trace target changed"};
    // $2aca4..$2acb6 falls through after restoring the old long.
    // It saves the new PC and ciphertext, then XORs the next long
    // with NOT/SWAP of the long immediately preceding that PC.
    const auto inverted = ~as_long(*key);
    const auto decoded = as_long(*target) ^ ((inverted << 16U) | (inverted >> 16U));
    // The trace exception stacks the branch destination. The handler clears
    // IPL in its live SR, restores the encrypted long, then RTE restores the
    // stacked SR. D0/A0/A1 are saved again on the same supervisor stack.
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-second-trace-return", true, {}};
    const auto write = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::uint32_t i = 0; i < 4; ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x08 + i});
        if (value) write(0xf57e4 + i, MemoryTransferElementWidth::byte, *value);
        else batch.invalidate_linear_ranges.push_back({0xf57e4 + i, 1});
    }
    batch.invalidate_linear_ranges.push_back({0xf57ec, 6});
    write(0xf57e8, MemoryTransferElementWidth::longword, 0x2ab94);
    write(0xf57f2, MemoryTransferElementWidth::longword, destination);
    write(0x2abe4, MemoryTransferElementWidth::longword, as_long(*encrypted));
    write(0x2ab94, MemoryTransferElementWidth::longword, destination);
    write(0x2ab98, MemoryTransferElementWidth::longword, as_long(*target));
    write(destination, MemoryTransferElementWidth::longword, decoded);
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_trace_return_pc = destination;
    next.game_init_second_config_callback_pc = destination;
    next.state = State::game_init_second_config_trace_return_boundary;
    next.local_instruction_count += 15;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_branches(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    constexpr std::uint32_t begin = 0x2abe0, end = 0x2acc2, terminal = 0x2acbe;
    if (c.state != State::game_init_second_config_trace_return_boundary
        || !c.eon_illegal_trace_enabled || c.eon_supervisor_a7 != 0xf57f6
        || c.eon_trace_return_pc != 0x2abf4
        || c.last_sequence > std::numeric_limits<std::uint64_t>::max() - 32U)
        return {false, "Millennium Atari trace branch chain is unavailable"};
    const auto region = memory.read_linear_range(begin, end - begin);
    const auto pointer = memory.read_linear_range(0x2ab94, 4);
    const auto saved = memory.read_linear_range(0x2ab98, 4);
    const auto vector = memory.read_linear_range(0x24, 4);
    const auto stack_pc = memory.read_linear_range(0xf57f2, 4);
    const auto as_long = [](const auto& bytes) {
        std::uint32_t value = 0;
        for (const auto byte : bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!region || !pointer || as_long(*pointer) != c.eon_trace_return_pc || !saved
        || !vector || as_long(*vector) != 0x2ac92 || !stack_pc
        || as_long(*stack_pc) != c.eon_trace_return_pc)
        return {false, "Millennium Atari trace frame or pointer changed"};

    // Reconstruct the source window in a private buffer. Only the currently
    // decrypted long may differ from the original admitted source.
    auto code = *region;
    const auto offset = [](std::uint32_t address) { return static_cast<std::size_t>(address - begin); };
    const auto read = [&code, &offset](std::uint32_t address) {
        std::uint32_t value = 0;
        for (unsigned i = 0; i < 4; ++i) value = (value << 8U) | code[offset(address) + i];
        return value;
    };
    const auto put = [&code, &offset](std::uint32_t address, std::uint32_t value) {
        for (unsigned i = 0; i < 4; ++i)
            code[offset(address) + i] = static_cast<std::uint8_t>(value >> (24U - 8U * i));
    };
    const auto decrypt = [&read](std::uint32_t address, std::uint32_t cipher) {
        const auto inverted = ~read(address - 4U);
        return cipher ^ ((inverted << 16U) | (inverted >> 16U));
    };
    std::uint32_t pc = c.eon_trace_return_pc, cipher = as_long(*saved);
    const auto decoded = read(pc);
    put(pc, cipher);
    if (to_hex(sha256(code)) != "e3877c3102aeac82145b8aec2dd8dd091c577e0062f58ef0fd061f82ee1d3890"
        || decrypt(pc, cipher) != decoded)
        return {false, "Millennium Atari trace source window changed"};
    put(pc, decoded);
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-trace-branches", true, {}};
    const auto write = [&batch](std::uint32_t address, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, value});
    };
    unsigned steps = 0;
    while ((read(pc) >> 16U) == 0x6000U && steps < 32U) {
        const auto displacement = static_cast<std::int16_t>(read(pc) & 0xffffU);
        const auto target = static_cast<std::int64_t>(pc) + 2 + displacement;
        if (target < begin + 4U || target > end - 4U || (target & 1))
            return {false, "Millennium Atari trace branch leaves the admitted window"};
        // The handler restores the previous long before reading the new
        // ciphertext and its preceding key. This ordering also handles overlap.
        put(pc, cipher);
        pc = static_cast<std::uint32_t>(target);
        cipher = read(pc);
        const auto next_code = decrypt(pc, cipher);
        put(pc, next_code);
        ++steps;
    }
    if (steps != 28U || pc != terminal
        || to_hex(sha256(std::span<const std::uint8_t>(code).subspan(offset(pc), 4)))
            != "b6cfae1dd73302e2d2b6ca8bc20335887001d9ec9c6cc778bc65a1101804bfbe")
        return {false, "Millennium Atari trace chain did not reach its verified boundary"};
    // The branch chain is atomic to the host. Emit its final byte changes
    // once, after modelling all intermediate restores in the private buffer.
    for (std::size_t i = 0; i < code.size(); ++i) {
        if (code[i] == (*region)[i]) continue;
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, begin + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, code[i]});
    }
    write(0xf57f2, pc);
    write(0x2ab94, pc);
    write(0x2ab98, cipher);
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_trace_return_pc = pc;
    next.game_init_second_config_callback_pc = pc;
    next.local_instruction_count += 15U * steps;
    next.last_sequence += steps;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_vector_copy(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_trace_return_boundary
        || !c.eon_illegal_trace_enabled || c.eon_supervisor_a7 != 0xf57f6
        || c.eon_trace_return_pc != 0x2acbe
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari trace vector copy is unavailable"};
    const auto instruction = memory.read_linear_range(0x2acbe, 10);
    const auto handler = memory.read_linear_range(0x2ac92, 0x2c);
    const auto pointer = memory.read_linear_range(0x2ab94, 4);
    const auto saved = memory.read_linear_range(0x2ab98, 4);
    const auto vector = memory.read_linear_range(0x24, 4);
    const auto stack_pc = memory.read_linear_range(0xf57f2, 4);
    const auto key = memory.read_linear_range(0x2acc4, 4);
    const auto target = memory.read_linear_range(0x2acc8, 4);
    const auto as_long = [](const auto& bytes) {
        std::uint32_t value = 0;
        for (const auto byte : bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!instruction || to_hex(sha256(*instruction)) != "b34d8bce4f0d79fca8e085dbc9429281dbc32b8b3c43181b2dc5354f78ed696e"
        || !handler || to_hex(sha256(*handler)) != "2a7961aeb579f4fc56fc04f8d0a3e272005cd32c15107db372ca11d94542d736"
        || !pointer || as_long(*pointer) != 0x2acbe || !saved
        || to_hex(sha256(*saved)) != "22e26f32b8f4905b690ef5536a353e9bbdeba2ca34f073c0df2156bad412325e"
        || !vector || as_long(*vector) != 0x2ac92 || !stack_pc || as_long(*stack_pc) != 0x2acbe
        || !key || to_hex(sha256(*key)) != "0c38eb85594f1849c9be56c1d68f0c2c442d6b0c971de4a0ab633e0a4997e1bf"
        || !target || to_hex(sha256(*target)) != "2c6bf0251072ed0afe98b30ec827fc45673f3c8fba111124fae8d1cda6be9c58")
        return {false, "Millennium Atari trace vector source changed"};
    const auto inverted = ~as_long(*key);
    const auto decoded = as_long(*target) ^ ((inverted << 16U) | (inverted >> 16U));
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-trace-vector-copy", true, {}};
    const auto write = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    // MOVE.L $4.L,$7C.L copies the reset vector to the trap-15
    // vector. Preserve ownership byte by byte; TOS vector contents
    // and the resulting N/Z flags are not supplied by Eon.
    for (std::uint32_t i = 0; i < 4; ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 4U + i});
        if (value) write(0x7c + i, MemoryTransferElementWidth::byte, *value);
        else batch.invalidate_linear_ranges.push_back({0x7c + i, 1});
    }
    // The following trace exception restores the executed long and
    // decrypts the next PC before RTE. D0/A0/A1 remain unchanged.
    write(0x2acbe, MemoryTransferElementWidth::longword, as_long(*saved));
    write(0x2ab94, MemoryTransferElementWidth::longword, 0x2acc8);
    write(0x2ab98, MemoryTransferElementWidth::longword, as_long(*target));
    write(0x2acc8, MemoryTransferElementWidth::longword, decoded);
    write(0xf57f2, MemoryTransferElementWidth::longword, 0x2acc8);
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_trace_return_pc = 0x2acc8;
    next.game_init_second_config_callback_pc = 0x2acc8;
    next.local_instruction_count += 15;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_table_return(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_trace_return_boundary
        || !c.eon_illegal_trace_enabled || c.eon_supervisor_a7 != 0xf57f6
        || c.eon_trace_return_pc != 0x2ace4 || c.eon_trace_d0 != 0xffff
        || c.eon_trace_a0 != 0x2acf8 || c.eon_trace_a1 != 0x28
        || c.eon_trace_d1 != 0x2ac92 || c.eon_trace_a4 != 0x2ab9c
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari trace table return unavailable"};
    const auto instruction = memory.read_linear_range(0x2ace4, 4);
    const auto saved = memory.read_linear_range(0x2ab98, 4);
    const auto target = memory.read_linear_range(0x2acf8, 4);
    const auto prefix = memory.read_linear_range(0x2acf4, 4);
    const auto pointer = memory.read_linear_range(0x2ab94, 4);
    const auto vector = memory.read_linear_range(0x24, 4);
    const auto stack = memory.read_linear_range(0xf57f2, 4);
    const auto handler = memory.read_linear_range(0x2ac92, 0x2c);
    const auto hash_is = [](const auto& bytes, const char* hash) {
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto value = [](const auto& bytes) {
        std::uint32_t n = 0;
        for (auto b : bytes) n = (n << 8U) | b;
        return n;
    };
    if (!hash_is(instruction, "7253dc34e10ccc9570456553e51e929f7c78f23c05afac503ce7f642bf3d3ef8")
        || !hash_is(saved, "c24a390ccffa0113b92d684458135ed746c76fd6fdbd04b500b64944964f2e79")
        || !hash_is(target, "d037bd462b4fe65023964341e98310f3ac3239bf29216266a465c08e93c0cdc1")
        || !hash_is(prefix, "033f439bc97994a447c703098ca5b85945388197a2031e935934f4a7789d049e")
        || !hash_is(handler, "2a7961aeb579f4fc56fc04f8d0a3e272005cd32c15107db372ca11d94542d736")
        || !pointer || value(*pointer) != 0x2ace4 || !vector || value(*vector) != 0x2ac92
        || !stack || value(*stack) != 0x2ace4)
        return {false, "Millennium Atari trace table return source changed"};
    const auto key = ~value(*prefix);
    const auto decoded = value(*target) ^ ((key << 16U) | (key >> 16U));
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-trace-table-return", true, {}};
    using W = MemoryTransferElementWidth;
    const auto write = [&batch](std::uint32_t at, W width, std::uint32_t n) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, n});
    };
    write(0xf57e4, W::longword, c.eon_trace_d0);
    write(0xf57e8, W::longword, c.eon_trace_a0);
    write(0xf57ec, W::longword, c.eon_trace_a1);
    write(0xf57f2, W::longword, 0x2acf8);
    write(0x2ace4, W::longword, value(*saved));
    write(0x2ab94, W::longword, 0x2acf8);
    write(0x2ab98, W::longword, value(*target));
    write(0x2acf8, W::longword, decoded);
    auto staged = memory;
    const auto applied = staged.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    auto next = c;
    next.eon_trace_return_pc = 0x2acf8;
    next.game_init_second_config_callback_pc = 0x2acf8;
    next.local_instruction_count += 15;
    ++next.last_sequence;
    memory = std::move(staged);
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_table_loop(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_trace_return_boundary
        || !c.eon_illegal_trace_enabled || c.eon_supervisor_a7 != 0xf57f6
        || c.eon_trace_return_pc != 0x2ace0 || c.eon_trace_d0 != 7
        || c.eon_trace_a0 != 0x2acea || c.eon_trace_a1 != 12
        || c.eon_trace_d1 != 0x2b262 || c.eon_trace_a4 != 0x2ab9c
        || c.last_sequence > std::numeric_limits<std::uint64_t>::max() - 40)
        return {false, "Millennium Atari trace table loop unavailable"};
    constexpr std::uint32_t begin = 0x2acd4;
    const auto original = memory.read_linear_range(begin, 0x14);
    const auto table = memory.read_linear_range(0x2ace8, 16);
    const auto saved_bytes = memory.read_linear_range(0x2ab98, 4);
    const auto pointer = memory.read_linear_range(0x2ab94, 4);
    const auto vector = memory.read_linear_range(0x24, 4);
    const auto stack = memory.read_linear_range(0xf57f2, 4);
    const auto handler = memory.read_linear_range(0x2ac92, 0x2c);
    const auto hash_is = [](const auto& bytes, const char* hash) {
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto value = [](const auto& bytes) {
        std::uint32_t n = 0;
        for (auto b : bytes) n = (n << 8U) | b;
        return n;
    };
    if (!hash_is(original, "ab233f0738d8d95979b4f58c51d284c23e8407a0d994a9e77f9c9a80dd015dda")
        || !hash_is(table, "c80c7548b05f6480ed2c686c8fe68660c643b804af6c6918b9414559a2cfe58f")
        || !hash_is(saved_bytes, "244e7d4aaa5c3da1a690e0f911c87cdd139ddd912497033d2136d1b5142866e6")
        || !hash_is(handler, "2a7961aeb579f4fc56fc04f8d0a3e272005cd32c15107db372ca11d94542d736")
        || !pointer || value(*pointer) != 0x2ace0 || !vector || value(*vector) != 0x2ac92
        || !stack || value(*stack) != 0x2ace0)
        return {false, "Millennium Atari trace table source changed"};
    auto code = *original;
    const auto read_code = [&code](std::uint32_t at, unsigned count) {
        std::uint32_t n = 0;
        for (unsigned i = 0; i < count; ++i) n = (n << 8U) | code.at(at - begin + i);
        return n;
    };
    const auto write_code = [&code](std::uint32_t at, unsigned count, std::uint32_t n) {
        for (unsigned i = 0; i < count; ++i)
            code.at(at - begin + i) = static_cast<std::uint8_t>(n >> ((count - i - 1U) * 8U));
    };
    constexpr struct { std::uint32_t pc; const char* hash; } instructions[] = {
        {0x2acd8, "6302a58ccd51bff411d5949b0ae81b419dcb96a8f08bdbc1c05a700c63da88fc"},
        {0x2acda, "e3157cc8b4cfae83c10dbc29f03f4b71f98de6aca8faf1ae67a31345ce788378"},
        {0x2acdc, "315087c24de6c77cffaeb2e70cbc0b6be33c94a2c21b4707dc570e84e6379cd5"},
        {0x2acde, "344951c41bc30cc2c9873168d42c8edefeb60f8d403a10871448454c0d85251e"},
        {0x2ace0, "9ebad37de8d8528138e6157ed1189ffd07350a98217faa97a2116bbdc225ba79"}
    };
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-trace-table-loop", true, {}};
    using W = MemoryTransferElementWidth;
    const auto write = [&batch](std::uint32_t at, W width, std::uint32_t n) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            width, NativeRuntimeByteOrder::big_endian, n});
    };
    std::uint32_t pc = 0x2ace0, d0 = 7, d1 = c.eon_trace_d1;
    std::uint32_t a0 = c.eon_trace_a0, a1 = 12, saved = value(*saved_bytes);
    unsigned steps = 0;
    while (pc != 0x2ace4 && steps < 40) {
        const auto ins = std::ranges::find_if(instructions, [pc](const auto& i) { return i.pc == pc; });
        if (ins == std::end(instructions)
            || to_hex(sha256(std::span<const std::uint8_t>(code).subspan(pc - begin, 4))) != ins->hash)
            return {false, "Millennium Atari trace table instruction changed"};
        auto next_pc = pc + 2;
        switch (pc) {
        case 0x2ace0:
            d0 = (d0 & 0xffff0000U) | ((d0 - 1U) & 0xffffU);
            next_pc = (d0 & 0xffffU) == 0xffffU ? 0x2ace4 : 0x2acd8;
            break;
        case 0x2acd8: d1 = 0; break;
        case 0x2acda:
            if (a0 < 0x2ace8 || a0 + 2 > 0x2acf8) return {false, "Millennium Atari trace table read outside bounds"};
            d1 = (std::uint32_t((*table)[a0 - 0x2ace8]) << 8U) | (*table)[a0 - 0x2ace8 + 1U];
            a0 += 2;
            break;
        case 0x2acdc: d1 += c.eon_trace_a4; break;
        case 0x2acde:
            if (a1 < 12 || a1 > 0x24 || (a1 == 0x24 && d1 != 0x2ac92))
                return {false, "Millennium Atari trace table write outside bounds"};
            write(a1, W::longword, d1);
            a1 += 4;
            break;
        default: return {false, "Millennium Atari trace table instruction unavailable"};
        }
        write_code(pc, 4, saved);
        if (next_pc < begin + 4 || next_pc + 4 > begin + code.size())
            return {false, "Millennium Atari trace table target outside bounds"};
        const auto cipher = read_code(next_pc, 4);
        const auto key = ~read_code(next_pc - 4U, 4);
        write_code(next_pc, 4, cipher ^ ((key << 16U) | (key >> 16U)));
        saved = cipher;
        pc = next_pc;
        ++steps;
    }
    if (pc != 0x2ace4 || a1 != 0x28 || a0 != 0x2acf8 || d0 != 0xffff
        || d1 != 0x2ac92 || steps != 36
        || to_hex(sha256(std::span<const std::uint8_t>(code).subspan(pc - begin, 4)))
            != "7253dc34e10ccc9570456553e51e929f7c78f23c05afac503ce7f642bf3d3ef8")
        return {false, "Millennium Atari trace table did not reach its verified return"};
    for (std::size_t i = 0; i < code.size(); ++i)
        if (code[i] != (*original)[i]) write(begin + static_cast<std::uint32_t>(i), W::byte, code[i]);
    write(0xf57e4, W::longword, d0);
    write(0xf57e8, W::longword, a0);
    write(0xf57ec, W::longword, a1);
    write(0xf57f2, W::longword, pc);
    write(0x2ab94, W::longword, pc);
    write(0x2ab98, W::longword, saved);
    auto staged = memory;
    const auto applied = staged.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    auto next = c;
    next.eon_trace_d0 = d0;
    next.eon_trace_d1 = d1;
    next.eon_trace_a0 = a0;
    next.eon_trace_a1 = a1;
    next.eon_trace_return_pc = pc;
    next.game_init_second_config_callback_pc = pc;
    next.local_instruction_count += steps * 15U;
    next.last_sequence += steps;
    memory = std::move(staged);
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_store(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_trace_return_boundary
        || !c.eon_illegal_trace_enabled || c.eon_supervisor_a7 != 0xf57f6
        || c.eon_trace_return_pc != 0x2acde || c.eon_trace_d0 != 7
        || c.eon_trace_a0 != 0x2acea || c.eon_trace_a1 != 8
        || c.eon_trace_d1 != 0x2b262 || c.eon_trace_a4 != 0x2ab9c
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari trace store unavailable"};
    const auto instruction = memory.read_linear_range(0x2acde, 4);
    const auto saved = memory.read_linear_range(0x2ab98, 4);
    const auto target = memory.read_linear_range(0x2ace0, 4);
    const auto prefix = memory.read_linear_range(0x2acdc, 2);
    const auto pointer = memory.read_linear_range(0x2ab94, 4);
    const auto vector = memory.read_linear_range(0x24, 4);
    const auto stack = memory.read_linear_range(0xf57f2, 4);
    const auto handler = memory.read_linear_range(0x2ac92, 0x2c);
    const auto hash_is = [](const auto& bytes, const char* hash) {
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto value = [](const auto& bytes) {
        std::uint32_t n = 0;
        for (auto b : bytes) n = (n << 8U) | b;
        return n;
    };
    if (!hash_is(instruction, "344951c41bc30cc2c9873168d42c8edefeb60f8d403a10871448454c0d85251e")
        || !hash_is(saved, "7991accd2707743e7f523b503819282950530ff8361a21617a74bc07670befee")
        || !hash_is(target, "5f725640e866d2f703a652852914f9b797f6601ac33e2fe1120af35660f861a4")
        || !hash_is(prefix, "22d6a325e40be882ceb627298e286f16dbd3aad39677d386a73158be3744a381")
        || !hash_is(handler, "2a7961aeb579f4fc56fc04f8d0a3e272005cd32c15107db372ca11d94542d736")
        || !pointer || value(*pointer) != 0x2acde || !vector || value(*vector) != 0x2ac92
        || !stack || value(*stack) != 0x2acde)
        return {false, "Millennium Atari trace store source changed"};
    const auto key = (value(*prefix) << 16U) | (value(*saved) >> 16U);
    const auto inverted = ~key;
    const auto restored = ((value(*saved) & 0xffffU) << 16U) | (value(*target) & 0xffffU);
    const auto decoded = restored ^ ((inverted << 16U) | (inverted >> 16U));
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-trace-store", true, {}};
    using W = MemoryTransferElementWidth;
    const auto write = [&batch](std::uint32_t address, W width, std::uint32_t n) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, n});
    };
    write(8, W::longword, c.eon_trace_d1);
    write(0xf57e4, W::longword, c.eon_trace_d0);
    write(0xf57e8, W::longword, c.eon_trace_a0);
    write(0xf57ec, W::longword, 12);
    write(0xf57f2, W::longword, 0x2ace0);
    write(0x2acde, W::word, value(*saved) >> 16U);
    write(0x2ab94, W::longword, 0x2ace0);
    write(0x2ab98, W::longword, restored);
    write(0x2ace0, W::longword, decoded);
    auto staged = memory;
    const auto applied = staged.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    auto next = c;
    next.eon_trace_a1 = 12;
    next.eon_trace_return_pc = 0x2ace0;
    next.game_init_second_config_callback_pc = 0x2ace0;
    next.local_instruction_count += 15;
    ++next.last_sequence;
    memory = std::move(staged);
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_data(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_trace_return_boundary
        || !c.eon_illegal_trace_enabled || c.eon_supervisor_a7 != 0xf57f6
        || c.eon_trace_return_pc != 0x2acd8 || c.eon_trace_d0 != 7
        || c.eon_trace_a1 != 8 || c.eon_trace_a4 != 0x2ab9c
        || c.last_sequence > std::numeric_limits<std::uint64_t>::max() - 3)
        return {false, "Millennium Atari trace data unavailable"};
    struct SpanIdentity {
        std::uint32_t pc;
        const char* instruction;
        const char* saved;
        const char* target;
        const char* key_prefix;
    };
    constexpr SpanIdentity spans[] = {
        {0x2acd8, "6302a58ccd51bff411d5949b0ae81b419dcb96a8f08bdbc1c05a700c63da88fc",
         "f5221f3d1b82382346539bf604924739df4ff616e2f31abdd35998cc98677f39",
         "1530843f67985db0aa0aa327f2a1f65c4e4ae97a253d235ac9820df61c54e0de",
         "c23331b46f1cf2b0dd5f0caa124c3901838134e6b3b9085ccc4a34cc9a6fcb67"},
        {0x2acda, "e3157cc8b4cfae83c10dbc29f03f4b71f98de6aca8faf1ae67a31345ce788378",
         "6dfad711513a3db7fdd4fc1f1783ebf41ed750e40d2e97e22c89f976120f1b3a",
         "22c863510b529ab0cfb6058675e9114ceb0e0a7f5f0cc4d1f4de107ce061eb23",
         "cb779847d31119bfb552628322df28f3d7da22402352aad557e531ef80ac8299"},
        {0x2acdc, "315087c24de6c77cffaeb2e70cbc0b6be33c94a2c21b4707dc570e84e6379cd5",
         "1efe175a89e33f60b6400584fce58a24df6986179b76c270a77c32536e1a60da",
         "74ee16c918e0d6e835b7b0662468b4c53657d6e9c9d2abde583f642647d33198",
         "7732499c169c9d9fecee01f4f96255f00ff527933c10909bdb21f4fa721f4f20"}
    };
    auto staged = memory;
    const auto operand = staged.read_linear_range(0x2ace8, 2);
    if (!operand || to_hex(sha256(*operand)) != "f8bc5f7c02ba5d053b4332c4bbbcb25aab9592b24342fcd596c70bec2c38c626")
        return {false, "Millennium Atari trace data operand changed"};
    const auto value = [](const auto& bytes) {
        std::uint32_t n = 0;
        for (auto b : bytes) n = (n << 8U) | b;
        return n;
    };
    std::uint32_t a0 = 0x2ace8, d1 = 0;
    for (const auto& span : spans) {
        const auto instruction = staged.read_linear_range(span.pc, 4);
        const auto saved = staged.read_linear_range(0x2ab98, 4);
        const auto target = staged.read_linear_range(span.pc + 2, 4);
        const auto prefix = staged.read_linear_range(span.pc - 2, 2);
        const auto pointer = staged.read_linear_range(0x2ab94, 4);
        const auto vector = staged.read_linear_range(0x24, 4);
        const auto stack = staged.read_linear_range(0xf57f2, 4);
        const auto failure = [&](const char* part) {
            return MillenniumAtariConfigConsumerResult{false,
                "Millennium Atari trace data " + std::to_string(span.pc) + " " + part + " changed"};
        };
        if (!instruction || to_hex(sha256(*instruction)) != span.instruction) return failure("instruction");
        if (!saved || to_hex(sha256(*saved)) != span.saved) return failure("saved");
        if (!target || to_hex(sha256(*target)) != span.target) return failure("target");
        if (!prefix || to_hex(sha256(*prefix)) != span.key_prefix) return failure("key");
        if (!pointer || value(*pointer) != span.pc || !vector || value(*vector) != 0x2ac92
            || !stack || value(*stack) != span.pc) return failure("trace frame");
        const auto handler = staged.read_linear_range(0x2ac92, 0x2c);
        if (!handler || to_hex(sha256(*handler)) != "2a7961aeb579f4fc56fc04f8d0a3e272005cd32c15107db372ca11d94542d736")
            return {false, "Millennium Atari trace handler changed"};
        if (span.pc == 0x2acd8) d1 = 0;
        else if (span.pc == 0x2acda) { d1 = value(*operand); a0 += 2; }
        else d1 += c.eon_trace_a4;
        const auto key = (value(*prefix) << 16U) | (value(*saved) >> 16U);
        const auto inverted = ~key;
        const auto restored_target = ((value(*saved) & 0xffffU) << 16U) | (value(*target) & 0xffffU);
        const auto decoded = restored_target ^ ((inverted << 16U) | (inverted >> 16U));
        NativeRuntimeEffectBatch batch{"millennium-atari-eon-trace-data-" + std::to_string(span.pc), true, {}};
        const auto write = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t n) {
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                width, NativeRuntimeByteOrder::big_endian, n});
        };
        using W = MemoryTransferElementWidth;
        write(0xf57e4, W::longword, c.eon_trace_d0);
        write(0xf57e8, W::longword, a0);
        write(0xf57ec, W::longword, c.eon_trace_a1);
        write(0xf57f2, W::longword, span.pc + 2);
        write(span.pc, W::word, value(*saved) >> 16U);
        write(0x2ab94, W::longword, span.pc + 2);
        write(0x2ab98, W::longword, restored_target);
        write(span.pc + 2, W::longword, decoded);
        const auto applied = staged.apply(batch);
        if (!applied.accepted) return {false, applied.error};
    }
    auto next = c;
    next.eon_trace_a0 = a0;
    next.eon_trace_d1 = d1;
    next.eon_trace_return_pc = 0x2acde;
    next.game_init_second_config_callback_pc = 0x2acde;
    next.local_instruction_count += 45;
    next.last_sequence += 3;
    memory = std::move(staged);
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_moveq(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_trace_return_boundary
        || !c.eon_illegal_trace_enabled || c.eon_supervisor_a7 != 0xf57f6
        || c.eon_trace_return_pc != 0x2acd6 || c.eon_trace_a4 != 0x2ab9c
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari trace MOVEQ unavailable"};
    const auto instruction = memory.read_linear_range(0x2acd6, 4);
    const auto saved = memory.read_linear_range(0x2ab98, 4);
    const auto key_prefix = memory.read_linear_range(0x2acd4, 2);
    const auto target = memory.read_linear_range(0x2acd8, 4);
    const auto handler = memory.read_linear_range(0x2ac92, 0x2c);
    const auto pointer = memory.read_linear_range(0x2ab94, 4);
    const auto vector = memory.read_linear_range(0x24, 4);
    const auto stack = memory.read_linear_range(0xf57f2, 4);
    const auto value = [](const auto& bytes) {
        std::uint32_t n = 0;
        for (auto b : bytes) n = (n << 8U) | b;
        return n;
    };
    if (!instruction || to_hex(sha256(*instruction)) != "88328163994d9a69e81ff5f49f5fd56de3cd1d9e38b8c8f77d8a5b02f1f20fd3"
        || !saved || to_hex(sha256(*saved)) != "051a150f17e38ebde9c85e441818f257592ad03798fe9dfb715c61f8d51a6a5e"
        || !key_prefix || (*key_prefix)[0] != 0x40 || (*key_prefix)[1] != 0xb1
        || !target || to_hex(sha256(*target)) != "eb29c0b3527e3776bfc40d6956aefb66c193969d5e07157aaa0c59204aee3c62"
        || !handler || to_hex(sha256(*handler)) != "2a7961aeb579f4fc56fc04f8d0a3e272005cd32c15107db372ca11d94542d736"
        || !pointer || value(*pointer) != 0x2acd6 || !vector || value(*vector) != 0x2ac92
        || !stack || value(*stack) != 0x2acd6)
        return {false, "Millennium Atari trace MOVEQ source changed"};
    // MOVEQ #7,D0. The trace handler saves D0 before restoring the
    // previous ciphertext and reading the overlapping PC-4 key.
    const auto key = (value(*key_prefix) << 16U) | (value(*saved) >> 16U);
    const auto inverted = ~key;
    const auto restored_target = ((value(*saved) & 0xffffU) << 16U) | (value(*target) & 0xffffU);
    const auto decoded = restored_target ^ ((inverted << 16U) | (inverted >> 16U));
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-trace-moveq", true, {}};
    const auto write = [&batch](std::uint32_t address, std::uint32_t n) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, n});
    };
    write(0xf57e4, 7);
    write(0xf57f2, 0x2acd8);
    // The following decode overwrites the low word of the restored long.
    // Project the final non-overlapping writes as one batch.
    batch.effects.push_back({batch.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2acd6},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, value(*saved) >> 16U});
    write(0x2ab94, 0x2acd8);
    write(0x2ab98, restored_target);
    write(0x2acd8, decoded);
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_trace_d0 = 7;
    next.eon_trace_return_pc = 0x2acd8;
    next.game_init_second_config_callback_pc = 0x2acd8;
    next.local_instruction_count += 15;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_lea_a4(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_trace_return_boundary
        || !c.eon_illegal_trace_enabled || c.eon_supervisor_a7 != 0xf57f6
        || c.eon_trace_return_pc != 0x2acd2 || c.eon_trace_a1 != 8
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari trace LEA A4 unavailable"};
    const auto ins = memory.read_linear_range(0x2acd2, 4);
    const auto saved = memory.read_linear_range(0x2ab98, 4);
    const auto handler = memory.read_linear_range(0x2ac92, 0x2c);
    const auto ptr = memory.read_linear_range(0x2ab94, 4);
    const auto vector = memory.read_linear_range(0x24, 4);
    const auto stack = memory.read_linear_range(0xf57f2, 4);
    const auto target = memory.read_linear_range(0x2acd6, 4);
    const auto value = [](const auto& bytes) {
        std::uint32_t n = 0;
        for (auto b : bytes) n = (n << 8U) | b;
        return n;
    };
    if (!ins || value(*ins) != 0x49fafec8U || !saved || value(*saved) != 0xb60d40b1U
        || !handler || to_hex(sha256(*handler)) != "2a7961aeb579f4fc56fc04f8d0a3e272005cd32c15107db372ca11d94542d736"
        || !ptr || value(*ptr) != 0x2acd2 || !vector || value(*vector) != 0x2ac92
        || !stack || value(*stack) != 0x2acd2 || !target)
        return {false, "Millennium Atari trace LEA A4 source changed"};
    const auto a4 = static_cast<std::uint32_t>(0x2acd4 + static_cast<std::int16_t>(0xfec8));
    if (a4 != 0x2ab9c) return {false, "Millennium Atari trace LEA A4 target changed"};
    constexpr std::uint32_t inverted = ~0xb60d40b1U;
    const auto decoded = value(*target) ^ ((inverted << 16U) | (inverted >> 16U));
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-trace-lea-a4", true, {}};
    const auto write = [&batch](std::uint32_t address, std::uint32_t n) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, n});
    };
    // The handler does not save A4; it remains live across RTE.
    write(0xf57f2, 0x2acd6);
    write(0x2acd2, value(*saved));
    write(0x2ab94, 0x2acd6);
    write(0x2ab98, value(*target));
    write(0x2acd6, decoded);
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_trace_a4 = a4;
    next.eon_trace_return_pc = 0x2acd6;
    next.game_init_second_config_callback_pc = 0x2acd6;
    next.local_instruction_count += 15;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_movea(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_trace_return_boundary
        || !c.eon_illegal_trace_enabled || c.eon_supervisor_a7 != 0xf57f6
        || c.eon_trace_return_pc != 0x2accc
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari trace MOVEA unavailable"};
    const auto ins = memory.read_linear_range(0x2accc, 6);
    const auto handler = memory.read_linear_range(0x2ac92, 0x2c);
    const auto saved = memory.read_linear_range(0x2ab98, 4);
    const auto ptr = memory.read_linear_range(0x2ab94, 4);
    const auto vector = memory.read_linear_range(0x24, 4);
    const auto stack = memory.read_linear_range(0xf57f2, 4);
    const auto key = memory.read_linear_range(0x2acce, 4);
    const auto target = memory.read_linear_range(0x2acd2, 4);
    const auto value = [](const auto& bytes) {
        std::uint32_t n = 0;
        for (auto b : bytes) n = (n << 8U) | b;
        return n;
    };
    if (!ins || (*ins)[0] != 0x22 || (*ins)[1] != 0x7c
        || (*ins)[2] != 0 || (*ins)[3] != 0 || (*ins)[4] != 0 || (*ins)[5] != 8
        || !handler || to_hex(sha256(*handler)) != "2a7961aeb579f4fc56fc04f8d0a3e272005cd32c15107db372ca11d94542d736"
        || !saved || value(*saved) != 0x22624186U
        || !ptr || value(*ptr) != 0x2accc || !vector || value(*vector) != 0x2ac92
        || !stack || value(*stack) != 0x2accc || !key || value(*key) != 8
        || !target || value(*target) != 0xb60d40b1U)
        return {false, "Millennium Atari trace MOVEA source changed"};
    // Restore the previous ciphertext before reading PC-4. The key
    // overlaps the restored longword by two bytes.
    constexpr std::uint32_t inverted = ~0x41860008U;
    constexpr auto decoded = 0xb60d40b1U ^ ((inverted << 16U) | (inverted >> 16U));
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-trace-movea", true, {}};
    const auto write = [&batch](std::uint32_t address, std::uint32_t n) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, n});
    };
    write(0xf57ec, 8); // MOVEM saved A1
    write(0xf57f2, 0x2acd2);
    write(0x2accc, value(*saved));
    write(0x2ab94, 0x2acd2);
    write(0x2ab98, value(*target));
    write(0x2acd2, decoded);
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_trace_a1 = 8;
    next.eon_trace_return_pc = 0x2acd2;
    next.game_init_second_config_callback_pc = 0x2acd2;
    next.local_instruction_count += 15;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_lea(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_trace_return_boundary
        || !c.eon_illegal_trace_enabled || c.eon_supervisor_a7 != 0xf57f6
        || c.eon_trace_return_pc != 0x2acc8
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari trace LEA is unavailable"};
    const auto instruction = memory.read_linear_range(0x2acc8, 4);
    const auto handler = memory.read_linear_range(0x2ac92, 0x2c);
    const auto pointer = memory.read_linear_range(0x2ab94, 4);
    const auto saved = memory.read_linear_range(0x2ab98, 4);
    const auto vector = memory.read_linear_range(0x24, 4);
    const auto stack_pc = memory.read_linear_range(0xf57f2, 4);
    const auto target = memory.read_linear_range(0x2accc, 4);
    const auto as_long = [](const auto& bytes) {
        std::uint32_t value = 0;
        for (const auto byte : bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!instruction || to_hex(sha256(*instruction)) != "44b0465f247302a36902878eb76729f5688d3a37184cb5080c7f9d4221a9cbbb"
        || !handler || to_hex(sha256(*handler)) != "2a7961aeb579f4fc56fc04f8d0a3e272005cd32c15107db372ca11d94542d736"
        || !pointer || as_long(*pointer) != 0x2acc8 || !saved
        || to_hex(sha256(*saved)) != "2c6bf0251072ed0afe98b30ec827fc45673f3c8fba111124fae8d1cda6be9c58"
        || !vector || as_long(*vector) != 0x2ac92 || !stack_pc || as_long(*stack_pc) != 0x2acc8
        || !target || to_hex(sha256(*target)) != "900c7ed5ba2be85c6bfef03b9dbd49e7eda08c0a570d49e034840beebbdabe57")
        return {false, "Millennium Atari trace LEA source changed"};
    const auto displacement = static_cast<std::int16_t>(
        (static_cast<std::uint16_t>((*instruction)[2]) << 8U) | (*instruction)[3]);
    const auto a0 = static_cast<std::uint32_t>(0x2acca + displacement);
    if (a0 != 0x2ace8) return {false, "Millennium Atari trace LEA target changed"};
    // LEA sets A0 without changing flags. The trace handler restores the
    // current ciphertext before reading the next key at PC-4, which is
    // therefore the saved ciphertext in this adjacent-instruction case.
    const auto inverted = ~as_long(*saved);
    const auto decoded = as_long(*target) ^ ((inverted << 16U) | (inverted >> 16U));
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-trace-lea", true, {}};
    const auto write = [&batch](std::uint32_t address, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, value});
    };
    write(0xf57e8, a0); // MOVEM saves the new A0 on the supervisor stack.
    write(0xf57f2, 0x2accc);
    write(0x2acc8, as_long(*saved));
    write(0x2ab94, 0x2accc);
    write(0x2ab98, as_long(*target));
    write(0x2accc, decoded);
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_trace_return_pc = 0x2accc;
    next.game_init_second_config_callback_pc = 0x2accc;
    next.local_instruction_count += 15;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_trace_entry(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_illegal_boundary
        || c.game_init_second_config_callback_pc != 0x2abe2 || c.eon_supervisor_a7 != 0xf57f6
        || !c.eon_illegal_vector_original_unknown || c.eon_illegal_vector_target != 0x2ac58
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari trace entry is unavailable"};
    const auto handler = memory.read_linear_range(0x2ac58, 0x66);
    const auto key = memory.read_linear_range(0x2abe0, 4);
    const auto encrypted = memory.read_linear_range(0x2abe4, 4);
    const auto vector = memory.read_linear_range(0x10, 4);
    const auto pointer = memory.read_linear_range(0x2ab94, 4);
    const auto as_long = [](const auto& bytes) {
        std::uint32_t value = 0;
        for (const auto byte : bytes) value = (value << 8U) | byte;
        return value;
    };
    if (!handler || to_hex(sha256(*handler)) != "ee387cc700dcb99f2c29e079666642afb70e02f1710127382926ef62750244dd"
        || !key || to_hex(sha256(*key)) != "e758f108493f0d7f88afc2de3690848d384aef4cae87b266c9a0ed3688b613d9"
        || !encrypted || to_hex(sha256(*encrypted)) != "3025427854cf8dfad214204eeaf93359c4b299dff46ecd176e5d26a39517fb32"
        || !vector || as_long(*vector) != 0x2ac58 || !pointer || as_long(*pointer) != 0x2ab94)
        return {false, "Millennium Atari trace entry source changed"};
    // The preceding illegal exception cleared T. The second exception
    // therefore takes BEQ after BCHG sets T in its saved SR. RTE restores
    // trace mode with IPL 7 and resumes at the advanced fault PC.
    const auto inverted = ~as_long(*key);
    const auto mask = (inverted << 16U) | (inverted >> 16U);
    const auto decoded = as_long(*encrypted) ^ mask;
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-second-trace-entry", true, {}};
    const auto write = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    // MOVEM saves D0/A0/A1. Only A0 and the owned bytes of D0
    // are available. A1 and the exception SR remain opaque.
    for (std::uint32_t i = 0; i < 4; ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x08 + i});
        if (value) write(0xf57e4 + i, MemoryTransferElementWidth::byte, *value);
        else batch.invalidate_linear_ranges.push_back({0xf57e4 + i, 1});
    }
    batch.invalidate_linear_ranges.push_back({0xf57ec, 6});
    write(0xf57e8, MemoryTransferElementWidth::longword, 0x2ab94);
    write(0xf57f2, MemoryTransferElementWidth::longword, 0x2abe4);
    write(0x20, MemoryTransferElementWidth::longword, 0x2b1e2);
    write(0x24, MemoryTransferElementWidth::longword, 0x2ac92);
    write(0x2ab94, MemoryTransferElementWidth::longword, 0x2abe4);
    write(0x2ab98, MemoryTransferElementWidth::longword, as_long(*encrypted));
    write(0x2abe4, MemoryTransferElementWidth::longword, decoded);
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_illegal_trace_enabled = true;
    next.eon_illegal_trace_pc = 0x2abe4;
    next.game_init_second_config_callback_pc = 0x2abe4;
    next.state = State::game_init_second_config_trace_entry_boundary;
    next.local_instruction_count += 20;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_second_illegal_handler(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_vector_read_boundary
        || c.game_init_second_config_callback_pc != 0x2abae || c.eon_callback_a6 != 0x2ab6c
        || c.eon_supervisor_a7 != 0xf57fc
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari second illegal handler is unavailable"};
    const auto code = memory.read_linear_range(0x2abae, 0x36);
    if (!code || to_hex(sha256(*code)) != "9a413186e13bfbba16ab4daa81bb9cac0f0a10f2e7b178d2391c9b39ccae6b9d")
        return {false, "Millennium Atari second illegal handler source changed"};
    const auto byte_at = [&memory](std::uint32_t address) {
        return memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address});
    };
    // The original TOS illegal vector is opaque. It is saved in D0, replaced
    // by the PEA target, then restored at $2abc0 before the vector table read.
    for (std::uint32_t i = 0; i < 4; ++i)
        if (byte_at(0x10 + i))
            return {false, "Millennium Atari original illegal vector is already owned"};
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-second-illegal-handler", true, {}};
    const auto write = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            width, NativeRuntimeByteOrder::big_endian, value});
    };
    // $2abc6 reads the restored $08-$27 vector table. Preserve each
    // owned byte and revoke the corresponding destination byte otherwise.
    for (std::uint32_t i = 0; i < 32; ++i) {
        const auto value = byte_at(0x08 + i);
        if (value) write(0x2ab6c + i, MemoryTransferElementWidth::byte, *value);
        else batch.invalidate_linear_ranges.push_back({0x2ab6c + i, 1});
    }
    // The 68000 illegal exception stacks the faulting PC and an opaque SR
    // on the Eon supervisor stack. The handler installs the next vector and
    // writes its callback pointer before the next ILLEGAL at $2abe2.
    batch.invalidate_linear_ranges.push_back({0xf57f6, 2});
    write(0xf57f8, MemoryTransferElementWidth::longword, 0x2abbe);
    write(0x10, MemoryTransferElementWidth::longword, 0x2ac58);
    write(0x2ab94, MemoryTransferElementWidth::longword, 0x2ab94);
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_illegal_vector_original_unknown = true;
    next.eon_illegal_vector_target = 0x2ac58;
    next.eon_illegal_callback_a0 = 0x2ab94;
    next.eon_supervisor_a7 -= 6;
    next.game_init_second_config_callback_pc = 0x2abe2;
    next.state = State::game_init_second_config_illegal_boundary;
    next.local_instruction_count += 11;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_game_init_palette(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    const bool start = c.state == State::game_init_complete && c.eon_palette_fade_pass == 0;
    const bool fade = c.state == State::game_init_palette_outer_recurrence_boundary
        && c.eon_palette_fade_pass > 0 && c.eon_palette_fade_pass <= 7;
    const bool finish = c.state == State::game_init_palette_terminal_xbios_selector_6_boundary
        && c.eon_palette_fade_pass == 7;
    if (!c.eon_game_init_decoded || c.eon_game_init_palette_complete || (!start && !fade && !finish)
        || !c.eon_palette_pending || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari palette transition is unavailable"};
    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!matches(0x2b448, 128, "3a422e521a489d846bd07f3127bccd2bfcadf39fd1d21b5674dd857accb48565")
        || !matches(0x2aaf2, 18, "155575e295ad1e7831c0eef9809316db6f68321beb0661c03b7c14bb141f793e")
        || !matches(0x2a66c, 96, "a2263d35c251e787a9a5705a5277bcf641321817f825e7689081280fbd157dfe"))
        return {false, "Millennium Atari palette code or source changed"};
    auto next = c;
    // Eon commits the pending palette at the next host-driven display step.
    // This does not claim execution of the registered original VBL callback.
    next.eon_active_palette = c.eon_palette_words;
    ++next.eon_display_revision;
    ++next.last_sequence;
    if (finish) {
        if (!matches(0x2a64c, 32, "77b4492c7cf619c9046e54e4a75c2956d78ddae0d00f6c5edac68b0a3473d5b6"))
            return {false, "Millennium Atari terminal palette changed"};
        next.eon_palette_pending = false;
        next.eon_game_init_palette_complete = true;
        next.game_init_palette_rts_return_address = 0x2ab04;
        next.game_init_second_config_open = true;
        next.caller_d7 = 0x2a634;
        next.next_jsr_address = 0x2ab0a;
        next.next_jsr_target = 0x2aa0c;
        next.state = State::jsr_2aa0c_boundary;
        checkpoint_ = std::move(next);
        return {true, {}};
    }
    if (fade && c.eon_palette_fade_pass == 7) {
        const auto terminal = memory.read_linear_range(0x2a64c, 32);
        if (!terminal || to_hex(sha256(*terminal)) != "77b4492c7cf619c9046e54e4a75c2956d78ddae0d00f6c5edac68b0a3473d5b6")
            return {false, "Millennium Atari terminal palette changed"};
        for (std::size_t i = 0; i < 16; ++i)
            next.eon_palette_words[i] = static_cast<std::uint16_t>(((*terminal)[i*2] << 8U) | (*terminal)[i*2+1]);
        next.selector_6_pointer_argument = 0x2a64c;
        next.xbios_trap_address = 0x2b4c2;
        next.state = State::game_init_palette_terminal_xbios_selector_6_boundary;
        checkpoint_ = std::move(next);
        return {true, {}};
    }
    if (start && (!matches(0x2b428, 32, "66687aadf862bd776c8fc18b8e9f8e20089714856ee233b3902a591d0d5f2925")
        || !matches(0x2b3c8, 96, "2ea9ab9198d1638007400cd2c3bef1cc745b864b76011a0e1bc52180ac6452d4")
        || c.caller_a5 != 0xffd06))
        return {false, "Millennium Atari palette initial state changed"};
    const auto source = memory.read_linear_range(start ? 0x2a66c : 0x2b3c8, 96);
    const auto destination = memory.read_linear_range(0x2b428, 32);
    if (!source || !destination) return {false, "Millennium Atari palette work area is not owned"};
    std::array<std::uint8_t,96> work{};
    std::array<std::uint16_t,16> palette{};
    std::copy(source->begin(), source->end(), work.begin());
    for (std::size_t i = 0; i < 16; ++i) {
        palette[i] = static_cast<std::uint16_t>(((*destination)[2*i] << 8U) | (*destination)[2*i+1]);
        if (!start && palette[i] != c.eon_palette_words[i])
            return {false, "Millennium Atari palette work words changed"};
    }
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-palette-" + std::to_string(c.eon_palette_fade_pass + 1U), true, {}};
    const auto write = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    if (start) {
        // The clear uses the carried A5, which is six bytes beyond the
        // visible screen. The saved A3 supplies the terminal Setpalette pointer.
        for (std::uint32_t i = 0; i < 8; ++i) write(c.caller_a5 + i * 4U, Width::longword, 0);
    }
    std::array<bool,16> changed{};
    for (std::uint32_t group = 0; group < 16; ++group) {
        for (std::uint32_t lane = 0; lane < 3; ++lane) {
            const auto offset = group * 6U + lane * 2U;
            const auto sum = static_cast<std::uint16_t>(work[offset] + work[offset + 1U]);
            if (sum > 0xffU) {
                palette[group] = static_cast<std::uint16_t>(palette[group] + (0x100U >> (lane * 4U)));
                changed[group] = true;
            }
            work[offset] = static_cast<std::uint8_t>(sum);
        }
    }
    // Publish the final value of each destination once. The native memory
    // batch rejects overlapping writes within a transaction.
    for (std::uint32_t i = 0; i < 96; ++i)
        if (start || (i & 1U) == 0) write(0x2b3c8 + i, Width::byte, work[i]);
    for (std::uint32_t i = 0; i < 16; ++i)
        if (changed[i]) write(0x2b428 + i * 2U, Width::word, palette[i]);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_palette_words = palette;
    ++next.eon_palette_fade_pass;
    next.selector_6_pointer_argument = 0x2b428;
    next.xbios_trap_address = 0x2b4ac;
    next.xbios_selector = 6;
    next.state = State::game_init_palette_outer_recurrence_boundary;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_game_init_decode(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (!c.eon_first_config_read || c.eon_game_init_decoded || c.state != State::jsr_2b2be_boundary
        || c.next_jsr_address != 0x2aaec || c.next_jsr_target != 0x2b2be
        || c.caller_a5 != c.eon_display_base || c.eon_display_base != 0xf8000
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari game-init decode is unavailable"};
    const auto code = memory.read_linear_range(0x2b2be, 266);
    const auto source = memory.read_linear_range(0x2c24a, 9597);
    if (!code || to_hex(sha256(*code)) != "38c314803bf3b984568e54ad171141cbe724976176562fbb1adc908c4f3a4825"
        || !source || to_hex(sha256(*source)) != "a28a49eea33a14210193bbe6e36abf95700ac6789681bf1a9eac5d09a0999055")
        return {false, "Millennium Atari game-init code or C source changed"};
    constexpr std::uint32_t screen = 0xf8000;
    for (std::uint32_t i = 0; i < 32000; ++i)
        if (memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, screen + i}))
            return {false, "Millennium Atari game-init display is already owned"};
    const auto word = [&source](std::size_t offset) {
        return static_cast<std::uint16_t>(((*source)[offset] << 8U) | (*source)[offset + 1U]);
    };
    const auto d6 = static_cast<std::uint16_t>(((word(2) - 1U) >> 2U) + 1U);
    const auto d7 = static_cast<std::uint16_t>(word(4) & 0xffU);
    if (word(2) != 80 || d6 != 20 || d7 != 200)
        return {false, "Millennium Atari game-init dimensions changed"};
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-game-init-decode", true, {}};
    batch.effects.reserve(16002);
    const auto write_word = [&batch](std::uint32_t address, std::uint16_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, value});
    };
    write_word(0x2b2ba, d6);
    write_word(0x2b2bc, d7);
    std::size_t pos = 6, read_end = 6;
    std::uint32_t plane = 0, row = 0, column = 0, packets = 0, words = 0, last_count = 0;
    while (plane < 4) {
        if (pos >= source->size()) return {false, "Millennium Atari game-init packet exceeds C source"};
        const auto header = (*source)[pos++];
        if (pos > read_end) read_end = pos;
        ++packets;
        enum class Mode { literal, repeated_byte, reversed_pair };
        Mode mode;
        std::uint32_t count;
        std::uint16_t value = 0;
        if ((header & 0xc0U) == 0) {
            mode = Mode::literal;
            count = header + 1U;
        } else if ((header & 0x40U) == 0) {
            mode = Mode::reversed_pair;
            if (pos >= source->size()) return {false, "Millennium Atari extended count exceeds C source"};
            count = ((header & 0x3fU) << 8U) | (*source)[pos++];
        } else if (header & 0x80U) {
            mode = Mode::reversed_pair;
            count = header & 0x3fU;
        } else {
            mode = Mode::repeated_byte;
            count = header & 0x3fU;
            if (pos >= source->size()) return {false, "Millennium Atari repeated byte exceeds C source"};
            const auto byte = (*source)[pos++];
            value = static_cast<std::uint16_t>((byte << 8U) | byte);
        }
        if (pos > read_end) read_end = pos;
        if (mode == Mode::reversed_pair) {
            if (pos + 2U > source->size()) return {false, "Millennium Atari pair exceeds C source"};
            value = static_cast<std::uint16_t>(((*source)[pos + 1U] << 8U) | (*source)[pos]);
            if (pos + 2U > read_end) read_end = pos + 2U;
        }
        if (!count) count = 65536U;
        for (std::uint32_t n = 0; n < count && plane < 4; ++n) {
            if (mode == Mode::literal) {
                if (pos + 2U > source->size()) return {false, "Millennium Atari literal pair exceeds C source"};
                value = word(pos);
                pos += 2U;
                if (pos > read_end) read_end = pos;
            }
            write_word(screen + plane * 2U + row * 160U + column * 8U, value);
            ++words;
            last_count = count - n;
            if (++column == 20) {
                column = 0;
                if (++row == 200) { row = 0; ++plane; }
            }
        }
        // The last plane exits before the source's post-run ADDQ #2,A4.
        if (mode == Mode::reversed_pair && plane < 4) pos += 2U;
    }
    if (words != 16000 || batch.effects.size() != 16002)
        return {false, "Millennium Atari game-init output size changed"};
    auto next = c;
    next.eon_game_init_decoded = true;
    next.eon_game_init_packet_count = packets;
    next.eon_game_init_source_bytes = static_cast<std::uint32_t>(read_end);
    next.eon_game_init_screen_words = words;
    next.game_init_a3 = 0x2b2ba;
    next.game_init_a0 = screen + 6U;
    next.game_init_a6 = screen + 6U + 199U * 160U;
    next.caller_a5 = screen + 6U + 32000U;
    next.game_init_source_address = 0x2c24aU + static_cast<std::uint32_t>(pos);
    next.game_init_d5 = next.game_init_d6 = next.game_init_d7 = 0;
    next.game_init_d2 = static_cast<std::uint16_t>(last_count);
    next.game_init_completed_planes = 4;
    next.game_init_next_instruction = 0x2b3c6;
    next.state = State::game_init_complete;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    ++next.last_sequence;
    ++next.local_instruction_count;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_first_config_read(
    std::span<const std::uint8_t> payload, NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (!c.eon_first_fopen_prefix_executed || c.eon_first_config_read
        || c.state != State::gemdos_selector_61_boundary || c.gemdos_trap_address != 0x2a5b4
        || c.gemdos_selector != 0x3d || c.gemdos_open_mode != 2 || c.gemdos_filename_pointer != 0x2a640
        || c.last_sequence > std::numeric_limits<std::uint64_t>::max() - 3U
        || payload.size() != 9597 || to_hex(sha256(payload)) !=
            "a28a49eea33a14210193bbe6e36abf95700ac6789681bf1a9eac5d09a0999055")
        return {false, "Millennium Atari first read-only config is unavailable"};
    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!matches(0x2a640, 12, "0767c1675356ee7f288dcca2e719156e419d83ed17bf61eeb6307bc6ecb6e07e")
        || !matches(0x2a5aa, 0x44, "a5b07aba3ae42fbba09508be482d9396e584480d5e0786fccece0f765545e056")
        || !matches(0x2aa12, 28, "1c9c5c0421ae427b95b370d93a501b7afe1d5e5e17f9e55edec6053a7cb970be")
        || !matches(0x2aada, 18, "b57a65f987273c544a3b4bb8826792332a01aa3fe3ba019798bbb437ba2eca1f"))
        return {false, "Millennium Atari first config resident code changed"};
    const auto screen = memory.read_linear_range(0x2a50e, 4);
    if (!screen) return {false, "Millennium Atari display pointer is not owned"};
    const auto screen_address = (static_cast<std::uint32_t>((*screen)[0]) << 24U)
        | (static_cast<std::uint32_t>((*screen)[1]) << 16U)
        | (static_cast<std::uint32_t>((*screen)[2]) << 8U) | (*screen)[3];
    if (screen_address != c.eon_display_base || screen_address != 0xf8000)
        return {false, "Millennium Atari display pointer changed"};

    // A private read-only handle serves only the hash-verified FAT payload.
    // The short read is the file size, bounded by the requested $7D42 bytes.
    constexpr std::uint16_t handle = 1;
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-first-config-read", true, {}};
    batch.effects.reserve(payload.size() + 1U);
    batch.effects.push_back({1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2a5fa},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, handle});
    for (std::size_t i = 0; i < payload.size(); ++i)
        batch.effects.push_back({i + 2U, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2c24aULL + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, payload[i]});
    auto next = c;
    next.eon_first_config_read = true;
    next.gemdos_61_result_d0 = handle;
    next.gemdos_handle_store_address = 0x2a5fa;
    next.gemdos_stack_cleanup_bytes = 8;
    next.fopen_branch_address = 0x2aa12;
    next.fopen_branch_target = 0x2aa1c;
    next.fopen_positive_d0 = 0x7d42;
    next.fopen_positive_d1 = 0x2c24a;
    next.gemdos_63_trap_address = 0x2a5d0;
    next.gemdos_63_selector = 0x3f;
    next.gemdos_63_handle = handle;
    next.gemdos_63_buffer = 0x2c24a;
    next.gemdos_63_count = 0x7d42;
    next.gemdos_63_result_d0 = static_cast<std::int32_t>(payload.size());
    next.gemdos_63_stack_cleanup_bytes = 12;
    next.gemdos_62_trap_address = 0x2a5e6;
    next.gemdos_62_selector = 0x3e;
    next.gemdos_62_handle = handle;
    next.gemdos_62_result_d0 = 0;
    next.gemdos_62_stack_cleanup_bytes = 4;
    next.fread_prefix_a4 = 0x2c24c;
    next.fread_prefix_d6 = static_cast<std::uint16_t>((payload[2] << 8U) | payload[3]);
    next.fread_prefix_d7 = static_cast<std::uint16_t>((payload[4] << 8U) | payload[5]);
    next.caller_a5 = screen_address;
    next.next_jsr_address = 0x2aaec;
    next.next_jsr_target = 0x2b2be;
    next.state = State::jsr_2b2be_boundary;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.last_sequence += 3U;
    next.local_instruction_count += 29;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_first_fopen_prefix(const NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (!c.eon_first_supexec_dispatched || c.eon_first_fopen_prefix_executed
        || c.state != State::jsr_2aa0c_boundary || c.next_jsr_address != 0x2aad4
        || c.next_jsr_target != 0x2aa0c || c.caller_d7 != 0x2a640
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari first Fopen prefix is unavailable"};
    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!matches(0x2aa0c, 6, "25939d2a8a98420749b181f742081cc576f302cffd0bea5b8008765af3b5d9f0")
        || !matches(0x2a5aa, 12, "bdfb77219a19903ee730f3361af0958841aae3570ef3ed0d2ea60c3b56a3491e")
        || !matches(0x2a640, 12, "0767c1675356ee7f288dcca2e719156e419d83ed17bf61eeb6307bc6ecb6e07e"))
        return {false, "Millennium Atari Fopen caller, helper or filename changed"};
    auto next = c;
    // The JSR at $2AA0C enters the helper with D7 holding the literal
    // filename pointer. The helper pushes mode 2, D7 and GEMDOS $3D.
    next.eon_first_fopen_prefix_executed = true;
    next.next_jsr_address = 0x2aa0c;
    next.next_jsr_target = 0x2a5aa;
    next.gemdos_trap_address = 0x2a5b4;
    next.gemdos_selector = 0x3d;
    next.gemdos_open_mode = 2;
    next.gemdos_filename_pointer = c.caller_d7;
    next.state = State::gemdos_selector_61_boundary;
    next.local_instruction_count += 4;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::dispatch_eon_first_supexec(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (!c.eon_2b55a_epilogue_executed || c.eon_first_supexec_dispatched
        || c.state != State::xbios_selector_38_boundary || c.xbios_trap_address != 0x2aa72
        || c.xbios_selector != 0x26 || c.selector_38_pointer_argument != 0x2aa42
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari first Supexec is unavailable"};
    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!matches(0x2aa42, 26, "bf3647c5a7d9979e1a58728581128b34b19575a0e266ade769a5877097fb2bf9")
        || !matches(0x2aa3a, 8, "62db63aef97d106af047adbac22d59b287003e47c4ff43d2217a394c125e6d40")
        || !matches(0x2aac8, 12, "640c16147e988b54b2a23d14ea55b7bdcd059c4e733a1bd0206a7f06f1ac3f18"))
        return {false, "Millennium Atari Supexec callback or caller changed"};
    // Eon creates its own virtual TOS clock and VBL queue at epoch zero.
    // These are compatibility device values, never original machine data.
    constexpr std::uint32_t queue = 0xf6000;
    const auto vacant = [&memory](std::uint32_t address, std::uint32_t count) {
        for (std::uint32_t i = 0; i < count; ++i)
            if (memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address + i})) return false;
        return true;
    };
    if (!vacant(0x456, 4) || !vacant(0x4ba, 4) || !vacant(queue, 32))
        return {false, "Millennium Atari virtual TOS clock or VBL queue is already owned"};
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-first-supexec", true, {}};
    const auto write = [&batch](std::uint32_t address, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, value});
    };
    write(0x456, queue);
    write(0x4ba, 0);
    for (std::uint32_t slot = 0; slot < 8; ++slot) write(queue + slot * 4U, slot == 1 ? 0x2aa3a : 0);
    // MOVE.L $4BA.W,D0; MOVE.L D0,$2AA34; MOVEA.L $456.W,A0;
    // MOVE.L #$2AA3A,D0; ADDQ.L #4,A0; MOVE.L D0,(A0); RTS.
    write(0x2aa34, 0);
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    auto next = c;
    next.eon_first_supexec_dispatched = true;
    next.eon_vbl_queue_address = queue;
    next.eon_clock_200hz = 0;
    next.selector_38_stack_cleanup_bytes = 6;
    next.caller_d7 = 0x2a640;
    next.next_jsr_address = 0x2aad4;
    next.next_jsr_target = 0x2aa0c;
    next.state = State::jsr_2aa0c_boundary;
    next.local_instruction_count += 10;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_2b55a_epilogue(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (!c.eon_2b55a_a1_loop_executed || c.eon_2b55a_epilogue_executed
        || c.state != State::loop_branch_boundary || c.loop_branch_target != 0x2b600
        || c.loop_d7_value != 0xffff || c.callee_a3 != 0x2b0e6
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari $2b55a epilogue is unavailable"};
    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!matches(0x2b600, 28, "51ea54e46ad38380435c7a367889825fce566b4f33036fb5dd38846dafdf4ab7")
        || !matches(0x2b562, 6, "7f09b538ef863cae65b4a16e1301251bde1fed37c1dba591dd4ec9f4b34106b1")
        || !matches(0x2aac8, 6, "fd41f7c5a0cdb684768c3da230cb9ca56bac136abd2254b55090d6b1cf58da78")
        || !matches(0x2aa68, 16, "c58568ac191d9764b05e7f1992ba29c5fd8630b9a57e07095198bea8ea75a400"))
        return {false, "Millennium Atari $2b55a epilogue or caller changed"};
    const auto a3 = c.callee_a3;
    const NativeRuntimeEffectBatch batch{"millennium-atari-eon-2b55a-epilogue", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, a3 + 0x5ca}, MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, a3 + 0x5c7}, MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0x0f},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, a3 + 0x5d1}, MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, a3 + 0x5d6}, MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0xff},
        {5, {NativeRuntimeAddressSpace::linear, std::nullopt, a3 + 0x5cf}, MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0xff},
        {6, {NativeRuntimeAddressSpace::linear, std::nullopt, a3 + 0x5c6}, MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0xff}}};
    auto next = c;
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    // The wrapper's MOVEM restores the same symbolic register values it
    // saved. No frame values or original OS return values are fabricated.
    next.eon_2b55a_epilogue_executed = true;
    next.movem_instruction_address = 0x2b562;
    next.movem_register_mask = 0x7fff;
    next.rts_return_address = 0x2aac8;
    next.next_jsr_address = 0x2aac8;
    next.next_jsr_target = 0x2aa68;
    next.selector_38_pointer_argument = 0x2aa42;
    next.xbios_trap_address = 0x2aa72;
    next.xbios_selector = 0x26;
    next.state = State::xbios_selector_38_boundary;
    next.local_instruction_count += 12;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_2b55a_a1_loop(NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (!c.eon_2b55a_prefix_executed || c.eon_2b55a_a1_loop_executed
        || c.state != State::a1_setup_boundary || c.callee_a3 != 0x2b0e6
        || c.setup_a1 != 0x2b61c || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari $2b55a A1 loop is unavailable"};
    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!matches(0x2b5b2, 78, "7f008797dfe3d78a9540f33b196ee4a8f8255bf8f9f5a47fcab2e53ef13688cd")
        || !matches(0x2bdfc, 6, "54a77731f2b1d49e863e261035af945a63e0cc774e2d4cd6bba829e9f869a2ba")
        || !matches(0x2be02, 10, "92e419e7182b7a6ce0056101af40559afc6a34fc143a2aebeb301d84a94cdb0a"))
        return {false, "Millennium Atari $2b55a A1 code or tables changed"};
    const auto word_at = [&memory](std::uint32_t address) -> std::optional<std::uint16_t> {
        const auto bytes = memory.read_linear_range(address, 2);
        if (!bytes) return std::nullopt;
        return static_cast<std::uint16_t>(((*bytes)[0] << 8U) | (*bytes)[1]);
    };
    NativeRuntimeEffectBatch batch{"millennium-atari-eon-2b55a-a1-loop", true, {}};
    const auto write = [&batch](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using Width = MemoryTransferElementWidth;
    auto next = c;
    for (std::uint32_t iteration = 0; iteration < 3; ++iteration) {
        const auto a1 = 0x2b61cU + iteration * 0x30U;
        const auto index = iteration * 2U;
        const auto first_address = 0x2bdfcU + index;
        const auto first = word_at(first_address);
        if (!first) return {false, "Millennium Atari first indexed word is not owned"};
        // MOVEA.W sign-extends. D0 retains the loop index until ADDQ.W.
        const auto second_address = static_cast<std::uint32_t>(
            static_cast<std::int64_t>(c.callee_a3) + static_cast<std::int16_t>(*first));
        const auto second = word_at(second_address);
        if (!second) return {false, "Millennium Atari second indexed word is not owned"};
        const auto pointer = static_cast<std::uint32_t>(
            static_cast<std::int64_t>(c.callee_a3) + static_cast<std::int16_t>(*second));
        write(a1 + 0x1b, Width::byte, 1);
        write(a1, Width::byte, 0);
        write(a1 + 0x2c, Width::byte, 0);
        write(a1 + 0x2d, Width::byte, 0);
        write(a1 + 0x2e, Width::byte, 0);
        write(a1 + 0x10, Width::longword, 0x2bdca);
        write(a1 + 0x14, Width::longword, 0x2bdca);
        write(a1 + 6, Width::word, *first);
        write(a1 + 0x0a, Width::word, 2);
        write(a1 + 2, Width::longword, pointer);
        next.loop_iteration = iteration;
        next.loop_current_a1 = a1;
        next.indexed_word_source_address = first_address;
        next.indexed_word_value = *first;
        next.a0_indexed_source_address = second_address;
        next.a0_indexed_word_value = *second;
        next.loop_a0_value = pointer;
    }
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return {false, applied.error};
    next.eon_2b55a_a1_loop_executed = true;
    next.setup_a0_first = 0x2bdca;
    next.setup_a0_second = 0x2bdfa;
    next.setup_d7 = 2;
    next.indexed_word_instruction_address = 0x2b5de;
    next.a0_indexed_instruction_address = 0x2b5ec;
    next.loop_d0_value = 6;
    next.loop_d7_value = 0xffff;
    next.loop_branch_target = 0x2b600;
    next.state = State::loop_branch_boundary;
    next.local_instruction_count += 2 + 3 * 18;
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_2b55a_prefix(const NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::jsr_2b55a_boundary || !c.eon_palette_pending
        || c.next_jsr_address != 0x2aac2 || c.next_jsr_target != 0x2b55a
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari $2b55a prefix is unavailable"};
    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!matches(0x2b55a, 14, "e9b1e0d856459192954cbe54e73a80b084e274b319718c76abf1bf9066c95996")
        || !matches(0x2b598, 26, "a743a509ccc8bf127d2baecc99e063ebbef385ae6dc5bd35632b390519b1406d"))
        return {false, "Millennium Atari $2b55a prefix changed"};
    const auto source = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x2bdfb});
    if (!source) return {false, "Millennium Atari $2bdfb source is not owned"};
    auto next = c;
    // BSR targets MOVEQ #0,D0. PC-relative LEAs use the extension-word
    // address, and the second MOVE.B reads the first MOVE.B's destination.
    next.eon_2b55a_prefix_executed = true;
    next.bsr_instruction_address = 0x2b55e;
    next.bsr_target = 0x2b598;
    next.bsr_return_address = 0x2b562;
    next.callee_a3 = 0x2b0e6;
    next.callee_clear_address = 0x2b6b6;
    next.indexed_instruction_address = 0x2b5a6;
    next.indexed_source_base = 0x2bdfa;
    next.indexed_source_address = 0x2bdfb;
    next.indexed_source_byte = *source;
    next.indexed_first_destination = 0x2b6ae;
    next.indexed_second_destination = 0x2b6af;
    next.setup_a1 = 0x2b61c;
    next.state = State::a1_setup_boundary;
    next.local_instruction_count += 9; // JSR, MOVEM, BSR, MOVEQ, LEAs, CLR, two MOVEs
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

NativeRuntimeEffectBatch
MillenniumAtariConfigConsumerSession::make_eon_2b55a_prefix_effect_batch(std::string id) const {
    const auto& c = checkpoint_;
    if (!c.eon_2b55a_prefix_executed || c.state != MillenniumAtariConfigConsumerState::a1_setup_boundary
        || id.empty()) throw std::runtime_error("Millennium Atari $2b55a prefix effect is unavailable");
    const auto effect = [](std::size_t order, std::uint32_t address, std::uint8_t value) {
        return NativeRuntimeWriteEffect{order, {NativeRuntimeAddressSpace::linear, std::nullopt, address},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value};
    };
    return {std::move(id), true, {effect(1, c.callee_clear_address, 0),
        effect(2, c.indexed_first_destination, c.indexed_source_byte),
        effect(3, c.indexed_second_destination, c.indexed_source_byte)}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_cursor_or_palette(
    const NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (!c.line_a_eon_initialized || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari Eon cursor or palette service is unavailable"};
    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    auto next = c;
    if (c.state == State::xbios_selector_21_boundary && c.xbios_trap_address == 0x2aab0
        && c.xbios_selector == 0x15 && !c.eon_cursor_hidden) {
        if (!matches(0x2aaaa, 10, "573761263b925efb3b34f15d8965c0a04cc97fdbd6d49f9db5eb91ed2734ec17"))
            return {false, "Millennium Atari Cursconf caller changed"};
        // Cursconf(0,0) hides the VT-52 cursor. The return is undefined
        // for this operation and the next instruction does not consume D0.
        next.eon_cursor_hidden = true;
        next.selector_21_stack_cleanup_bytes = 6;
        next.selector_6_pointer_argument = 0x2a612;
        next.xbios_trap_address = 0x2aabe;
        next.xbios_selector = 6;
        next.state = State::xbios_selector_6_boundary;
        next.local_instruction_count += 3;
    } else if (c.state == State::xbios_selector_6_boundary && c.xbios_trap_address == 0x2aabe
        && c.xbios_selector == 6 && c.eon_cursor_hidden && !c.eon_palette_pending
        && c.selector_6_pointer_argument == 0x2a612) {
        if (!matches(0x2aab4, 14, "61e0b7f6ccfb8f95b948a41b2e4342a539483597744c878dbaa9dab7d07dc966")
            || !matches(0x2aac2, 6, "7c6c6f72b8d63701d7aba94734f6fc9e9e54324253cf3e65740a25a5d7d73042")
            || !matches(0x2a612, 32, "66687aadf862bd776c8fc18b8e9f8e20089714856ee233b3902a591d0d5f2925"))
            return {false, "Millennium Atari Setpalette caller or source changed"};
        const auto bytes = memory.read_linear_range(0x2a612, 32);
        if (!bytes) return {false, "Millennium Atari palette is not owned"};
        for (std::size_t i = 0; i < next.eon_palette_words.size(); ++i) {
            const auto word = static_cast<std::uint16_t>(((*bytes)[i * 2U] << 8U) | (*bytes)[i * 2U + 1U]);
            if ((word & ~0x0777U) != 0) return {false, "Unsupported Millennium Atari ST palette"};
            next.eon_palette_words[i] = word;
        }
        // Setpalette schedules the palette for a vertical blank.
        next.eon_palette_pending = true;
        next.selector_6_stack_cleanup_bytes = 6;
        next.next_jsr_address = 0x2aac2;
        next.next_jsr_target = 0x2b55a;
        next.state = State::jsr_2b55a_boundary;
        ++next.local_instruction_count;
    } else return {false, "Millennium Atari Eon cursor or palette call is not pending"};
    ++next.last_sequence;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_line_a(const NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::line_a_init_boundary || !c.status_register_eon_user_mode
        || c.eon_display_query_mask != 7 || c.eon_display_base != 0xf8000
        || c.eon_display_resolution != 0 || c.line_a_init_address != 0x2a546
        || c.line_a_init_opcode != 0xa000 || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari Eon Line-A initialization is unavailable"};
    const auto code = memory.read_linear_range(0x2a546, 0x18);
    if (!code || to_hex(sha256(*code)) !=
        "1705523f57debe7644c3a874cd76e42464f1f34f227c9ee1247026afdb2f3539")
        return {false, "Millennium Atari Line-A caller changed"};
    // Reserve only Eon's documented Line-A variable block and two work
    // arrays. Unwritten bytes remain unknown in native memory.
    for (std::uint32_t address = 0xf7000; address < 0xf8000; ++address)
        if (memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
            return {false, "Millennium Atari Eon Line-A range is already owned"};
    checkpoint_.line_a_eon_initialized = true;
    checkpoint_.line_a_returned_a0 = 0xf7000;
    checkpoint_.line_a_result_a3 = 0xf7100;
    checkpoint_.line_a_result_a4 = 0xf7300;
    checkpoint_.line_a_a3_store_address = 0x2a514;
    checkpoint_.line_a_a4_store_address = 0x2a518;
    checkpoint_.xbios_trap_address = 0x2aab0;
    checkpoint_.xbios_selector = 0x15;
    checkpoint_.state = State::xbios_selector_21_boundary;
    ++checkpoint_.last_sequence;
    checkpoint_.local_instruction_count += 5;
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_display_query(
    const NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (!c.status_register_eon_user_mode || !c.generation
        || c.last_sequence == std::numeric_limits<std::uint64_t>::max())
        return {false, "Millennium Atari Eon display policy is unavailable"};
    std::uint8_t selector = 0;
    if (c.state == State::xbios_trap_boundary && c.xbios_trap_address == 0x2a520
        && c.xbios_selector == 2 && c.eon_display_query_mask == 0) selector = 2;
    else if (c.state == State::xbios_selector_three_boundary && c.xbios_trap_address == 0x2a52e
        && c.xbios_selector == 3 && c.eon_display_query_mask == 1) selector = 3;
    else if (c.state == State::xbios_selector_four_boundary && c.xbios_trap_address == 0x2a53c
        && c.xbios_selector == 4 && c.eon_display_query_mask == 3) selector = 4;
    else return {false, "Millennium Atari Eon display query is not pending"};

    const auto code = memory.read_linear_range(0x2a51c, 0x2a);
    if (!code || to_hex(sha256(*code)) !=
        "384be02bac1cf712d9bfddf225873ab0e0112cedd1736b5321fc695d8519b9e4")
        return {false, "Millennium Atari display query code changed"};

    // Eon's single shared logical/physical ST-low display occupies the
    // final 32 KiB of its 1 MiB address space. Reserve the range without
    // initializing pixels or assigning an original machine address.
    constexpr std::uint32_t base = 0xf8000, size = 0x8000;
    if (selector == 2) {
        for (std::uint32_t address = base; address < base + size; ++address)
            if (memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
                return {false, "Millennium Atari Eon display range is already owned"};
    } else if (c.eon_display_base != base || c.eon_display_resolution != 0) {
        return {false, "Millennium Atari Eon display allocation is unavailable"};
    }

    auto next = c;
    next.eon_display_base = base;
    next.eon_display_resolution = 0;
    ++next.last_sequence;
    next.local_instruction_count += selector == 4 ? 2 : 3;
    if (selector == 2) {
        next.eon_display_query_mask = 1;
        next.selector_two_result_d0 = base;
        next.selector_two_store_address = 0x2a50a;
        next.selector_two_stack_cleanup_bytes = 2;
        next.state = State::xbios_selector_three_boundary;
        next.xbios_trap_address = 0x2a52e;
        next.xbios_selector = 3;
    } else if (selector == 3) {
        next.eon_display_query_mask = 3;
        next.selector_three_result_d0 = base;
        next.selector_three_store_address = 0x2a50e;
        next.selector_four_stack_cleanup_bytes = 2;
        next.state = State::xbios_selector_four_boundary;
        next.xbios_trap_address = 0x2a53c;
        next.xbios_selector = 4;
    } else {
        next.eon_display_query_mask = 7;
        next.selector_four_result_d0_word = 0;
        next.selector_four_store_address = 0x2a512;
        next.selector_three_stack_cleanup_bytes = 2;
        next.line_a_init_address = 0x2a546;
        next.line_a_init_opcode = 0xa000;
        next.state = State::line_a_init_boundary;
    }
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_eon_user_mode_entry(
    const NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    if (checkpoint_.state != State::status_register_boundary || !checkpoint_.generation
        || checkpoint_.boundary_instruction_address != 0x2aa88 || checkpoint_.boundary_opcode != 0x40c0)
        return {false, "Millennium Atari user-mode entry is unavailable"};
    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!matches(0x2aa88, 8, "bf71712c1db5ed6801b8bca287ddd4eec25ef997f65f9d648d9fc3b9549fffb8")
        || !matches(0x2aaa4, 6, "6ec32af4de8fc8c6c16fdbd7bac7dd3020176bb81c05c22068e83abe1a2744d8")
        || !matches(0x2a51c, 12, "27b88513ba00f3593ee0478f51e610c359775783e83b4155afdb691cdf4ccc80"))
        return {false, "Millennium Atari user-mode branch code changed"};
    // MOVE SR,D0 / BCLR #13,D0 / BEQ uses only S for this branch.
    // The process policy supplies S=0. Other SR bits and D0 remain unknown.
    checkpoint_.status_register_eon_user_mode = true;
    checkpoint_.observed_privilege = MillenniumAtariObservedPrivilege::user;
    checkpoint_.supervisor_bit_was_set = false;
    checkpoint_.branch_taken = true;
    checkpoint_.converged_jsr_address = 0x2aaa4;
    checkpoint_.converged_jsr_target = 0x2a51c;
    checkpoint_.converged_jsr_return_address = 0x2aaaa;
    checkpoint_.xbios_trap_address = 0x2a520;
    checkpoint_.xbios_selector = 2;
    checkpoint_.local_instruction_count = 5;
    checkpoint_.local_control_transfers_executed = 4;
    checkpoint_.state = State::xbios_trap_boundary;
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::dispatch_game_init_second_config_xbios_38(
    const NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_post_second_config_xbios_38_boundary
        || !c.game_init_second_config_return_derived || c.xbios_trap_address != 0x2ab24
        || c.xbios_selector != 0x26 || c.game_init_second_config_xbios_pointer != 0x2ab2a)
        return {false, "Second config Supexec dispatch is unavailable"};
    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!matches(0x2ab1c, 14, "e0138afcef40098416e0ed5d67db73c2cd9086bc9bc4afd5a9d4cb9ee2694bb7")
        || !matches(0x2ab2a, 2, "94126e00234da9f6a95d7d0d4065844653773c086fff50aced52a766e5f1205c")
        || !matches(0x2ab9c, 18, "6c3b3497a80e66ddaeb5408422df37c45ad0c1e3bd283b8cb7c6f857152d81ee"))
        return {false, "Second config Supexec caller or callback changed"};
    const auto branch = memory.read_linear_range(c.game_init_second_config_xbios_pointer, 2);
    if (!branch || (*branch)[0] != 0x60 || (*branch)[1] == 0
        || static_cast<std::int32_t>(c.game_init_second_config_xbios_pointer + 2U)
            + static_cast<std::int8_t>((*branch)[1]) != 0x2ab9c)
        return {false, "Second config Supexec branch target changed"};
    checkpoint_.state = State::game_init_second_config_callback_stack_boundary;
    checkpoint_.game_init_second_config_callback_dispatched = true;
    checkpoint_.game_init_second_config_callback_pc = 0x2ab9c;
    ++checkpoint_.local_instruction_count;
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::execute_game_init_second_config_rts(
    const NativeRuntimeMemory& memory) {
    using State = MillenniumAtariConfigConsumerState;
    const auto& c = checkpoint_;
    if (c.state != State::game_init_second_config_rts_boundary
        || !c.game_init_second_config_open || c.game_init_palette_rts_return_address != 0x2ab04
        || c.game_init_second_config_rts_address != 0x2a5ec
        || !c.gemdos_62_result_observed || c.gemdos_62_result_d0 != 0)
        return {false, "Second config return lacks its verified caller or close"};
    const auto matches = [&memory](std::uint32_t address, std::size_t count, const char* hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    // The JSR at $2ab0a pushes $2ab10. The two nested JSRs and
    // tail-called Fclose balance their own frames before the RTS.
    if (!matches(0x2ab04, 0x26, "86a8b0e45836104404d008aaddcbc086a7fda56ab7119f534948f10ad2c7c7dd")
        || !matches(0x2aa0c, 0x2a, "07136cc8596d80f232ea73eeb130b13cfe6b6fb77d53f490a2c082cca019269a")
        || !matches(0x2a5aa, 0x44, "a5b07aba3ae42fbba09508be482d9396e584480d5e0786fccece0f765545e056"))
        return {false, "Second config return code contradicts the admitted caller"};
    checkpoint_.state = State::game_init_post_second_config_xbios_38_boundary;
    checkpoint_.game_init_second_config_return_derived = true;
    checkpoint_.game_init_second_config_rts_return_address = 0x2ab10;
    checkpoint_.game_init_second_config_caller_sha256 =
        "eea2683953b1fe18e3e7b88e1744fa10a9684444fe183d283efee9f54302c1a0";
    checkpoint_.game_init_a3 = 0x2a64c;
    checkpoint_.game_init_a4 = 0x2a66c;
    checkpoint_.game_init_second_config_xbios_pointer = 0x2ab2a;
    checkpoint_.xbios_trap_address = 0x2ab24;
    checkpoint_.xbios_selector = 0x26;
    checkpoint_.local_instruction_count += 6;
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::advance_game_init_post_config_rts(
    const NativeRuntimeMemory& memory, std::uint32_t owned_a7, std::uint64_t sequence) {
    return advance_millennium_atari_post_config_rts_policy(*this, memory, owned_a7, sequence);
}

namespace {

template <std::size_t Size>
struct ExecutableByteAnchor {
    std::string_view sha256;
    static constexpr std::size_t size() { return Size; }
};

std::uint8_t require_byte(const NativeRuntimeMemory& memory, const std::uint32_t address) {
    const auto value = memory.read_byte(
        {NativeRuntimeAddressSpace::linear, std::nullopt, address});
    if (!value) throw std::runtime_error("Millennium Atari config byte is absent from native memory");
    return *value;
}

template <std::size_t Size>
bool memory_matches(const NativeRuntimeMemory& memory, const std::uint32_t address,
    const ExecutableByteAnchor<Size>& anchor) {
    std::array<std::uint8_t, Size> observed{};
    for (std::size_t index = 0; index < Size; ++index) {
        observed[index] = require_byte(memory,
            address + static_cast<std::uint32_t>(index));
    }
    return to_hex(sha256(observed)) == anchor.sha256;
}

} // namespace

MillenniumAtariConfigConsumerSession::MillenniumAtariConfigConsumerSession(
    const std::uint64_t generation, const NativeRuntimeMemory& memory,
    const MillenniumAtariReadOnlyGemdosCheckpoint& gemdos,
    const MillenniumAtariFreadConfigLoadAddressBoundary& load_boundary,
    const MillenniumAtariFreadMappedConfigPrelude& prelude) {
    constexpr std::uint32_t jsr_instruction = 0x7703c;
    constexpr std::uint32_t jsr_return = 0x77042;
    constexpr std::uint32_t jsr_target = 0x2a500;
    constexpr std::uint32_t jump_target = 0x2aa88;
    constexpr std::uint16_t move_sr_d0 = 0x40c0;
    constexpr std::string_view prelude_sha256 =
        "dede20eddbd8015da1d1a4f2f5e53424c2bc2195bff238d830ea24c9f522ea59";
    const auto require_span = [&memory]<std::size_t Size>(const std::uint32_t address,
        const ExecutableByteAnchor<Size>& anchor, const char* message) {
        if (!memory_matches(memory, address, anchor)) throw std::runtime_error(message);
    };
    constexpr ExecutableByteAnchor<20> xbios_prefix{"751915c217471e4763ebeef2928dc4cca68bc481dae3113adabb441c2446ee2f"};
    require_span(0x2a51cU, xbios_prefix, "Unexpected Millennium Atari XBIOS continuation bytes");
    constexpr ExecutableByteAnchor<16> selector_three_continuation{"f4a7b019591ccff43e4478ac1549e262387ebfb22c16ded18457fe2aca6bbcc2"};
    require_span(0x2a52eU, selector_three_continuation, "Unexpected Millennium Atari selector-3 continuation bytes");
    constexpr ExecutableByteAnchor<12> selector_four_continuation{"42c6d7ede7609ced9c859e6222d678edf861018b86ee80be2cfe6f8a23010e44"};
    require_span(0x2a53cU, selector_four_continuation, "Unexpected Millennium Atari selector-4 continuation bytes");
    constexpr ExecutableByteAnchor<24> line_a_continuation{"1705523f57debe7644c3a874cd76e42464f1f34f227c9ee1247026afdb2f3539"};
    require_span(0x2a546U, line_a_continuation, "Unexpected Millennium Atari Line-A continuation bytes");
    constexpr ExecutableByteAnchor<8> caller_continuation{"37f9fb95e45dc6c4807821ac79189a2d764fffe6bbbef6196ee17f3ad1a18684"};
    require_span(0x2aaaaU, caller_continuation, "Unexpected Millennium Atari Line-A caller bytes");
    constexpr ExecutableByteAnchor<16> selector_21_continuation{"de3f0996c3b76c20c1e83a686f9a97f7a5ad8f9575a03d8f01b7f4cadf45a233"};
    require_span(0x2aab0U, selector_21_continuation, "Unexpected Millennium Atari selector-21 continuation bytes");
    constexpr ExecutableByteAnchor<10> selector_6_continuation{"ba614a28f861921a263225ef85209b20dc2673ea3444cb556b88ca29b2b23163"};
    require_span(0x2aabeU, selector_6_continuation, "Unexpected Millennium Atari selector-6 continuation bytes");
    constexpr ExecutableByteAnchor<8> jsr_prefix{"b1b4328c9f54737553994259dac4dfb0247bf422414ed05a1c5c6166ec37ba62"};
    require_span(0x2b55aU, jsr_prefix, "Unexpected $2b55a prefix");
    constexpr ExecutableByteAnchor<16> bsr_prefix{"967cb0022c8e29e0bef0dae618b95750fff3afa255094f9356210f1c89686fa3"};
    require_span(0x2b59aU, bsr_prefix, "Unexpected $2b59a prefix");
    constexpr ExecutableByteAnchor<12> indexed_writes{"e87859079e18a266cc359d7e0be47667c5cfe79dbffa05daad80ee951fa777d7"};
    require_span(0x2b5a6U, indexed_writes, "Unexpected indexed writes");
    constexpr ExecutableByteAnchor<48> a1_setup{"4345389397550c90280802d10a3f03b3e181745bcb98f8c693a2c0980722a1ef"};
    require_span(0x2b5b2U, a1_setup, "Unexpected A1 setup bytes");
    constexpr ExecutableByteAnchor<18> indexed_word{"6fae36f2f65050ca3ff99c8cb73f43a8c130dd4d252d4b7d38d0be9118eeba78"};
    require_span(0x2b5deU, indexed_word, "Unexpected indexed word bytes");
    constexpr ExecutableByteAnchor<20> tail{"82379ace33d5464b74e03aa0669f8a1097498fd21ce3639c180ab5e21cac810b"};
    require_span(0x2b5ecU, tail, "Unexpected indexed tail");
    constexpr ExecutableByteAnchor<42> loop_setup{"9efa7511411f3ca6698746d8bac484420a14e67e35467be2909f3647b0612034"};
    require_span(0x2b5b8U, loop_setup, "Unexpected loop setup");
    constexpr ExecutableByteAnchor<28> epilogue{"51ea54e46ad38380435c7a367889825fce566b4f33036fb5dd38846dafdf4ab7"};
    require_span(0x2b600U, epilogue, "Unexpected loop epilogue");
    constexpr ExecutableByteAnchor<6> movem_rts{"7f09b538ef863cae65b4a16e1301251bde1fed37c1dba591dd4ec9f4b34106b1"};
    constexpr ExecutableByteAnchor<6> caller_jsr{"fd41f7c5a0cdb684768c3da230cb9ca56bac136abd2254b55090d6b1cf58da78"};
    require_span(0x2b562U, movem_rts, "Unexpected MOVEM return continuation");
    require_span(0x2aac8U, caller_jsr, "Unexpected MOVEM caller continuation");
    constexpr ExecutableByteAnchor<12> aa68_prefix{"fd6e1ace58bbc4108fcc0b8a7f75103c04337c41d24b2c9de5907f9538aaf439"};
    require_span(0x2aa68U, aa68_prefix, "Unexpected $2aa68 prefix");
    constexpr ExecutableByteAnchor<6> selector38_return{"59f7345ed980fd79117e7ad10db1a93c3872cafca3000afb7ef3f7eda5603adc"};
    constexpr ExecutableByteAnchor<12> selector38_caller{"7218804023c2ec3e694e19b581efeb17703f7bfe78d77b6da330354cc23a18f2"};
    require_span(0x2aa72U, selector38_return, "Unexpected selector-38 return");
    require_span(0x2aaceU, selector38_caller, "Unexpected selector-38 caller");
    constexpr ExecutableByteAnchor<6> jsr_2a5aa{"25939d2a8a98420749b181f742081cc576f302cffd0bea5b8008765af3b5d9f0"};
    constexpr ExecutableByteAnchor<12> gemdos61{"bdfb77219a19903ee730f3361af0958841aae3570ef3ed0d2ea60c3b56a3491e"};
    require_span(0x2aa0cU, jsr_2a5aa, "Unexpected $2aa0c caller");
    require_span(0x2a5aaU, gemdos61, "Unexpected GEMDOS 61 prefix");
    constexpr ExecutableByteAnchor<12> gemdos61_return{"dfe4c3bc4466d6d8772f3633cb125f64ea7a9114d3d0be45aca5be3daf28b30b"};
    constexpr ExecutableByteAnchor<12> fopen_branch{"fc103b11f1dfc5ee90e07376b76549242e52fd0823e6c6775f090cfd8ef7204d"};
    constexpr ExecutableByteAnchor<18> fopen_positive{"84dffae90b11dbe9032b435f839fb2f0afe57565b2052c7dcf177c06410b6d32"};
    require_span(0x2a5b6U, gemdos61_return, "Unexpected GEMDOS 61 return");
    require_span(0x2aa12U, fopen_branch, "Unexpected Fopen caller branch");
    require_span(0x2aa1cU, fopen_positive, "Unexpected Fopen positive continuation");
    if(require_byte(memory,0x2a632U)!=0x60||require_byte(memory,0x2a633U)!=0xfe)throw std::runtime_error("Unexpected Fopen failure spin");
    constexpr ExecutableByteAnchor<16> gemdos63{"6d2ddd7da4866769c78162433427fb37fe2f885926f429c098fca3062e282921"};
    require_span(0x2a5c2U, gemdos63, "Unexpected GEMDOS 63 prefix");
    constexpr ExecutableByteAnchor<10> gemdos63_return{"9f590fdbc6197d898da37312cddcb27a0411bf687877778f77320cb5c61f8ed3"};
    constexpr ExecutableByteAnchor<6> fread_caller_jump{"a3bf89946746662879548e7a74f8f77c8d107c234cae2908c9b94abe94b19f89"};
    constexpr ExecutableByteAnchor<12> gemdos62{"e815352850ca1cb7dffb7fa6d7e46d7775e82146695009e790e525daac17a2e9"};
    require_span(0x2a5d2U, gemdos63_return, "Unexpected GEMDOS 63 return");
    require_span(0x2aa2eU, fread_caller_jump, "Unexpected Fread caller jump");
    require_span(0x2a5dcU, gemdos62, "Unexpected GEMDOS 62 prefix");
    constexpr ExecutableByteAnchor<6> gemdos62_return{"1653b046f59ffdf7cdcdae81914ab08b45f9fd09915e21b1c27ea8c6021e0b2f"};
    constexpr ExecutableByteAnchor<18> fclose_caller{"b57a65f987273c544a3b4bb8826792332a01aa3fe3ba019798bbb437ba2eca1f"};
    constexpr ExecutableByteAnchor<6> jsr_2b2be{"2454ed31c410499746fd0817e23556106ddbb3a6089f52720385a9d815567450"};
    require_span(0x2a5e8U, gemdos62_return, "Unexpected GEMDOS 62 return");
    require_span(0x2aadaU, fclose_caller, "Unexpected Fclose caller continuation");
    require_span(0x2aaecU, jsr_2b2be, "Unexpected $2b2be caller");
    constexpr ExecutableByteAnchor<34> game_init_setup{"8086ab4a24f6f30bc4c267337bf872a4d258efae4ac89d0726392167ebd86de5"};
    require_span(0x2b2beU, game_init_setup, "Unexpected game-init setup");
    constexpr ExecutableByteAnchor<12> game_init_source_dispatch{"948e269d0e24d6ec05013d07ffe3d3ba66400189b98a30d676b44e5b39683fe6"};
    constexpr ExecutableByteAnchor<16> game_init_nonzero_dispatch{"4b98ca43cbf9af758b5d56087a8d113f23fedf107e1320a2a6ee137d6cfe92c3"};
    require_span(0x2b2deU, game_init_source_dispatch, "Unexpected game-init source dispatch");
    require_span(0x2b322U, game_init_nonzero_dispatch, "Unexpected game-init nonzero dispatch");
    constexpr ExecutableByteAnchor<48> game_init_zero_counter_continuation{"9b3476f5d2ecb028149eec6ee575cd79c7c9f94589a7e7398d794ecd176f04ef"};
    require_span(0x2b2f2U, game_init_zero_counter_continuation, "Unexpected game-init zero-counter continuation");
    constexpr ExecutableByteAnchor<68> game_init_replicated_run{"6429d7b0634cff176ec01486b3f4e05bd648e3de11a67edd151f8345724b6701"};
    constexpr ExecutableByteAnchor<66> game_init_swapped_run{"dbf80460ade3c9cc5fba8b4a62937920cc9e131052d3a48bfc8b0981e150a9b9"};
    constexpr ExecutableByteAnchor<14> game_init_extended_prefix{"72fa63385edc5122cd3fe1c4031d0a0089a187d498c04ff1f8be912f4462b0c5"};
    if(!memory_matches(memory,0x2b332U,game_init_replicated_run))throw std::runtime_error("Unexpected replicated-run continuation");
    if(!memory_matches(memory,0x2b376U,game_init_swapped_run))throw std::runtime_error("Unexpected swapped-run continuation");
    require_span(0x2b3b8U, game_init_extended_prefix, "Unexpected extended-run prefix");
    constexpr ExecutableByteAnchor<18> game_init_caller_2b448{"155575e295ad1e7831c0eef9809316db6f68321beb0661c03b7c14bb141f793e"};
    constexpr ExecutableByteAnchor<62> game_init_palette_copy_prefix{"748d9b2df05839b68583069e29ff34954477ce7a367b0a88ef9e9bad7abfa0ca"};
    constexpr ExecutableByteAnchor<40> game_init_palette_arithmetic{"0866601f1a271ee74b399dd544b5b1ced15693e600c30034531a094dbc41d746"};
    constexpr ExecutableByteAnchor<16> game_init_palette_post_xbios{"9e3fd4aeca606c5560b204d12a20a77de12552ded7fa64a0677cca56c4676bf1"};
    constexpr ExecutableByteAnchor<10> game_init_palette_terminal{"876ea72e7f61e2604ffa34d0fae7a6c1b3f880aa43e88006af18e1f67677c967"};
    constexpr ExecutableByteAnchor<12> game_init_palette_caller{"ae672762da7616abc67d0a1e5a5aaf3ab540b96b94b9689b31f8a11a8de256d7"};
    constexpr ExecutableByteAnchor<22> game_init_second_config_caller{"eea2683953b1fe18e3e7b88e1744fa10a9684444fe183d283efee9f54302c1a0"};
    require_span(0x2aaf2U, game_init_caller_2b448, "Unexpected post-game-init caller bytes");
    require_span(0x2b448U, game_init_palette_copy_prefix, "Unexpected palette-copy prefix");
    require_span(0x2b486U, game_init_palette_arithmetic, "Unexpected palette arithmetic");
    require_span(0x2b4aeU, game_init_palette_post_xbios, "Unexpected post-XBIOS palette continuation");
    require_span(0x2b4beU, game_init_palette_terminal, "Unexpected terminal palette continuation");
    require_span(0x2ab04U, game_init_palette_caller, "Unexpected palette caller continuation");
    require_span(0x2ab10U, game_init_second_config_caller, "Unexpected second-config caller continuation");
    if (generation == 0 || gemdos.generation != generation
        || gemdos.state != MillenniumAtariReadOnlyGemdosState::config_jsr_boundary
        || gemdos.config_jsr_instruction_address != jsr_instruction
        || gemdos.config_jsr_target_address != jsr_target
        || load_boundary.fread_destination_address != jsr_target
        || load_boundary.payload_initial_jump_opcode != 0x4ef9
        || load_boundary.payload_initial_jump_target_address != jump_target
        || load_boundary.payload_initial_jump_target_file_offset_from_destination != 0x588
        || prelude.fread_destination_address != jsr_target
        || prelude.mapped_entry_address != jump_target
        || prelude.mapped_entry_file_offset != 0x588
        || prelude.initial_opcode != move_sr_d0 || prelude.sha256 != prelude_sha256
        || require_byte(memory, jsr_target) != 0x4e
        || require_byte(memory, jsr_target + 1U) != 0xf9
        || (static_cast<std::uint32_t>(require_byte(memory, jsr_target + 2U)) << 24U
            | static_cast<std::uint32_t>(require_byte(memory, jsr_target + 3U)) << 16U
            | static_cast<std::uint32_t>(require_byte(memory, jsr_target + 4U)) << 8U
            | require_byte(memory, jsr_target + 5U)) != jump_target
        || (static_cast<std::uint16_t>(require_byte(memory, jump_target)) << 8U
            | require_byte(memory, jump_target + 1U)) != move_sr_d0) {
        throw std::runtime_error("Unexpected Millennium Atari config consumer entry");
    }
    checkpoint_.generation = generation;
    checkpoint_.state = MillenniumAtariConfigConsumerState::status_register_boundary;
    checkpoint_.jsr_instruction_address = jsr_instruction;
    checkpoint_.jsr_return_address = jsr_return;
    checkpoint_.jsr_target_address = jsr_target;
    checkpoint_.entry_jump_opcode = load_boundary.payload_initial_jump_opcode;
    checkpoint_.entry_jump_target_address = jump_target;
    checkpoint_.entry_jump_file_offset =
        load_boundary.payload_initial_jump_target_file_offset_from_destination;
    checkpoint_.boundary_instruction_address = jump_target;
    checkpoint_.boundary_opcode = move_sr_d0;
    checkpoint_.boundary_dependency = "68000 SR privilege/status value";
    checkpoint_.mapped_prelude_sha256 = std::string(prelude_sha256);
    checkpoint_.selector_two_continuation_sha256 =
        "751915c217471e4763ebeef2928dc4cca68bc481dae3113adabb441c2446ee2f";
    checkpoint_.selector_three_continuation_sha256 =
        "f4a7b019591ccff43e4478ac1549e262387ebfb22c16ded18457fe2aca6bbcc2";
    checkpoint_.selector_four_continuation_sha256 =
        "42c6d7ede7609ced9c859e6222d678edf861018b86ee80be2cfe6f8a23010e44";
    checkpoint_.line_a_continuation_sha256 =
        "1705523f57debe7644c3a874cd76e42464f1f34f227c9ee1247026afdb2f3539";
    checkpoint_.line_a_caller_continuation_sha256 =
        "37f9fb95e45dc6c4807821ac79189a2d764fffe6bbbef6196ee17f3ad1a18684";
    checkpoint_.selector_21_continuation_sha256 =
        "de3f0996c3b76c20c1e83a686f9a97f7a5ad8f9575a03d8f01b7f4cadf45a233";
    checkpoint_.selector_6_continuation_sha256 =
        "ba614a28f861921a263225ef85209b20dc2673ea3444cb556b88ca29b2b23163";
    checkpoint_.jsr_2b55a_prefix_sha256 =
        "b1b4328c9f54737553994259dac4dfb0247bf422414ed05a1c5c6166ec37ba62";
    checkpoint_.bsr_2b59a_prefix_sha256 =
        "967cb0022c8e29e0bef0dae618b95750fff3afa255094f9356210f1c89686fa3";
    checkpoint_.indexed_write_sha256 =
        "e87859079e18a266cc359d7e0be47667c5cfe79dbffa05daad80ee951fa777d7";
    checkpoint_.a1_setup_sha256 =
        "4345389397550c90280802d10a3f03b3e181745bcb98f8c693a2c0980722a1ef";
    checkpoint_.indexed_word_sha256="6fae36f2f65050ca3ff99c8cb73f43a8c130dd4d252d4b7d38d0be9118eeba78";
    checkpoint_.a0_indexed_tail_sha256="82379ace33d5464b74e03aa0669f8a1097498fd21ce3639c180ab5e21cac810b";
    checkpoint_.loop_setup_sha256="9efa7511411f3ca6698746d8bac484420a14e67e35467be2909f3647b0612034";
    checkpoint_.loop_epilogue_sha256="51ea54e46ad38380435c7a367889825fce566b4f33036fb5dd38846dafdf4ab7";
    checkpoint_.movem_rts_sha256="7f09b538ef863cae65b4a16e1301251bde1fed37c1dba591dd4ec9f4b34106b1";
    checkpoint_.caller_jsr_2aa68_sha256="fd41f7c5a0cdb684768c3da230cb9ca56bac136abd2254b55090d6b1cf58da78";
    checkpoint_.jsr_2aa68_prefix_sha256="fd6e1ace58bbc4108fcc0b8a7f75103c04337c41d24b2c9de5907f9538aaf439";
    checkpoint_.selector_38_return_sha256="59f7345ed980fd79117e7ad10db1a93c3872cafca3000afb7ef3f7eda5603adc";
    checkpoint_.selector_38_caller_sha256="7218804023c2ec3e694e19b581efeb17703f7bfe78d77b6da330354cc23a18f2";
    checkpoint_.caller_jsr_2a5aa_sha256="25939d2a8a98420749b181f742081cc576f302cffd0bea5b8008765af3b5d9f0";
    checkpoint_.gemdos_61_prefix_sha256="bdfb77219a19903ee730f3361af0958841aae3570ef3ed0d2ea60c3b56a3491e";
    std::vector<std::uint8_t> palette_source_bytes;
    palette_source_bytes.reserve(checkpoint_.game_init_palette_source_longs.size()*4U);
    for(std::size_t i=0;i<checkpoint_.game_init_palette_source_longs.size();++i){
        const auto address=0x2a66cU+static_cast<std::uint32_t>(i*4U);
        const auto first=require_byte(memory,address),second=require_byte(memory,address+1U),third=require_byte(memory,address+2U),fourth=require_byte(memory,address+3U);
        palette_source_bytes.insert(palette_source_bytes.end(),{first,second,third,fourth});
        checkpoint_.game_init_palette_source_longs[i]=(static_cast<std::uint32_t>(first)<<24U)|(static_cast<std::uint32_t>(second)<<16U)|(static_cast<std::uint32_t>(third)<<8U)|fourth;
    }
    checkpoint_.game_init_palette_source_sha256=to_hex(sha256(palette_source_bytes));
    if(checkpoint_.game_init_palette_source_sha256!="a2263d35c251e787a9a5705a5277bcf641321817f825e7689081280fbd157dfe")
        throw std::runtime_error("Unexpected palette-copy source SHA-256 "+checkpoint_.game_init_palette_source_sha256);
    checkpoint_.local_control_transfers_executed = 2;
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::observe_status_register(
    const MillenniumAtariStatusRegisterObservation& observation) {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::status_register_boundary) {
        return {false, "Millennium Atari config consumer is not at the SR boundary"};
    }
    if (observation.generation != checkpoint_.generation || observation.sequence == 0
        || observation.sequence <= checkpoint_.last_sequence
        || observation.instruction_address != checkpoint_.boundary_instruction_address) {
        return {false, "Millennium Atari SR observation is stale or at the wrong instruction"};
    }
    constexpr std::uint16_t supervisor_mask = 0x2000;
    const bool supervisor = (observation.status_register & supervisor_mask) != 0;
    if (supervisor != (observation.privilege == MillenniumAtariObservedPrivilege::supervisor)) {
        return {false, "Millennium Atari SR value contradicts observed privilege"};
    }

    auto next = checkpoint_;
    next.state = MillenniumAtariConfigConsumerState::xbios_trap_boundary;
    next.last_sequence = observation.sequence;
    next.status_register_read = true;
    next.observed_status_register = observation.status_register;
    next.observed_privilege = observation.privilege;
    next.supervisor_bit_was_set = supervisor;
    // BCLR #13,D0 sets Z when the observed S bit was clear. BEQ therefore
    // bypasses hardware setup for an observed user-mode SR.
    next.branch_taken = !supervisor;
    next.converged_jsr_address = 0x2aaa4;
    next.converged_jsr_target = 0x2a51c;
    next.converged_jsr_return_address = 0x2aaaa;
    next.xbios_trap_address = 0x2a520;
    next.xbios_selector = 2;
    next.local_instruction_count = supervisor ? 10U : 5U;
    next.local_control_transfers_executed = supervisor ? 3U : 4U;
    if (supervisor) {
        next.hardware_write_executed = true;
        next.resulting_status_register = 0x0300;
        next.hardware_writes = {
            {1, 0x2aa98, 0xffff8800U, 0x07},
            {2, 0x2aa98, 0xffff8802U, 0xff},
            {3, 0x2aa9c, 0xffff8800U, 0x0e},
        };
    } else {
        // BCLR found a clear bit and therefore sets CCR.Z before BEQ.
        next.resulting_status_register =
            static_cast<std::uint16_t>(observation.status_register | 0x0004U);
    }
    checkpoint_ = std::move(next);
    return {true, {}};
}

std::vector<NativeRuntimeEffectBatch>
MillenniumAtariConfigConsumerSession::make_hardware_effect_batches(
    std::string id_prefix) const {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::xbios_trap_boundary
        || checkpoint_.generation == 0 || id_prefix.empty()) {
        throw std::runtime_error("Millennium Atari hardware effects are not admitted");
    }
    if (!checkpoint_.hardware_write_executed) return {};
    if (checkpoint_.observed_privilege != MillenniumAtariObservedPrivilege::supervisor
        || checkpoint_.hardware_writes.size() != 3) {
        throw std::runtime_error("Millennium Atari hardware effects lack supervisor evidence");
    }
    // MOVEP writes two non-contiguous bytes. MOVE.B then intentionally
    // overwrites the first address, so it is a separate atomic batch.
    NativeRuntimeEffectBatch movep{id_prefix + "-movep", true, {}};
    movep.effects = {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0xffff8800U},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0x07},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0xffff8802U},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0xff},
    };
    NativeRuntimeEffectBatch move_byte{id_prefix + "-move-byte", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0xffff8800U},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0x0e}}};
    return {std::move(movep), std::move(move_byte)};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::observe_xbios_selector_two(
    const MillenniumAtariXbiosSelectorTwoObservation& observation) {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::xbios_trap_boundary) {
        return {false, "Millennium Atari config consumer is not at XBIOS selector 2"};
    }
    if (observation.generation != checkpoint_.generation
        || observation.sequence <= checkpoint_.last_sequence
        || observation.trap_address != 0x2a520 || observation.selector != 2) {
        return {false, "Millennium Atari XBIOS selector-2 observation is stale or mismatched"};
    }
    auto next = checkpoint_;
    next.state = MillenniumAtariConfigConsumerState::xbios_selector_three_boundary;
    next.last_sequence = observation.sequence;
    next.selector_two_result_observed = true;
    next.selector_two_result_d0 = observation.result_d0;
    next.selector_two_store_address = 0x2a50a;
    next.selector_two_stack_cleanup_bytes = 2;
    next.xbios_trap_address = 0x2a52e;
    next.xbios_selector = 3;
    next.local_instruction_count += 3;
    checkpoint_ = std::move(next);
    return {true, {}};
}

NativeRuntimeEffectBatch
MillenniumAtariConfigConsumerSession::make_selector_two_result_effect_batch(
    std::string id) const {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::xbios_selector_three_boundary
        || (!checkpoint_.selector_two_result_observed && !(checkpoint_.eon_display_query_mask & 1))
        || checkpoint_.generation == 0
        || checkpoint_.selector_two_store_address != 0x2a50a || id.empty()) {
        throw std::runtime_error("Millennium Atari selector-2 result effect is not admitted");
    }
    return {std::move(id), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt,
            checkpoint_.selector_two_store_address},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
        checkpoint_.selector_two_result_d0}}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::observe_xbios_selector_three(
    const MillenniumAtariXbiosSelectorThreeObservation& observation) {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::xbios_selector_three_boundary) {
        return {false, "Millennium Atari config consumer is not at XBIOS selector 3"};
    }
    if (observation.generation != checkpoint_.generation
        || observation.sequence <= checkpoint_.last_sequence
        || observation.trap_address != 0x2a52e || observation.selector != 3) {
        return {false, "Millennium Atari XBIOS selector-3 observation is stale or mismatched"};
    }
    auto next = checkpoint_;
    next.state = MillenniumAtariConfigConsumerState::xbios_selector_four_boundary;
    next.last_sequence = observation.sequence;
    next.selector_three_result_observed = true;
    next.selector_three_result_d0 = observation.result_d0;
    next.selector_three_store_address = 0x2a50e;
    next.selector_four_stack_cleanup_bytes = 2;
    next.xbios_trap_address = 0x2a53c;
    next.xbios_selector = 4;
    next.local_instruction_count += 3;
    checkpoint_ = std::move(next);
    return {true, {}};
}

NativeRuntimeEffectBatch
MillenniumAtariConfigConsumerSession::make_selector_three_result_effect_batch(
    std::string id) const {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::xbios_selector_four_boundary
        || (!checkpoint_.selector_three_result_observed && !(checkpoint_.eon_display_query_mask & 2))
        || checkpoint_.generation == 0
        || checkpoint_.selector_three_store_address != 0x2a50e || id.empty()) {
        throw std::runtime_error("Millennium Atari selector-3 result effect is not admitted");
    }
    return {std::move(id), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt,
            checkpoint_.selector_three_store_address},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
        checkpoint_.selector_three_result_d0}}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::observe_xbios_selector_four(
    const MillenniumAtariXbiosSelectorFourObservation& observation) {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::xbios_selector_four_boundary) {
        return {false, "Millennium Atari config consumer is not at XBIOS selector 4"};
    }
    if (observation.generation != checkpoint_.generation
        || observation.sequence <= checkpoint_.last_sequence
        || observation.trap_address != 0x2a53c || observation.selector != 4) {
        return {false, "Millennium Atari XBIOS selector-4 observation is stale or mismatched"};
    }
    auto next = checkpoint_;
    next.state = MillenniumAtariConfigConsumerState::line_a_init_boundary;
    next.last_sequence = observation.sequence;
    next.selector_four_result_observed = true;
    next.selector_four_result_d0_word = static_cast<std::uint16_t>(observation.result_d0);
    next.selector_four_store_address = 0x2a512;
    next.selector_three_stack_cleanup_bytes = 2;
    next.line_a_init_address = 0x2a546;
    next.line_a_init_opcode = 0xa000;
    next.local_instruction_count += 2;
    checkpoint_ = std::move(next);
    return {true, {}};
}

NativeRuntimeEffectBatch
MillenniumAtariConfigConsumerSession::make_selector_four_result_effect_batch(
    std::string id) const {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::line_a_init_boundary
        || (!checkpoint_.selector_four_result_observed && !(checkpoint_.eon_display_query_mask & 4))
        || checkpoint_.generation == 0
        || checkpoint_.selector_four_store_address != 0x2a512 || id.empty()) {
        throw std::runtime_error("Millennium Atari selector-4 result effect is not admitted");
    }
    return {std::move(id), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt,
            checkpoint_.selector_four_store_address},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
        checkpoint_.selector_four_result_d0_word}}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::observe_line_a(
    const MillenniumAtariLineAObservation& observation) {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::line_a_init_boundary) {
        return {false, "Millennium Atari config consumer is not at Line-A init"};
    }
    if (observation.generation != checkpoint_.generation
        || observation.sequence <= checkpoint_.last_sequence
        || observation.instruction_address != 0x2a546
        || observation.returned_a0 > 0xfffffff3U) {
        return {false, "Millennium Atari Line-A observation is stale or mismatched"};
    }
    auto next = checkpoint_;
    next.state = MillenniumAtariConfigConsumerState::xbios_selector_21_boundary;
    next.last_sequence = observation.sequence;
    next.line_a_result_observed = true;
    next.line_a_returned_a0 = observation.returned_a0;
    next.line_a_result_a3 = observation.value_at_a0_plus_8;
    next.line_a_result_a4 = observation.value_at_a0_plus_12;
    next.line_a_a3_store_address = 0x2a514;
    next.line_a_a4_store_address = 0x2a518;
    next.xbios_trap_address = 0x2aab0;
    next.xbios_selector = 0x15;
    next.local_instruction_count += 7;
    checkpoint_ = std::move(next);
    return {true, {}};
}

NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_line_a_result_effect_batch(
    std::string id) const {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::xbios_selector_21_boundary
        || (!checkpoint_.line_a_result_observed && !checkpoint_.line_a_eon_initialized)
        || checkpoint_.generation == 0 || id.empty()) {
        throw std::runtime_error("Millennium Atari Line-A result effect is not admitted");
    }
    NativeRuntimeEffectBatch batch{std::move(id), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2a514},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
            checkpoint_.line_a_result_a3},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2a518},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
            checkpoint_.line_a_result_a4},
    }};
    if (checkpoint_.line_a_eon_initialized) {
        const auto append = [&batch](std::uint32_t address, MemoryTransferElementWidth width,
                                      std::uint32_t value) {
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
                NativeRuntimeByteOrder::big_endian, value});
        };
        // Documented Line-A fields PLANES, VWRAP, INTIN and PTSIN.
        append(0xf7000, MemoryTransferElementWidth::word, 4);
        append(0xf7002, MemoryTransferElementWidth::word, 160);
        append(0xf7008, MemoryTransferElementWidth::longword, checkpoint_.line_a_result_a3);
        append(0xf700c, MemoryTransferElementWidth::longword, checkpoint_.line_a_result_a4);
    }
    return batch;
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::observe_xbios_selector_21(
    const MillenniumAtariXbiosSelector21Observation& observation) {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::xbios_selector_21_boundary) {
        return {false, "Millennium Atari config consumer is not at XBIOS selector 21"};
    }
    if (observation.generation != checkpoint_.generation
        || observation.sequence <= checkpoint_.last_sequence
        || observation.trap_address != 0x2aab0 || observation.selector != 0x15) {
        return {false, "Millennium Atari XBIOS selector-21 observation is stale or mismatched"};
    }
    auto next = checkpoint_;
    next.state = MillenniumAtariConfigConsumerState::xbios_selector_6_boundary;
    next.last_sequence = observation.sequence;
    next.selector_21_result_observed = true;
    next.selector_21_result_d0 = observation.result_d0;
    next.selector_21_stack_cleanup_bytes = 6;
    next.selector_6_pointer_argument = 0x2a612;
    next.xbios_trap_address = 0x2aabe;
    next.xbios_selector = 6;
    next.local_instruction_count += 3;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult
MillenniumAtariConfigConsumerSession::observe_xbios_selector_6(
    const MillenniumAtariXbiosSelector6Observation& observation) {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::xbios_selector_6_boundary) {
        return {false, "Millennium Atari config consumer is not at XBIOS selector 6"};
    }
    if (observation.generation != checkpoint_.generation
        || observation.sequence <= checkpoint_.last_sequence
        || observation.trap_address != 0x2aabe || observation.selector != 6) {
        return {false, "Millennium Atari XBIOS selector-6 observation is stale or mismatched"};
    }
    auto next = checkpoint_;
    next.state = MillenniumAtariConfigConsumerState::jsr_2b55a_boundary;
    next.last_sequence = observation.sequence;
    next.selector_6_result_observed = true;
    next.selector_6_result_d0 = observation.result_d0;
    next.selector_6_stack_cleanup_bytes = 6;
    next.next_jsr_address = 0x2aac2;
    next.next_jsr_target = 0x2b55a;
    next.local_instruction_count += 1;
    checkpoint_ = std::move(next);
    return {true, {}};
}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_bchg_2b55a(
    const MillenniumAtariBchgObservation& observation) {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::jsr_2b55a_boundary) {
        return {false, "Millennium Atari consumer is not at JSR $2b55a"};
    }
    static_cast<void>(observation);
    return {false, "JSR $2b55a is outside the exact $2a500-loaded config mapping"};
}

NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_bchg_effect_batch(
    std::string id) const {
    static_cast<void>(id);
    throw std::runtime_error(
        "Millennium Atari JSR $2b55a has no admitted memory effect");
}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_jsr_2b55a() {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::jsr_2b55a_boundary) {
        return {false, "Millennium Atari consumer is not at JSR $2b55a"};
    }
    checkpoint_.state = MillenniumAtariConfigConsumerState::bsr_2b59a_boundary;
    checkpoint_.bsr_instruction_address = 0x2b55e;
    checkpoint_.bsr_target = 0x2b59a;
    checkpoint_.local_instruction_count += 2;
    return {true, {}};
}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_bsr_2b59a() {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::bsr_2b59a_boundary) {
        return {false, "Millennium Atari consumer is not at BSR $2b59a"};
    }
    checkpoint_.state = MillenniumAtariConfigConsumerState::d0_indexed_write_boundary;
    checkpoint_.bsr_return_address = 0x2b562;
    checkpoint_.callee_a3 = 0x2b0e8;
    checkpoint_.callee_clear_address = 0x2b6b8;
    checkpoint_.indexed_instruction_address = 0x2b5a6;
    checkpoint_.local_instruction_count += 3; // BSR, LEA, CLR.B
    return {true, {}};
}

NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_bsr_2b59a_effect_batch(
    std::string id) const {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::d0_indexed_write_boundary
        || id.empty()) throw std::runtime_error("Millennium Atari $2b59a effect is not admitted");
    return {std::move(id), true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, checkpoint_.callee_clear_address},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}};
}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_d0_indexed_byte(
    const MillenniumAtariD0IndexedByteObservation& observation) {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::d0_indexed_write_boundary) return {false, "Not at D0-indexed write"};
    const auto displacement = static_cast<std::int16_t>(observation.d0 & 0xffffU);
    const auto expected = static_cast<std::uint32_t>(0x2bdfdLL + displacement);
    if (observation.generation != checkpoint_.generation || observation.sequence <= checkpoint_.last_sequence
        || observation.instruction_address != 0x2b5a6 || observation.source_address != expected) return {false, "D0-indexed observation mismatch"};
    checkpoint_.state = MillenniumAtariConfigConsumerState::a1_setup_boundary;
    checkpoint_.last_sequence = observation.sequence;
    checkpoint_.indexed_source_base = 0x2bdfc;
    checkpoint_.indexed_source_address = expected;
    checkpoint_.indexed_source_byte = observation.source_byte;
    checkpoint_.indexed_first_destination = 0x2b6b0;
    checkpoint_.indexed_second_destination = 0x2b6b1;
    checkpoint_.indexed_instruction_address = 0x2b5b2;
    checkpoint_.local_instruction_count += 2;
    return {true, {}};
}

NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_d0_indexed_effect_batch(std::string id) const {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::a1_setup_boundary || id.empty()) throw std::runtime_error("Indexed effect unavailable");
    return {std::move(id), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, checkpoint_.indexed_first_destination}, MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, checkpoint_.indexed_source_byte},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, checkpoint_.indexed_second_destination}, MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, checkpoint_.indexed_source_byte}}};
}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_a1_setup() {
    if (checkpoint_.eon_2b55a_prefix_executed)
        return {false, "Millennium Atari Eon A1 setup requires its source-bound policy"};
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::a1_setup_boundary) return {false, "Not at A1 setup"};
    checkpoint_.state = MillenniumAtariConfigConsumerState::d0_indexed_word_boundary;
    checkpoint_.setup_a1 = 0x2b61e;
    checkpoint_.setup_a0_first = 0x2bdcc;
    checkpoint_.setup_a0_second = 0x2bdfc;
    checkpoint_.setup_d7 = 2;
    checkpoint_.indexed_word_instruction_address = 0x2b5de;
    checkpoint_.local_instruction_count += 11;
    return {true, {}};
}

NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_a1_setup_effect_batch(std::string id) const {
    if (checkpoint_.state != MillenniumAtariConfigConsumerState::d0_indexed_word_boundary || id.empty()) throw std::runtime_error("A1 setup effect unavailable");
    return {std::move(id), true, {
        {1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b639},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,1},
        {2,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b61e},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0},
        {3,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b64a},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0},
        {4,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b64b},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0},
        {5,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b64c},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0},
        {6,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b62e},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,0x2bdcc},
        {7,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b632},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,0x2bdcc}}};
}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_d0_indexed_word(const MillenniumAtariD0IndexedWordObservation& o){
    if(checkpoint_.state!=MillenniumAtariConfigConsumerState::d0_indexed_word_boundary)return{false,"Not at D0-indexed word"};
    const auto disp=static_cast<std::int16_t>(o.d0&0xffffU); const auto expected=static_cast<std::uint32_t>(0x2bdfeLL+disp);
    if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2b5de||o.source_address!=expected||(checkpoint_.loop_iteration>0&&(o.d0&0xffffU)!=checkpoint_.loop_d0_value))return{false,"D0-indexed word mismatch"};
    checkpoint_.state=MillenniumAtariConfigConsumerState::a0_indexed_word_boundary;checkpoint_.last_sequence=o.sequence;checkpoint_.indexed_word_source_address=expected;checkpoint_.indexed_word_value=o.source_word;checkpoint_.a0_indexed_instruction_address=0x2b5ec;checkpoint_.local_instruction_count+=3;return{true,{}};
}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_d0_indexed_word_effect_batch(std::string id)const{
    if(checkpoint_.state!=MillenniumAtariConfigConsumerState::a0_indexed_word_boundary||id.empty())throw std::runtime_error("Indexed word effect unavailable");
    const auto a1=checkpoint_.loop_iteration==0?0x2b61e:checkpoint_.loop_current_a1;
    return{std::move(id),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,a1+6U},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,0xbdfc},{2,{NativeRuntimeAddressSpace::linear,std::nullopt,a1+10U},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,2}}};
}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_a0_indexed_word(const MillenniumAtariA0IndexedWordObservation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::a0_indexed_word_boundary)return{false,"Not at A0-indexed word"};const auto expected=static_cast<std::uint32_t>(static_cast<std::int64_t>(checkpoint_.callee_a3)+static_cast<std::int16_t>(checkpoint_.indexed_word_value));if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2b5ec||o.source_address!=expected)return{false,"A0-indexed word mismatch"};const auto prior=checkpoint_.loop_iteration==0?static_cast<std::uint16_t>(checkpoint_.setup_d7):checkpoint_.loop_d7_value;checkpoint_.state=MillenniumAtariConfigConsumerState::loop_branch_boundary;checkpoint_.last_sequence=o.sequence;checkpoint_.a0_indexed_source_address=expected;checkpoint_.a0_indexed_word_value=o.source_word;checkpoint_.loop_a0_value=0x56eee4;checkpoint_.loop_d0_value=static_cast<std::uint16_t>(o.source_word+2U);checkpoint_.loop_d7_value=static_cast<std::uint16_t>(prior-1U);checkpoint_.loop_branch_target=checkpoint_.loop_d7_value==0xffffU?0x2b600:0x2b5b8;checkpoint_.local_instruction_count+=6;return{true,{}};}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_a0_indexed_tail_effect_batch(std::string id)const{if(checkpoint_.state!=MillenniumAtariConfigConsumerState::loop_branch_boundary||id.empty())throw std::runtime_error("Tail effect unavailable");return{std::move(id),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b620},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,checkpoint_.loop_a0_value}}};}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_loop_iteration_setup(){
if(checkpoint_.state!=MillenniumAtariConfigConsumerState::loop_branch_boundary||checkpoint_.loop_branch_target!=0x2b5b8||checkpoint_.loop_d7_value==0xffffU)return{false,"Loop iteration setup unavailable"};
checkpoint_.state=MillenniumAtariConfigConsumerState::d0_indexed_word_boundary;++checkpoint_.loop_iteration;checkpoint_.loop_current_a1=0x2b61eU + checkpoint_.loop_iteration*0x30U;checkpoint_.setup_a0_first=0x2bdcc;checkpoint_.setup_a0_second=0x2bdfc;checkpoint_.indexed_word_instruction_address=0x2b5de;checkpoint_.local_instruction_count+=10;return{true,{}};}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_loop_iteration_setup_effect_batch(std::string id)const{
if(checkpoint_.state!=MillenniumAtariConfigConsumerState::d0_indexed_word_boundary||checkpoint_.loop_iteration<1||id.empty())throw std::runtime_error("Loop setup effect unavailable");
const auto a1=checkpoint_.loop_current_a1;
return{std::move(id),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,a1+0x1b},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,1},{2,{NativeRuntimeAddressSpace::linear,std::nullopt,a1},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0},{3,{NativeRuntimeAddressSpace::linear,std::nullopt,a1+0x2c},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0},{4,{NativeRuntimeAddressSpace::linear,std::nullopt,a1+0x2d},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0},{5,{NativeRuntimeAddressSpace::linear,std::nullopt,a1+0x2e},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0},{6,{NativeRuntimeAddressSpace::linear,std::nullopt,a1+0x10},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,0x2bdcc},{7,{NativeRuntimeAddressSpace::linear,std::nullopt,a1+0x14},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,0x2bdcc}}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_loop_epilogue(){if(checkpoint_.eon_2b55a_a1_loop_executed||checkpoint_.state!=MillenniumAtariConfigConsumerState::loop_branch_boundary||checkpoint_.loop_branch_target!=0x2b600||checkpoint_.loop_d7_value!=0xffffU)return{false,"Loop epilogue unavailable"};checkpoint_.state=MillenniumAtariConfigConsumerState::movem_restore_boundary;checkpoint_.movem_instruction_address=0x2b562;checkpoint_.movem_register_mask=0x7fff;checkpoint_.local_instruction_count+=7;return{true,{}};}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_loop_epilogue_effect_batch(std::string id)const{if(checkpoint_.state!=MillenniumAtariConfigConsumerState::movem_restore_boundary||id.empty())throw std::runtime_error("Loop epilogue effect unavailable");return{std::move(id),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b6b2},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,0},{2,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b6af},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0x0f},{3,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b6b9},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0},{4,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b6be},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0xff},{5,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b6b7},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0xff},{6,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b6ae},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0xff}}};}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_movem_frame(const MillenniumAtariMovemFrameObservation&o){
if(checkpoint_.state!=MillenniumAtariConfigConsumerState::movem_restore_boundary)return{false,"Not at MOVEM restore"};
if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2b562||o.frame_address>0xffffffbfU||o.rts_return_address!=0x2aac8)return{false,"MOVEM frame mismatch"};
checkpoint_.state=MillenniumAtariConfigConsumerState::jsr_2aa68_boundary;checkpoint_.last_sequence=o.sequence;checkpoint_.movem_frame_observed=true;checkpoint_.movem_frame_address=o.frame_address;checkpoint_.restored_registers=o.registers;checkpoint_.restored_stack_address=o.frame_address+64U;checkpoint_.rts_return_address=o.rts_return_address;checkpoint_.next_jsr_address=0x2aac8;checkpoint_.next_jsr_target=0x2aa68;checkpoint_.local_instruction_count+=3;return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_jsr_2aa68(){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::jsr_2aa68_boundary)return{false,"Not at JSR $2aa68"};checkpoint_.state=MillenniumAtariConfigConsumerState::xbios_selector_38_boundary;checkpoint_.selector_38_pointer_argument=0x2aa42;checkpoint_.xbios_trap_address=0x2aa72;checkpoint_.xbios_selector=0x26;checkpoint_.local_instruction_count+=3;return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_xbios_selector_38(const MillenniumAtariXbiosSelector38Observation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::xbios_selector_38_boundary)return{false,"Not at XBIOS selector 38"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.trap_address!=0x2aa72||o.selector!=0x26)return{false,"Selector-38 observation mismatch"};checkpoint_.state=MillenniumAtariConfigConsumerState::jsr_2aa0c_boundary;checkpoint_.last_sequence=o.sequence;checkpoint_.selector_38_result_observed=true;checkpoint_.selector_38_result_d0=o.result_d0;checkpoint_.selector_38_stack_cleanup_bytes=6;checkpoint_.caller_d7=0x2a640;checkpoint_.next_jsr_address=0x2aad4;checkpoint_.next_jsr_target=0x2aa0c;checkpoint_.local_instruction_count+=4;return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_jsr_2aa0c(){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::jsr_2aa0c_boundary)return{false,"Not at JSR $2aa0c"};checkpoint_.state=MillenniumAtariConfigConsumerState::gemdos_selector_61_boundary;checkpoint_.next_jsr_address=0x2aa0c;checkpoint_.next_jsr_target=0x2a5aa;checkpoint_.gemdos_trap_address=0x2a5b4;checkpoint_.gemdos_selector=0x3d;checkpoint_.gemdos_open_mode=2;checkpoint_.gemdos_filename_pointer=checkpoint_.caller_d7;checkpoint_.local_instruction_count+=5;return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_gemdos_selector_61(const MillenniumAtariGemdosSelector61Observation&o){
if(checkpoint_.state!=MillenniumAtariConfigConsumerState::gemdos_selector_61_boundary)return{false,"Not at GEMDOS selector 61"};
if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.trap_address!=0x2a5b4||o.selector!=0x3d)return{false,"GEMDOS selector-61 observation mismatch"};
checkpoint_.last_sequence=o.sequence;checkpoint_.gemdos_61_result_observed=true;checkpoint_.gemdos_61_result_d0=o.result_d0;checkpoint_.gemdos_handle_store_address=0x2a5fa;checkpoint_.gemdos_stack_cleanup_bytes=6;checkpoint_.fopen_branch_address=0x2aa12;checkpoint_.gemdos_61_return_sha256="dfe4c3bc4466d6d8772f3633cb125f64ea7a9114d3d0be45aca5be3daf28b30b";checkpoint_.fopen_caller_branch_sha256="55dcd9fa27242e6bf6bc6f1f019a8fc086215fd0629c33a88a0a6f7e623517dc";
if(o.result_d0<0){checkpoint_.state=MillenniumAtariConfigConsumerState::fopen_failure_spin;checkpoint_.fopen_branch_target=0x2a632;checkpoint_.fopen_caller_branch_sha256="3a06cb0af877cc363d5ad25b670d680c77b4abcd00955b260c2139270b57426c";checkpoint_.local_instruction_count+=7;}else{checkpoint_.state=MillenniumAtariConfigConsumerState::jsr_2a5c2_boundary;checkpoint_.fopen_branch_target=0x2aa1c;checkpoint_.fopen_positive_d0=0x7d42;checkpoint_.fopen_positive_d1=0x2c24a;checkpoint_.next_jsr_address=0x2aa28;checkpoint_.next_jsr_target=0x2a5c2;checkpoint_.fopen_caller_branch_sha256="e3c9dfa674089f687e0042be07645d2d57bf321a76d53b0276f86ba8316f06f4";checkpoint_.local_instruction_count+=7;}return{true,{}};}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_gemdos_selector_61_effect_batch(std::string id)const{if((checkpoint_.state!=MillenniumAtariConfigConsumerState::jsr_2a5c2_boundary&&checkpoint_.state!=MillenniumAtariConfigConsumerState::fopen_failure_spin)||id.empty())throw std::runtime_error("GEMDOS selector-61 effect unavailable");return{std::move(id),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2a5fa},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,static_cast<std::uint16_t>(checkpoint_.gemdos_61_result_d0)}}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_jsr_2a5c2(){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::jsr_2a5c2_boundary)return{false,"Not at JSR $2a5c2"};checkpoint_.state=MillenniumAtariConfigConsumerState::gemdos_selector_63_boundary;checkpoint_.gemdos_63_trap_address=0x2a5d0;checkpoint_.gemdos_63_selector=0x3f;checkpoint_.gemdos_63_handle=static_cast<std::uint16_t>(checkpoint_.gemdos_61_result_d0);checkpoint_.gemdos_63_buffer=checkpoint_.fopen_positive_d1;checkpoint_.gemdos_63_count=checkpoint_.fopen_positive_d0;checkpoint_.gemdos_63_prefix_sha256="6d2ddd7da4866769c78162433427fb37fe2f885926f429c098fca3062e282921";checkpoint_.local_instruction_count+=5;return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_gemdos_selector_63(const MillenniumAtariGemdosSelector63Observation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::gemdos_selector_63_boundary)return{false,"Not at GEMDOS selector 63"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.trap_address!=0x2a5d0||o.selector!=0x3f)return{false,"GEMDOS selector-63 observation mismatch"};checkpoint_.state=MillenniumAtariConfigConsumerState::gemdos_selector_62_boundary;checkpoint_.last_sequence=o.sequence;checkpoint_.gemdos_63_result_observed=true;checkpoint_.gemdos_63_result_d0=o.result_d0;checkpoint_.gemdos_63_stack_cleanup_bytes=12;checkpoint_.gemdos_63_return_sha256="9f590fdbc6197d898da37312cddcb27a0411bf687877778f77320cb5c61f8ed3";checkpoint_.fread_caller_jump_sha256="a3bf89946746662879548e7a74f8f77c8d107c234cae2908c9b94abe94b19f89";checkpoint_.gemdos_62_trap_address=0x2a5e6;checkpoint_.gemdos_62_selector=0x3e;checkpoint_.gemdos_62_handle=checkpoint_.gemdos_63_handle;checkpoint_.gemdos_62_prefix_sha256="e815352850ca1cb7dffb7fa6d7e46d7775e82146695009e790e525daac17a2e9";checkpoint_.local_instruction_count+=7;return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_gemdos_selector_62(const MillenniumAtariGemdosSelector62Observation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::gemdos_selector_62_boundary)return{false,"Not at GEMDOS selector 62"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.trap_address!=0x2a5e6||o.selector!=0x3e)return{false,"GEMDOS selector-62 observation mismatch"};checkpoint_.state=MillenniumAtariConfigConsumerState::fread_prefix_boundary;checkpoint_.last_sequence=o.sequence;checkpoint_.gemdos_62_result_observed=true;checkpoint_.gemdos_62_result_d0=o.result_d0;checkpoint_.gemdos_62_stack_cleanup_bytes=4;checkpoint_.gemdos_62_return_sha256="1653b046f59ffdf7cdcdae81914ab08b45f9fd09915e21b1c27ea8c6021e0b2f";checkpoint_.fread_prefix_a4=0x2c24c;checkpoint_.local_instruction_count+=5;return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_fread_prefix(const MillenniumAtariFreadPrefixObservation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::fread_prefix_boundary)return{false,"Not at Fread prefix"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.first_address!=0x2c24c||o.second_address!=0x2c24e||checkpoint_.gemdos_63_result_d0<4)return{false,"Fread prefix observation mismatch"};checkpoint_.state=MillenniumAtariConfigConsumerState::jsr_2b2be_boundary;checkpoint_.last_sequence=o.sequence;checkpoint_.fread_prefix_observed=true;checkpoint_.fread_prefix_d6=o.first_word;checkpoint_.fread_prefix_d7=o.second_word;checkpoint_.caller_a5=checkpoint_.selector_three_result_d0;checkpoint_.next_jsr_address=0x2aaec;checkpoint_.next_jsr_target=0x2b2be;checkpoint_.fread_caller_prefix_sha256="06aca8d014e4064f17c8dba3c9b19ed705214dcb63cc41b0b3d9f8da7a2cd782";checkpoint_.local_instruction_count+=4;return{true,{}};}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_fread_prefix_effect_batch(std::string id)const{if(checkpoint_.state!=MillenniumAtariConfigConsumerState::jsr_2b2be_boundary||id.empty())throw std::runtime_error("Fread prefix effect unavailable");return{std::move(id),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2c24c},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,checkpoint_.fread_prefix_d6},{2,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2c24e},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,checkpoint_.fread_prefix_d7}}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_jsr_2b2be(){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::jsr_2b2be_boundary)return{false,"Not at JSR $2b2be"};checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_source_byte_boundary;checkpoint_.game_init_a3=0x2b2ba;checkpoint_.game_init_d7=static_cast<std::uint16_t>(checkpoint_.fread_prefix_d7&0x00ffU);const auto decremented=static_cast<std::uint16_t>(checkpoint_.fread_prefix_d6-1U);checkpoint_.game_init_d6=static_cast<std::uint16_t>((decremented>>2U)+1U);checkpoint_.game_init_a6=checkpoint_.caller_a5;checkpoint_.game_init_a0=checkpoint_.caller_a5;checkpoint_.game_init_d5=4;checkpoint_.game_init_d2=0;checkpoint_.game_init_source_address=0x2c250;checkpoint_.game_init_dispatch_sha256="73fd6f3a91efb666e74c8022cd546f20457e599c36268691b0a27f43b22dc2bd";checkpoint_.local_instruction_count+=11;return{true,{}};}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_game_init_setup_effect_batch(std::string id)const{if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_source_byte_boundary||id.empty())throw std::runtime_error("Game-init setup effect unavailable");return{std::move(id),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b2ba},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_d6},{2,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b2bc},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_d7}}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_source_byte(const MillenniumAtariGameInitSourceByteObservation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_source_byte_boundary)return{false,"Not at game-init source byte"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2b2de||o.source_address!=checkpoint_.game_init_source_address)return{false,"Game-init source-byte observation mismatch"};checkpoint_.last_sequence=o.sequence;checkpoint_.game_init_source_observed=true;checkpoint_.game_init_source_byte=o.source_byte;checkpoint_.game_init_d2=o.source_byte;checkpoint_.game_init_source_address=o.source_address+1U;checkpoint_.game_init_source_dispatch_sha256="948e269d0e24d6ec05013d07ffe3d3ba66400189b98a30d676b44e5b39683fe6";const auto masked=static_cast<std::uint8_t>(o.source_byte&0xc0U);if(masked==0){checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_zero_copy_boundary;checkpoint_.game_init_next_instruction=0x2b2ea;checkpoint_.local_instruction_count+=4;}else{checkpoint_.game_init_nonzero_dispatch_sha256="4b98ca43cbf9af758b5d56087a8d113f23fedf107e1320a2a6ee137d6cfe92c3";if((o.source_byte&0x40U)==0){checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_bit6_clear_boundary;checkpoint_.game_init_next_instruction=0x2b3b8;checkpoint_.local_instruction_count+=6;}else if((o.source_byte&0x80U)!=0){checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_bit7_set_boundary;checkpoint_.game_init_next_instruction=0x2b376;checkpoint_.local_instruction_count+=7;}else{checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_second_source_boundary;checkpoint_.game_init_d2=static_cast<std::uint16_t>(o.source_byte&0x3fU);checkpoint_.game_init_next_instruction=0x2b338;checkpoint_.local_instruction_count+=9;}}return{true,{}};}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_game_init_source_byte_effect_batch(std::string id)const{if(!checkpoint_.game_init_source_observed||checkpoint_.game_init_source_address==0||id.empty())throw std::runtime_error("Game-init source-byte effect unavailable");return{std::move(id),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,checkpoint_.game_init_source_address-1U},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_source_byte}}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_zero_pair(const MillenniumAtariGameInitZeroPairObservation&o){
if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_zero_copy_boundary)return{false,"Not at game-init zero pair"};
if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2b2ea||o.first_source_address!=checkpoint_.game_init_source_address||o.second_source_address!=checkpoint_.game_init_source_address+1U)return{false,"Game-init zero-pair observation mismatch"};
checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_zero_counter_branch_boundary;checkpoint_.last_sequence=o.sequence;checkpoint_.game_init_zero_pair_observed=true;checkpoint_.game_init_zero_first_byte=o.first_source_byte;checkpoint_.game_init_zero_second_byte=o.second_source_byte;checkpoint_.game_init_zero_destination_address=checkpoint_.caller_a5;checkpoint_.game_init_source_address+=2U;checkpoint_.caller_a5+=8U;checkpoint_.game_init_d6=static_cast<std::uint16_t>(checkpoint_.game_init_d6-1U);checkpoint_.game_init_next_instruction=0x2b2f2;checkpoint_.game_init_zero_pair_prefix_sha256="8b97786735b1f1be41f931a62098f2f1080b5067b2db2a9835125619ad3b7623";checkpoint_.local_instruction_count+=3;return{true,{}};}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_game_init_zero_pair_effect_batch(std::string id)const{if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_zero_counter_branch_boundary||!checkpoint_.game_init_zero_pair_observed||id.empty())throw std::runtime_error("Game-init zero-pair effect unavailable");return{std::move(id),true,{{1,{NativeRuntimeAddressSpace::linear,std::nullopt,checkpoint_.game_init_source_address-2U},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_zero_first_byte},{2,{NativeRuntimeAddressSpace::linear,std::nullopt,checkpoint_.game_init_source_address-1U},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_zero_second_byte},{3,{NativeRuntimeAddressSpace::linear,std::nullopt,checkpoint_.game_init_zero_destination_address},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_zero_first_byte},{4,{NativeRuntimeAddressSpace::linear,std::nullopt,checkpoint_.game_init_zero_destination_address+1U},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_zero_second_byte}}};}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_game_init_zero_counter_branch(){
    if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_zero_counter_branch_boundary)return{false,"Not at game-init zero counter branch"};
    checkpoint_.game_init_zero_counter_continuation_sha256="9b3476f5d2ecb028149eec6ee575cd79c7c9f94589a7e7398d794ecd176f04ef";
    ++checkpoint_.local_instruction_count;
    if(checkpoint_.game_init_d6==0){
        checkpoint_.game_init_d7=static_cast<std::uint16_t>(checkpoint_.game_init_d7-1U); checkpoint_.local_instruction_count+=2;
        if(checkpoint_.game_init_d7!=0){
            checkpoint_.game_init_d6=static_cast<std::uint16_t>((checkpoint_.fread_prefix_d6-1U)>>2U)+1U;
            checkpoint_.game_init_a6+=0xa0U; checkpoint_.caller_a5=checkpoint_.game_init_a6; checkpoint_.local_instruction_count+=3;
        }else{
            checkpoint_.game_init_d5=static_cast<std::uint16_t>(checkpoint_.game_init_d5-1U); checkpoint_.local_instruction_count+=2;
            if(checkpoint_.game_init_d5==0){checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_complete;checkpoint_.game_init_next_instruction=0x2b3c6;checkpoint_.game_init_completed_planes=4;return{true,{}};}
            checkpoint_.game_init_a0+=2U;checkpoint_.game_init_a6=checkpoint_.game_init_a0;
            checkpoint_.game_init_d6=static_cast<std::uint16_t>((checkpoint_.fread_prefix_d6-1U)>>2U)+1U;
            checkpoint_.game_init_d7=static_cast<std::uint16_t>(checkpoint_.fread_prefix_d7&0x00ffU);
            checkpoint_.caller_a5=checkpoint_.game_init_a6; checkpoint_.game_init_completed_planes=4U-checkpoint_.game_init_d5; checkpoint_.local_instruction_count+=6;
        }
    }
    checkpoint_.game_init_d2=static_cast<std::uint16_t>((checkpoint_.game_init_d2&0xff00U)|static_cast<std::uint8_t>(checkpoint_.game_init_d2-1U));checkpoint_.local_instruction_count+=2;
    if(static_cast<std::uint8_t>(checkpoint_.game_init_d2)!=0){checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_zero_copy_boundary;checkpoint_.game_init_next_instruction=0x2b2ea;}
    else{checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_source_byte_boundary;checkpoint_.game_init_next_instruction=0x2b2de;++checkpoint_.local_instruction_count;}
    return{true,{}};
}

void MillenniumAtariConfigConsumerSession::execute_game_init_alternate_run(const std::uint16_t value,const std::uint32_t source_advance_after_run){
    checkpoint_.game_init_alternate_writes.clear();
    for(;;){
        checkpoint_.game_init_alternate_writes.push_back({checkpoint_.caller_a5,value});
        checkpoint_.caller_a5+=8U;
        checkpoint_.game_init_d6=static_cast<std::uint16_t>(checkpoint_.game_init_d6-1U);
        checkpoint_.local_instruction_count+=4;
        if(checkpoint_.game_init_d6==0){
            checkpoint_.game_init_d7=static_cast<std::uint16_t>(checkpoint_.game_init_d7-1U);checkpoint_.local_instruction_count+=2;
            if(checkpoint_.game_init_d7!=0){
                checkpoint_.game_init_d6=static_cast<std::uint16_t>(((checkpoint_.fread_prefix_d6-1U)>>2U)+1U);
                checkpoint_.game_init_a6+=0xa0U;checkpoint_.caller_a5=checkpoint_.game_init_a6;checkpoint_.local_instruction_count+=3;
            }else{
                checkpoint_.game_init_d5=static_cast<std::uint16_t>(checkpoint_.game_init_d5-1U);checkpoint_.local_instruction_count+=2;
                if(checkpoint_.game_init_d5==0){checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_complete;checkpoint_.game_init_next_instruction=0x2b3c6;checkpoint_.game_init_completed_planes=4;return;}
                checkpoint_.game_init_a0+=2U;checkpoint_.game_init_a6=checkpoint_.game_init_a0;
                checkpoint_.game_init_d6=static_cast<std::uint16_t>(((checkpoint_.fread_prefix_d6-1U)>>2U)+1U);
                checkpoint_.game_init_d7=static_cast<std::uint16_t>(checkpoint_.fread_prefix_d7&0x00ffU);
                checkpoint_.caller_a5=checkpoint_.game_init_a6;checkpoint_.game_init_completed_planes=4U-checkpoint_.game_init_d5;checkpoint_.local_instruction_count+=6;
            }
        }
        checkpoint_.game_init_d2=static_cast<std::uint16_t>(checkpoint_.game_init_d2-1U);checkpoint_.local_instruction_count+=2;
        if(checkpoint_.game_init_d2!=0)continue;
        checkpoint_.game_init_source_address+=source_advance_after_run;
        checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_source_byte_boundary;
        checkpoint_.game_init_next_instruction=0x2b2de;
        return;
    }
}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_replicated_byte(const MillenniumAtariGameInitReplicatedByteObservation&o){
    if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_second_source_boundary)return{false,"Not at replicated-byte source"};
    if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2b338||o.source_address!=checkpoint_.game_init_source_address)return{false,"Replicated-byte observation mismatch"};
    checkpoint_.last_sequence=o.sequence;checkpoint_.game_init_alternate_source_addresses={o.source_address};checkpoint_.game_init_alternate_source_bytes={o.source_byte};checkpoint_.game_init_source_address+=1U;checkpoint_.game_init_alternate_run_sha256="6429d7b0634cff176ec01486b3f4e05bd648e3de11a67edd151f8345724b6701";
    execute_game_init_alternate_run(static_cast<std::uint16_t>((static_cast<std::uint16_t>(o.source_byte)<<8U)|o.source_byte),0U);return{true,{}};
}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_swapped_pair(const MillenniumAtariGameInitSwappedPairObservation&o){
    if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_bit7_set_boundary)return{false,"Not at swapped-pair source"};
    if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2b37a||o.first_source_address!=checkpoint_.game_init_source_address||o.second_source_address!=o.first_source_address+1U)return{false,"Swapped-pair observation mismatch"};
    checkpoint_.last_sequence=o.sequence;checkpoint_.game_init_d2=static_cast<std::uint16_t>(checkpoint_.game_init_d2&0x3fU);checkpoint_.game_init_alternate_source_addresses={o.first_source_address,o.second_source_address};checkpoint_.game_init_alternate_source_bytes={o.first_source_byte,o.second_source_byte};checkpoint_.game_init_alternate_run_sha256="dbf80460ade3c9cc5fba8b4a62937920cc9e131052d3a48bfc8b0981e150a9b9";
    execute_game_init_alternate_run(static_cast<std::uint16_t>((static_cast<std::uint16_t>(o.second_source_byte)<<8U)|o.first_source_byte),2U);return{true,{}};
}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_extended_run(const MillenniumAtariGameInitExtendedRunObservation&o){
    if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_bit6_clear_boundary)return{false,"Not at extended-run source"};
    if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2b3c0||o.count_source_address!=checkpoint_.game_init_source_address||o.first_value_address!=o.count_source_address+1U||o.second_value_address!=o.count_source_address+2U)return{false,"Extended-run observation mismatch"};
    checkpoint_.last_sequence=o.sequence;checkpoint_.game_init_d2=static_cast<std::uint16_t>(((checkpoint_.game_init_d2&0x3fU)<<8U)|o.count_low_byte);checkpoint_.game_init_alternate_source_addresses={o.count_source_address,o.first_value_address,o.second_value_address};checkpoint_.game_init_alternate_source_bytes={o.count_low_byte,o.first_value_byte,o.second_value_byte};checkpoint_.game_init_source_address+=1U;checkpoint_.game_init_alternate_run_sha256="72fa63385edc5122cd3fe1c4031d0a0089a187d498c04ff1f8be912f4462b0c5+dbf80460ade3c9cc5fba8b4a62937920cc9e131052d3a48bfc8b0981e150a9b9";
    execute_game_init_alternate_run(static_cast<std::uint16_t>((static_cast<std::uint16_t>(o.second_value_byte)<<8U)|o.first_value_byte),2U);return{true,{}};
}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_game_init_alternate_effect_batch(std::string id)const{
    if(id.empty()||checkpoint_.game_init_alternate_source_addresses.size()!=checkpoint_.game_init_alternate_source_bytes.size()||checkpoint_.game_init_alternate_source_addresses.empty())throw std::runtime_error("Game-init alternate effect unavailable");
    NativeRuntimeEffectBatch batch{std::move(id),true,{}};std::size_t order=1;
    for(std::size_t i=0;i<checkpoint_.game_init_alternate_source_addresses.size();++i)batch.effects.push_back({order++,{NativeRuntimeAddressSpace::linear,std::nullopt,checkpoint_.game_init_alternate_source_addresses[i]},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_alternate_source_bytes[i]});
    for(const auto&w:checkpoint_.game_init_alternate_writes)batch.effects.push_back({order++,{NativeRuntimeAddressSpace::linear,std::nullopt,w.address},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,w.value});
    return batch;
}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_game_init_return(){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_complete)return{false,"Game-init return is unavailable"};checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_jsr_2b448_boundary;checkpoint_.game_init_a3=0x2a64c;checkpoint_.game_init_a0=0x2a66c;checkpoint_.next_jsr_address=0x2aafe;checkpoint_.next_jsr_target=0x2b448;checkpoint_.game_init_caller_2b448_sha256="155575e295ad1e7831c0eef9809316db6f68321beb0661c03b7c14bb141f793e";checkpoint_.local_instruction_count+=4;return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::execute_game_init_palette_copy_prefix(){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_jsr_2b448_boundary)return{false,"Palette-copy prefix is unavailable"};checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_palette_transform_boundary;checkpoint_.game_init_palette_clear_destination=checkpoint_.caller_a5;checkpoint_.game_init_palette_copy_destination=0x2b3c8;checkpoint_.caller_a5=0x2b428;checkpoint_.game_init_a0=0x2b3c8;checkpoint_.game_init_d7=6;checkpoint_.game_init_d6=15;checkpoint_.game_init_d5=2;checkpoint_.game_init_palette_copy_prefix_sha256="748d9b2df05839b68583069e29ff34954477ce7a367b0a88ef9e9bad7abfa0ca";checkpoint_.game_init_next_instruction=0x2b486;checkpoint_.local_instruction_count+=41;return{true,{}};}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_game_init_palette_copy_effect_batch(std::string id)const{if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_palette_transform_boundary||id.empty())throw std::runtime_error("Palette-copy effects are unavailable");NativeRuntimeEffectBatch batch{std::move(id),true,{}};std::size_t order=1;for(std::size_t i=0;i<8;++i)batch.effects.push_back({order++,{NativeRuntimeAddressSpace::linear,std::nullopt,checkpoint_.game_init_palette_clear_destination+static_cast<std::uint32_t>(i*4U)},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,0});for(std::size_t i=0;i<checkpoint_.game_init_palette_source_longs.size();++i)batch.effects.push_back({order++,{NativeRuntimeAddressSpace::linear,std::nullopt,checkpoint_.game_init_palette_copy_destination+static_cast<std::uint32_t>(i*4U)},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_palette_source_longs[i]});return batch;}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_palette_words(const MillenniumAtariGameInitPaletteWordsObservation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_palette_transform_boundary)return{false,"Palette arithmetic is unavailable"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2b486||o.source_address!=0x2b3c8||o.destination_address!=0x2b428)return{false,"Palette-word observation mismatch"};checkpoint_.last_sequence=o.sequence;std::array<std::uint8_t,96> source{};for(std::size_t i=0;i<checkpoint_.game_init_palette_source_longs.size();++i){const auto value=checkpoint_.game_init_palette_source_longs[i];source[i*4U]=static_cast<std::uint8_t>(value>>24U);source[i*4U+1U]=static_cast<std::uint8_t>(value>>16U);source[i*4U+2U]=static_cast<std::uint8_t>(value>>8U);source[i*4U+3U]=static_cast<std::uint8_t>(value);}checkpoint_.game_init_palette_result_words=o.destination_words;std::size_t carry_count=0;for(std::size_t group=0;group<16;++group){std::uint16_t weight=0x0100;for(std::size_t lane=0;lane<3;++lane){const auto source_index=group*6U+lane*2U;const std::uint16_t sum=static_cast<std::uint16_t>(static_cast<std::uint16_t>(source[source_index])+source[source_index+1U]);if(sum>0xffU){checkpoint_.game_init_palette_result_words[group]=static_cast<std::uint16_t>(checkpoint_.game_init_palette_result_words[group]+weight);++carry_count;}checkpoint_.game_init_palette_result_bytes[group*3U+lane]=static_cast<std::uint8_t>(sum);weight=static_cast<std::uint16_t>(weight>>4U);}}checkpoint_.state=MillenniumAtariConfigConsumerState::game_init_palette_xbios_selector_6_boundary;checkpoint_.game_init_palette_arithmetic_sha256="0866601f1a271ee74b399dd544b5b1ced15693e600c30034531a094dbc41d746";checkpoint_.game_init_palette_xbios_trap_address=0x2b4ac;checkpoint_.game_init_palette_xbios_selector=6;checkpoint_.game_init_palette_xbios_pointer=0x2b428;checkpoint_.game_init_palette_completed_passes=1;checkpoint_.game_init_next_instruction=0x2b4ac;checkpoint_.local_instruction_count+=419U+carry_count;return{true,{}};}
NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_game_init_palette_arithmetic_effect_batch(std::string id)const{if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_palette_xbios_selector_6_boundary||id.empty())throw std::runtime_error("Palette arithmetic effects are unavailable");NativeRuntimeEffectBatch batch{std::move(id),true,{}};std::size_t order=1;for(std::size_t group=0;group<16;++group)for(std::size_t lane=0;lane<3;++lane)batch.effects.push_back({order++,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b3c8U+static_cast<std::uint32_t>(group*6U+lane*2U)},MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_palette_result_bytes[group*3U+lane]});for(std::size_t i=0;i<checkpoint_.game_init_palette_result_words.size();++i)batch.effects.push_back({order++,{NativeRuntimeAddressSpace::linear,std::nullopt,0x2b428U+static_cast<std::uint32_t>(i*2U)},MemoryTransferElementWidth::word,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_palette_result_words[i]});return batch;}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_palette_xbios_selector_6(const MillenniumAtariGameInitPaletteXbios6Observation&o){const auto recurrent=checkpoint_.state==MillenniumAtariConfigConsumerState::game_init_palette_xbios_selector_6_boundary;const auto terminal=checkpoint_.state==MillenniumAtariConfigConsumerState::game_init_palette_terminal_xbios_selector_6_boundary;if(!recurrent&&!terminal)return{false,"Palette XBIOS selector-6 result is unavailable"};const auto expected_trap=terminal?0x2b4c2U:0x2b4acU;if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.trap_address!=expected_trap||o.selector!=6)return{false,"Palette XBIOS selector-6 observation mismatch"};auto next=checkpoint_;next.last_sequence=o.sequence;if(terminal){next.state=MillenniumAtariConfigConsumerState::game_init_palette_rts_boundary;next.game_init_palette_terminal_result_d0=o.result_d0;next.game_init_palette_xbios_stack_cleanup_bytes=6;next.game_init_palette_terminal_sha256="876ea72e7f61e2604ffa34d0fae7a6c1b3f880aa43e88006af18e1f67677c967";next.game_init_palette_rts_address=0x2b4c6;next.game_init_next_instruction=0x2b4c6;next.local_instruction_count+=2;checkpoint_=std::move(next);return{true,{}};}next.game_init_palette_xbios_result_observed=true;next.game_init_palette_xbios_result_d0=o.result_d0;next.game_init_palette_xbios_stack_cleanup_bytes=6;next.game_init_palette_post_xbios_sha256="9e3fd4aeca606c5560b204d12a20a77de12552ded7fa64a0677cca56c4676bf1";next.game_init_palette_delay_initial_d0=0x4e20;next.game_init_palette_delay_iterations=0x4e20;next.game_init_palette_delay_final_d0=0;next.game_init_palette_outer_backedge_address=0x2b46e;next.local_instruction_count+=40003U;if(next.game_init_d7==0){next.game_init_d7=0xffff;next.state=MillenniumAtariConfigConsumerState::game_init_palette_terminal_xbios_selector_6_boundary;next.game_init_palette_terminal_trap_address=0x2b4c2;next.game_init_next_instruction=0x2b4c2;next.local_instruction_count+=2;}else{next.game_init_d7=static_cast<std::uint16_t>(next.game_init_d7-1U);next.state=MillenniumAtariConfigConsumerState::game_init_palette_outer_recurrence_boundary;next.game_init_next_instruction=0x2b46e;}checkpoint_=std::move(next);return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_palette_recurrence(const MillenniumAtariGameInitPaletteRecurrenceObservation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_palette_outer_recurrence_boundary)return{false,"Recurrent palette pass is unavailable"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2b46e||o.source_address!=0x2b3c8||o.destination_address!=0x2b428)return{false,"Recurrent palette observation mismatch"};auto next=checkpoint_;next.last_sequence=o.sequence;next.game_init_palette_result_words=o.destination_words;std::size_t carry_count=0;for(std::size_t group=0;group<16;++group){std::uint16_t weight=0x0100;for(std::size_t lane=0;lane<3;++lane){const auto source_index=group*6U+lane*2U;const auto sum=static_cast<std::uint16_t>(static_cast<std::uint16_t>(o.source_bytes[source_index])+o.source_bytes[source_index+1U]);if(sum>0xffU){next.game_init_palette_result_words[group]=static_cast<std::uint16_t>(next.game_init_palette_result_words[group]+weight);++carry_count;}next.game_init_palette_result_bytes[group*3U+lane]=static_cast<std::uint8_t>(sum);weight=static_cast<std::uint16_t>(weight>>4U);}}next.state=MillenniumAtariConfigConsumerState::game_init_palette_xbios_selector_6_boundary;next.game_init_palette_recurrence_sha256="a50d1864336da9b76c9594f94b2eb736108d738d0aefc6443a91c8e8fdd7088b";++next.game_init_palette_completed_passes;next.game_init_next_instruction=0x2b4ac;next.local_instruction_count+=424U+carry_count;checkpoint_=std::move(next);return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_palette_rts(const MillenniumAtariGameInitPaletteRtsObservation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_palette_rts_boundary)return{false,"Palette RTS destination is unavailable"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2b4c6||o.stack_address>0xfffffffbU||o.return_address!=0x2ab04)return{false,"Palette RTS observation mismatch"};auto next=checkpoint_;next.state=MillenniumAtariConfigConsumerState::jsr_2aa0c_boundary;next.last_sequence=o.sequence;next.game_init_palette_rts_stack_address=o.stack_address;next.game_init_palette_rts_return_address=o.return_address;next.game_init_palette_caller_continuation_sha256="ae672762da7616abc67d0a1e5a5aaf3ab540b96b94b9689b31f8a11a8de256d7";next.game_init_second_config_open=true;next.caller_d7=0x2a634;next.next_jsr_address=0x2ab0a;next.next_jsr_target=0x2aa0c;next.local_instruction_count+=3;checkpoint_=std::move(next);return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_second_config_fopen(const MillenniumAtariGemdosSelector61Observation&o){if(!checkpoint_.game_init_second_config_open||checkpoint_.state!=MillenniumAtariConfigConsumerState::gemdos_selector_61_boundary||checkpoint_.gemdos_filename_pointer!=0x2a634)return{false,"Second config Fopen result is unavailable"};return observe_gemdos_selector_61(o);}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_second_config_fread(const MillenniumAtariGemdosSelector63Observation&o){if(!checkpoint_.game_init_second_config_open||checkpoint_.state!=MillenniumAtariConfigConsumerState::gemdos_selector_63_boundary||checkpoint_.gemdos_63_buffer!=0x2c24a||checkpoint_.gemdos_63_count!=0x7d42)return{false,"Second config Fread result is unavailable"};return observe_gemdos_selector_63(o);}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_second_config_fclose(const MillenniumAtariGemdosSelector62Observation&o){if(!checkpoint_.game_init_second_config_open||checkpoint_.state!=MillenniumAtariConfigConsumerState::gemdos_selector_62_boundary)return{false,"Second config Fclose result is unavailable"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.trap_address!=0x2a5e6||o.selector!=0x3e)return{false,"Second config Fclose observation mismatch"};auto next=checkpoint_;next.state=MillenniumAtariConfigConsumerState::game_init_second_config_rts_boundary;next.last_sequence=o.sequence;next.gemdos_62_result_observed=true;next.gemdos_62_result_d0=o.result_d0;next.gemdos_62_stack_cleanup_bytes=4;next.gemdos_62_return_sha256="1653b046f59ffdf7cdcdae81914ab08b45f9fd09915e21b1c27ea8c6021e0b2f";next.game_init_second_config_rts_address=0x2a5ec;next.local_instruction_count+=3;checkpoint_=std::move(next);return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_second_config_rts(const MillenniumAtariGameInitSecondConfigRtsObservation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_second_config_rts_boundary)return{false,"Second config RTS destination is unavailable"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2a5ec||o.stack_address>0xfffffffbU||o.return_address!=0x2ab10)return{false,"Second config RTS observation mismatch"};auto next=checkpoint_;next.state=MillenniumAtariConfigConsumerState::game_init_post_second_config_xbios_38_boundary;next.last_sequence=o.sequence;next.game_init_second_config_rts_stack_address=o.stack_address;next.game_init_second_config_rts_return_address=o.return_address;next.game_init_second_config_caller_sha256="eea2683953b1fe18e3e7b88e1744fa10a9684444fe183d283efee9f54302c1a0";next.game_init_a3=0x2a64c;next.game_init_a4=0x2a66c;next.game_init_second_config_xbios_pointer=0x2ab2a;next.xbios_trap_address=0x2ab24;next.xbios_selector=0x26;next.local_instruction_count+=6;checkpoint_=std::move(next);return{true,{}};}
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_second_config_xbios_38(const MillenniumAtariXbiosSelector38Observation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_post_second_config_xbios_38_boundary&&checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_second_config_callback_stack_boundary)return{false,"Second config XBIOS selector-38 result is unavailable"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.trap_address!=0x2ab24||o.selector!=0x26)return{false,"Second config XBIOS selector-38 observation mismatch"};auto next=checkpoint_;next.state=MillenniumAtariConfigConsumerState::game_init_config_final_rts_boundary;next.last_sequence=o.sequence;next.game_init_second_config_xbios_result_d0=o.result_d0;next.game_init_second_config_xbios_cleanup_bytes=6;next.game_init_second_config_xbios_return_sha256="2b1d33a613d225ccb932ee7c7ad5efb29dcdd736ba28ad3c4b75162694bc09ed";next.game_init_config_final_rts_address=0x2ab28;next.local_instruction_count+=2;checkpoint_=std::move(next);return{true,{}};}
// $77042 belongs to the separately hash-admitted staged PRG profile, not the
// resident $2a500 image supplied to this session's constructor.  Validate its
// typed entry/return here without demanding those nonresident bytes at launch.
MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_config_final_rts(const MillenniumAtariGameInitSecondConfigRtsObservation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_config_final_rts_boundary)return{false,"Final config RTS destination is unavailable"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x2ab28||o.stack_address>0xfffffffbU||o.return_address!=0x77042)return{false,"Final config RTS observation mismatch"};auto next=checkpoint_;next.state=MillenniumAtariConfigConsumerState::game_init_post_config_gemdos_61_boundary;next.last_sequence=o.sequence;next.game_init_config_final_rts_stack_address=o.stack_address;next.game_init_config_final_rts_return_address=o.return_address;next.game_init_post_config_caller_sha256="dc2a50400e22fdbe4870f790d4f70c7446caa379dc68281a0445db4ee027fe4d";next.game_init_post_config_preserved_stack_long=0x11e00;next.gemdos_trap_address=0x77056;next.gemdos_selector=0x3d;next.gemdos_open_mode=2;next.gemdos_filename_pointer=0x1d6d8;next.local_instruction_count+=6;checkpoint_=std::move(next);return{true,{}};}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_post_config_fopen(const MillenniumAtariGemdosSelector61Observation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_post_config_gemdos_61_boundary)return{false,"Post-config Fopen result is unavailable"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.trap_address!=0x77056||o.selector!=0x3d)return{false,"Post-config Fopen observation mismatch"};auto next=checkpoint_;next.last_sequence=o.sequence;next.game_init_post_config_fopen_result_d0=o.result_d0;next.game_init_post_config_handle_word=static_cast<std::uint16_t>(o.result_d0);if(o.result_d0<0){next.state=MillenniumAtariConfigConsumerState::game_init_post_config_fopen_failure_spin;next.game_init_post_config_fopen_branch_sha256="d124b586e52a783689925186d8cc93366870526fd894567b7c55761a617807c7";next.game_init_post_config_failure_spin_address=0x77060;next.local_instruction_count+=4;}else{next.state=MillenniumAtariConfigConsumerState::game_init_post_config_gemdos_63_boundary;next.game_init_post_config_fopen_branch_sha256="2ceb9e3c6a8c2882f13708d64367b0a9f8bf18ee7456ea396a3e600734825476";next.gemdos_trap_address=0x77074;next.gemdos_selector=0x3f;next.game_init_post_config_fread_buffer=0x11e00;next.game_init_post_config_fread_count=0x20000;next.local_instruction_count+=9;}checkpoint_=std::move(next);return{true,{}};}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_post_config_fread(const MillenniumAtariGemdosSelector63Observation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_post_config_gemdos_63_boundary)return{false,"Post-config Fread result is unavailable"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.trap_address!=0x77074||o.selector!=0x3f)return{false,"Post-config Fread observation mismatch"};auto next=checkpoint_;next.state=MillenniumAtariConfigConsumerState::game_init_post_config_gemdos_62_boundary;next.last_sequence=o.sequence;next.game_init_post_config_fread_result_d0=o.result_d0;next.game_init_post_config_fread_cleanup_bytes=12;next.game_init_post_config_fread_return_sha256="368338a18784d37b5867fa551121703b2fb0ab613db51cbc5b2c08e14f474558";next.gemdos_trap_address=0x7707c;next.gemdos_selector=0x3e;next.local_instruction_count+=2;checkpoint_=std::move(next);return{true,{}};}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_post_config_fclose(const MillenniumAtariGemdosSelector62Observation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_post_config_gemdos_62_boundary)return{false,"Post-config Fclose result is unavailable"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.trap_address!=0x7707c||o.selector!=0x3e)return{false,"Post-config Fclose observation mismatch"};auto next=checkpoint_;next.state=MillenniumAtariConfigConsumerState::game_init_post_config_rts_boundary;next.last_sequence=o.sequence;next.game_init_post_config_fclose_result_d0=o.result_d0;next.game_init_post_config_fclose_cleanup_bytes=12;next.game_init_post_config_fclose_return_sha256="aa177208872c4125af13601feb4566003e5fb01c851c44f8b7f4904fb5f52b52";next.game_init_post_config_write_addresses={0x2ab2c,0x11dfc};next.game_init_post_config_write_value=0x361436a7;next.game_init_post_config_rts_address=0x770b6;next.local_instruction_count+=5;checkpoint_=std::move(next);return{true,{}};}

NativeRuntimeEffectBatch MillenniumAtariConfigConsumerSession::make_game_init_post_config_effect_batch(std::string id)const{if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_post_config_rts_boundary||id.empty())throw std::runtime_error("Post-config effects are unavailable");NativeRuntimeEffectBatch batch{std::move(id),true,{}};for(std::size_t i=0;i<checkpoint_.game_init_post_config_write_addresses.size();++i)batch.effects.push_back({i+1,{NativeRuntimeAddressSpace::linear,std::nullopt,checkpoint_.game_init_post_config_write_addresses[i]},MemoryTransferElementWidth::longword,NativeRuntimeByteOrder::big_endian,checkpoint_.game_init_post_config_write_value});return batch;}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::observe_game_init_post_config_rts(const MillenniumAtariGameInitSecondConfigRtsObservation&o){if(checkpoint_.state!=MillenniumAtariConfigConsumerState::game_init_post_config_rts_boundary)return{false,"Post-config RTS destination is unavailable"};if(o.generation!=checkpoint_.generation||o.sequence<=checkpoint_.last_sequence||o.instruction_address!=0x770b6||o.stack_address>0xfffffffbU||o.return_address>0xffffffU||(o.return_address&1U)!=0U)return{false,"Post-config RTS observation mismatch"};auto next=checkpoint_;next.state=MillenniumAtariConfigConsumerState::game_init_post_config_complete;next.last_sequence=o.sequence;next.game_init_post_config_rts_stack_address=o.stack_address;next.game_init_post_config_rts_return_address=o.return_address;next.local_instruction_count+=1;checkpoint_=std::move(next);return{true,{}};}

MillenniumAtariConfigConsumerResult MillenniumAtariConfigConsumerSession::revoke(
    const std::uint64_t generation) {
    if (checkpoint_.state == MillenniumAtariConfigConsumerState::revoked) {
        return {false, "Millennium Atari config consumer generation is already revoked"};
    }
    if (generation == 0 || generation != checkpoint_.generation) {
        return {false, "Millennium Atari config consumer revocation generation is stale"};
    }
    checkpoint_.state = MillenniumAtariConfigConsumerState::revoked;
    return {true, {}};
}

} // namespace eon
