#include "engine/millennium_atari_post_config_rts_policy.hpp"

#include <cassert>

int main() {
    using namespace eon;
    MillenniumAtariConfigConsumerCheckpoint checkpoint;
    checkpoint.state = MillenniumAtariConfigConsumerState::game_init_post_config_rts_boundary;
    checkpoint.generation = 1;
    checkpoint.last_sequence = 3;
    checkpoint.game_init_post_config_rts_address = 0x770b6;
    checkpoint.game_init_post_config_fclose_return_sha256 =
        "aa177208872c4125af13601feb4566003e5fb01c851c44f8b7f4904fb5f52b52";
    checkpoint.game_init_config_final_rts_stack_address = 0x80000;
    NativeRuntimeMemory memory;
    // Synthetic owned RTS opcode and stack, not a hardware observation.
    NativeRuntimeEffectBatch batch{"rts-fixture", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x770b6},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0x4e75},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x80004},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1234}}};
    assert(memory.apply(batch).accepted);
    auto plan = plan_millennium_atari_post_config_rts_policy(checkpoint, memory, 0x80004, 4);
    assert(plan && plan->return_address == 0x1234);
    assert(!plan_millennium_atari_post_config_rts_policy(checkpoint, memory, 0x80006, 4));
    assert(!plan_millennium_atari_post_config_rts_policy(checkpoint, memory, 0x80004, 3));
    checkpoint.game_init_post_config_fclose_return_sha256.clear();
    assert(!plan_millennium_atari_post_config_rts_policy(checkpoint, memory, 0x80004, 4));
}
