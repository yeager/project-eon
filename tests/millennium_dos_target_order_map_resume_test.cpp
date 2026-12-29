#include "engine/millennium_dos_target_order_map_resume.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>
#include <map>

int main(int argc, char** argv) {
    using namespace eon;
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    constexpr std::uint16_t cs = 0x4000;
    NativeRuntimeMemory memory;
    std::map<unsigned, std::uint8_t> bytes;
    for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x7601U, 0x0fU},
        {0x7610U, 0xbfU}, {0x75c8U, 0x2bU}, {0x09faU, 0x51U}, {0x0a4bU, 0x98U},
        {0xd3ccU, 3U}, {0x0ea4U, 0x16U}, {0x0ae3U, 0x1aU}, {0x0ef7U, 9U},
        {0x0bdfU, 0x72U}, {0x0a0cU, 0xd7U}, {0x04efU, 0x2aU}, {0x0caaU, 10U},
        {0x0d68U, 0xc1U}, {0x76cfU, 0x20U}, {0x0bd7U, 8U}, {0xb86eU, 0x20U},
        {0xb886U, 0x2eU}, {0x76dfU, 0x14U}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU},
        {0x0124U, 13U}, {0xae28U, 0x12U}, {0x0b1bU, 0x1fU}, {0x0b76U, 0x27U},
        {0xb0c0U, 0x3eU}, {0xb26bU, 0x0dU}})
        for (unsigned i = 0; i < count; ++i) bytes[start + i] = (*game)[start - 0x100U + i];
    for (const auto& [at, value] : {std::pair{0xda1eU, 0U}, {0x75afU, 0x10U}, {0x75b0U, 0x76U},
        {0x07f9U, 0U}, {0x07d9U, 1U}, {0xda3aU, 1U}, {0x75a8U, 0U}, {0x75a9U, 0xdaU}, {0x75aeU, 3U},
        {0x75aaU, 0x86U}, {0x75abU, 0xb8U}, {0x75acU, 0x6eU}, {0x75adU, 0xb8U},
        {0x07daU, 0x80U}, {0x07dbU, 0U}, {0x07dcU, 0x7eU}, {0x07d8U, 0U},
        {0x07d6U, 0xeaU}, {0x07d7U, 8U},
        {0x07e2U, 0U}, {0x07e3U, 0U}, {0x07e4U, 0x6eU}, {0x07e5U, 2U},
        {0x07e6U, 0x88U}, {0x07e7U, 0U}, {0x07e8U, 0xbcU}, {0x07e9U, 0U},
        {0xda05U, 4U}, {0x0107U, 0U}, {0x0108U, 0xa0U}, {0x0120U, 1U},
        {0x0121U, 1U}, {0xd0c7U, 0U}, {0xd0c8U, 0U}, {0xda13U, 1U},
        {0x740fU, 4U}, {0x7410U, 0x34U}, {0x7411U, 0x12U}, {0x7412U, 2U}})
        bytes[at] = static_cast<std::uint8_t>(value);
    NativeRuntimeEffectBatch setup{"target-order-map-resume-fixture", true, {}};
    for (const auto& [at, value] : bytes)
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    assert(memory.apply(setup).accepted);
    MillenniumDosPostGxSequenceCheckpoint caller;
    caller.generation = 1; caller.game_segment = cs; caller.eon_owned = true;
    caller.map_navigation = true; caller.status_video_segment = 0xa000;
    caller.next_instruction = 0xd3d5; caller.next_target = 0x7601;
    auto stack = MillenniumDosMapTargetStack::begin(*game, caller, memory);
    assert(stack);
    MillenniumDosVirtualVgaEonCheckpoint vga;
    vga.generation = 1; vga.function_zero_complete = true; vga.current_mode = 0x0e;
    vga.ega_mode_register_profile = MillenniumDosVirtualVgaEonModeRegisterProfile::ega_mode_0e_reference_defaults;
    vga.ega_mode_graphics_controller_known_mask = (1U << 1U) | (1U << 3U) | (1U << 5U) | (1U << 8U);
    vga.ega_mode_graphics_controller_registers[8] = 0xff;
    assert(stack->dispatch_target(*game, memory, vga, {0x80, 0x7e, 1}));
    auto prior = stack->checkpoint();
    prior.next_instruction = 0xb277; prior.next_target = 0;
    prior.target_order_cursor_destination.reset(); prior.target_order_cursor_saved_si.reset();
    const auto resumed = resume_millennium_dos_target_order_map(*game, *stack, prior, memory);
    if (!resumed.accepted) throw std::runtime_error(resumed.error);
    assert(resumed.accepted && resumed.checkpoint.next_instruction == 0x76e9
        && resumed.checkpoint.next_target == 0x0b76 && resumed.checkpoint.target_order_map_resume);
    auto wrong = prior; ++wrong.generation;
    assert(!resume_millennium_dos_target_order_map(*game, *stack, wrong, memory).accepted);
    const auto held = advance_millennium_dos_target_order_map_release(
        *game, resumed.checkpoint, memory, MillenniumDosMouseState{0, 0, 1});
    if (!held.accepted) throw std::runtime_error(held.error + " keyboard="
        + std::to_string(memory.read_dos_owned_byte(cs, 0x7f9).value_or(256))
        + " mouse=" + std::to_string(memory.read_dos_owned_byte(cs, 0x7d9).value_or(256)));
    assert(held.accepted && held.checkpoint.next_target == 0x0b76);
    const auto released = advance_millennium_dos_target_order_map_release(
        *game, held.checkpoint, memory, MillenniumDosMouseState{0, 0, 0});
    assert(released.accepted && released.checkpoint.next_instruction == 0x76ec
        && released.checkpoint.next_target == 0x0bdf);
    NativeRuntimeEffectBatch visible{"target-order-cursor-visible", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, cs, 0x7d8}, MemoryTransferElementWidth::byte,
        NativeRuntimeByteOrder::little_endian, 1}}};
    assert(memory.apply(visible).accepted);
    const auto shown = draw_millennium_dos_status_cursor(*game, released.checkpoint, memory, vga,
        MillenniumDosMouseState{0, 0, 0});
    if (!shown.accepted) throw std::runtime_error(shown.error);
    assert(shown.checkpoint.next_instruction == 0x76ef && shown.effects.effects.empty());
    const auto finished = finish_millennium_dos_target_order_map_resume(*game, *stack, shown.checkpoint, memory);
    assert(finished.accepted && finished.checkpoint.next_instruction == 0xd3d8
        && finished.checkpoint.next_target == 0x7bcb && !finished.checkpoint.map_navigation
        && !finished.checkpoint.target_order_map_resume);
}
