#include "millennium_dos_base_status_graphics_test.hpp"
#include "millennium_dos_busy_mcga_test.hpp"
#include "millennium_dos_base_status_position_test.hpp"
#include "engine/millennium_dos_post_gx_ega_return_eon.hpp"
#include "millennium_dos_research_status_sprite_chain_test.hpp"
#include "millennium_dos_base_empty_slot_render_test.hpp"
#include "millennium_dos_base_occupied_slot_render_test.hpp"
#include "data/zip_archive.hpp"
#include "data/millennium_dos_video_driver.hpp"
#include "millennium_dos_calendar_callback_test.hpp"
#include "millennium_dos_int1c_prefix_test.hpp"
#include "millennium_dos_bios_keyboard_init_test.hpp"
#include "millennium_dos_calendar_display_prefix_test.hpp"
#include "millennium_dos_calendar_display_return_test.hpp"
#include "millennium_dos_calendar_display_resume_test.hpp"
#include "millennium_dos_status_animation_step_test.hpp"
#include "millennium_dos_active_status_dispatch_test.hpp"
#include "millennium_dos_calendar_chain_test.hpp"
#include "millennium_dos_hour_callback_test.hpp"
#include "millennium_dos_minute_callback_test.hpp"

#include <cassert>
#include <filesystem>
#include <stdexcept>

void test_millennium_dos_secondary_list_text(std::span<const std::uint8_t> bank);

void test_millennium_dos_research_secondary_mcga_draw(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> video);
void test_millennium_dos_secondary_mcga_stream(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver);

