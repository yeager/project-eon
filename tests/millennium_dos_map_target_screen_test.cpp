#include "engine/millennium_dos_mcga_map_screen.hpp"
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
    constexpr std::uint16_t cs = 0x4000, screen = 0x6000;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"target-screen-fixture", true, {}};
    std::map<unsigned, std::uint8_t> bytes;
    for (const auto& [start, count] : {std::pair{0xd3d5U, 3U}, {0x7601U, 0x0fU},
        {0x7610U, 0xbfU}, {0x75c8U, 0x2bU}, {0x09faU, 0x51U}, {0x0a4bU, 0x98U},
        {0xd3ccU, 3U}, {0x0ea4U, 0x16U}, {0x0ae3U, 0x1aU}, {0x0ef7U, 9U},
        {0x0bdfU, 0x72U}, {0x09faU, 0x12U}, {0x0a0cU, 0xd7U}, {0x04efU, 0x2aU},
        {0x0caaU, 10U}, {0x0d68U, 0xc1U}, {0x76cfU, 0x20U}, {0x0bd7U, 8U},
        {0xb86eU, 0x20U}, {0xb886U, 0x2eU}, {0x76dfU, 10U}, {0xd104U, 0x24U}, {0xd0c9U, 0x3bU},
        {0x0124U, 13U}, {0x4bf7U, 0x70U}, {0xb055U, 0x16U},
        {0x4d2cU, 10U}, {0x4b70U, 0x4eU}})
        for (unsigned i = 0; i < count; ++i) bytes[start + i] = (*game)[start - 0x100U + i];
    for (const auto& [at, value] : {std::pair{0xda1eU, 0U}, {0x75afU, 0x10U}, {0x75b0U, 0x76U},
        {0x07f9U, 0U}, {0x07d9U, 1U}, {0xda3aU, 1U}, {0x75a8U, 0U}, {0x75aeU, 3U},
        {0x75aaU, 0x86U}, {0x75abU, 0xb8U}, {0x75acU, 0x6eU}, {0x75adU, 0xb8U},
        {0x07daU, 0x80U}, {0x07dbU, 0U}, {0x07dcU, 0x7eU}, {0x07d8U, 0U},
        {0x07e2U, 0U}, {0x07e3U, 0U}, {0x07e4U, 0x6eU}, {0x07e5U, 2U},
        {0x07e6U, 0U}, {0x07e7U, 0U}, {0x07e8U, 0xffU}, {0x07e9U, 0U},
        {0xda05U, 4U}, {0x0107U, 0U}, {0x0108U, 0xa0U}, {0x010aU, 0U},
        {0x010bU, 0U}, {0x010cU, 0U}, {0x010dU, 0x60U}, {0x0120U, 1U},
        {0x0121U, 1U}, {0xd0c7U, 0U}, {0xd0c8U, 0U}, {0xda13U, 1U}})
        bytes[at] = static_cast<std::uint8_t>(value);
    const auto add = [&](std::uint16_t segment, unsigned at, std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [at, value] : bytes) add(cs, at, value);
    for (unsigned i = 0; i < 0xbe00U; ++i) add(screen, i, static_cast<std::uint8_t>(i >> 8U));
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
    auto mcga_memory=memory;
    auto mcga_vga=vga; mcga_vga.current_mode=0x13;
    NativeRuntimeEffectBatch mcga_setup{"mcga-map-fixture",true,{}};
    const auto mcga_put=[&](std::uint16_t seg,unsigned at,std::uint8_t value) {
        mcga_setup.effects.push_back({mcga_setup.effects.size()+1,
            {NativeRuntimeAddressSpace::dos_segmented,seg,at},MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::little_endian,value});
    };
    mcga_put(cs,0xda05,1);
    for (unsigned i=0;i<0xbe00U;++i) mcga_put(0xa000,0x2d00U+i,static_cast<std::uint8_t>(i>>8U));
    assert(mcga_memory.apply(mcga_setup).accepted);
    auto mcga_stack=MillenniumDosMapTargetStack::begin(*game,caller,mcga_memory);
    assert(mcga_stack && mcga_stack->dispatch_target(*game,mcga_memory,mcga_vga,{0x80,0x7e,1}));
    mcga_setup={"mcga-research-entry",true,{}};
    mcga_put(cs,0xda13,5);
    assert(mcga_memory.apply(mcga_setup).accepted);
    auto research=caller; research.ax=5; research.next_instruction=0xb060; research.next_target=0x4d2c;
    const auto saved_mcga=save_millennium_dos_mcga_research_screen(*game,research,mcga_memory,mcga_vga);
    assert(saved_mcga.accepted && saved_mcga.checkpoint.next_instruction==0x4d33
        && saved_mcga.sha256.size()==64 && saved_mcga.saved.segment==screen);
    mcga_setup={"mcga-map-return",true,{}};
    mcga_put(cs,0xda13,1); mcga_put(0xa000,0x2d00U+0x1234U,0xff);
    assert(mcga_memory.apply(mcga_setup).accepted);
    auto wrong_mcga=saved_mcga.saved; wrong_mcga.generation=2;
    assert(!restore_millennium_dos_mcga_map_target_screen(*game,*mcga_stack,mcga_memory,mcga_vga,wrong_mcga).accepted);
    const auto restored_mcga=restore_millennium_dos_mcga_map_target_screen(
        *game,*mcga_stack,mcga_memory,mcga_vga,saved_mcga.saved);
    assert(restored_mcga.accepted && restored_mcga.next_instruction==0xb891);
    assert(mcga_memory.apply(restored_mcga.effects).accepted);
    assert(mcga_memory.read_dos_owned_byte(0xa000,0x2d00U+0x1234U)==0x12);
    assert(stack->dispatch_target(*game, memory, vga, {0x80, 0x7e, 1}));
    const MillenniumDosResearchSavedScreen saved{1, screen, 0};
    auto wrong = saved; wrong.generation = 2;
    assert(!restore_millennium_dos_map_target_screen(*game, *stack, memory, vga, wrong).accepted);
    auto bad_vga = vga; bad_vga.ega_mode_graphics_controller_registers[8] = 0;
    assert(!restore_millennium_dos_map_target_screen(*game, *stack, memory, bad_vga, saved).accepted);
    const auto restore = restore_millennium_dos_map_target_screen(*game, *stack, memory, vga, saved);
    assert(restore.accepted && restore.next_instruction == 0xb891 && restore.effects.effects.size() == 0xbe00);
    assert(memory.apply(restore.effects).accepted);
    for (unsigned plane = 0; plane < 4; ++plane)
        assert(memory.read_byte({NativeRuntimeAddressSpace::ega_planar, static_cast<std::uint16_t>(plane), 0x0b40U + 0x123U})
            == static_cast<std::uint8_t>((plane * 0x2f80U + 0x123U) >> 8U));
    assert(stack->words().size() == 3 && stack->words().back() == 0);
}
