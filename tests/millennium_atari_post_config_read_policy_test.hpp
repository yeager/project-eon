#include "engine/millennium_atari_post_config_read_policy.hpp"

#include <cassert>
inline void test_millennium_atari_post_config_read_policy(const eon::MillenniumAtariBootstrapSession& bootstrap,
    eon::MillenniumAtariConfigConsumerSession consumer, eon::NativeRuntimeMemory memory) {
    using namespace eon;
    assert(consumer.checkpoint().state == MillenniumAtariConfigConsumerState::game_init_post_config_gemdos_61_boundary);
    NativeRuntimeEffectBatch setup{"test-post-config-caller", true, {}};
    const auto put = [&](std::uint32_t at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, value});
    };
    for (std::size_t i = 0; i < 22; ++i) put(0x77042U + static_cast<std::uint32_t>(i),
        bootstrap.target().bytes[0x42U + i]);
    for (std::size_t i = 0; i < 12; ++i) put(0x1d6d8U + static_cast<std::uint32_t>(i),
        bootstrap.bss_source().bytes[0x86U + i]);
    assert(memory.apply(setup).accepted);
    auto result = plan_millennium_atari_post_config_read_policy(bootstrap, consumer.checkpoint(), memory);
    assert(result && result->eon_policy && !result->original_execution_observed
        && result->selector == 0x3d && result->result_d0 == 1);
    assert(advance_millennium_atari_post_config_read_policy(bootstrap, consumer, memory).accepted);
    result = plan_millennium_atari_post_config_read_policy(bootstrap, consumer.checkpoint(), memory);
    assert(result && result->selector == 0x3f && result->result_d0 == 84720);
    assert(advance_millennium_atari_post_config_read_policy(bootstrap, consumer, memory).accepted);
    result = plan_millennium_atari_post_config_read_policy(bootstrap, consumer.checkpoint(), memory);
    assert(result && result->selector == 0x3e && result->result_d0 == 0);
    setup = {"test-post-config-detached", true, {}};
    put(0x11e00, 0);
    assert(memory.apply(setup).accepted);
    assert(!plan_millennium_atari_post_config_read_policy(bootstrap, consumer.checkpoint(), memory));
    setup = {"test-post-config-restored", true, {}};
    put(0x11e00, bootstrap.post_config_payload()[0]);
    assert(memory.apply(setup).accepted);
    assert(advance_millennium_atari_post_config_read_policy(bootstrap, consumer, memory).accepted);
    assert(consumer.checkpoint().state == MillenniumAtariConfigConsumerState::game_init_post_config_rts_boundary);
    assert(!advance_millennium_atari_post_config_read_policy(bootstrap, consumer, memory).accepted);
    const auto a7 = consumer.checkpoint().game_init_config_final_rts_stack_address + 4U;
    const auto sequence = consumer.checkpoint().last_sequence + 1U;
    assert(!consumer.advance_game_init_post_config_rts(memory, a7, sequence).accepted);
    assert(bootstrap.target().bytes[0xb6] == 0x4e && bootstrap.target().bytes[0xb7] == 0x75);
    NativeRuntimeEffectBatch rts{"test-post-config-rts-owned", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x770b6},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 0x4e75},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, a7},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x123456}}};
    assert(memory.apply(rts).accepted);
    assert(!consumer.advance_game_init_post_config_rts(memory, a7 + 2U, sequence).accepted);
    assert(consumer.advance_game_init_post_config_rts(memory, a7, sequence).accepted);
    assert(consumer.checkpoint().game_init_post_config_rts_return_address == 0x123456);
    assert(!consumer.advance_game_init_post_config_rts(memory, a7, sequence + 1U).accepted);
}