void test_millennium_dos_post_gx_ega_return(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver) {
    using namespace eon;
    MillenniumDosPostGxEgaCopyCheckpoint copy;
    copy.generation = 1;
    copy.game_segment = 0x4000;
    copy.driver_segment = 0x6000;
    copy.next_instruction = 0x09fd;
    copy.height = 33;
    copy.planar_write_count = 7920;
    copy.port_write_count = 8U + 4U * copy.height;
    copy.source_sha256 = "a72878aacedc281f0f21430552168d769c0fe90b8eeb629329c92f1c9d56da48";
    NativeRuntimeMemory memory;
    assert(!MillenniumDosPostGxEgaReturnEon::execute(game, driver, copy, memory).accepted);
    const auto put = [&](NativeRuntimeEffectBatch& batch, std::uint16_t offset, std::uint16_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, copy.game_segment, offset},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto seed_code = [&](NativeRuntimeMemory& target) {
        NativeRuntimeEffectBatch code{"test-game-return-code", true, {}};
        for (std::size_t i = 0; i < 0x13; ++i) {
            code.effects.push_back({i + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, copy.game_segment, 0x5b82U + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
                game[0x5a82U + i]});
        }
        assert(target.apply(code).accepted);
    };
    seed_code(memory);
    NativeRuntimeEffectBatch initial{"test-ega-return-initial", true, {}};
    put(initial, 0x4109, 1);
    put(initial, 0x55ac, 0);
    assert(memory.apply(initial).accepted);
    auto invalid_ports = copy;
    invalid_ports.port_write_count = 12;
    assert(!MillenniumDosPostGxEgaReturnEon::execute(game, driver, invalid_ports, memory).accepted);
    const auto changed = MillenniumDosPostGxEgaReturnEon::execute(game, driver, copy, memory);
    assert(changed.accepted && changed.checkpoint.value_changed
        && changed.checkpoint.next_instruction == 0xd52c && changed.effects.effects.size() == 1);
    assert(memory.apply(changed.effects).accepted);
    const auto same = MillenniumDosPostGxEgaReturnEon::execute(game, driver, copy, memory);
    assert(same.accepted && !same.checkpoint.value_changed
        && !same.checkpoint.previous_initialized_from_image
        && same.checkpoint.next_instruction == 0x5b94 && same.effects.effects.empty());
    NativeRuntimeMemory uninitialized;
    seed_code(uninitialized);
    NativeRuntimeEffectBatch ax_only{"test-ega-return-ax", true, {}};
    put(ax_only, 0x4109, 1);
    assert(uninitialized.apply(ax_only).accepted);
    const auto seeded = MillenniumDosPostGxEgaReturnEon::execute(game, driver, copy, uninitialized);
    assert(seeded.accepted && seeded.checkpoint.previous_initialized_from_image
        && seeded.checkpoint.previous_value == 0 && seeded.checkpoint.value_changed
        && seeded.effects.effects.size() == 1 && seeded.effects.effects[0].value == 1);
    assert(uninitialized.apply(seeded.effects).accepted);
    NativeRuntimeMemory partial;
    seed_code(partial);
    ax_only.effects.push_back({2, {NativeRuntimeAddressSpace::dos_segmented, copy.game_segment, 0x55ac},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    assert(partial.apply(ax_only).accepted);
    assert(!MillenniumDosPostGxEgaReturnEon::execute(game, driver, copy, partial).accepted);
    NativeRuntimeMemory equal_image;
    seed_code(equal_image);
    NativeRuntimeEffectBatch zero_ax{"test-ega-return-zero", true, {}};
    put(zero_ax, 0x4109, 0);
    assert(equal_image.apply(zero_ax).accepted);
    const auto equal_seeded = MillenniumDosPostGxEgaReturnEon::execute(game, driver, copy, equal_image);
    assert(equal_seeded.accepted && equal_seeded.checkpoint.previous_initialized_from_image
        && !equal_seeded.checkpoint.value_changed && equal_seeded.effects.effects.size() == 1
        && equal_seeded.effects.effects[0].value == 0);
    assert(!MillenniumDosPostGxEgaReturnEon::execute(game.first(game.size() - 1),
        driver, copy, memory).accepted);
    copy.next_instruction = 0;
    assert(!MillenniumDosPostGxEgaReturnEon::execute(game, driver, copy, memory).accepted);
}

void test_millennium_dos_post_gx_changed_dispatch(std::span<const std::uint8_t> game);
void test_millennium_dos_base_occupied_gx(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> gx);
void test_millennium_dos_base_occupied_aligned(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> gx, std::span<const std::uint8_t> driver);
void test_millennium_dos_base_probe_sprite_entry(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> gx, std::span<const std::uint8_t> driver);
void test_millennium_dos_post_gx_changed_video_return(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver);
void test_millennium_dos_post_gx_changed_mcga_video_return(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver);
void test_millennium_dos_post_gx_final_video_return(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver);
void test_millennium_dos_post_gx_local_return(std::span<const std::uint8_t> game);
void test_millennium_dos_f4_list_prefix(std::span<const std::uint8_t> game);
void test_millennium_dos_f4_right_cancel(std::span<const std::uint8_t> game);
void test_millennium_dos_f4_keyboard_poll(std::span<const std::uint8_t> game);
void test_millennium_dos_f4_selected_wait(std::span<const std::uint8_t> game);
void test_millennium_dos_f4_selected_text_plan(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank);
void test_millennium_dos_f5_bulletin_prefix(std::span<const std::uint8_t> game);
void test_millennium_dos_f5_bulletin_initialization(std::span<const std::uint8_t> game);
void test_millennium_dos_f5_bulletin_screen_save(std::span<const std::uint8_t> game);
void test_millennium_dos_f5_inner_rectangle(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text, std::span<const std::uint8_t> video);
void test_millennium_dos_f5_inner_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> text,
    std::span<const std::uint8_t> video);
void test_millennium_dos_research_projects(std::span<const std::uint8_t> game);
void test_millennium_dos_research_completion(std::span<const std::uint8_t> game);
void test_millennium_dos_research_production_chain(std::span<const std::uint8_t> game);
void test_millennium_dos_resource_assignment_status(std::span<const std::uint8_t> game);
void test_millennium_dos_resource_status_prefix(std::span<const std::uint8_t> game);
void test_millennium_dos_selector_three_animation(std::span<const std::uint8_t> game);
void test_millennium_dos_selector_three_clock(std::span<const std::uint8_t> game);
void test_millennium_dos_research_secondary_clock(std::span<const std::uint8_t> game);
void test_millennium_dos_secondary_special_branch(std::span<const std::uint8_t> game);
void test_millennium_dos_secondary_special_dialog(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank);
void test_millennium_dos_secondary_special_glyph(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver);
void test_millennium_dos_secondary_special_rectangle(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text, std::span<const std::uint8_t> video);
void test_millennium_dos_secondary_special_mcga(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text, std::span<const std::uint8_t> video,
    std::span<const std::uint8_t> sound);
void test_millennium_dos_secondary_transition();
void test_millennium_dos_secondary_assignment(std::span<const std::uint8_t> game);
void test_millennium_dos_secondary_assignment_empty_status(std::span<const std::uint8_t> game);
void test_millennium_dos_secondary_assignment_numeric(std::span<const std::uint8_t> game);
void test_millennium_dos_research_secondary_start(std::span<const std::uint8_t> game);
void test_millennium_dos_research_secondary_rectangle(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text);
void test_millennium_dos_research_secondary_geometry(std::span<const std::uint8_t> game);
void test_millennium_dos_research_secondary_draw(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> video);
void test_millennium_dos_research_secondary_hide(std::span<const std::uint8_t> game);
void test_millennium_dos_research_secondary_cursor_hide(std::span<const std::uint8_t> game);
void test_millennium_dos_research_secondary_live_dispatch(std::span<const std::uint8_t> game);
void test_millennium_dos_research_secondary_restore(std::span<const std::uint8_t> game);
void test_millennium_dos_research_list(std::span<const std::uint8_t> game);
void test_millennium_dos_research_keyboard(std::span<const std::uint8_t> game);
void test_millennium_dos_research_object_map_select(std::span<const std::uint8_t> game);
void test_millennium_dos_research_object_map_draw(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver);
void test_millennium_dos_analysis_short(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> text_driver);
void test_millennium_dos_research_diagram(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver);
void test_millennium_dos_research_panel_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver);
void test_millennium_dos_file_panel_list_render(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver,
    std::span<const std::uint8_t> original_save);
void test_millennium_dos_research_panel_coordinator(std::span<const std::uint8_t> game);
void test_millennium_dos_research_panel_host(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver);
void test_millennium_dos_research_panel_outline(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text, std::span<const std::uint8_t> video,
    std::span<const std::uint8_t> title);
void test_millennium_dos_research_resource_check(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver);
void test_millennium_dos_research_resource_debit(std::span<const std::uint8_t> game);
void test_millennium_dos_research_debit_animation(std::span<const std::uint8_t> game);
void test_millennium_dos_research_debit_label(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver,
    std::span<const std::uint8_t> title, std::span<const std::uint8_t> video_driver);
void test_millennium_dos_energy_plan(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank);
void test_millennium_dos_energy_calculation(std::span<const std::uint8_t> game);
void test_millennium_dos_energy_text_plan(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank);
void test_millennium_dos_energy_numbers(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank);
void test_millennium_dos_planet_info(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver);
void test_millennium_dos_planet_info_plan(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> gx);
void test_millennium_dos_energy_number_draw(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver);
void test_millennium_dos_energy_return(std::span<const std::uint8_t> game);
void test_millennium_dos_energy_cursor_return(std::span<const std::uint8_t> game);
void test_millennium_dos_energy_map_resume(std::span<const std::uint8_t> game);
void test_millennium_dos_energy_map_wait(std::span<const std::uint8_t> game);
void test_millennium_dos_energy_status_selector(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> sound, std::span<const std::uint8_t> voc_a);
void test_millennium_dos_planet_first_number(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver);
void test_millennium_dos_planet_indexed_text(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver);
void test_millennium_dos_planet_failsafe(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver);
void test_millennium_dos_planet_decimal(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver);
void test_millennium_dos_planet_after_decimal(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> gx);
void test_millennium_dos_planet_sound_return(std::span<const std::uint8_t> game);
void test_millennium_dos_resource_panel_plan(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> gx);
void test_millennium_dos_resource_status(std::span<const std::uint8_t> game);
void test_millennium_dos_resource_warning(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank);
void test_millennium_dos_energy_map_poll(std::span<const std::uint8_t> game);
void test_millennium_dos_energy_sound_return(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> video, std::span<const std::uint8_t> sound,
    eon::MillenniumDosVideoDriverKind kind);
void test_millennium_dos_energy_gx(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> gx);
void test_millennium_dos_f5_bulletin_panel(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank);
void test_millennium_dos_busy_bulletin(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank);
void test_millennium_dos_bulletin_record_draw(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> bank, std::span<const std::uint8_t> driver);
void test_millennium_dos_f4_list_drawing(std::span<const std::uint8_t> game);
void test_millennium_dos_f4_ega_screen_save(std::span<const std::uint8_t> game);
void test_millennium_dos_f4_ega_rectangle(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> text_driver, std::span<const std::uint8_t> video_driver);
void test_millennium_dos_post_gx_table_call(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver, std::span<const std::uint8_t> sound,
    std::span<const std::uint8_t> static_data, std::span<const std::uint8_t> text_driver,
    std::span<const std::uint8_t> voc);

int test_millennium_dos_post_gx_ega_return_real_media(const std::filesystem::path& root) {
    const auto archive = eon::ZipArchive::open_verified(
        root / "Millennium-Return-to-Earth_DOS_EN.zip",
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123");
    const auto game = archive.extract_asset_by_sha256(
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    const auto driver = archive.extract_asset_by_sha256(
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a");
    if (!game || !driver) throw std::runtime_error("Missing admitted EGA return media");
    test_millennium_dos_post_gx_ega_return(*game, *driver);
    test_millennium_dos_post_gx_changed_dispatch(*game);
    test_millennium_dos_post_gx_changed_video_return(*game, *driver);
    const auto mcga = archive.extract_asset_by_sha256(
        "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228");
    if (!mcga) throw std::runtime_error("Missing admitted MCGA return media");
    test_millennium_dos_post_gx_changed_mcga_video_return(*game, *mcga);
    test_millennium_dos_post_gx_final_video_return(*game, *driver);
    test_millennium_dos_post_gx_local_return(*game);
    const auto sound = archive.extract_asset_by_sha256(
        "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1");
    const auto static_data = archive.extract_asset_by_sha256(
        "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d");
    const auto text_driver = archive.extract_asset_by_sha256(
        "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20");
    const auto title = archive.extract_asset_by_sha256(
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6");
    const auto voc = archive.extract_asset_by_sha256(
        "5f796a7fe8bcf5113a65087f76853061f8d96065f9a3cbe66b6c61303b677a88");
    if (!sound || !static_data || !text_driver || !title || !voc) throw std::runtime_error("Missing admitted startup data");
    test_millennium_dos_post_gx_table_call(*game, *driver, *sound, *static_data, *text_driver, *voc);
    test_millennium_dos_f4_list_prefix(*game);
    test_millennium_dos_f4_right_cancel(*game);
    test_millennium_dos_f4_keyboard_poll(*game);
    test_millennium_dos_f4_selected_wait(*game);
    test_millennium_dos_f4_selected_text_plan(*game, *static_data);
    test_millennium_dos_f5_bulletin_prefix(*game);
    test_millennium_dos_f5_bulletin_initialization(*game);
    test_millennium_dos_busy_bulletin(*game, *static_data);
    const auto mcga_text = archive.extract_asset_by_sha256(
        "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318");
    if (!mcga_text) throw std::runtime_error("Missing admitted MCGA text driver");
    if (!sound) throw std::runtime_error("Missing admitted SIBM driver");
    test_millennium_dos_busy_mcga_complex(*game, *static_data, *mcga_text);
    const auto mcga_video = archive.extract_asset_by_sha256(
        "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228");
    if (!mcga_video) throw std::runtime_error("Missing admitted MCGA video driver");
    test_millennium_dos_secondary_special_mcga(*game, *mcga_text, *mcga_video, *sound);
    test_millennium_dos_research_secondary_mcga_draw(*game, *mcga_video);
    test_millennium_dos_secondary_mcga_stream(*game, *static_data, *mcga_text);
    test_millennium_dos_secondary_list_text(*static_data);
    test_millennium_dos_bulletin_record_draw(*game, *static_data, *text_driver);
    test_millennium_dos_f5_bulletin_screen_save(*game);
    test_millennium_dos_f5_inner_rectangle(*game, *text_driver, *driver);
    test_millennium_dos_f5_inner_text(*game, *static_data, *text_driver, *driver);
    test_millennium_dos_research_projects(*game);
    test_millennium_dos_research_completion(*game);
    test_millennium_dos_research_production_chain(*game);
    test_millennium_dos_base_status_position(*game, *text_driver);
    test_millennium_dos_base_status_graphics(*game, *static_data, *text_driver, *title, *driver, *sound);
    test_millennium_dos_base_empty_slot_render(*game, *static_data, *text_driver);
    test_millennium_dos_base_occupied_slot_render(*game, *static_data, *text_driver);
    test_millennium_dos_resource_assignment_status(*game);
    test_millennium_dos_resource_status_prefix(*game);
    test_millennium_dos_selector_three_animation(*game);
    test_millennium_dos_selector_three_clock(*game);
    test_millennium_dos_research_secondary_clock(*game);
    test_millennium_dos_secondary_special_branch(*game);
    test_millennium_dos_secondary_special_dialog(*game, *static_data);
    test_millennium_dos_secondary_special_glyph(*game, *static_data, *text_driver);
    test_millennium_dos_secondary_special_rectangle(*game, *text_driver, *driver);
    test_millennium_dos_secondary_transition();
    test_millennium_dos_secondary_assignment(*game);
    test_millennium_dos_secondary_assignment_empty_status(*game);
    test_millennium_dos_secondary_assignment_numeric(*game);
    test_millennium_dos_research_secondary_start(*game);
    test_millennium_dos_research_secondary_rectangle(*game, *text_driver);
    test_millennium_dos_research_secondary_geometry(*game);
    test_millennium_dos_research_secondary_draw(*game, *driver);
    test_millennium_dos_research_secondary_hide(*game);
    test_millennium_dos_research_secondary_cursor_hide(*game);
    test_millennium_dos_research_secondary_live_dispatch(*game);
    test_millennium_dos_research_secondary_restore(*game);
    test_millennium_dos_research_list(*game);
    test_millennium_dos_research_keyboard(*game);
    test_millennium_dos_research_object_map_select(*game);
    test_millennium_dos_research_object_map_draw(*game, *driver);
    test_millennium_dos_analysis_short(*game, *static_data, *text_driver);
    test_millennium_dos_research_diagram(*game, *static_data, *text_driver, *title, *driver);
    test_millennium_dos_research_panel_text(*game, *static_data, *text_driver, *title, *driver);
    const auto file_panel_save = archive.extract_asset_by_sha256(
        "a9b3d77534d3d575012f9553bfed9520edf92a83af408c977e7f0fd226a470e7");
    if (!file_panel_save) throw std::runtime_error("Missing admitted file panel save");
    test_millennium_dos_file_panel_list_render(*game, *static_data, *text_driver, *title, *driver, *file_panel_save);
    test_millennium_dos_research_panel_coordinator(*game);
    test_millennium_dos_research_panel_host(*game, *static_data, *text_driver, *title, *driver);
    test_millennium_dos_research_panel_outline(*game, *text_driver, *driver, *title);
    test_millennium_dos_research_resource_check(*game, *static_data, *text_driver, *title, *driver);
    test_millennium_dos_research_resource_debit(*game);
    test_millennium_dos_research_debit_animation(*game);
    test_millennium_dos_research_debit_label(*game, *static_data, *text_driver, *title, *driver);
    test_millennium_dos_minute_callback(*game);
    test_millennium_dos_energy_plan(*game, *static_data);
    test_millennium_dos_energy_calculation(*game);
    test_millennium_dos_energy_text_plan(*game, *static_data);
    test_millennium_dos_energy_numbers(*game, *static_data);
    test_millennium_dos_planet_info(*game, *static_data, *text_driver);
    test_millennium_dos_planet_first_number(*game, *static_data, *text_driver);
    test_millennium_dos_planet_indexed_text(*game, *static_data, *text_driver);
    test_millennium_dos_planet_failsafe(*game, *static_data, *text_driver);
    test_millennium_dos_planet_decimal(*game, *static_data, *text_driver);
    test_millennium_dos_energy_number_draw(*game, *static_data, *text_driver);
    test_millennium_dos_energy_return(*game);
    test_millennium_dos_energy_cursor_return(*game);
    test_millennium_dos_energy_map_resume(*game);
    test_millennium_dos_energy_map_wait(*game);
    const auto voc_a = archive.extract_asset_by_sha256(
        "5e3aab196c2199de9e045610cf1e5094e04619e78e2f27166d0b10a28a2b65c3");
    if (!voc_a) throw std::runtime_error("Missing admitted SFXA");
    test_millennium_dos_energy_status_selector(*game, *sound, *voc_a);
    test_millennium_dos_calendar_callback(*game);
    test_millennium_dos_planet_sound_return(*game);
    test_millennium_dos_int1c_prefix(*game);
    test_millennium_dos_bios_keyboard_init();
    test_millennium_dos_calendar_display_prefix(*game);
    test_millennium_dos_calendar_display_return(*game);
    test_millennium_dos_calendar_display_resume(*game);
    test_millennium_dos_status_animation_step(*game);
    test_millennium_dos_active_status_dispatch(*game);
    test_millennium_dos_calendar_chain(*game);
    test_millennium_dos_hour_callback(*game);
    test_millennium_dos_resource_status(*game);
    test_millennium_dos_resource_warning(*game, *static_data);
    test_millennium_dos_energy_map_poll(*game);
    test_millennium_dos_energy_sound_return(*game, *driver, *sound, eon::MillenniumDosVideoDriverKind::ega640);
    test_millennium_dos_energy_sound_return(*game, *mcga, *sound, eon::MillenniumDosVideoDriverKind::mcga);
    const auto gx = archive.extract_asset_by_sha256(
        "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f");
    if (!gx) throw std::runtime_error("Missing admitted energy GX media");
    test_millennium_dos_base_occupied_gx(*game, *gx);
    test_millennium_dos_base_occupied_aligned(*game, *gx, *driver);
    test_millennium_dos_base_probe_sprite_entry(*game, *gx, *driver);
    test_millennium_dos_research_status_sprite_chain_impl(*game, *gx, *driver, *title);
    test_millennium_dos_planet_after_decimal(*game, *static_data, *gx);
    test_millennium_dos_resource_panel_plan(*game, *static_data, *gx);
    test_millennium_dos_planet_info_plan(*game, *static_data, *gx);
    test_millennium_dos_energy_gx(*game, *gx);
    test_millennium_dos_f5_bulletin_panel(*game, *static_data);
    test_millennium_dos_f4_list_drawing(*game);
    test_millennium_dos_f4_ega_screen_save(*game);
    test_millennium_dos_f4_ega_rectangle(*game, *text_driver, *driver);
    return 0;
}
