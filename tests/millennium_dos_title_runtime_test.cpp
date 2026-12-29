#include "engine/release_runtime.hpp"
#include "engine/millennium_dos_sdl_framebuffer.hpp"
#include "engine/millennium_dos_post_voice_file_loader_eon.hpp"
#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "engine/millennium_dos_post_gx_mcga_setup_eon.hpp"
#include "engine/millennium_dos_virtual_vga_eon_compatibility.hpp"
#include "engine/native_session_controller.hpp"
#include "engine/millennium_dos_video_function_zero_eon_compatibility.hpp"
#include "engine/millennium_dos_title_int15_eon_no_cassette_service.hpp"
#include "engine/millennium_dos_sibm_startup_eon_compatibility_service.hpp"
#include "data/millennium_dos_sound_driver.hpp"
#include "data/sha256.hpp"
#include "platform/game_data.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include "millennium_dos_mcga_map_live_test.hpp"

void test_millennium_dos_post_gx_mode_check(std::span<const std::uint8_t> game);
void test_millennium_dos_post_gx_video_setup(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver_bytes, eon::MillenniumDosVideoDriverKind kind);
void test_millennium_dos_post_gx_palette(std::span<const std::uint8_t> game);
void test_millennium_dos_post_gx_palette_return(std::span<const std::uint8_t> game);
void test_millennium_dos_post_gx_buffer_setup(std::span<const std::uint8_t> game);
void test_millennium_dos_post_gx_buffer_return(std::span<const std::uint8_t> game);
void test_millennium_dos_post_gx_index_setup(std::span<const std::uint8_t> game);
void test_millennium_dos_post_gx_record_load(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> gx);
void test_millennium_dos_post_gx_page_commands(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver);

static void check_ega_map_start(eon::ReleaseRuntimeCoordinator& ega_runtime) {
    struct SlotTestDirectory {
        std::filesystem::path path;
        ~SlotTestDirectory() {
            if (!path.empty()) {
                std::error_code ignored;
                std::filesystem::remove_all(path, ignored);
            }
        }
    } slot_directory;
    if (std::getenv("EON_TEST_EGA_FILE_SLOT_ROUNDTRIP")) {
        const auto* scratch = std::getenv("EON_TEST_TMPDIR");
        if (!scratch || !*scratch) throw std::runtime_error("Slot round trip requires EON_TEST_TMPDIR");
        for (unsigned attempt = 0; attempt < 100; ++attempt) {
            const auto candidate = std::filesystem::path(scratch)
                / ("millennium-live-slots-" + std::to_string(attempt));
            std::error_code ec;
            if (std::filesystem::create_directory(candidate, ec)) {
                slot_directory.path = candidate;
                break;
            }
        }
        if (slot_directory.path.empty()) throw std::runtime_error("Cannot create slot round-trip directory");
        ega_runtime.configure_millennium_dos_save_directory(slot_directory.path);
    }
    // Drive the real admitted game through its panel and into the map loop.
    // A held button must be released before the panel can return.
    ega_runtime.set_millennium_dos_mouse_state(eon::MillenniumDosMouseState{320, 100, 0});
    bool reached_map = false;
    unsigned panel_polls = 0;
    using MapProgress = std::tuple<unsigned, unsigned, unsigned, unsigned, unsigned,
        unsigned, unsigned, unsigned, unsigned, unsigned, std::optional<std::size_t>>;
    std::optional<MapProgress> previous_progress;
    unsigned stationary_steps = 0;
    for (unsigned step = 0; step < 4096; ++step) {
        const auto before = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(before);
        if (before->post_gx_sequence) {
            const auto& sequence = *before->post_gx_sequence;
            const MapProgress progress{sequence.next_instruction, sequence.next_target,
                sequence.helper_segment, sequence.helper_offset, sequence.remaining,
                sequence.status_panel_init_phase, sequence.map_hover_phase,
                sequence.special_text_phase, sequence.special_text_remaining, sequence.stream_call_depth,
                ega_runtime.native_runtime_memory_revision()};
            stationary_steps = previous_progress == progress ? stationary_steps + 1U : 0U;
            previous_progress = progress;
            if (stationary_steps > 16) {
                throw std::runtime_error("EGA map startup stopped at "
                    + std::to_string(sequence.next_instruction) + " target "
                    + std::to_string(sequence.next_target) + " helper "
                    + std::to_string(sequence.helper_segment) + ":"
                    + std::to_string(sequence.helper_offset) + " remaining "
                    + std::to_string(sequence.remaining) + " panel "
                    + std::to_string(sequence.status_panel_init_phase) + " restore "
                    + std::to_string(sequence.status_sprite_restore_phase) + " ax "
                    + std::to_string(sequence.ax));
            }
            if (sequence.next_instruction == 0x760f && sequence.next_target == 0x7610) {
                const auto revision = ega_runtime.native_runtime_memory_revision();
                const auto save = ega_runtime.inspect_millennium_dos_save_bytes();
                if (!save || save->size() != 0x2542 || (*save)[0] != 0x56 || (*save)[1] != 0)
                    throw std::runtime_error("Idle map lacks a read-only save inspection");
                for (unsigned i = 0; i < save->size(); ++i)
                    if ((*save)[i].has_value() == (i >= 0x21ef && i < 0x21fb))
                        throw std::runtime_error("Unexpected save ownership at " + std::to_string(i));
                assert(!ega_runtime.project_millennium_dos_save_bytes());
                assert(ega_runtime.native_runtime_memory_revision() == revision);
                reached_map = true;
                break;
            }
            if (sequence.next_instruction == 0x7782 || sequence.next_instruction == 0x6fa2) {
                ++panel_polls;
                // Set-1 Space is the game's keyboard fire input. The
                // installed IRQ writes its owned key-state byte.
                if (panel_polls <= 2) {
                    const auto key = ega_runtime.observe_millennium_dos_game_sdl_scan_code(
                        0x39, panel_polls == 1);
                    assert(key.accepted);
                }
                ega_runtime.set_millennium_dos_mouse_state(eon::MillenniumDosMouseState{
                    320, 100, static_cast<std::uint16_t>(panel_polls == 1 ? 1 : 0)});
            }
        }
        const auto drive = ega_runtime.drive_active_native_session(1);
        if (!drive.accepted() || !drive.boundary_reached || !drive.error.empty())
            throw std::runtime_error("EGA map startup at "
                + std::to_string(before->post_gx_sequence
                    ? before->post_gx_sequence->next_instruction : before->boundary.address)
                + " " + drive.error);
    }
    if (!reached_map) {
        const auto stopped = ega_runtime.millennium_dos_native_process_checkpoint();
        throw std::runtime_error("EGA map startup exceeded step bound at "
            + std::to_string(stopped && stopped->post_gx_sequence
                ? stopped->post_gx_sequence->next_instruction : 0));
    }
    ega_runtime.set_millennium_dos_mouse_state(eon::MillenniumDosMouseState{320, 100, 0});
    const auto map_step = ega_runtime.drive_active_native_session(1);
    assert(map_step.accepted() && map_step.boundary_reached);
    const auto map = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(map && map->post_gx_sequence && map->post_gx_sequence->eon_owned
        && !map->post_gx_sequence->original_execution_observed
        && map->post_gx_sequence->next_instruction != 0x760f);
    const auto memory = ega_runtime.native_runtime_memory_checkpoint();
    assert(memory);
    const auto cs = map->post_gx_sequence->game_segment;
    std::array<std::optional<std::uint8_t>, 0x10000> bytes{};
    for (const auto& cell : memory->initialized_bytes)
        if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
            && cell.location.segment == cs && cell.location.offset < bytes.size())
            bytes[cell.location.offset] = cell.value;
    const auto word = [&](unsigned offset) -> std::optional<unsigned> {
        if (offset + 1U >= bytes.size() || !bytes[offset] || !bytes[offset + 1U]) return std::nullopt;
        return *bytes[offset] | (static_cast<unsigned>(*bytes[offset + 1U]) << 8U);
    };
    assert(bytes[0x07f9] == 0 && bytes[0xda3a] && bytes[0x75a8] && bytes[0x75ae]);
    std::optional<eon::MillenniumDosMouseState> point;
    std::vector<unsigned> rectangles;
    const auto append_rectangles = [&](unsigned base, unsigned count) {
        for (unsigned i = 0; i < count; ++i) rectangles.push_back(base + i * 8U);
    };
    // Preserve the game's hit-test order, including overlapping rectangles.
    if (!*bytes[0xda3a]) append_rectangles(0x2fbf, 10);
    if (const auto base = word(0x75a6)) append_rectangles(*base, *bytes[0x75a8]);
    if (const auto base = word(0x75ac)) append_rectangles(*base, *bytes[0x75ae]);
    const auto contains = [&](unsigned offset, unsigned x, unsigned y) {
        return offset + 7U < bytes.size() && bytes[offset] && bytes[offset + 1U]
            && bytes[offset + 2U] && bytes[offset + 3U] && x >= *bytes[offset]
            && x < *bytes[offset + 1U] && y >= *bytes[offset + 2U] && y < *bytes[offset + 3U];
    };
    if (std::getenv("EON_TEST_EGA_RESOURCE_TOGGLE") || std::getenv("EON_TEST_EGA_MAP_ENERGY") || std::getenv("EON_TEST_EGA_MAP_PLANET")
        || std::getenv("EON_TEST_EGA_MAP_RESOURCE") || std::getenv("EON_TEST_EGA_RESEARCH_DEBIT")) {
        const auto drive = [&]() {
            if (ega_runtime.millennium_dos_sibm_sample_playback_active()) {
                const auto samples = ega_runtime.render_millennium_dos_sibm_sample_audio(10000);
                assert(samples && !samples->empty());
            }
            const auto prior = ega_runtime.millennium_dos_native_process_checkpoint();
            const auto result = ega_runtime.drive_active_native_session(1);
            if (!result.accepted() || !result.error.empty()) {
                const auto state = ega_runtime.native_runtime_memory_checkpoint();
                std::string details;
                if (state) for (const auto& cell : state->initialized_bytes) {
                    const auto& location = cell.location;
                    if (location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                        && location.segment == cs && (location.offset == 0x121 || location.offset == 0x122
                            || location.offset == 0x7d8 || location.offset == 0xd0c7 || location.offset == 0xd0c8
                            || (location.offset >= 0x12cc && location.offset <= 0x12d5)
                            || location.offset == 0xda20 || location.offset == 0xda21))
                        details += " " + std::to_string(location.offset) + "=" + std::to_string(cell.value);
                }
                throw std::runtime_error("Map panel at " + std::to_string(prior && prior->post_gx_sequence
                    ? prior->post_gx_sequence->next_instruction : 0) + " phase="
                    + std::to_string(prior && prior->post_gx_sequence ? prior->post_gx_sequence->energy_phase : 0)
                    + " target=" + std::to_string(prior && prior->post_gx_sequence
                        ? prior->post_gx_sequence->next_target : 0)
                    + " cx=" + std::to_string(prior && prior->post_gx_sequence ? prior->post_gx_sequence->cx : 0)
                    + " helper=" + std::to_string(prior && prior->post_gx_sequence
                        ? prior->post_gx_sequence->helper_segment : 0) + ":"
                    + std::to_string(prior && prior->post_gx_sequence
                        ? prior->post_gx_sequence->helper_offset : 0)
                    + " navigation=" + std::to_string(prior && prior->post_gx_sequence
                        ? prior->post_gx_sequence->map_navigation : false) + " " + result.error + details);
            }
            const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
            if (!current || !current->post_gx_sequence) throw std::runtime_error("Missing energy sequence");
            return *current->post_gx_sequence;
        };
        const auto refresh = [&]() {
            const auto state = ega_runtime.native_runtime_memory_checkpoint();
            assert(state);
            bytes.fill(std::nullopt);
            for (const auto& cell : state->initialized_bytes)
                if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == cs && cell.location.offset < bytes.size())
                    bytes[cell.location.offset] = cell.value;
        };
        eon::MillenniumDosMouseState base{16, 18, 0};
        ega_runtime.set_millennium_dos_mouse_state(base);
        bool base_hovered = false, base_released = false, base_returned = false;
        for (unsigned step = 0; step < 4096 && !base_hovered; ++step) {
            if (drive().next_instruction != 0x760f) continue;
            refresh();
            base_hovered = bytes[0x75a9] == 0x30 && word(0x75aa) == 0x6f9a
                && word(0x07da) == base.x / 2U && word(0x07dc) == base.y;
        }
        if (!base_hovered) throw std::runtime_error("Energy test cannot hover Moon Base");
        base.buttons = 1;
        ega_runtime.set_millennium_dos_mouse_state(base);
        for (unsigned step = 0; step < 4096 && !base_returned; ++step) {
            const auto sequence = drive();
            if (sequence.next_instruction == 0x7782 && !base_released) {
                base.buttons = 0;
                ega_runtime.set_millennium_dos_mouse_state(base);
                base_released = true;
            }
            base_returned = base_released && sequence.next_instruction == 0xd3d8;
        }
        if (!base_returned) throw std::runtime_error("Energy test cannot enter Moon Base");
        if (std::getenv("EON_TEST_EGA_RESOURCE_TOGGLE")) {
            refresh(); rectangles.clear();
            if (bytes[0xda3a] == 0) append_rectangles(0x2fbf, 10);
            if (const auto base_table = word(0x75a6)) append_rectangles(*base_table, bytes[0x75a8].value_or(0));
            if (const auto base_table = word(0x75ac)) append_rectangles(*base_table, bytes[0x75ae].value_or(0));
            std::optional<eon::MillenniumDosMouseState> point;
            for (const auto offset : rectangles) {
                if (word(offset + 6U) != 0x834e) continue;
                for (unsigned y = 8; y < 188 && !point; ++y)
                    for (unsigned x = 0; x < 80 && !point; ++x) {
                        if (!contains(offset, x, y)) continue;
                        const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                            [&](unsigned candidate) { return contains(candidate, x, y); });
                        if (hit != rectangles.end() && *hit == offset)
                            point = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                                static_cast<std::uint16_t>(y), 0};
                    }
            }
            if (!point) throw std::runtime_error("Energy setup is unreachable");
            ega_runtime.set_millennium_dos_mouse_state(*point);
            bool hover = false;
            for (unsigned n = 0; n < 4096 && !hover; ++n) {
                if (drive().next_instruction == 0x760f) { refresh(); hover = word(0x75aa) == 0x834e; }
            }
            if (!hover) throw std::runtime_error("Energy setup did not hover");
            point->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*point);
            bool selected = false, returned = false;
            for (unsigned n = 0; n < 16384 && !returned; ++n) {
                const auto s = drive();
                if (s.next_instruction == 0x76e8 && s.next_target == 0x834e) {
                    selected = true; point->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*point);
                }
                returned = selected && s.next_instruction == 0xd3d8 && s.next_target == 0x7bcb;
            }
            if (!returned) throw std::runtime_error("Energy setup did not return");
            base.buttons = 0; ega_runtime.set_millennium_dos_mouse_state(base);
            bool base_hover = false;
            for (unsigned n = 0; n < 4096 && !base_hover; ++n)
                if (drive().next_instruction == 0x760f) { refresh(); base_hover = word(0x75aa) == 0x6f9a; }
            if (!base_hover) throw std::runtime_error("Energy setup cannot revisit base");
            base.buttons = 1; ega_runtime.set_millennium_dos_mouse_state(base);
            bool base_release = false, base_return = false;
            std::uint16_t base_ip = 0, base_target = 0;
            for (unsigned n = 0; n < 4096 && !base_return; ++n) {
                const auto s = drive();
                base_ip = s.next_instruction; base_target = s.next_target;
                if ((s.next_instruction == 0x76e8 && s.next_target == 0x6f9a)
                    || (s.next_instruction == 0x6f9f && s.next_target == 0x771d)) {
                    base_release = true; base.buttons = 0; ega_runtime.set_millennium_dos_mouse_state(base);
                }
                base_return = base_release && s.next_instruction == 0xd3d8;
            }
            if (!base_return) throw std::runtime_error("Energy setup cannot restore base: "
                + std::to_string(base_ip) + "/" + std::to_string(base_target));
        }
        refresh();
        rectangles.clear();
        if (bytes[0xda3a] == 0) append_rectangles(0x2fbf, 10);
        if (const auto base_table = word(0x75a6)) append_rectangles(*base_table, bytes[0x75a8].value_or(0));
        if (const auto base_table = word(0x75ac)) append_rectangles(*base_table, bytes[0x75ae].value_or(0));
        if (std::getenv("EON_TEST_EGA_MAP_RESOURCE") || std::getenv("EON_TEST_EGA_RESOURCE_TOGGLE")) {
            std::optional<eon::MillenniumDosMouseState> resource;
            for (const auto offset : rectangles) {
                if (word(offset + 6U) != 0x8180) continue;
                for (unsigned y = 8; y < 188 && !resource; ++y)
                    for (unsigned x = 0; x < 80 && !resource; ++x) {
                        if (!contains(offset, x, y)) continue;
                        const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                            [&](unsigned candidate) { return contains(candidate, x, y); });
                        if (hit != rectangles.end() && *hit == offset)
                            resource = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                                static_cast<std::uint16_t>(y), 0};
                    }
            }
            if (!resource) throw std::runtime_error("Resource rectangle is unreachable");
            ega_runtime.set_millennium_dos_mouse_state(*resource);
            bool hovered = false;
            for (unsigned step = 0; step < 4096 && !hovered; ++step) {
                if (drive().next_instruction != 0x760f) continue;
                refresh();
                hovered = word(0x75aa) == 0x8180 && word(0x07da) == resource->x / 2U
                    && word(0x07dc) == resource->y;
            }
            if (!hovered) throw std::runtime_error("Resource rectangle did not hover");
            resource->buttons = 1;
            ega_runtime.set_millennium_dos_mouse_state(*resource);
            bool selected = false, rendered = false;
            std::uint16_t resource_ip = 0, resource_target = 0;
            for (unsigned step = 0; step < 4096 && !rendered; ++step) {
                const auto sequence = drive();
                resource_ip = sequence.next_instruction; resource_target = sequence.next_target;
                if (!selected && sequence.next_instruction == 0x76e8 && sequence.next_target == 0x8180) {
                    selected = true; resource->buttons = 0;
                    ega_runtime.set_millennium_dos_mouse_state(*resource);
                }
                rendered = selected && sequence.map_resource_panel && sequence.next_instruction == 0x820d;
            }
            if (!rendered) throw std::runtime_error("Resource panel did not finish drawing "
                + std::to_string(resource_ip) + "/" + std::to_string(resource_target)
                + " selected=" + std::to_string(selected));
            const auto view = ega_runtime.millennium_dos_f4_label_presentation();
            if (!view || view->selected_text.size() != 15)
                throw std::runtime_error("Resource labels lack localized presentation");
            for (const auto& cell : view->selected_text) assert(cell.complete && cell.transparent_background);
            bool sound_returned = false, cursor_shown = false, map_returned = false;
            std::uint16_t last_ip = 0, last_target = 0;
            for (unsigned step = 0; step < 256 && !map_returned; ++step) {
                const auto sequence = drive();
                last_ip = sequence.next_instruction;
                last_target = sequence.next_target;
                if (last_ip == 0x8222) {
                    const auto status = ega_runtime.millennium_dos_f4_label_presentation();
                    if (!status || status->selected_text.size() != 16)
                        throw std::runtime_error("Resource status lacks localized presentation");
                    const auto& cell = status->selected_text.back();
                    assert(cell.complete && cell.x == 64 && (cell.y == 40 || cell.y == 64));
                }
                sound_returned |= last_ip == 0x8228 && !last_target;
                cursor_shown |= sound_returned && last_ip == 0x8230 && last_target == 0x0bdf;
                map_returned = cursor_shown && last_ip == 0xd3d8 && last_target == 0x7bcb
                    && !sequence.map_resource_panel;
            }
            if (!map_returned) throw std::runtime_error("Resource sound/cursor did not return to the map ip="
                + std::to_string(last_ip) + " target=" + std::to_string(last_target));
            if (std::getenv("EON_TEST_EGA_RESOURCE_TOGGLE")) {
                for (const unsigned target : {0x833cU}) {
                    refresh(); rectangles.clear();
                    if (bytes[0xda3a] == 0) append_rectangles(0x2fbf, 10);
                    if (const auto base = word(0x75a6)) append_rectangles(*base, bytes[0x75a8].value_or(0));
                    if (const auto base = word(0x75ac)) append_rectangles(*base, bytes[0x75ae].value_or(0));
                    std::optional<eon::MillenniumDosMouseState> point;
                    for (const auto offset : rectangles) {
                        if (word(offset + 6U) != target) continue;
                        for (unsigned y = 8; y < 188 && !point; ++y)
                            for (unsigned x = 0; x < 80 && !point; ++x) {
                                if (!contains(offset, x, y)) continue;
                                const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                                    [&](unsigned candidate) { return contains(candidate, x, y); });
                                if (hit != rectangles.end() && *hit == offset)
                                    point = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                                        static_cast<std::uint16_t>(y), 0};
                            }
                    }
                    if (!point) throw std::runtime_error("Resource toggle is unreachable");
                    ega_runtime.set_millennium_dos_mouse_state(*point);
                    bool hover = false;
                    for (unsigned n = 0; n < 4096 && !hover; ++n) {
                        const auto s = drive();
                        if (s.next_instruction == 0x760f) { refresh(); hover = word(0x75aa) == target; }
                    }
                    if (!hover) throw std::runtime_error("Resource toggle did not hover");
                    point->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*point);
                    bool dispatched = false, waiting = false, redrawn = false, returned = false;
                    std::uint16_t ip = 0, dest = 0;
                    for (unsigned n = 0; n < 16384 && !returned; ++n) {
                        const auto s = drive(); ip = s.next_instruction; dest = s.next_target;
                        dispatched |= ip == 0x76e8 && dest == target;
                        if (dispatched && ip == 0x8260 && dest == 0x0b76) {
                            waiting = true; point->buttons = 0;
                            ega_runtime.set_millennium_dos_mouse_state(*point);
                        }
                        redrawn |= waiting && ip == 0x820d;
                        returned = redrawn && ip == 0xd3d8 && dest == 0x7bcb;
                    }
                    refresh();
                    if (!returned || bytes[0x12f7] != (target == 0x8233 ? 1 : 0))
                        throw std::runtime_error("Resource toggle did not return: ip=" + std::to_string(ip)
                            + " target=" + std::to_string(dest) + " flag="
                            + std::to_string(bytes[0x12f7].value_or(255)));
                }
            }
            return;
        }
        if (std::getenv("EON_TEST_EGA_MAP_PLANET")) {
            std::optional<eon::MillenniumDosMouseState> planet;
            for (const auto offset : rectangles) {
                if (word(offset + 6U) != 0x843c) continue;
                for (unsigned y = 8; y < 188 && !planet; ++y)
                    for (unsigned x = 0; x < 80 && !planet; ++x) {
                        if (!contains(offset, x, y)) continue;
                        const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                            [&](unsigned candidate) { return contains(candidate, x, y); });
                        if (hit != rectangles.end() && *hit == offset)
                            planet = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                                static_cast<std::uint16_t>(y), 0};
                    }
            }
            if (!planet) throw std::runtime_error("Planet rectangle is unreachable");
            ega_runtime.set_millennium_dos_mouse_state(*planet);
            bool hovered = false;
            for (unsigned step = 0; step < 4096 && !hovered; ++step) {
                if (drive().next_instruction != 0x760f) continue;
                refresh();
                hovered = word(0x75aa) == 0x843c && word(0x07da) == planet->x / 2U
                    && word(0x07dc) == planet->y;
            }
            if (!hovered) throw std::runtime_error("Planet rectangle did not hover");
            const auto frame = [&]() {
                const auto state = ega_runtime.native_runtime_memory_checkpoint();
                const auto palette = ega_runtime.millennium_dos_ega_presentation_state();
                assert(state && palette);
                std::string error;
                const auto pixels = eon::millennium_dos_ega_planar_overlay_rgba(*state, palette->palette, error);
                if (!pixels) throw std::runtime_error(error);
                return *pixels;
            };
            const auto before = frame();
            planet->buttons = 1;
            ega_runtime.set_millennium_dos_mouse_state(*planet);
            bool selected = false, gx = false, gx_returned = false, text = false;
            std::uint16_t last_ip = 0, last_target = 0;
            for (unsigned step = 0; step < 4096 && !text; ++step) {
                const auto sequence = drive();
                last_ip = sequence.next_instruction;
                last_target = sequence.next_target;
                if (last_ip == 0x76e8 && last_target == 0x843c) {
                    selected = true;
                    planet->buttons = 0;
                    ega_runtime.set_millennium_dos_mouse_state(*planet);
                }
                gx |= selected && sequence.map_planet_panel && last_ip == 0x843f
                    && last_target == 0x5b1f && sequence.ax == 0x0c;
                gx_returned |= gx && last_ip == 0x8471 && last_target == 0x0bd7;
                text = gx_returned && last_ip == 0x8477 && last_target == 0x068a && sequence.ax == 0xd0;
            }
            if (!text) throw std::runtime_error("Planet handoff did not complete selected="
                + std::to_string(selected) + " gx=" + std::to_string(gx) + " returned="
                + std::to_string(gx_returned) + " ip=" + std::to_string(last_ip)
                + " target=" + std::to_string(last_target));
            assert(frame() != before);
            bool labels_complete = false;
            for (unsigned step = 0; step < 128 && !labels_complete; ++step) {
                const auto sequence = drive();
                labels_complete = sequence.next_instruction == 0x8489 && sequence.next_target == 0x05f1;
            }
            if (!labels_complete) throw std::runtime_error("Planet labels did not complete");
            const auto view = ega_runtime.millennium_dos_f4_label_presentation();
            if (!view || view->selected_text.size() != 5)
                throw std::runtime_error("Planet labels lack localized presentation");
            for (const auto& cell : view->selected_text)
                assert(cell.complete && cell.transparent_background && cell.background_pixels.size() == 176U * 8U);
            bool indexed_text = false;
            for (unsigned step = 0; step < 8 && !indexed_text; ++step) {
                const auto sequence = drive();
                indexed_text = sequence.next_instruction == 0x84ab && sequence.next_target == 0x068a;
            }
            if (!indexed_text) throw std::runtime_error("Planet first number did not return");
            bool values_complete = false;
            for (unsigned step = 0; step < 32 && !values_complete; ++step) {
                const auto sequence = drive();
                values_complete = sequence.next_instruction == 0x84c4 && !sequence.next_target;
            }
            if (!values_complete) throw std::runtime_error("Planet indexed values did not return");
            const auto values = ega_runtime.millennium_dos_f4_label_presentation();
            if (!values || values->selected_text.size() != 8)
                throw std::runtime_error("Planet indexed values lack localized presentation");
            bool decimals_complete = false;
            for (unsigned step = 0; step < 32 && !decimals_complete; ++step) {
                const auto sequence = drive();
                decimals_complete = sequence.next_instruction == 0x84e9 && !sequence.next_target;
            }
            if (!decimals_complete) throw std::runtime_error("Planet decimal values did not return");
            bool life_gx = false, life_returned = false;
            for (unsigned step = 0; step < 32 && !life_returned; ++step) {
                const auto sequence = drive();
                life_gx |= sequence.next_instruction == 0x5ab8
                    && sequence.next_target == 0x5b1f && sequence.ax == 0x44;
                life_returned = life_gx && sequence.next_instruction == 0x8506 && !sequence.next_target;
            }
            if (!life_returned) throw std::runtime_error("Planet life graphic did not return");
            bool sound_returned = false, cursor_shown = false, map_returned = false;
            for (unsigned step = 0; step < 128 && !map_returned; ++step) {
                const auto sequence = drive();
                sound_returned |= sequence.next_instruction == 0x850c && !sequence.next_target;
                cursor_shown |= sound_returned && sequence.next_instruction == 0x8514
                    && sequence.next_target == 0x0bdf;
                map_returned = cursor_shown && sequence.next_instruction == 0xd3d8
                    && sequence.next_target == 0x7bcb && !sequence.map_planet_panel;
            }
            if (!map_returned) throw std::runtime_error("Planet sound/cursor did not return to the map");
            return;
        }
        std::optional<eon::MillenniumDosMouseState> energy;
        for (const auto offset : rectangles) {
            if (word(offset + 6U) != 0x834e) continue;
            for (unsigned y = 8; y < 188 && !energy; ++y)
                for (unsigned x = 0; x < 80 && !energy; ++x) {
                    if (!contains(offset, x, y)) continue;
                    const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                        [&](unsigned candidate) { return contains(candidate, x, y); });
                    if (hit != rectangles.end() && *hit == offset)
                        energy = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                            static_cast<std::uint16_t>(y), 0};
                }
        }
        if (!energy) throw std::runtime_error("Energy rectangle is unreachable");
        ega_runtime.set_millennium_dos_mouse_state(*energy);
        bool hovered = false;
        for (unsigned step = 0; step < 4096 && !hovered; ++step) {
            if (drive().next_instruction != 0x760f) continue;
            refresh();
            hovered = word(0x75aa) == 0x834e && word(0x07da) == energy->x / 2U
                && word(0x07dc) == energy->y;
        }
        if (!hovered) throw std::runtime_error("Energy rectangle did not hover");
        const auto frame = [&]() {
            const auto state = ega_runtime.native_runtime_memory_checkpoint();
            const auto palette = ega_runtime.millennium_dos_ega_presentation_state();
            assert(state && palette);
            std::string error;
            const auto pixels = eon::millennium_dos_ega_planar_overlay_rgba(*state, palette->palette, error);
            if (!pixels) throw std::runtime_error(error);
            return *pixels;
        };
        const auto before = frame();
        energy->buttons = 1;
        ega_runtime.set_millennium_dos_mouse_state(*energy);
        bool selected = false, released = false, panel = false;
        std::uint16_t last_instruction = 0, last_target = 0;
        unsigned last_phase = 0;
        for (unsigned step = 0; step < 4096 && !panel; ++step) {
            const auto sequence = drive();
            last_instruction = sequence.next_instruction;
            last_target = sequence.next_target;
            last_phase = sequence.energy_phase;
            selected |= sequence.next_instruction == 0x76e8 && sequence.next_target == 0x834e;
            if (selected && sequence.next_instruction == 0x76e8 && !released) {
                energy->buttons = 0;
                ega_runtime.set_millennium_dos_mouse_state(*energy);
                released = true;
            }
            panel = sequence.map_energy_panel && sequence.energy_phase == 6
                && sequence.next_instruction == 0x837f && sequence.next_target == 0x5af1;
        }
        if (!selected || !released || !panel)
            throw std::runtime_error("Energy GX entry did not complete selected=" + std::to_string(selected)
                + " released=" + std::to_string(released) + " ip=" + std::to_string(last_instruction)
                + " target=" + std::to_string(last_target) + " phase=" + std::to_string(last_phase));
        refresh();
        assert(bytes[0x75a8] == 0x0b && word(0x75a6) == 0x3077);
        assert(word(0x12de) == 10 && word(0x12e0).has_value() && frame() != before);
        const auto view = ega_runtime.millennium_dos_f4_label_presentation();
        if (!view || view->selected_text.size() != 14)
            throw std::runtime_error("Energy panel lacks its localized labels");
        for (const auto& cell : view->selected_text)
            assert(cell.complete && cell.transparent_background
                && cell.background_pixels.size() == static_cast<std::size_t>(cell.width) * cell.height);
        if (std::getenv("EON_TEST_EGA_ENERGY_NUMBERS")) {
            bool completed = false;
            for (unsigned step = 0; step < 512; ++step) {
                const auto sequence = drive();
                if (sequence.energy_phase == 9 && sequence.energy_number_stage == 8
                    && sequence.next_instruction == 0x842b) {
                    completed = true;
                    break;
                }
            }
            if (!completed) throw std::runtime_error("Energy numbers exceeded step bound");
            refresh();
            assert(bytes[0x06db] == 0);
            const auto numbers = ega_runtime.millennium_dos_f4_label_presentation();
            if (!numbers || numbers->selected_text.size() != 17)
                throw std::runtime_error("Energy numeric labels missing");
            for (unsigned n = 14; n < 17; ++n) {
                const auto& cell = numbers->selected_text[n];
                assert(cell.complete && cell.transparent_background
                    && cell.background_pixels.size() == static_cast<std::size_t>(cell.width) * cell.height);
                assert(cell.text.id == (n == 14 ? "millennium.dos.energy.batteries"
                                               : "millennium.dos.energy.kilowatts"));
            }
            if (std::getenv("EON_TEST_EGA_ENERGY_RETURN")) {
                bool returned = false;
                std::uint16_t last_ip = 0, last_target = 0;
                for (unsigned step = 0; step < 128; ++step) {
                    const auto sequence = drive();
                    last_ip = sequence.next_instruction;
                    last_target = sequence.next_target;
                    if (sequence.next_instruction == 0x8439 && sequence.next_target == 0x0bdf) {
                        returned = true;
                        break;
                    }
                }
                if (!returned) throw std::runtime_error("Energy return exceeded step bound ip="
                    + std::to_string(last_ip) + " target=" + std::to_string(last_target));
                refresh();
                assert(bytes[0x75a9] == 0);
                bool resumed = false;
                for (unsigned step = 0; step < 16; ++step) {
                    const auto sequence = drive();
                    if (sequence.next_instruction == 0xd3d8 && sequence.next_target == 0x7bcb
                        && !sequence.map_navigation) {
                        resumed = true;
                        break;
                    }
                }
                if (!resumed) throw std::runtime_error("Energy map did not resume");
                bool input_ready = false;
                for (unsigned step = 0; step < 32; ++step) {
                    if (drive().next_instruction == 0x760f) { input_ready = true; break; }
                }
                if (!input_ready) throw std::runtime_error("Energy map did not return to input");
                energy->buttons = 1;
                ega_runtime.set_millennium_dos_mouse_state(*energy);
                bool selected_again = false, reopened = false;
                std::uint16_t reopen_ip = 0, reopen_target = 0;
                unsigned reopen_phase = 0;
                for (unsigned step = 0; step < 4096 && !reopened; ++step) {
                    const auto sequence = drive();
                    reopen_ip = sequence.next_instruction;
                    reopen_target = sequence.next_target;
                    reopen_phase = sequence.energy_phase;
                    if (sequence.next_instruction == 0x76e5) {
                        refresh();
                        reopen_phase = (bytes[0xd0c7].value_or(0xff) << 16U)
                            | (bytes[0xd0c8].value_or(0xff) << 8U) | bytes[0x122].value_or(0xff);
                    }
                    if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x834e) {
                        selected_again = true;
                        energy->buttons = 0;
                        ega_runtime.set_millennium_dos_mouse_state(*energy);
                    }
                    reopened = sequence.map_energy_panel && sequence.energy_phase == 6
                        && sequence.next_instruction == 0x837f;
                }
                if (!selected_again || !reopened)
                    throw std::runtime_error("Energy panel did not reopen from the resumed map selected="
                        + std::to_string(selected_again) + " ip=" + std::to_string(reopen_ip)
                        + " target=" + std::to_string(reopen_target) + " selector=" + std::to_string(reopen_phase));
            }
        }
        return;
    }
    std::uint64_t total_delivery = 0;
    const auto run_research = [&](bool force) {
        const bool object_test = force || std::getenv("EON_TEST_EGA_MAP_RESEARCH_OBJECT") != nullptr;
        const bool research_list = object_test || std::getenv("EON_TEST_EGA_MAP_RESEARCH_LIST") != nullptr
            || std::getenv("EON_TEST_EGA_RESEARCH_DEBIT") != nullptr;
        const bool research_panel = std::getenv("EON_TEST_EGA_MAP_RESEARCH_PANEL") != nullptr;
        // $7e42 installs the $30ff project-list rectangles. The $9dcb
        // action is absent from the initial $300f Moon Base table.
        const unsigned action = std::getenv("EON_TEST_EGA_BASE_VIEW_ENTRY") ? 0x8528U
            : research_panel ? 0x7fb0U : 0x7e42U;
        // The global Moon Base action installs the static $300f table. The
        // startup local-system map instead owns the generated $5b95 table.
        bool loaded_gx55_selected = false, loaded_gx55_completed = false;
        const auto drive = [&]() {
            const auto prior = ega_runtime.millennium_dos_native_process_checkpoint();
            if (object_test && prior && prior->post_gx_sequence
                && prior->post_gx_sequence->next_instruction == 0x9fe0) {
                // Move into the new list before its first mouse poll. The
                // previous panel can leave X left of the $a0fe division domain.
                ega_runtime.set_millennium_dos_mouse_state(eon::MillenniumDosMouseState{64, 64, 0});
            }
            if (ega_runtime.millennium_dos_sibm_sample_playback_active()) {
                const auto samples = ega_runtime.render_millennium_dos_sibm_sample_audio(10000);
                assert(samples && !samples->empty());
            }
            const auto result = ega_runtime.drive_active_native_session(1);
            if ((!result.accepted() || !result.error.empty()) && prior && prior->post_gx_sequence
                && prior->post_gx_sequence->next_instruction == 0x7fd0) {
                const auto memory = ega_runtime.native_runtime_memory_checkpoint();
                const auto& seq = *prior->post_gx_sequence;
                std::string details;
                if (memory) for (const auto& cell : memory->initialized_bytes) {
                    if (cell.location.address_space != eon::NativeRuntimeAddressSpace::dos_segmented
                        || cell.location.segment != seq.game_segment) continue;
                    const auto at = cell.location.offset;
                    if (at == 0xda20 || at == 0xda21 || at == 0xda13 || at == 0x07d8
                        || at == 0x12e5 || at == 0x12f7 || at == 0x1306)
                        details += " [" + std::to_string(at) + "=" + std::to_string(cell.value) + "]";
                }
                throw std::runtime_error(result.error + details);
            }
            if (!result.accepted() || !result.error.empty())
                throw std::runtime_error("Moon Base at " + std::to_string(prior && prior->post_gx_sequence
                    ? prior->post_gx_sequence->next_instruction : 0) + " " + result.error);
            const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
            if (!current || !current->post_gx_sequence) throw std::runtime_error("Missing Moon Base sequence");
            const auto& sequence = *current->post_gx_sequence;
            if (std::getenv("EON_TEST_EGA_LOADED_RESEARCH")) {
                loaded_gx55_selected |= sequence.next_instruction == 0x5ac1 && sequence.ax == 0x55;
                loaded_gx55_completed |= loaded_gx55_selected && sequence.next_instruction == 0x7f64
                    && sequence.map_analysis_panel && sequence.analysis_research;
            }
            if (sequence.research_timer_phase == 4 || sequence.research_timer_phase == 5) {
                const auto memory = ega_runtime.native_runtime_memory_checkpoint();
                if (!memory || !sequence.research_timer_project)
                    throw std::runtime_error("Kind-one production lacks owned dispatch state");
                const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
                    for (const auto& cell : memory->initialized_bytes)
                        if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                            && cell.location.segment == cs && cell.location.offset == at) return cell.value;
                    return std::nullopt;
                };
                const unsigned record = 0x281bU + sequence.research_timer_project;
                const bool valid_phase = sequence.research_timer_phase == 4
                    ? sequence.si == (byte(record) == 0 ? 0x8be6 : 0x8c02) && (sequence.research_timer_slot
                        ? (sequence.next_instruction == 0x89a4 && sequence.next_target == 0x8b09
                            && byte(sequence.research_timer_slot) == 0 && byte(sequence.research_timer_slot + 1U) == 0)
                        : (sequence.next_instruction == 0x89a0 && !sequence.next_target))
                    : sequence.next_instruction == 0x890b && sequence.next_target == 0xbcf4
                        && sequence.si == record && byte(0xdb19)
                        && (((byte(record) == 1 || byte(record) == 0) && sequence.research_timer_slot
                                && byte(sequence.research_timer_slot + 2U) == 2
                                && byte(sequence.research_timer_slot + 3U) == 0 && (*byte(0xdb19) & 2U))
                            || (byte(record) == 2 && !sequence.research_timer_slot
                                && byte(0x12ee) && *byte(0x12ee) > 0 && *byte(0x12ee) <= 100
                                && byte(0x12ef) == 0 && (*byte(0xdb19) & 4U)));
                if ((byte(record) != 0 && byte(record) != 1 && byte(record) != 2) || byte(record + 6U) != 100
                    || byte(0x1306) != 100 || !valid_phase)
                    throw std::runtime_error("Research production did not preserve its completion boundary");
            }
            return *current->post_gx_sequence;
        };
        const auto refresh = [&]() {
            const auto state = ega_runtime.native_runtime_memory_checkpoint();
            assert(state);
            bytes.fill(std::nullopt);
            for (const auto& cell : state->initialized_bytes)
                if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == cs && cell.location.offset < bytes.size())
                    bytes[cell.location.offset] = cell.value;
        };
        eon::MillenniumDosMouseState base_point{16, 18, 0};
        ega_runtime.set_millennium_dos_mouse_state(base_point);
        bool base_hovered = false;
        for (unsigned step = 0; step < 4096 && !base_hovered; ++step) {
            const auto sequence = drive();
            if (sequence.next_instruction != 0x760f) continue;
            refresh();
            base_hovered = bytes[0x75a9] == 0x30 && word(0x75aa) == 0x6f9a
                && word(0x07da) == base_point.x / 2U && word(0x07dc) == base_point.y;
        }
        if (!base_hovered) throw std::runtime_error("Global Moon Base rectangle did not hover");
        base_point.buttons = 1;
        ega_runtime.set_millennium_dos_mouse_state(base_point);
        bool base_selected = false, base_released = false, base_returned = false;
        for (unsigned step = 0; step < 4096 && !base_returned; ++step) {
            const auto sequence = drive();
            base_selected |= sequence.next_instruction == 0x76e8 && sequence.next_target == 0x6f9a;
            if (base_selected && sequence.next_instruction == 0x7782) {
                base_point.buttons = 0;
                ega_runtime.set_millennium_dos_mouse_state(base_point);
                base_released = true;
            }
            base_returned = base_released && sequence.next_instruction == 0xd3d8;
        }
        if (!base_selected || !base_released || !base_returned)
            throw std::runtime_error("Global Moon Base action did not return");
        refresh();
        rectangles.clear();
        if (bytes[0xda3a] == 0) append_rectangles(0x2fbf, 10);
        if (const auto base = word(0x75a6)) append_rectangles(*base, *bytes[0x75a8]);
        if (const auto base = word(0x75ac)) append_rectangles(*base, *bytes[0x75ae]);
        if (word(0x75a6) != 0x300f || bytes[0x75a8] != 7)
            throw std::runtime_error("Moon Base did not install $300f: table="
                + std::to_string(word(0x75a6).value_or(0)) + " count="
                + std::to_string(bytes[0x75a8].value_or(0)));
        std::optional<eon::MillenniumDosMouseState> point;
        std::string candidates;
        for (const auto offset : rectangles) {
            if (word(offset + 6U) != action) continue;
            candidates += " " + std::to_string(offset);
            for (unsigned y = 8; y < 188 && !point; ++y)
                for (unsigned x = 0; x < 80 && !point; ++x) {
                    if (!contains(offset, x, y)) continue;
                    const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                        [&](unsigned candidate) { return contains(candidate, x, y); });
                    if (hit != rectangles.end() && *hit == offset)
                        point = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                            static_cast<std::uint16_t>(y), 0};
                }
        }
        if (!point) throw std::runtime_error("No reachable base rectangle for " + std::to_string(action) + ", candidates" + candidates
            + " table=" + std::to_string(word(0x75a6).value_or(0))
            + " count=" + std::to_string(bytes[0x75a8].value_or(0)));
        const auto frame = [&]() {
            const auto state = ega_runtime.native_runtime_memory_checkpoint();
            const auto palette = ega_runtime.millennium_dos_ega_presentation_state();
            assert(state && palette);
            std::string error;
            auto pixels = eon::millennium_dos_ega_planar_overlay_rgba(*state, palette->palette, error);
            if (!pixels) throw std::runtime_error(error);
            return *pixels;
        };
        auto mouse = *point;
        ega_runtime.set_millennium_dos_mouse_state(mouse);
        bool hovered = false;
        for (unsigned step = 0; step < 4096; ++step) {
            const auto prior = ega_runtime.millennium_dos_native_process_checkpoint();
            const auto drive = ega_runtime.drive_active_native_session(1);
            if (!drive.accepted() || !drive.error.empty())
                throw std::runtime_error("Analysis hover at " + std::to_string(prior && prior->post_gx_sequence
                    ? prior->post_gx_sequence->next_instruction : 0) + " " + drive.error);
            const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
            if (!current || !current->post_gx_sequence
                || current->post_gx_sequence->next_instruction != 0x760f) continue;
            const auto state = ega_runtime.native_runtime_memory_checkpoint();
            assert(state);
            unsigned target = 0;
            for (const auto& cell : state->initialized_bytes)
                if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == cs) {
                    if (cell.location.offset == 0x75aa) target |= cell.value;
                    if (cell.location.offset == 0x75ab) target |= static_cast<unsigned>(cell.value) << 8U;
                }
            if (target == action) { hovered = true; break; }
        }
        assert(hovered);
        const auto before = frame();
        mouse.buttons = 1;
        ega_runtime.set_millennium_dos_mouse_state(mouse);
        if (std::getenv("EON_TEST_EGA_BASE_VIEW_ENTRY")) {
            bool selected = false, drawing = false, base_returned = false;
            unsigned base_slots = 0;
            for (unsigned step = 0; step < 4096; ++step) {
                const auto sequence = drive();
                if (!selected && sequence.next_instruction == 0x76e8 && sequence.next_target == 0x8528
                    && sequence.cx == 0x8528) {
                    mouse.buttons = 0;
                    ega_runtime.set_millennium_dos_mouse_state(mouse);
                    selected = true;
                }
                drawing |= selected && sequence.next_instruction == 0x852e;
                if (drawing && std::getenv("EON_TEST_EGA_BASE_VIEW_RETURN")) {
                    if (sequence.next_instruction == 0x85a5) ++base_slots;
                    if (sequence.next_instruction == 0x76ef && !sequence.next_target) {
                        assert(base_slots == 8);
                        const auto presentation = ega_runtime.millennium_dos_f4_label_presentation();
                        assert(presentation && presentation->selected_text.size() == 8);
                        for (const auto& text : presentation->selected_text)
                            assert(text.text.id == "millennium.dos.base-slot.vacant");
                        if (!std::getenv("EON_TEST_EGA_BASE_SLOT_CLICK")) return;
                        base_returned = true;
                    }
                }
                if (base_returned && sequence.next_instruction == 0x760f) {
                    refresh(); rectangles.clear();
                    if (bytes[0xda3a] == 0) append_rectangles(0x2fbf, 10);
                    if (const auto table = word(0x75a6)) append_rectangles(*table, bytes[0x75a8].value_or(0));
                    if (const auto table = word(0x75ac)) append_rectangles(*table, bytes[0x75ae].value_or(0));
                    assert(word(0x75a6) == 0x317f && bytes[0x75a8] == 9);
                    std::optional<eon::MillenniumDosMouseState> slot;
                    for (unsigned y = 8; y < 188 && !slot; ++y)
                        for (unsigned x = 0; x < 80 && !slot; ++x) {
                            if (!contains(0x317f, x, y)) continue;
                            const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                                [&](unsigned candidate) { return contains(candidate, x, y); });
                            if (hit != rectangles.end() && *hit == 0x317f)
                                slot = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                                    static_cast<std::uint16_t>(y), 0};
                        }
                    if (!slot) throw std::runtime_error("First base slot is unreachable");
                    ega_runtime.set_millennium_dos_mouse_state(*slot);
                    bool hovered = false;
                    for (unsigned n = 0; n < 4096 && !hovered; ++n) {
                        if (drive().next_instruction != 0x760f) continue;
                        refresh(); hovered = word(0x75aa) == 0x8cf9 && bytes[0x75a9] == 0x98;
                    }
                    if (!hovered) throw std::runtime_error("First base slot did not hover");
                    slot->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*slot);
                    bool clicked = false, released = false, returned = false;
                    std::uint16_t last_ip = 0, last_target = 0;
                    for (unsigned n = 0; n < 4096 && !returned; ++n) {
                        const auto next = drive(); last_ip = next.next_instruction; last_target = next.next_target;
                        if (last_ip == 0x8d18) {
                            clicked = true; slot->buttons = 0;
                            ega_runtime.set_millennium_dos_mouse_state(*slot);
                        }
                        released |= clicked && last_ip == 0x76ec;
                        returned = released && last_ip == 0x760f;
                    }
                    if (!returned) throw std::runtime_error("Empty base slot did not return to input: ip="
                        + std::to_string(last_ip) + " target=" + std::to_string(last_target));
                    return;
                }
                if (drawing && std::getenv("EON_TEST_EGA_BASE_FIRST_SLOT")
                    && sequence.next_instruction == 0x85a5 && !sequence.next_target) {
                    assert(sequence.ax == 0xb9 && sequence.dx == 0xa9 && sequence.remaining == 8);
                    const auto presentation = ega_runtime.millennium_dos_f4_label_presentation();
                    assert(presentation && presentation->selected_text.size() == 1);
                    assert(presentation->selected_text.front().text.id == "millennium.dos.base-slot.vacant");
                    assert(!presentation->selected_text.front().background_pixels.empty());
                    const auto memory = ega_runtime.native_runtime_memory_checkpoint();
                    assert(memory);
                    bool returned_stream = false;
                    for (const auto& cell : memory->initialized_bytes)
                        if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                            && cell.location.segment == cs && cell.location.offset == 0x05ca && cell.value == 0x7b)
                            returned_stream = true;
                    assert(returned_stream);
                    return;
                }
                if (drawing && !std::getenv("EON_TEST_EGA_BASE_FIRST_SLOT")
                    && !std::getenv("EON_TEST_EGA_BASE_VIEW_RETURN")
                    && !std::getenv("EON_TEST_EGA_BASE_SLOT_CLICK")
                    && sequence.next_instruction == 0x8562 && sequence.next_target == 0x068a) {
                    return;
                }
            }
            throw std::runtime_error("Base view map click did not reach $8528");
        }
        if (research_panel) {
            bool selected = false, released = false, gx_returned = false, text_call = false;
            bool sound_call = false, playback_seen = false, sound_returned = false, cursor_returned = false;
            for (unsigned step = 0; step < 4096 && !cursor_returned; ++step) {
                playback_seen |= ega_runtime.millennium_dos_sibm_sample_playback_active();
                const auto sequence = drive();
                selected |= sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7fb0;
                if (selected && sequence.next_instruction == 0x76e8 && !released) {
                    mouse.buttons = 0;
                    ega_runtime.set_millennium_dos_mouse_state(mouse);
                    released = true;
                }
                gx_returned |= selected && sequence.map_research_panel && sequence.next_instruction == 0x7fb6;
                text_call |= gx_returned && sequence.map_research_panel
                    && sequence.next_instruction == 0x7fc7 && sequence.next_target == 0x0666
                    && sequence.ax == 0xd6;
                sound_call |= text_call && sequence.next_instruction == 0x7fcd
                    && sequence.next_target == 0xd0c9 && sequence.ax == 0x106;
                sound_returned |= sound_call && sequence.next_instruction == 0x7fd0
                    && sequence.next_target == 0x0bd7;
                cursor_returned = sound_returned && sequence.next_instruction == 0x7fd9
                    && sequence.next_target == 0x4c89 && sequence.ax == 7;
            }
            if (!selected || !released || !gx_returned || !text_call || !sound_call
                || !playback_seen || !sound_returned || !cursor_returned)
                throw std::runtime_error("Research panel did not complete the owned text, SIBM and cursor path");
            const auto view = ega_runtime.millennium_dos_f4_label_presentation();
            if (!view || view->selected_text.size() != 3
                || view->selected_text[0].text.id != "millennium.dos.research-panel.project"
                || view->selected_text[1].text.id != "millennium.dos.research-panel.progress"
                || view->selected_text[2].text.id != "millennium.dos.research-panel.demand")
                throw std::runtime_error("Research panel labels were not published");
            const auto outline_before = ega_runtime.native_runtime_memory_checkpoint();
            if (!outline_before) throw std::runtime_error("Research outline lacks framebuffer");
            const auto in_outline = [](const auto& cell) {
                if (cell.location.address_space != eon::NativeRuntimeAddressSpace::ega_planar
                    || cell.location.offset >= 16000) return false;
                const auto y = cell.location.offset / 80U, x = cell.location.offset % 80U;
                return y >= 48 && y < 141 && x >= 40 && x < 80;
            };
            std::array<std::optional<std::uint8_t>, 4U * 16000U> outside{};
            for (const auto& cell : outline_before->initialized_bytes) {
                if (cell.location.address_space != eon::NativeRuntimeAddressSpace::ega_planar
                    || !cell.location.segment || *cell.location.segment >= 4
                    || cell.location.offset >= 16000 || in_outline(cell)) continue;
                outside[*cell.location.segment * 16000U + cell.location.offset] = cell.value;
            }
            const auto outlined = drive();
            if (outlined.next_instruction != 0x7fea || outlined.next_target != 0x06a6 || outlined.ax != 0x1615)
                throw std::runtime_error("Research outline did not reach the positioning call");
            const auto outline_after = ega_runtime.native_runtime_memory_checkpoint();
            if (!outline_after) throw std::runtime_error("Research outline lacks resulting framebuffer");
            const auto cleared = std::count_if(outline_after->initialized_bytes.begin(),
                outline_after->initialized_bytes.end(), [&](const auto& cell) { return in_outline(cell) && !cell.value; });
            const auto total = std::count_if(outline_after->initialized_bytes.begin(),
                outline_after->initialized_bytes.end(), in_outline);
            // GX $6e already has black pixels in this area. The fill is
            // idempotent on startup, so a nonzero preimage is not required.
            if (cleared != 4 * 93 * 40)
                throw std::runtime_error("Research outline did not clear the owned EGA rectangle: before_nonzero="
                    + std::to_string(std::count_if(outline_before->initialized_bytes.begin(),
                        outline_before->initialized_bytes.end(), [&](const auto& cell) { return in_outline(cell) && cell.value; }))
                    + " cleared=" + std::to_string(cleared)
                    + " owned=" + std::to_string(total));
            for (const auto& cell : outline_after->initialized_bytes) {
                if (cell.location.address_space != eon::NativeRuntimeAddressSpace::ega_planar
                    || !cell.location.segment || *cell.location.segment >= 4
                    || cell.location.offset >= 16000 || in_outline(cell)) continue;
                const auto old = outside[*cell.location.segment * 16000U + cell.location.offset];
                if (old && *old != cell.value) throw std::runtime_error("Research outline changed pixels outside its rectangle");
            }
            const auto positioned = drive();
            if (positioned.next_instruction != 0x7ff0 || positioned.next_target != 0x05e9 || positioned.ax != 0x7c12)
                throw std::runtime_error("Research positioning did not reach the next text call");
            const auto colored = drive();
            if (colored.next_instruction != 0x801f || colored.next_target != 0x0666)
                throw std::runtime_error("Research text setup did not reach the next indexed stream");
            if (colored.ax == 0xbf) {
                const auto empty = drive();
                if (empty.next_instruction != 0x80b1 || empty.next_target != 0x05e9)
                    throw std::runtime_error("Research empty slot did not reach its text setup");
                const auto positioned_empty = drive();
                if (positioned_empty.next_instruction != 0x80b5 || positioned_empty.next_target != 0x06f6)
                    throw std::runtime_error("Research empty slot did not reach its numeric field");
                auto progress = positioned_empty;
                for (unsigned step = 0; step < 8 && progress.next_instruction != 0x8142; ++step) progress = drive();
                if (progress.next_instruction != 0x8142 || progress.next_target != 0x0b76)
                    throw std::runtime_error("Research status did not reach cursor show");
                mouse.buttons = 1;
                ega_runtime.set_millennium_dos_mouse_state(mouse);
                const auto waiting = drive();
                if (waiting.next_instruction != 0x8142)
                    throw std::runtime_error("Research cursor release did not wait");
                mouse.buttons = 0;
                ega_runtime.set_millennium_dos_mouse_state(mouse);
                const auto shown = drive();
                mouse.buttons = 1;
                ega_runtime.set_millennium_dos_mouse_state(mouse);
                const auto held = drive();
                if (shown.next_instruction != 0x76e9 || held.next_instruction != 0x76e9)
                    throw std::runtime_error("Research cursor wait did not hold");
                mouse.buttons = 0;
                ega_runtime.set_millennium_dos_mouse_state(mouse);
                const auto released = drive();
                if (released.next_instruction != 0x76ec || released.next_target != 0x0bdf)
                    throw std::runtime_error("Research cursor wait did not release");
                const auto restored = drive();
                if (restored.next_instruction != 0x76ef || restored.next_target)
                    throw std::runtime_error("Research cursor did not return to map dispatch");
                const auto map = drive();
                if (map.next_instruction != 0xd3d8 || map.next_target != 0x7bcb || map.map_navigation
                    || map.map_research_panel)
                    throw std::runtime_error("Research panel did not return to the game loop");
                const auto returned_memory = ega_runtime.native_runtime_memory_checkpoint();
                if (!returned_memory) throw std::runtime_error("Research return lacks owned map state");
                const auto owned = [&](unsigned offset) -> std::optional<std::uint8_t> {
                    for (const auto& cell : returned_memory->initialized_bytes)
                        if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                            && cell.location.segment == cs && cell.location.offset == offset) return cell.value;
                    return std::nullopt;
                };
                if (owned(0x75a8) != 2 || owned(0x75a6) != 0x2f || owned(0x75a7) != 0x31
                    || owned(0x75a9) != 0)
                    throw std::runtime_error("Research return did not preserve the secondary hit table");
            }
            return;
        }
        if (research_list) {
            bool analysis_entered = false, analysis_released = false, analysis_returned = false;
            for (unsigned step = 0; step < 4096 && !analysis_returned; ++step) {
                const auto sequence = drive();
                if (loaded_gx55_completed) return;
                analysis_entered |= sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7e42;
                if (analysis_entered && sequence.next_instruction == 0x76e8 && !analysis_released) {
                    mouse.buttons = 0;
                    ega_runtime.set_millennium_dos_mouse_state(mouse);
                    analysis_released = true;
                }
                analysis_returned = analysis_released && sequence.next_instruction == 0xd3d8;
            }
            if (!analysis_returned) throw std::runtime_error("Analysis did not install the project list");
            refresh();
            if (word(0x75a6) != 0x30ff || bytes[0x75a8] != 6)
                throw std::runtime_error("Analysis did not install $30ff project rectangles");
            rectangles.clear();
            if (bytes[0xda3a] == 0) append_rectangles(0x2fbf, 10);
            if (const auto base = word(0x75a6)) append_rectangles(*base, *bytes[0x75a8]);
            if (const auto base = word(0x75ac)) append_rectangles(*base, *bytes[0x75ae]);
            std::optional<eon::MillenniumDosMouseState> list_point;
            for (const auto offset : rectangles) {
                // The admitted five-record list is mode 1 ($3107).
                if (word(offset + 6U) != 0x9dcb || bytes[offset + 5U] != 1) continue;
                for (unsigned y = 8; y < 188 && !list_point; ++y)
                    for (unsigned x = 0; x < 80 && !list_point; ++x) {
                        if (!contains(offset, x, y)) continue;
                        const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                            [&](unsigned candidate) { return contains(candidate, x, y); });
                        if (hit != rectangles.end() && *hit == offset)
                            list_point = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                                static_cast<std::uint16_t>(y), 0};
                    }
            }
            if (!list_point) throw std::runtime_error("No reachable $9dcb project-list rectangle");
            mouse = *list_point;
            ega_runtime.set_millennium_dos_mouse_state(mouse);
            bool list_hovered = false;
            for (unsigned step = 0; step < 4096 && !list_hovered; ++step) {
                const auto sequence = drive();
                if (sequence.next_instruction != 0x760f) continue;
                refresh();
                list_hovered = word(0x75aa) == 0x9dcb && bytes[0xda13] == 1;
            }
            if (!list_hovered) throw std::runtime_error("Research list rectangle did not hover");
            mouse.buttons = 1;
            ega_runtime.set_millennium_dos_mouse_state(mouse);
            bool opened = false, released = false;
            for (unsigned step = 0; step < 4096 && !opened; ++step) {
                const auto sequence = drive();
                if (loaded_gx55_completed) return;
                if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x9dcb) {
                    mouse.buttons = 0;
                    ega_runtime.set_millennium_dos_mouse_state(mouse);
                    released = true;
                }
                opened = sequence.map_research_list && sequence.next_instruction == 0x760f
                    && sequence.next_target == 0x9ece;
            }
            if (!released || !opened) throw std::runtime_error("Research list did not open");
            // $a0d6 uses the game mouse coordinates, half the host X.
            const bool debit_test = object_test || std::getenv("EON_TEST_EGA_RESEARCH_DEBIT") != nullptr;
            const bool kind_one_return = std::getenv("EON_TEST_EGA_KIND_ONE_RETURN") != nullptr;
            const bool kind_three_return = std::getenv("EON_TEST_EGA_KIND_THREE_RETURN") != nullptr;
            const bool kind_zero_return = std::getenv("EON_TEST_EGA_KIND_ZERO_SUSPENDED") != nullptr;
            const bool secondary_test = debit_test || kind_one_return || kind_three_return || kind_zero_return
                || std::getenv("EON_TEST_EGA_RESEARCH_SECONDARY") != nullptr;
            const bool completion_test = secondary_test || std::getenv("EON_TEST_EGA_RESEARCH_COMPLETION") != nullptr;
            const bool progress_test = completion_test || std::getenv("EON_TEST_EGA_RESEARCH_PROGRESS") != nullptr;
            // Select the source-specific project for completion or a
            // subsequent selection in the completed list.
            // Kind zero is already complete in the original new game
            // ($281c+7 = 100). Complete the first available kind-one
            // project before selecting kind zero from the completed list.
            const unsigned selected_record = kind_zero_return ? 0x2838U : kind_three_return ? 0x2854U : kind_one_return ? 0x2838U
                : debit_test ? 0x288cU : progress_test ? 0x2838U : 0x281cU;
            const unsigned selected_project = selected_record - 0x281cU + 1U;
            mouse = {112, static_cast<std::uint16_t>(kind_zero_return ? 64 : kind_three_return ? 72 : debit_test && !kind_one_return
                ? 88 : progress_test ? 64 : 56), 0};
            ega_runtime.set_millennium_dos_mouse_state(mouse);
            bool selected_hover = false;
            for (unsigned step = 0; step < 4096 && !selected_hover; ++step) {
                const auto sequence = drive();
                if (sequence.next_instruction != 0x760f || sequence.next_target != 0x9ece) continue;
                refresh();
                selected_hover = word(0x9726) == (selected_project - 1U) / 0x1cU + 1U
                    && word(0x972c) == selected_record;
            }
            if (!selected_hover) throw std::runtime_error("Research project did not hover");
            mouse.buttons = 1;
            ega_runtime.set_millennium_dos_mouse_state(mouse);
            bool picked = false, analysis = false, returned = false, waverider_label = false;
            for (unsigned step = 0; step < 4096 && !returned; ++step) {
                const auto sequence = drive();
                if (sequence.next_instruction == 0x9edb) {
                    picked = true;
                    mouse.buttons = 0;
                    ega_runtime.set_millennium_dos_mouse_state(mouse);
                }
                if (sequence.next_instruction == 0x7e53) {
                    refresh();
                    if (!picked || word(0x12fa) != selected_project
                        || bytes[0x12ff] != bytes[selected_record + 7U])
                        throw std::runtime_error("Research selection did not update the base record");
                }
                analysis |= sequence.map_analysis_panel && sequence.analysis_phase == 8
                    && sequence.next_instruction == 0x7f6a;
                if (kind_three_return && sequence.map_analysis_panel && sequence.analysis_phase == 8) {
                    const auto view = ega_runtime.millennium_dos_f4_label_presentation();
                    if (view) for (const auto& cell : view->selected_text)
                        waverider_label |= cell.complete && cell.text.id == "millennium.dos.research-project.waverider";
                }
                returned = analysis && sequence.next_instruction == 0x760f;
            }
            if (!picked || !analysis || !returned || (kind_three_return && !waverider_label))
                throw std::runtime_error("Research selection did not display and return from analysis");
            if (progress_test) {
                refresh();
                // $4c89/$4e4f on the $9dcb list entry sets the list limits.
                // $7f6a returns through cursor show without changing them.
                // Use the right-button map action before selecting F9.
                const auto cursor_x = word(0x07da);
                const auto ymin = word(0x07e6), ymax = word(0x07e8);
                if (!cursor_x || ymin != 52 || ymax != 111)
                    throw std::runtime_error("Research list cursor bounds differ: x="
                        + std::to_string(cursor_x.value_or(0xffff)) + " y="
                        + std::to_string(ymin.value_or(0xffff)) + ".."
                        + std::to_string(ymax.value_or(0xffff)));
                mouse = {static_cast<std::uint16_t>(*cursor_x * 2U), static_cast<std::uint16_t>(*ymin), 2};
                ega_runtime.set_millennium_dos_mouse_state(mouse);
                bool right_entered = false, right_released = false, global_returned = false;
                for (unsigned step = 0; step < 4096 && !global_returned; ++step) {
                    const auto sequence = drive();
                    if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7f75) {
                        right_entered = true;
                        mouse.buttons = 0;
                        ega_runtime.set_millennium_dos_mouse_state(mouse);
                        right_released = true;
                    }
                    if (right_released && sequence.next_instruction == 0x760f) {
                        refresh();
                        global_returned = word(0x07e6) == 8 && word(0x07e8) == 0xbc;
                    }
                }
                if (!right_entered || !global_returned) {
                    refresh();
                    const auto stopped = ega_runtime.millennium_dos_native_process_checkpoint();
                    const auto* seq = stopped && stopped->post_gx_sequence ? &*stopped->post_gx_sequence : nullptr;
                    throw std::runtime_error("Right-click did not restore global map cursor bounds: entered="
                        + std::to_string(right_entered) + " released=" + std::to_string(right_released)
                        + " ip=" + std::to_string(seq ? seq->next_instruction : 0)
                        + " target=" + std::to_string(seq ? seq->next_target : 0)
                        + " cx=" + std::to_string(seq ? seq->cx : 0)
                        + " y=" + std::to_string(word(0x07e6).value_or(0xffff)) + ".."
                        + std::to_string(word(0x07e8).value_or(0xffff))
                        + " map=" + std::to_string(bytes[0xda3a].value_or(0xff)));
                }
                const auto initial_progress = bytes[selected_record + 7U];
                const auto rate = bytes[selected_record + 0x18U];
                if (!initial_progress || *initial_progress >= 99 || !rate || !*rate
                    || word(0x12fa) != selected_project || bytes[0x12ff] != initial_progress)
                    throw std::runtime_error("Selected Research project is not advancing: project="
                        + std::to_string(selected_project) + " active=" + std::to_string(word(0x12fa).value_or(0xffff))
                        + " progress=" + std::to_string(initial_progress.value_or(0xff))
                        + " active_progress=" + std::to_string(bytes[0x12ff].value_or(0xff))
                        + " rate=" + std::to_string(rate.value_or(0xff)));
                const auto initial_item_count = word(0xdb08), initial_group_count = word(0x280a);
                const auto initial_allocations = word(0xda27);
                if (completion_test && (bytes[selected_record] != (kind_three_return ? 3 : debit_test && !kind_one_return && !kind_zero_return ? 5 : 1)
                    || (kind_three_return && word(selected_record + 2U) != 69)
                    || ((!debit_test || kind_one_return || kind_zero_return) && !kind_three_return
                        && word(selected_record + 2U) != 67)
                    || word(0x1302) != 0 || !initial_item_count || !initial_group_count || !initial_allocations))
                    throw std::runtime_error("Research completion fixture is not the expected first event");
                rectangles.clear();
                if (bytes[0xda3a] == 0) append_rectangles(0x2fbf, 10);
                if (const auto base = word(0x75a6)) append_rectangles(*base, *bytes[0x75a8]);
                if (const auto base = word(0x75ac)) append_rectangles(*base, *bytes[0x75ae]);
                std::optional<eon::MillenniumDosMouseState> hour;
                for (const auto offset : rectangles) {
                    if (word(offset + 6U) != 0x7339) continue;
                    for (unsigned y = 8; y < 188 && !hour; ++y)
                        for (unsigned x = 0; x < 80 && !hour; ++x) {
                            if (!contains(offset, x, y)) continue;
                            const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                                [&](unsigned candidate) { return contains(candidate, x, y); });
                            if (hit != rectangles.end() && *hit == offset)
                                hour = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                                    static_cast<std::uint16_t>(y), 0};
                        }
                }
                if (!hour) throw std::runtime_error("No reachable F9 hour rectangle");
                ega_runtime.set_millennium_dos_mouse_state(*hour);
                bool hovered_hour = false;
                unsigned hour_polls = 0;
                for (unsigned step = 0; step < 4096 && !hovered_hour; ++step) {
                    if (drive().next_instruction != 0x760f) continue;
                    ++hour_polls;
                    refresh();
                    hovered_hour = word(0x75aa) == 0x7339
                        && word(0x07da) == hour->x / 2U && word(0x07dc) == hour->y;
                }
                if (!hovered_hour) {
                    refresh();
                    const auto stopped = ega_runtime.millennium_dos_native_process_checkpoint();
                    const auto* seq = stopped && stopped->post_gx_sequence ? &*stopped->post_gx_sequence : nullptr;
                    throw std::runtime_error("F9 hour rectangle did not hover: point="
                        + std::to_string(hour->x) + "," + std::to_string(hour->y)
                        + " polls=" + std::to_string(hour_polls)
                        + " ip=" + std::to_string(seq ? seq->next_instruction : 0)
                        + " target=" + std::to_string(seq ? seq->next_target : 0)
                        + " cursor=" + std::to_string(word(0x07da).value_or(0xffff))
                        + "," + std::to_string(word(0x07dc).value_or(0xffff))
                        + " hover=" + std::to_string(word(0x75aa).value_or(0xffff))
                        + " action=" + std::to_string(bytes[0x75a9].value_or(0xff))
                        + " map=" + std::to_string(bytes[0xda3a].value_or(0xff)));
                }
                hour->buttons = 1;
                ega_runtime.set_millennium_dos_mouse_state(*hour);
                const auto generation = ega_runtime.active_runtime_generation();
                const auto driver = ega_runtime.millennium_dos_int1c_driver_state();
                // Idle map dispatch can have map_navigation clear after the
                // right-button return. BIOS initialization checks the owned
                // timer hook directly and does not require that display flag.
                if (!driver || !driver->bios_initialized) {
                    const auto init = ega_runtime.initialize_millennium_dos_int1c_bios(generation, 0);
                    if (!init.accepted)
                        throw std::runtime_error("F9 INT 1Ch BIOS initialization: " + init.error);
                }
                // Deliver explicit host interrupts only at the live F9 wait.
                // This exercises the native callback without claiming BIOS cadence.
                unsigned callbacks = 0;
                bool advanced = false, entered_hour = false, completion_seen = false;
                const unsigned step_limit = completion_test ? 2'000'000U : 32768U;
                for (unsigned step = 0; step < step_limit && !advanced; ++step) {
                    const auto sequence = drive();
                    entered_hour |= sequence.map_function_nine && sequence.next_instruction == 0x73cc;
                    completion_seen |= sequence.research_timer_phase == 3
                        && sequence.next_instruction == 0x8823 && sequence.next_target == 0xbcf4;
                    if (sequence.next_instruction == 0x73cc && sequence.next_target == 0x7bcb
                        && sequence.map_function_nine) {
                        {
                            // Each INT $1c increments the owned divider.
                            // Deliver again while the actual F9 wait loops.
                            const auto tick = ega_runtime.deliver_millennium_dos_int1c(generation, ++total_delivery);
                            if (!tick.accepted) throw std::runtime_error("F9 INT 1Ch: " + tick.error);
                            if (tick.callback) {
                                if (tick.callback != 0x4fc4)
                                    throw std::runtime_error("F9 dispatched an unexpected callback");
                                ++callbacks;
                            }
                        }
                    }
                    if (entered_hour && sequence.research_timer_phase == 2) {
                        refresh();
                        advanced = bytes[selected_record + 7U] && (completion_test ? *bytes[selected_record + 7U] == 100
                            : *bytes[selected_record + 7U] > *initial_progress)
                            && bytes[0x12ff] == bytes[selected_record + 7U];
                    }
                }
                if (!advanced || !callbacks) {
                    refresh();
                    const auto stopped = ega_runtime.millennium_dos_native_process_checkpoint();
                    const auto* seq = stopped && stopped->post_gx_sequence ? &*stopped->post_gx_sequence : nullptr;
                    throw std::runtime_error("F9 did not advance the selected Research project, callbacks="
                        + std::to_string(callbacks) + " deliveries=" + std::to_string(total_delivery)
                        + " ip=" + std::to_string(seq ? seq->next_instruction : 0)
                        + " target=" + std::to_string(seq ? seq->next_target : 0)
                        + " phase=" + std::to_string(seq ? seq->research_timer_phase : 0)
                        + " f9=" + std::to_string(seq && seq->map_function_nine)
                        + " da1b=" + std::to_string(bytes[0xda1b].value_or(0xff))
                        + " da03=" + std::to_string(bytes[0xda03].value_or(0xff))
                        + " da1d=" + std::to_string(bytes[0xda1d].value_or(0xff))
                        + " 40ef=" + std::to_string(word(0x40ef).value_or(0xffff))
                        + " 40f1=" + std::to_string(word(0x40f1).value_or(0xffff))
                        + " 40f3=" + std::to_string(word(0x40f3).value_or(0xffff))
                        + " 40fb=" + std::to_string(bytes[0x40fb].value_or(0xff)));
                }
                if (completion_test && (!completion_seen || callbacks < 2))
                    throw std::runtime_error("Research did not traverse the completion sound boundary");
                const auto advanced_progress = bytes[selected_record + 7U];
                hour->buttons = 0;
                ega_runtime.set_millennium_dos_mouse_state(*hour);
                bool hour_released = false, map_returned = false;
                bool bulletin_wait = false, bulletin_text = false, bulletin_acknowledged = false;
                for (unsigned step = 0; step < 4096 && !map_returned; ++step) {
                    const auto sequence = drive();
                    if (completion_test && sequence.next_instruction == 0x73f4
                        && sequence.busy_bulletin_wait_phase == 2 && !(hour->buttons & 1U)) {
                        bulletin_wait = true;
                        const auto view = ega_runtime.millennium_dos_f4_label_presentation();
                        if (view) {
                            bool suffix = false, prompt = false;
                            for (const auto& cell : view->selected_text) {
                                suffix |= cell.complete && cell.text.id == "millennium.dos.f5.research-complete";
                                prompt |= cell.complete && cell.text.id == "millennium.dos.f5.left-continue";
                            }
                            bulletin_text |= suffix && prompt;
                        }
                        hour->buttons = 1;
                        ega_runtime.set_millennium_dos_mouse_state(*hour);
                    }
                    if (completion_test && sequence.next_instruction == 0x73fe && (hour->buttons & 1U)) {
                        bulletin_acknowledged = true;
                        hour->buttons = 0;
                        ega_runtime.set_millennium_dos_mouse_state(*hour);
                    }
                    hour_released |= sequence.next_instruction == 0x76e9
                        && sequence.next_target == 0x0b76;
                    map_returned = hour_released && !sequence.map_function_nine
                        && sequence.next_instruction == 0x760f;
                }
                if (!map_returned) {
                    const auto stopped = ega_runtime.millennium_dos_native_process_checkpoint();
                    const auto* seq = stopped && stopped->post_gx_sequence ? &*stopped->post_gx_sequence : nullptr;
                    throw std::runtime_error("F9 did not return to map after release, ip="
                        + std::to_string(seq ? seq->next_instruction : 0)
                        + " target=" + std::to_string(seq ? seq->next_target : 0)
                        + " hour_released=" + std::to_string(hour_released)
                        + " busy=" + std::to_string(seq && seq->busy_bulletin_active));
                }
                if (completion_test && (!bulletin_wait || !bulletin_text || !bulletin_acknowledged))
                    throw std::runtime_error("Research completion did not display and acknowledge its bulletin");
                refresh();
                if (bytes[selected_record + 7U] != advanced_progress || bytes[0x12ff] != advanced_progress)
                    throw std::runtime_error("Research progress changed during F9 return");
                // The first event completes the selected project. Object
                // allocation belongs to the separate second event.
                if (completion_test) {
                    if ((!debit_test && (word(0xdb08) != initial_item_count || word(0x280a) != initial_group_count))
                        || word(0xda27) != initial_allocations)
                        throw std::runtime_error("First Research event unexpectedly changed production counts");
                    if (secondary_test) {
                        // Return through the real right-button map action to
                        // restore the Moon Base hit table after F9.
                        hour->buttons = 2;
                        ega_runtime.set_millennium_dos_mouse_state(*hour);
                        bool reset_entered = false, reset = false;
                        for (unsigned step = 0; step < 4096 && !reset; ++step) {
                            const auto s = drive();
                            if (s.next_instruction == 0x76e8 && s.next_target == 0x7f75) {
                                reset_entered = true; hour->buttons = 0;
                                ega_runtime.set_millennium_dos_mouse_state(*hour);
                            }
                            if (reset_entered && s.next_instruction == 0x760f) {
                                refresh(); reset = word(0x75a6) == 0x300f && bytes[0x75a8] == 7;
                            }
                        }
                        if (!reset) throw std::runtime_error("Secondary test could not restore Moon Base");
                        const auto find_point = [&](std::uint16_t callback)
                            -> std::optional<eon::MillenniumDosMouseState> {
                            refresh(); rectangles.clear();
                            if (bytes[0xda3a] == 0) append_rectangles(0x2fbf, 10);
                            if (const auto base = word(0x75a6)) append_rectangles(*base, bytes[0x75a8].value_or(0));
                            if (const auto base = word(0x75ac)) append_rectangles(*base, bytes[0x75ae].value_or(0));
                            const auto xmin = word(0x07e2), xmax = word(0x07e4);
                            const auto ymin = word(0x07e6), ymax = word(0x07e8);
                            if (!xmin || !xmax || !ymin || !ymax) return std::nullopt;
                            for (const auto at : rectangles) {
                                if (word(at + 6U) != callback) continue;
                                for (unsigned y = *ymin; y <= *ymax && y < 200; ++y)
                                    for (unsigned x = 0; x < 80; ++x) {
                                        if (x * 4U < *xmin || x * 4U > *xmax || !contains(at, x, y)) continue;
                                        const auto first = std::find_if(rectangles.begin(), rectangles.end(),
                                            [&](unsigned candidate) { return contains(candidate, x, y); });
                                        if (first != rectangles.end() && *first == at)
                                            return eon::MillenniumDosMouseState{
                                                static_cast<std::uint16_t>(x * 8U),
                                                static_cast<std::uint16_t>(y), 0};
                                    }
                            }
                            return std::nullopt;
                        };
                        auto panel = find_point(0x7fb0);
                        if (!panel) throw std::runtime_error("No reachable Research panel after completion");
                        ega_runtime.set_millennium_dos_mouse_state(*panel);
                        bool hovered = false;
                        for (unsigned step = 0; step < 4096 && !hovered; ++step) {
                            const auto s = drive();
                            if (s.next_instruction == 0x760f) { refresh(); hovered = word(0x75aa) == 0x7fb0; }
                        }
                        if (!hovered) throw std::runtime_error("Secondary test could not hover Research");
                        panel->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*panel);
                        bool entered = false, ready = false;
                        for (unsigned step = 0; step < 4096 && !ready; ++step) {
                            const auto s = drive();
                            if (s.next_instruction == 0x76e8 && s.next_target == 0x7fb0) {
                                entered = true; panel->buttons = 0;
                                ega_runtime.set_millennium_dos_mouse_state(*panel);
                            }
                            ready = entered && s.next_instruction == 0x760f;
                        }
                        if (!ready) throw std::runtime_error("Secondary test could not reopen Research");
                        auto completed = find_point(0x9d19);
                        if (!completed) throw std::runtime_error("No reachable completed Research rectangle");
                        ega_runtime.set_millennium_dos_mouse_state(*completed);
                        hovered = false;
                        for (unsigned step = 0; step < 4096 && !hovered; ++step) {
                            const auto s = drive();
                            if (s.next_instruction == 0x760f) { refresh(); hovered = word(0x75aa) == 0x9d19; }
                        }
                        if (!hovered) throw std::runtime_error("Completed Research did not hover");
                        completed->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*completed);
                        bool list_entered = false, secondary_ready = false;
                        std::array<std::optional<std::uint8_t>, 4U * 0x2f80U> saved_planes{};
                        const auto capture_planes = [&](auto& planes) {
                            const auto state = ega_runtime.native_runtime_memory_checkpoint();
                            if (!state) throw std::runtime_error("Secondary test lacks EGA memory");
                            for (const auto& cell : state->initialized_bytes) {
                                if (cell.location.address_space != eon::NativeRuntimeAddressSpace::ega_planar
                                    || !cell.location.segment || *cell.location.segment >= 4
                                    || cell.location.offset < 0x0b40U || cell.location.offset >= 0x3ac0U) continue;
                                planes[*cell.location.segment * 0x2f80U + cell.location.offset - 0x0b40U] = cell.value;
                            }
                        };
                        decltype(drive()) last_secondary_step{};
                        for (unsigned step = 0; step < 8192 && !secondary_ready; ++step) {
                            const bool at_status_request = last_secondary_step.next_instruction == 0x76e5
                                && last_secondary_step.next_target == 0xd104;
                            const auto s = last_secondary_step = drive();
                            if (at_status_request && s.next_instruction == 0x76e5
                                && s.next_target == 0xd104) break;
                            if (s.next_instruction == 0x76e8 && s.next_target == 0x9d19) {
                                list_entered = true; capture_planes(saved_planes); completed->buttons = 0;
                                ega_runtime.set_millennium_dos_mouse_state(*completed);
                            }
                            secondary_ready = list_entered && s.next_instruction == 0x760f && s.next_target == 0x9f03;
                        }
                        if (!secondary_ready) {
                            refresh();
                            throw std::runtime_error("Completed Research did not reach $9f03: ip="
                                + std::to_string(last_secondary_step.next_instruction) + " target="
                                + std::to_string(last_secondary_step.next_target) + " action="
                                + std::to_string(word(0x75aa).value_or(0xffff)) + " sound="
                                + std::to_string(word(0xd0c7).value_or(0xffff))
                                + " cx=" + std::to_string(last_secondary_step.cx)
                                + " video_segment=" + std::to_string(last_secondary_step.status_video_segment)
                                + " owned=" + std::to_string(last_secondary_step.eon_owned)
                                + " observed=" + std::to_string(last_secondary_step.original_execution_observed)
                                + " enabled=" + std::to_string(bytes[0x120].value_or(0xff))
                                + " video=" + std::to_string(bytes[0x121].value_or(0xff))
                                + " policy=" + std::to_string(bytes[0x122].value_or(0xff))
                                + " cursor=" + std::to_string(bytes[0x7d8].value_or(0xff))
                                + " entered=" + std::to_string(list_entered));
                        }
                        if (debit_test || kind_one_return || kind_three_return || kind_zero_return || std::getenv("EON_TEST_EGA_RESEARCH_SECONDARY_SELECT")) {
                            // $a0d6 uses the completed-list coordinates and $9f17
                            // translates the hovered record through $9cb8. A
                            // completed kind-one record resets its progress at
                            // $9f4d and returns to the Research panel at $7fcd.
                            refresh();
                            const auto count = word(0x972e);
                            const auto xmin = word(0x07e2), xmax = word(0x07e4);
                            const auto ymin = word(0x07e6), ymax = word(0x07e8);
                            if (!count || !*count || *count > 23 || !xmin || !xmax || !ymin || !ymax)
                                throw std::runtime_error("Completed selection lacks owned list bounds");
                            std::optional<eon::MillenniumDosMouseState> point;
                            unsigned ordinal = 0, project = 0;
                            std::string candidates;
                            for (unsigned index = 0; index < *count && !point; ++index) {
                                const auto kind = bytes[0x9a22U + index * 0x1cU];
                                candidates += " [" + std::to_string(index) + ":kind="
                                    + std::to_string(kind.value_or(0xff));
                                if (!kind || *kind >= 0x17) continue;
                                const auto translated = bytes[0x9cb8U + *kind];
                                candidates += ",index=" + std::to_string(translated.value_or(0xff));
                                if (!translated || *translated >= 23) continue;
                                const unsigned record = 0x281cU + *translated * 0x1cU;
                                const unsigned id = *translated * 0x1cU + 1U;
                                candidates += ",type=" + std::to_string(bytes[record].value_or(0xff))
                                    + ",progress=" + std::to_string(bytes[record + 6U].value_or(0xff))
                                    + ",complete=" + std::to_string(bytes[record + 7U].value_or(0xff))
                                    + ",capacity=" + std::to_string(word(record + 0x1aU).value_or(0xffff)) + "]";
                                const unsigned expected_kind = kind_zero_return ? 0U : kind_three_return ? 3U : debit_test && !kind_one_return ? 5U : 1U;
                                if (bytes[record] != expected_kind || bytes[record + 6U] != 0
                                    || bytes[record + 7U] != 100
                                    || !word(record + 0x1aU)) continue;
                                if (!debit_test && *kind != (kind_zero_return ? 0 : 1)) continue;
                                const unsigned x = (6U + 32U * (index / 13U)) * 4U + 1U;
                                const unsigned y = (9U + index % 13U) * 8U + 1U;
                                // Cursor bounds apply to host X before $0bdf
                                // halves it for the $07da game coordinate.
                                if (x * 2U < *xmin || x * 2U > *xmax || y < *ymin || y > *ymax) continue;
                                point = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 2U),
                                    static_cast<std::uint16_t>(y), 0};
                                ordinal = index + 1U; project = id;
                            }
                            if (!point) throw std::runtime_error("No reachable completed "
                                + std::string(debit_test ? "kind-five" : "kind-one") + " record: bounds="
                                + std::to_string(*xmin) + ".." + std::to_string(*xmax) + ","
                                + std::to_string(*ymin) + ".." + std::to_string(*ymax) + candidates);
                            ega_runtime.set_millennium_dos_mouse_state(*point);
                            bool hovered_record = false;
                            for (unsigned step = 0; step < 8192 && !hovered_record; ++step) {
                                const auto s = drive();
                                if (s.next_instruction != 0x760f || s.next_target != 0x9f03) continue;
                                refresh();
                                hovered_record = word(0x9726) == ordinal
                                    && word(0x972c) == 0x9a22U + (ordinal - 1U) * 0x1cU;
                            }
                            if (!hovered_record) throw std::runtime_error("Completed record did not hover");
                            if (kind_one_return || kind_three_return || kind_zero_return) {
                                [&] {
                                point->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*point);
                                bool selected = false, returned = false;
                                for (unsigned step = 0; step < 16384 && !returned; ++step) {
                                    const auto s = drive();
                                    if (s.next_instruction == 0x9f1d && !selected) {
                                        selected = true; point->buttons = 0;
                                        ega_runtime.set_millennium_dos_mouse_state(*point);
                                    }
                                    returned = selected && s.next_instruction == 0xd3d8
                                        && !s.map_research_panel && !s.map_navigation;
                                }
                                refresh();
                                if (!returned || word(0x1302) != project || bytes[0x1306] != 0
                                    || bytes[0x281bU + project + 6U] != 0)
                                    throw std::runtime_error("Kind-one selection did not return");
                                auto reset = *point; reset.buttons = 2;
                                ega_runtime.set_millennium_dos_mouse_state(reset);
                                bool entered = false, restored = false;
                                for (unsigned step = 0; step < 4096 && !restored; ++step) {
                                    const auto s = drive();
                                    if (s.next_instruction == 0x76e8 && s.next_target == 0x7f75) {
                                        entered = true; reset.buttons = 0;
                                        ega_runtime.set_millennium_dos_mouse_state(reset);
                                    }
                                    if (entered && s.next_instruction == 0x760f) {
                                        refresh(); restored = word(0x75a6) == 0x300f && bytes[0x75a8] == 7;
                                    }
                                }
                                if (!restored) throw std::runtime_error("Kind-one map did not restore");
                                auto hour = find_point(0x7339);
                                if (!hour) throw std::runtime_error("Kind-one hour not reachable");
                                ega_runtime.set_millennium_dos_mouse_state(*hour);
                                bool hover = false;
                                for (unsigned step = 0; step < 4096 && !hover; ++step) {
                                    const auto s = drive();
                                    if (s.next_instruction == 0x760f) {
                                        refresh(); hover = word(0x75aa) == 0x7339;
                                    }
                                }
                                if (!hover) throw std::runtime_error("Kind-one hour not hovered");
                                hour->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*hour);
                                if (kind_zero_return) {
                                    refresh();
                                    const auto allocations = word(0xda27);
                                    bool suspended = false, released = false, returned = false;
                                    for (unsigned step = 0; step < 32768 && !returned; ++step) {
                                        const auto s = drive();
                                        if (s.next_instruction == 0x73cc && s.next_target == 0x7bcb
                                            && s.map_function_nine) {
                                            const auto tick = ega_runtime.deliver_millennium_dos_int1c(generation, ++total_delivery);
                                            if (!tick.accepted) throw std::runtime_error(tick.error);
                                        }
                                        if (s.research_timer_phase == 2) {
                                            refresh();
                                            suspended |= word(0x1300) == 0x0201;
                                        }
                                        if (suspended && s.next_instruction == 0x73d2 && (hour->buttons & 1U)) {
                                            hour->buttons = 0;
                                            ega_runtime.set_millennium_dos_mouse_state(*hour);
                                        }
                                        released |= suspended && s.next_instruction == 0x76e9 && s.next_target == 0x0b76;
                                        returned = released && !s.map_function_nine && s.next_instruction == 0x760f;
                                    }
                                    refresh();
                                    if (!returned || !suspended || word(0x1302) != project
                                        || bytes[0x1306] != 0 || word(0xda27) != allocations)
                                        throw std::runtime_error("Kind-zero suspension: returned=" + std::to_string(returned)
                                            + " suspended=" + std::to_string(suspended)
                                            + " mode=" + std::to_string(word(0x1300).value_or(0xffff))
                                            + " project=" + std::to_string(word(0x1302).value_or(0xffff))
                                            + " expected=" + std::to_string(project)
                                            + " progress=" + std::to_string(bytes[0x1306].value_or(0xff))
                                            + " allocations=" + std::to_string(word(0xda27).value_or(0xffff)));
                                    // The original resource check at $7c68 selects
                                    // shortage mode 2 before the timer can advance
                                    // this project. These are live owned values.
                                    if (word(0x1300) != 0x0201 || bytes[0x7c65] != 1
                                        || word(0x12dc) != 100)
                                        throw std::runtime_error("Kind-zero shortage state changed");
                                    for (unsigned column = 0; column < 16; ++column)
                                        if (word(0x130a + 2 * column) != 0)
                                            throw std::runtime_error("Kind-zero resource limit changed");
                                    return;
                                }
                                bool ticked = false, released = false, map_return = false;
                                const unsigned limit = 32768U;
                                for (unsigned step = 0; step < limit && !map_return; ++step) {
                                    const auto s = drive();
                                    if (s.next_instruction == 0x73cc && s.next_target == 0x7bcb
                                        && s.map_function_nine) {
                                        const auto tick = ega_runtime.deliver_millennium_dos_int1c(generation, ++total_delivery);
                                        if (!tick.accepted) throw std::runtime_error(tick.error);
                                        ticked |= tick.callback != 0;
                                    }
                                    if (ticked && s.next_instruction == 0x73d2) {
                                        hour->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*hour);
                                    }
                                    released |= ticked && s.next_instruction == 0x76e9
                                        && s.next_target == 0x0b76;
                                    map_return = released && !s.map_function_nine && s.next_instruction == 0x760f;
                                }
                                refresh();
                                if (!map_return || bytes[0x1300] != 1 || bytes[0x1301] != 2
                                    || word(0x1302) != project || bytes[0x1306] != 0)
                                    throw std::runtime_error("Suspended kind-one event did not return to map");
                                }();
                                return;
                            }
                            if (object_test) {
                                point->buttons = 1;
                                ega_runtime.set_millennium_dos_mouse_state(*point);
                                bool opened = false, hovered = false, selected = false, assigned = false;
                                unsigned row = 0;
                                unsigned saved_dx = 0, old_db00 = 0, old_db02 = 0, old_flags = 0;
                                bool warning = false, warning_text = false, dismissed = false;
                                eon::MillenniumDosMouseState production{};
                                decltype(drive()) last{};
                                for (unsigned step = 0; step < 16384 && !assigned; ++step) {
                                    const auto s = last = drive();
                                    if (s.next_instruction == 0x9f1d) {
                                        point->buttons = 0;
                                        ega_runtime.set_millennium_dos_mouse_state(*point);
                                    }
                                    if (!opened && s.next_instruction == 0x760f && s.next_target == 0x9fe1) {
                                        refresh();
                                        if (word(0x972a) != 0x2aa6 || word(0x972e) != 38
                                            || bytes[0xda13] != 6 || bytes[0xda1e] != 10)
                                            throw std::runtime_error("Production list lacks owned layout");
                                        for (unsigned index = 0; index < 38 && !row; ++index) {
                                            const unsigned at = 0x2aa6U + index * 0x1cU;
                                            const auto c = word(at + 2U);
                                            const auto kind = bytes[at + 1U], subtype = bytes[at + 4U];
                                            const auto progress = bytes[at + 7U], flags = bytes[0x2894];
                                            if (!c || *c < 8 || *c >= 46 || !kind || (*kind & 0x80U)
                                                || !subtype || *subtype > 7 || !progress || *progress < 100
                                                || !flags || !bytes[0xdad8U + *c - 8U]) continue;
                                            const unsigned sub = *subtype ? *subtype : 2U;
                                            const auto mapped = bytes[0x9750U + sub];
                                            if (!mapped || *c != 0x11 || !*bytes[0xdad8U + *c - 8U]) continue;
                                            // The only completed row in this new-game path
                                            // is the already occupied Moon category.
                                            row = index + 1U;
                                            const auto dx = word(0xda2e), db00 = word(0xdb00), db02 = word(0xdb02);
                                            if (!dx || !db00 || !db02) throw std::runtime_error("Production warning state is unowned");
                                            saved_dx = *dx; old_db00 = *db00; old_db02 = *db02; old_flags = *flags;
                                            production = {static_cast<std::uint16_t>((8U + 20U * (index / 13U)) * 8U + 1U),
                                                static_cast<std::uint16_t>((8U + index % 13U) * 8U + 1U), 0};
                                        }
                                        if (!row) {
                                            std::string details;
                                            for (unsigned index = 0; index < 38; ++index) {
                                                const unsigned at = 0x2aa6U + index * 0x1cU;
                                                const auto c = word(at + 2U);
                                                details += " [" + std::to_string(index) + ":" + std::to_string(c.value_or(0xffff))
                                                    + "/" + std::to_string(bytes[at + 1U].value_or(0xff))
                                                    + "/" + std::to_string(bytes[at + 4U].value_or(0xff))
                                                    + "/" + std::to_string(bytes[at + 7U].value_or(0xff))
                                                    + "/" + std::to_string(c && *c >= 8 && *c < 46
                                                        ? bytes[0xdad8U + *c - 8U].value_or(0xff) : 0xff) + "]";
                                            }
                                            throw std::runtime_error("No occupied Moon production row" + details);
                                        }
                                        opened = true;
                                        ega_runtime.set_millennium_dos_mouse_state(production);
                                    }
                                    if (opened && !hovered && s.next_instruction == 0x760f && s.next_target == 0x9fe1) {
                                        refresh();
                                        if (word(0x9726) == row && word(0x972c) == 0x2aa6U + (row - 1U) * 0x1cU) {
                                            hovered = true; production.buttons = 1;
                                            ega_runtime.set_millennium_dos_mouse_state(production);
                                        }
                                    }
                                    if (hovered && s.next_instruction == 0x9ff1) {
                                        selected = true; production.buttons = 0;
                                        ega_runtime.set_millennium_dos_mouse_state(production);
                                    }
                                    warning |= selected && s.secondary_assignment_warning_active
                                        && s.next_instruction == 0x4d33;
                                    if (warning && s.next_instruction == 0x8332) {
                                        const auto view = ega_runtime.millennium_dos_f4_label_presentation();
                                        constexpr std::array<std::string_view, 5> ids{
                                            "millennium.dos.assignment.colony-ship-for",
                                            "millennium.dos.celestial.11-moon",
                                            "millennium.dos.assignment.has",
                                            "millennium.dos.assignment.already-been",
                                            "millennium.dos.assignment.constructed"};
                                        warning_text = view && view->generation == s.generation
                                            && view->selected_text.size() == ids.size();
                                        if (warning_text) {
                                            for (std::size_t i = 0; i < ids.size(); ++i)
                                                warning_text &= view->selected_text[i].complete
                                                    && view->selected_text[i].text.id == ids[i];
                                        }
                                    }
                                    if (warning && s.next_instruction == 0x8332 && s.secondary_special_wait_released
                                        && !dismissed) {
                                        production.buttons = 1; dismissed = true;
                                        ega_runtime.set_millennium_dos_mouse_state(production);
                                    }
                                    if (dismissed && s.next_instruction == 0x8335) {
                                        production.buttons = 0;
                                        ega_runtime.set_millennium_dos_mouse_state(production);
                                    }
                                    if (selected && s.next_instruction == 0x7fd0 && s.next_target == 0x0bd7) {
                                        refresh();
                                        if (!warning || !warning_text || !dismissed || word(0xda2e) != saved_dx
                                                || word(0xdb00) != old_db00 || word(0xdb02) != old_db02
                                                || bytes[0x2894] != old_flags || word(0x1302) != 0)
                                            throw std::runtime_error("Occupied Moon warning did not restore its owned state");
                                        assigned = true;
                                    }
                                }
                                if (!assigned) throw std::runtime_error("Production selection did not return: ip="
                                    + std::to_string(last.next_instruction) + " target=" + std::to_string(last.next_target)
                                    + " opened=" + std::to_string(opened) + " hovered=" + std::to_string(hovered)
                                    + " selected=" + std::to_string(selected));
                                // The warning returns to the Research panel, which must
                                // redraw and release its cursor before the map resumes.
                                bool outline = false, cursor = false, map = false;
                                for (unsigned step = 0; step < 16384 && !map; ++step) {
                                    const auto s = last = drive();
                                    outline |= s.next_instruction == 0x7fd9 && s.next_target == 0x4c89;
                                    cursor |= outline && s.next_instruction == 0x8142 && s.next_target == 0x0b76;
                                    map = cursor && s.next_instruction == 0xd3d8 && s.next_target == 0x7bcb
                                        && !s.map_research_panel;
                                }
                                if (!map) throw std::runtime_error("Production warning did not return to map: ip="
                                    + std::to_string(last.next_instruction) + " target=" + std::to_string(last.next_target)
                                    + " outline=" + std::to_string(outline) + " cursor=" + std::to_string(cursor));
                                return;
                            }
                            if (debit_test) {
                                std::array<unsigned, 16> totals{};
                                for (unsigned i = 0; i < totals.size(); ++i) {
                                    const auto value = word(0x130aU + 2U * i);
                                    if (!value) throw std::runtime_error("Research debit lacks owned resource totals");
                                    totals[i] = *value;
                                }
                                point->buttons = 1;
                                ega_runtime.set_millennium_dos_mouse_state(*point);
                                bool selected = false, debit = false, label = false, restored = false;
                                bool status = false, returned = false;
                                unsigned retraces = 0;
                                decltype(drive()) last{};
                                for (unsigned step = 0; step < 16384 && !returned; ++step) {
                                    const auto s = last = drive();
                                    if (s.next_instruction == 0x9f1d && !selected) {
                                        selected = true; point->buttons = 0;
                                        ega_runtime.set_millennium_dos_mouse_state(*point);
                                    }
                                    if (s.next_instruction == 0x9fc2) {
                                        refresh();
                                        if (!selected || word(0x1302) != project || bytes[0x1306] != 0)
                                            throw std::runtime_error("Research debit selection lost its project");
                                    }
                                    if (s.next_instruction == 0x7fa1) {
                                        debit = true; refresh();
                                        if (word(0x1302) != project || bytes[0x1306] != 10
                                            || bytes[0x281bU + project + 6U] != 10)
                                            throw std::runtime_error("Research debit did not publish progress");
                                        bool changed = false;
                                        for (unsigned i = 0; i < totals.size(); ++i) {
                                            const auto value = word(0x130aU + 2U * i);
                                            if (!value) throw std::runtime_error("Research debit lost a resource");
                                            changed |= *value != totals[i];
                                        }
                                        if (!changed) throw std::runtime_error("Research debit did not charge resources");
                                    }
                                    label |= debit && s.next_instruction == 0x7faa;
                                    if (s.next_instruction == 0x7faa) ++retraces;
                                    restored |= label && s.next_instruction == 0x7faf;
                                    status |= restored && s.next_instruction == 0x8092;
                                    returned = status && s.next_instruction == 0x809a && !s.next_target;
                                }
                                if (!selected || !debit || !label || retraces != 90 || !restored || !status || !returned)
                                    throw std::runtime_error("Research debit animation did not return: ip="
                                        + std::to_string(last.next_instruction) + " target="
                                        + std::to_string(last.next_target) + " retraces=" + std::to_string(retraces));
                                return;
                            }
                            point->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*point);
                            bool selected_record = false, panel_ready = false;
                            decltype(drive()) last_selection{};
                            for (unsigned step = 0; step < 8192 && !panel_ready; ++step) {
                                const auto s = last_selection = drive();
                                if (selected_record && s.next_instruction == 0x9f1d) break;
                                if (s.next_instruction == 0x9f1d) {
                                    selected_record = true;
                                    point->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*point);
                                }
                                panel_ready = selected_record && s.next_instruction == 0x7fd0 && s.next_target == 0x0bd7;
                            }
                            refresh();
                            if (!panel_ready || bytes[0xda1e] != 0 || word(0x1302) != project
                                || bytes[0x281bU + project + 6U] != 0 || bytes[0x1306] != 0)
                                throw std::runtime_error("Completed selection did not reach its owned panel return: ip="
                                    + std::to_string(last_selection.next_instruction) + " target="
                                    + std::to_string(last_selection.next_target) + " selected=" + std::to_string(selected_record)
                                    + " ready=" + std::to_string(panel_ready) + " da20="
                                    + std::to_string(word(0xda20).value_or(0xffff)) + " da1e="
                                    + std::to_string(bytes[0xda1e].value_or(0xff)) + " ordinal="
                                    + std::to_string(word(0x9726).value_or(0xffff)) + " source="
                                    + std::to_string(word(0x972c).value_or(0xffff)) + " project="
                                    + std::to_string(word(0x1302).value_or(0xffff)) + " expected=" + std::to_string(project)
                                    + " secondary_progress=" + std::to_string(bytes[0x1306].value_or(0xff))
                                    + " record_progress=" + std::to_string(bytes[0x281bU + project + 6U].value_or(0xff)));
                            bool outlined = false, cursor_wait = false, map_return = false;
                            decltype(drive()) last_return{};
                            for (unsigned step = 0; step < 16384 && !map_return; ++step) {
                                const auto s = last_return = drive();
                                outlined |= s.next_instruction == 0x7fd9 && s.next_target == 0x4c89;
                                cursor_wait |= outlined && s.next_instruction == 0x8142 && s.next_target == 0x0b76;
                                map_return = cursor_wait && s.next_instruction == 0xd3d8
                                    && s.next_target == 0x7bcb && !s.map_research_panel && !s.map_navigation;
                            }
                            if (!map_return) throw std::runtime_error("Completed Research did not return to map: ip="
                                + std::to_string(last_return.next_instruction) + " target="
                                + std::to_string(last_return.next_target) + " outline=" + std::to_string(outlined)
                                + " cursor_wait=" + std::to_string(cursor_wait));
                            // $7fb0 replaces $75a6 with the secondary hit table.
                            // $8142 clears the action only. The real right-button
                            // $7635/$7f75 path rebuilds the Moon Base table.
                            auto reset_mouse = *panel;
                            reset_mouse.buttons = 2;
                            ega_runtime.set_millennium_dos_mouse_state(reset_mouse);
                            bool reset_entered = false, reset_table = false;
                            unsigned reset_map_polls = 0;
                            decltype(drive()) reset_last{};
                            for (unsigned step = 0; step < 4096 && !reset_table; ++step) {
                                const auto s = reset_last = drive();
                                if (s.next_instruction == 0x760f) ++reset_map_polls;
                                if (s.next_instruction == 0x76e8 && s.next_target == 0x7f75) {
                                    reset_entered = true;
                                    reset_mouse.buttons = 0;
                                    ega_runtime.set_millennium_dos_mouse_state(reset_mouse);
                                }
                                if (reset_entered && s.next_instruction == 0x760f) {
                                    refresh();
                                    reset_table = word(0x75a6) == 0x300f && bytes[0x75a8] == 7;
                                }
                            }
                            if (!reset_table) {
                                refresh();
                                throw std::runtime_error("Completed Research map reset did not rebuild the hit table: entered="
                                    + std::to_string(reset_entered) + " table="
                                    + std::to_string(word(0x75a6).value_or(0xffff)) + " count="
                                    + std::to_string(bytes[0x75a8].value_or(0xff))
                                    + " ip=" + std::to_string(reset_last.next_instruction)
                                    + " target=" + std::to_string(reset_last.next_target)
                                    + " polls=" + std::to_string(reset_map_polls)
                                    + " mouse_enabled=" + std::to_string(bytes[0x07d9].value_or(0xff))
                                    + " keyboard=" + std::to_string(bytes[0x07f9].value_or(0xff))
                                    + " mode=" + std::to_string(bytes[0xda3a].value_or(0xff))
                                    + " busy=" + std::to_string(bytes[0xda30].value_or(0xff))
                                    + " selector=" + std::to_string(bytes[0xda1d].value_or(0xff))
                                    + " clock=" + std::to_string(bytes[0xda03].value_or(0xff))
                                    + " clock_dirty=" + std::to_string(bytes[0xda1b].value_or(0xff))
                                    + " status_busy=" + std::to_string(bytes[0xa1a0].value_or(0xff))
                                    + " counter=" + std::to_string(word(0x40f7).value_or(0xffff))
                                    + " selector_word=" + std::to_string(word(0xd0c7).value_or(0xffff))
                                    + " sound_policy=" + std::to_string(bytes[0x0122].value_or(0xff))
                                    + " video_policy=" + std::to_string(bytes[0x0121].value_or(0xff))
                                    + " cx=" + std::to_string(reset_last.cx)
                                    + " video_segment=" + std::to_string(reset_last.status_video_segment)
                                    + " action=" + std::to_string(word(0x75aa).value_or(0xffff)));
                            }
                            auto again = find_point(0x7fb0);
                            if (!again) throw std::runtime_error("Completed Research reset map lacks its Research rectangle");
                            ega_runtime.set_millennium_dos_mouse_state(*again);
                            bool hovered_again = false;
                            for (unsigned step = 0; step < 4096 && !hovered_again; ++step) {
                                const auto s = drive();
                                if (s.next_instruction == 0x760f) {
                                    refresh(); hovered_again = word(0x75aa) == 0x7fb0;
                                }
                            }
                            if (!hovered_again) throw std::runtime_error("Returned Research map rectangle did not hover");
                            again->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*again);
                            bool dispatched_again = false;
                            for (unsigned step = 0; step < 4096 && !dispatched_again; ++step) {
                                const auto s = drive();
                                dispatched_again = s.next_instruction == 0x76e8 && s.next_target == 0x7fb0;
                            }
                            if (!dispatched_again) throw std::runtime_error("Returned Research map input did not dispatch");
                            again->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*again);
                            return;
                        }
                        completed->buttons = 2; ega_runtime.set_millennium_dos_mouse_state(*completed);
                        bool restored = false;
                        for (unsigned step = 0; step < 4096 && !restored; ++step) {
                            const auto s = drive();
                            restored = s.next_instruction == 0x9ff1 && !s.next_target
                                && s.research_secondary_saved_generation == s.generation
                                && s.research_secondary_saved_sha256.size() == 64;
                        }
                        if (!restored) throw std::runtime_error("Completed Research did not restore its saved EGA screen");
                        std::array<std::optional<std::uint8_t>, 4U * 0x2f80U> restored_planes{};
                        capture_planes(restored_planes);
                        if (std::any_of(saved_planes.begin(), saved_planes.end(), [](const auto& b) { return !b; })
                            || saved_planes != restored_planes)
                            throw std::runtime_error("Completed Research restored different EGA planes");
                    }
                    return;
                }

                // $6be7 calls $5bf5 during sprite restoration. Its local
                // layout replaces the base list. Right-click through $7f75
                // to $7728, which reinstalls the $300f Moon Base rectangles.
                hour->buttons = 2;
                ega_runtime.set_millennium_dos_mouse_state(*hour);
                bool base_reset_entered = false, base_reset_released = false, base_reset_done = false;
                for (unsigned step = 0; step < 4096 && !base_reset_done; ++step) {
                    const auto sequence = drive();
                    if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7f75) {
                        base_reset_entered = true;
                        hour->buttons = 0;
                        ega_runtime.set_millennium_dos_mouse_state(*hour);
                        base_reset_released = true;
                    }
                    if (base_reset_released && sequence.next_instruction == 0x760f) {
                        refresh();
                        base_reset_done = word(0x75a6) == 0x300f && bytes[0x75a8] == 7;
                    }
                }
                if (!base_reset_entered || !base_reset_done)
                    throw std::runtime_error("Right-click did not restore Moon Base rectangles after F9");
                // $300f is the Moon Base overview. Its $3037 rectangle
                // dispatches $7e42, which installs the $30ff Research list.
                rectangles.clear();
                if (bytes[0xda3a] == 0) append_rectangles(0x2fbf, 10);
                if (const auto base = word(0x75a6)) append_rectangles(*base, bytes[0x75a8].value_or(0));
                if (const auto base = word(0x75ac)) append_rectangles(*base, bytes[0x75ae].value_or(0));
                std::optional<eon::MillenniumDosMouseState> overview;
                for (const auto offset : rectangles) {
                    if (word(offset + 6U) != 0x7e42) continue;
                    for (unsigned y = 8; y < 188 && !overview; ++y)
                        for (unsigned x = 0; x < 80 && !overview; ++x) {
                            if (!contains(offset, x, y)) continue;
                            const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                                [&](unsigned candidate) { return contains(candidate, x, y); });
                            if (hit != rectangles.end() && *hit == offset)
                                overview = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                                    static_cast<std::uint16_t>(y), 0};
                        }
                }
                if (!overview) throw std::runtime_error("No reachable $7e42 Moon Base rectangle after F9");
                ega_runtime.set_millennium_dos_mouse_state(*overview);
                bool overview_hovered = false;
                for (unsigned step = 0; step < 4096 && !overview_hovered; ++step) {
                    if (drive().next_instruction != 0x760f) continue;
                    refresh();
                    overview_hovered = word(0x75aa) == 0x7e42;
                }
                if (!overview_hovered) throw std::runtime_error("Moon Base overview did not hover after F9");
                overview->buttons = 1;
                ega_runtime.set_millennium_dos_mouse_state(*overview);
                bool overview_entered = false, overview_released = false, overview_returned = false;
                for (unsigned step = 0; step < 4096 && !overview_returned; ++step) {
                    const auto sequence = drive();
                    if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7e42) {
                        overview_entered = true;
                        overview->buttons = 0;
                        ega_runtime.set_millennium_dos_mouse_state(*overview);
                        overview_released = true;
                    }
                    overview_returned = overview_released && sequence.next_instruction == 0xd3d8;
                }
                refresh();
                if (!overview_entered || !overview_returned || word(0x75a6) != 0x30ff || bytes[0x75a8] != 6)
                    throw std::runtime_error("Moon Base overview did not reinstall Research rectangles after F9");
                rectangles.clear();
                if (bytes[0xda3a] == 0) append_rectangles(0x2fbf, 10);
                if (const auto base = word(0x75a6)) append_rectangles(*base, bytes[0x75a8].value_or(0));
                if (const auto base = word(0x75ac)) append_rectangles(*base, bytes[0x75ae].value_or(0));
                list_point.reset();
                for (const auto offset : rectangles) {
                    if (word(offset + 6U) != 0x9dcb || bytes[offset + 5U] != 1) continue;
                    for (unsigned y = 8; y < 188 && !list_point; ++y)
                        for (unsigned x = 0; x < 80 && !list_point; ++x) {
                            if (!contains(offset, x, y)) continue;
                            const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                                [&](unsigned candidate) { return contains(candidate, x, y); });
                            if (hit != rectangles.end() && *hit == offset)
                                list_point = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                                    static_cast<std::uint16_t>(y), 0};
                        }
                }
                if (!list_point) throw std::runtime_error("No reachable $9dcb rectangle after F9");
                mouse = *list_point;
                ega_runtime.set_millennium_dos_mouse_state(mouse);
                bool list_hovered_again = false;
                for (unsigned step = 0; step < 4096 && !list_hovered_again; ++step) {
                    const auto sequence = drive();
                    if (sequence.next_instruction != 0x760f) continue;
                    refresh();
                    list_hovered_again = word(0x75aa) == 0x9dcb && bytes[0xda13] == 1;
                }
                if (!list_hovered_again) {
                    refresh();
                    const auto stopped = ega_runtime.millennium_dos_native_process_checkpoint();
                    const auto* seq = stopped && stopped->post_gx_sequence ? &*stopped->post_gx_sequence : nullptr;
                    throw std::runtime_error("Research list did not hover after F9: point="
                        + std::to_string(mouse.x) + "," + std::to_string(mouse.y)
                        + " cursor=" + std::to_string(word(0x07da).value_or(0xffff))
                        + "," + std::to_string(word(0x07dc).value_or(0xffff))
                        + " table=" + std::to_string(word(0x75a6).value_or(0xffff))
                        + " count=" + std::to_string(bytes[0x75a8].value_or(0xff))
                        + " hover=" + std::to_string(word(0x75aa).value_or(0xffff))
                        + " da13=" + std::to_string(bytes[0xda13].value_or(0xff))
                        + " da06=" + std::to_string(bytes[0xda06].value_or(0xff))
                        + " da3a=" + std::to_string(bytes[0xda3a].value_or(0xff))
                        + " ip=" + std::to_string(seq ? seq->next_instruction : 0));
                }
                mouse.buttons = 1;
                ega_runtime.set_millennium_dos_mouse_state(mouse);
                bool list_released = false, list_reopened = false;
                for (unsigned step = 0; step < 4096 && !list_reopened; ++step) {
                    const auto sequence = drive();
                    if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x9dcb) {
                        mouse.buttons = 0;
                        ega_runtime.set_millennium_dos_mouse_state(mouse);
                        list_released = true;
                    }
                    list_reopened = list_released && sequence.map_research_list
                        && sequence.next_instruction == 0x760f && sequence.next_target == 0x9ece;
                }
                if (!list_reopened) throw std::runtime_error("Research list did not reopen after F9");
                mouse = {112, 64, 0};
                ega_runtime.set_millennium_dos_mouse_state(mouse);
                bool row_hovered = false;
                for (unsigned step = 0; step < 4096 && !row_hovered; ++step) {
                    const auto sequence = drive();
                    if (sequence.next_instruction != 0x760f || sequence.next_target != 0x9ece) continue;
                    refresh();
                    row_hovered = word(0x9726) == 2 && word(0x972c) == 0x2838;
                }
                if (!row_hovered) throw std::runtime_error("Research project did not hover after F9");
                mouse.buttons = 1;
                ega_runtime.set_millennium_dos_mouse_state(mouse);
                bool reselected = false, redisplayed = false;
                for (unsigned step = 0; step < 32768 && !redisplayed; ++step) {
                    const auto sequence = drive();
                    if (sequence.next_instruction == 0x9edb) {
                        reselected = true;
                        mouse.buttons = 0;
                        ega_runtime.set_millennium_dos_mouse_state(mouse);
                    }
                    if (sequence.next_instruction == 0x7e53) {
                        refresh();
                        if (!reselected || word(0x12fa) != 29 || bytes[0x283f] != advanced_progress
                            || bytes[0x12ff] != advanced_progress)
                            throw std::runtime_error("Research progress was not preserved on reselection");
                    }
                    redisplayed = reselected && sequence.map_analysis_panel && sequence.analysis_phase == 8
                        && sequence.next_instruction == 0x7f6a;
                }
                if (!redisplayed) throw std::runtime_error("Updated Research analysis did not redisplay");
            }
            return;
        }
        bool released = false, rendered = false, dispatch_returned = false;
        for (unsigned step = 0; step < 4096; ++step) {
            const auto prior = ega_runtime.millennium_dos_native_process_checkpoint();
            if (ega_runtime.millennium_dos_sibm_sample_playback_active()) {
                const auto samples = ega_runtime.render_millennium_dos_sibm_sample_audio(10000);
                assert(samples && !samples->empty());
            }
            const auto drive = ega_runtime.drive_active_native_session(1);
            if (!drive.accepted() || !drive.error.empty())
                throw std::runtime_error("Analysis at " + std::to_string(prior && prior->post_gx_sequence
                    ? prior->post_gx_sequence->next_instruction : 0) + " " + drive.error);
            const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
            if (!current || !current->post_gx_sequence) continue;
            const auto& sequence = *current->post_gx_sequence;
            if (sequence.next_instruction == 0x76e8 && !released) {
                mouse.buttons = 0;
                ega_runtime.set_millennium_dos_mouse_state(mouse);
                released = true;
            }
            if (sequence.map_analysis_panel && sequence.analysis_phase == 8
                && sequence.next_instruction == 0x7f6a) {
                assert(released && before != frame());
                const auto view = ega_runtime.millennium_dos_f4_label_presentation();
                if (!view || view->selected_text.empty())
                    throw std::runtime_error("Analysis has no admitted visible text");
                // The freshly initialized first base record has zero at
                // $12cc+$2e. A saved or advanced game may take the short path.
                if (sequence.analysis_short || view->selected_text.size() != 1
                    || view->selected_text[0].text.id != "millennium.dos.analysis.none"
                    || view->analysis_digit_patch)
                    throw std::runtime_error("Fresh Moon Base analysis did not select the owned None branch");
                for (const auto& cell : view->selected_text) {
                    if (!cell.complete || !cell.transparent_background
                        || cell.background_pixels.size() != static_cast<std::size_t>(cell.width) * cell.height)
                        throw std::runtime_error("Analysis lacks complete owned text preimage");
                }
                rendered = true;
            }
            if (rendered && sequence.next_instruction == 0xd3d8) {
                if (sequence.map_analysis_panel || sequence.map_navigation)
                    throw std::runtime_error("Analysis dispatch retained its panel state");
                refresh();
                if (bytes[0x07d8] != 1 || bytes[0x75a9] != 0)
                    throw std::runtime_error("Analysis did not restore the map cursor and clear hover");
                dispatch_returned = true;
            }
            if (dispatch_returned && sequence.next_instruction == 0x760f) return;
        }
        throw std::runtime_error("Analysis did not return to map input");
    };
    if (std::getenv("EON_TEST_EGA_BASE_VIEW_ENTRY") || std::getenv("EON_TEST_EGA_MAP_ANALYSIS") || std::getenv("EON_TEST_EGA_MAP_RESEARCH_OBJECT")
        || std::getenv("EON_TEST_EGA_MAP_RESEARCH_LIST")
        || std::getenv("EON_TEST_EGA_MAP_RESEARCH_PANEL")) {
        run_research(false);
        return;
    }
    for (const auto offset : rectangles) {
        if (offset + 7U >= bytes.size() || !bytes[offset] || !bytes[offset + 1U]
            || !bytes[offset + 2U] || !bytes[offset + 3U] || bytes[offset + 5U] != 5
            || word(offset + 6U) != 0x79fa) continue;
        for (unsigned y = 8; y < 188 && !point; ++y)
            for (unsigned x = 0; x < 80 && !point; ++x) {
                if (!contains(offset, x, y)) continue;
                const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                    [&](unsigned candidate) { return contains(candidate, x, y); });
                if (hit != rectangles.end() && *hit == offset)
                    point = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                        static_cast<std::uint16_t>(y), 0};
            }
    }
    if (!point) {
        std::string details = "No reachable map stream-5 rectangle, candidates";
        for (const auto offset : rectangles) {
            if (word(offset + 6U) == 0x79fa && bytes[offset + 5U] == 5) {
                details += " " + std::to_string(offset) + "/"
                    + (bytes[offset] && bytes[offset + 1U] && bytes[offset + 2U] && bytes[offset + 3U]
                        ? std::to_string(*bytes[offset]) + "," + std::to_string(*bytes[offset + 1U])
                            + "," + std::to_string(*bytes[offset + 2U]) + "," + std::to_string(*bytes[offset + 3U])
                        : "unknown");
            }
        }
        throw std::runtime_error(details);
    }
    ega_runtime.set_millennium_dos_mouse_state(*point);
    bool hovered = false;
    unsigned matching_idle_count = 0;
    for (unsigned step = 0; step < 4096; ++step) {
        const auto before = ega_runtime.millennium_dos_native_process_checkpoint();
        const auto drive = ega_runtime.drive_active_native_session(1);
        if (!drive.accepted() || !drive.boundary_reached || !drive.error.empty())
            throw std::runtime_error("EGA map hover at "
                + std::to_string(before && before->post_gx_sequence
                    ? before->post_gx_sequence->next_instruction : 0) + " " + drive.error);
        const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
        if (current && current->post_gx_sequence && current->post_gx_sequence->next_instruction == 0x760f
            && current->post_gx_sequence->next_target == 0x7610) {
            const auto state = ega_runtime.native_runtime_memory_checkpoint();
            assert(state);
            unsigned target = 0;
            unsigned x = 0, y = 0;
            for (const auto& cell : state->initialized_bytes)
                if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == cs) {
                    if (cell.location.offset == 0x75aa) target |= cell.value;
                    if (cell.location.offset == 0x75ab) target |= static_cast<unsigned>(cell.value) << 8U;
                    if (cell.location.offset == 0x07da) x |= cell.value;
                    if (cell.location.offset == 0x07db) x |= static_cast<unsigned>(cell.value) << 8U;
                    if (cell.location.offset == 0x07dc) y |= cell.value;
                    if (cell.location.offset == 0x07dd) y |= static_cast<unsigned>(cell.value) << 8U;
                }
            if (x == point->x / 2U && y == point->y) ++matching_idle_count;
            if (target && matching_idle_count >= 2) { hovered = true; break; }
        }
    }
    assert(hovered);
    point->buttons = 1;
    ega_runtime.set_millennium_dos_mouse_state(*point);
    const auto click = ega_runtime.drive_active_native_session(1);
    assert(click.accepted() && click.boundary_reached && click.error.empty());
    const auto action = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(action && action->post_gx_sequence && action->post_gx_sequence->next_instruction == 0x76dc
        && action->post_gx_sequence->next_target == 0x0bd7 && action->post_gx_sequence->cx);
    if (action->post_gx_sequence->cx != 0x79fa)
        throw std::runtime_error("EGA map selected action " + std::to_string(action->post_gx_sequence->cx));
    bool sound_requested = false;
    for (unsigned step = 0; step < 8; ++step) {
        const auto drive = ega_runtime.drive_active_native_session(1);
        if (!drive.accepted() || !drive.boundary_reached || !drive.error.empty())
            throw std::runtime_error("EGA map action " + drive.error);
        const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
        if (current && current->post_gx_sequence
            && current->post_gx_sequence->next_instruction == 0xcf98
            && current->post_gx_sequence->next_target == 0x95) {
            assert(current->post_gx_sequence->cx == 0x79fa);
            sound_requested = true;
            break;
        }
    }
    if (!sound_requested) {
        const auto stopped = ega_runtime.millennium_dos_native_process_checkpoint();
        throw std::runtime_error("EGA map dispatch stopped at "
            + std::to_string(stopped && stopped->post_gx_sequence
                ? stopped->post_gx_sequence->next_instruction : 0) + " target "
            + std::to_string(stopped && stopped->post_gx_sequence
                ? stopped->post_gx_sequence->next_target : 0));
    }
    const auto start_sound = ega_runtime.drive_active_native_session(1);
    if (!start_sound.accepted() || !start_sound.error.empty())
        throw std::runtime_error("EGA map sound admission " + start_sound.error);
    assert(ega_runtime.millennium_dos_sibm_sample_playback_active());
    const auto first_sample = ega_runtime.render_millennium_dos_sibm_sample_audio(1);
    assert(first_sample && first_sample->size() == 1);
    const auto remainder = ega_runtime.render_millennium_dos_sibm_sample_audio(10000);
    assert(remainder && !remainder->empty()
        && !ega_runtime.millennium_dos_sibm_sample_playback_active());
    bool dispatched = false;
    for (unsigned step = 0; step < 8; ++step) {
        const auto drive = ega_runtime.drive_active_native_session(1);
        if (!drive.accepted() || !drive.error.empty())
            throw std::runtime_error("EGA map sound completion " + drive.error);
        const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
        if (current && current->post_gx_sequence
            && current->post_gx_sequence->next_instruction == 0x76e8
            && current->post_gx_sequence->next_target == 0x79fa) {
            dispatched = true;
            break;
        }
    }
    assert(dispatched);
    // Release the physical button and require the selected source stream to
    // finish drawing and return to the map's input loop.
    point->buttons = 0;
    ega_runtime.set_millennium_dos_mouse_state(*point);
    bool returned_to_map = false;
    bool visible_sprite_change = false;
    std::optional<std::vector<std::uint8_t>> before_sprite;
    const auto visible_frame = [&]() {
        const auto memory = ega_runtime.native_runtime_memory_checkpoint();
        const auto palette = ega_runtime.millennium_dos_ega_presentation_state();
        assert(memory && palette);
        std::string error;
        auto pixels = eon::millennium_dos_ega_planar_overlay_rgba(*memory, palette->palette, error);
        if (!pixels) throw std::runtime_error("EGA frame composition " + error);
        return *pixels;
    };
    std::string return_trace;
    std::optional<std::tuple<unsigned, unsigned, unsigned>> trace_step;
    std::optional<MapProgress> last_return_step;
    unsigned stalled_return_steps = 0;
    for (unsigned step = 0; step < 4096; ++step) {
        const auto before = ega_runtime.millennium_dos_native_process_checkpoint();
        if (before && before->post_gx_sequence) {
            const auto& sequence = *before->post_gx_sequence;
            if (sequence.next_instruction == 0x7943 && !before_sprite)
                before_sprite = visible_frame();
            const MapProgress progress{sequence.next_instruction, sequence.next_target,
                sequence.helper_segment, sequence.helper_offset, sequence.remaining,
                sequence.status_panel_init_phase, sequence.map_hover_phase,
                sequence.special_text_phase, sequence.special_text_remaining, sequence.stream_call_depth,
                ega_runtime.native_runtime_memory_revision()};
            stalled_return_steps = last_return_step == progress ? stalled_return_steps + 1U : 0U;
            last_return_step = progress;
            if (stalled_return_steps > 16)
                throw std::runtime_error("EGA map return stalled at "
                    + std::to_string(sequence.next_instruction));
        }
        const auto drive = ega_runtime.drive_active_native_session(1);
        if (!drive.accepted() || !drive.boundary_reached || !drive.error.empty())
            throw std::runtime_error("EGA map return at "
                + std::to_string(before && before->post_gx_sequence
                    ? before->post_gx_sequence->next_instruction : 0) + " " + drive.error);
        const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
        if (!current || !current->post_gx_sequence) continue;
        const auto& sequence = *current->post_gx_sequence;
        const auto step_id = std::tuple{static_cast<unsigned>(sequence.next_instruction),
            static_cast<unsigned>(sequence.next_target), static_cast<unsigned>(sequence.ax)};
        if (trace_step != step_id && return_trace.size() < 3000) {
            return_trace += " " + std::to_string(sequence.next_instruction) + "/"
                + std::to_string(sequence.next_target) + "/" + std::to_string(sequence.ax);
            trace_step = step_id;
        }
        if (sequence.next_instruction == 0x7985 && before_sprite && !visible_sprite_change) {
            const auto after_sprite = visible_frame();
            assert(after_sprite.size() == before_sprite->size());
            for (std::size_t i = 0; i + 3 < after_sprite.size(); i += 4)
                if (after_sprite[i + 3] && !std::equal(after_sprite.begin() + i,
                    after_sprite.begin() + i + 4, before_sprite->begin() + i)) {
                    visible_sprite_change = true;
                    break;
                }
        }
        if (sequence.next_instruction == 0x760f && sequence.next_target == 0x7610) {
            returned_to_map = true;
            break;
        }
    }
    if (!returned_to_map || !visible_sprite_change) {
        const auto stopped = ega_runtime.millennium_dos_native_process_checkpoint();
        throw std::runtime_error("EGA map action did not draw and return at "
            + std::to_string(stopped && stopped->post_gx_sequence
                ? stopped->post_gx_sequence->next_instruction : 0) + return_trace);
    }

    // Choose the next selector from the live hit-test order. The original
    // updates the context only when the hovered action changes.
    const auto refresh_map = [&]() {
        const auto state = ega_runtime.native_runtime_memory_checkpoint();
        assert(state);
        bytes.fill(std::nullopt);
        for (const auto& cell : state->initialized_bytes)
            if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                && cell.location.segment == cs && cell.location.offset < bytes.size())
                bytes[cell.location.offset] = cell.value;
        rectangles.clear();
        if (bytes[0xda3a] && !*bytes[0xda3a]) append_rectangles(0x2fbf, 10);
        if (const auto base = word(0x75a6); base && bytes[0x75a8])
            append_rectangles(*base, *bytes[0x75a8]);
        if (const auto base = word(0x75ac); base && bytes[0x75ae])
            append_rectangles(*base, *bytes[0x75ae]);
    };
    const auto drive_map = [&]() {
        if (ega_runtime.millennium_dos_sibm_sample_playback_active()) {
            const auto samples = ega_runtime.render_millennium_dos_sibm_sample_audio(10000);
            assert(samples && !samples->empty());
        }
        const auto drive = ega_runtime.drive_active_native_session(1);
        if (!drive.accepted() || !drive.error.empty())
            throw std::runtime_error("Map continuation " + drive.error);
        const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(current && current->post_gx_sequence);
        return *current->post_gx_sequence;
    };
    const auto try_research_object = [&]() {
        refresh_map();
        if (word(0x75ac) != 0x31c7) return false;
        std::optional<eon::MillenniumDosMouseState> destination, empty;
        unsigned action = 0xff, context = 0xff;
        for (unsigned y = 8; y < 188 && !destination; ++y)
            for (unsigned x = 0; x < 80 && !destination; ++x) {
                const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                    [&](unsigned offset) { return contains(offset, x, y); });
                const eon::MillenniumDosMouseState point{static_cast<std::uint16_t>(x * 8U),
                    static_cast<std::uint16_t>(y), 0};
                if (hit == rectangles.end()) { if (!empty) empty = point; continue; }
                if (word(*hit + 6U) == 0xaf50 && bytes[*hit + 4U] == 0x47 && bytes[*hit + 5U]) {
                    destination = point; action = *bytes[*hit + 4U]; context = *bytes[*hit + 5U];
                }
            }
        if (!destination) return false;
        for (unsigned y = 8; y < 188 && !empty; ++y)
            for (unsigned x = 0; x < 80 && !empty; ++x)
                if (std::none_of(rectangles.begin(), rectangles.end(),
                        [&](unsigned offset) { return contains(offset, x, y); }))
                    empty = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                        static_cast<std::uint16_t>(y), 0};
        if (!empty) throw std::runtime_error("Research object map has no empty hover point");
        const auto hover = [&](eon::MillenniumDosMouseState point, unsigned expected) {
            ega_runtime.set_millennium_dos_mouse_state(point);
            for (unsigned step = 0; step < 4096; ++step) {
                if (drive_map().next_instruction != 0x760f) continue;
                refresh_map();
                if (word(0x07da) == point.x / 2U && word(0x07dc) == point.y
                    && bytes[0x75a9] == expected && (!expected || bytes[0xda13] == context)) return;
            }
            throw std::runtime_error("Research object map hover did not reach its source record");
        };
        hover(*empty, 0); hover(*destination, action);
        destination->buttons = 1;
        ega_runtime.set_millennium_dos_mouse_state(*destination);
        bool selected = false, cleared = false, icon = false;
        for (unsigned step = 0; step < 4096 && !icon; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0xaf50) {
                selected = true; destination->buttons = 0;
                ega_runtime.set_millennium_dos_mouse_state(*destination);
            }
            cleared |= selected && sequence.next_instruction == 0xaf71 && sequence.next_target == 0xae3a;
            icon = cleared && sequence.next_instruction == 0xae40 && sequence.next_target == 0x5b1f
                && sequence.ax == 0x71;
        }
        if (!icon) throw std::runtime_error("Research object map did not reach the icon call");
        return true;
    };
    const auto click_context = [&](unsigned group, unsigned context, bool panel) {
        refresh_map();
        assert(bytes[0xda06] == group);
        std::optional<eon::MillenniumDosMouseState> destination, empty;
        unsigned action = 0xff;
        for (unsigned y = 8; y < 188 && !destination; ++y)
            for (unsigned x = 0; x < 80 && !destination; ++x) {
                const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                    [&](unsigned offset) { return contains(offset, x, y); });
                if (hit == rectangles.end()) {
                    if (!empty) empty = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                        static_cast<std::uint16_t>(y), 0};
                    continue;
                }
                const unsigned offset = *hit;
                if (word(offset + 6U) == 0x79fa && bytes[offset + 5U] == context && bytes[offset + 4U]) {
                    destination = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                        static_cast<std::uint16_t>(y), 0};
                    action = *bytes[offset + 4U];
                }
            }
        // Find an empty point independently if the target appeared first.
        for (unsigned y = 8; y < 188 && !empty; ++y)
            for (unsigned x = 0; x < 80 && !empty; ++x)
                if (std::none_of(rectangles.begin(), rectangles.end(),
                        [&](unsigned offset) { return contains(offset, x, y); }))
                    empty = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                        static_cast<std::uint16_t>(y), 0};
        if (!destination || !empty) throw std::runtime_error("Map context is not reachable");
        const auto hover = [&](const eon::MillenniumDosMouseState point, unsigned expected) {
            ega_runtime.set_millennium_dos_mouse_state(point);
            for (unsigned step = 0; step < 4096; ++step) {
                const auto sequence = drive_map();
                if (sequence.next_instruction != 0x760f) continue;
                refresh_map();
                if (word(0x07da) == point.x / 2U && word(0x07dc) == point.y
                    && bytes[0x75a9] == expected
                    && (!expected || bytes[0xda13] == context)) return;
            }
            throw std::runtime_error("Map hover did not reach expected context");
        };
        hover(*empty, 0);
        hover(*destination, action);
        destination->buttons = 1;
        ega_runtime.set_millennium_dos_mouse_state(*destination);
        bool selected = false, panel_polled = false, released = false;
        for (unsigned step = 0; step < 4096; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction == (panel ? 0x7728 : 0x7948)
                || (!panel && sequence.next_instruction == 0x7a67)) selected = true;
            if (panel && sequence.next_instruction == 0x7782) panel_polled = true;
            if (!released && (panel ? panel_polled : sequence.next_instruction == 0x76e9)) {
                destination->buttons = 0;
                ega_runtime.set_millennium_dos_mouse_state(*destination);
                released = true;
            }
            if (selected && released && sequence.next_instruction == 0x760f
                && (!panel || panel_polled)) return;
        }
        throw std::runtime_error("Map click did not return to input");
    };
    if (std::getenv("EON_TEST_EGA_FILE_PANEL_INPUT") || std::getenv("EON_TEST_EGA_FILE_SLOT_LOAD")
        || std::getenv("EON_TEST_EGA_FILE_SLOT_LOAD_MISSING")
        || std::getenv("EON_TEST_EGA_FILE_SLOT_ROUNDTRIP")
        || std::getenv("EON_TEST_EGA_FILE_SLOT_SAVE")
        || std::getenv("EON_TEST_EGA_FILE_SLOT_SAVE_BOUNDARY")) {
        refresh_map();
        const auto describe_panel_state = [&]() {
            refresh_map();
            std::string state;
            for (const unsigned at : {0xda3aU, 0x75a9U, 0xda13U, 0x75aaU, 0x75abU,
                                      0xa19eU, 0xa19fU, 0x07d8U, 0x07d9U, 0x07f9U})
                state += " " + std::to_string(at) + "="
                    + (bytes[at] ? std::to_string(*bytes[at]) : "unowned");
            return state;
        };
        const auto open_file_panel = [&]() {
        refresh_map();
        std::optional<eon::MillenniumDosMouseState> panel, empty;
        for (unsigned y = 8; y < 188 && (!panel || !empty); ++y)
            for (unsigned x = 0; x < 80 && (!panel || !empty); ++x) {
                const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                    [&](unsigned offset) { return contains(offset, x, y); });
                const eon::MillenniumDosMouseState point{static_cast<std::uint16_t>(x * 8U),
                    static_cast<std::uint16_t>(y), 0};
                if (hit == rectangles.end()) { if (!empty) empty = point; }
                else if (word(*hit + 6U) == 0x7415 && !panel) panel = point;
            }
        if (!panel || !empty)
            throw std::runtime_error("File panel callback is not reachable" + describe_panel_state());
        const auto hover = [&](const eon::MillenniumDosMouseState point, bool selected) {
            ega_runtime.set_millennium_dos_mouse_state(point);
            for (unsigned step = 0; step < 4096; ++step) {
                const auto sequence = drive_map();
                if (sequence.next_instruction != 0x760f) continue;
                refresh_map();
                if (word(0x07da) == point.x / 2U && word(0x07dc) == point.y
                    && (selected ? bytes[0x75a9] == 0x35 && bytes[0xda13] == 5
                                     && bytes[0x75aa] == 0x15 && bytes[0x75ab] == 0x74
                                 : bytes[0x75a9] == 0)) return;
            }
            throw std::runtime_error("File panel hover was not reached" + describe_panel_state());
        };
        hover(*empty, false); hover(*panel, true);
        panel->buttons = 1;
        ega_runtime.set_millennium_dos_mouse_state(*panel);
        bool entered = false, rendered = false, active = false, returned = false;
        std::string trace;
        std::pair<unsigned, unsigned> last{0, 0};
        for (unsigned step = 0; step < 4096 && !returned; ++step) {
            const auto sequence = drive_map();
            const auto location = std::pair{static_cast<unsigned>(sequence.next_instruction),
                static_cast<unsigned>(sequence.next_target)};
            if (location != last && trace.size() < 1500) {
                trace += " " + std::to_string(location.first) + "/" + std::to_string(location.second);
                last = location;
            }
            if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7415) {
                entered = true; panel->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*panel);
            }
            rendered |= entered && sequence.next_instruction == 0xca37 && !sequence.next_target;
            active |= rendered && sequence.next_instruction == 0x744d && sequence.next_target == 0x09fa;
            returned = active && sequence.next_instruction == 0x76e9 && sequence.next_target == 0x0b76;
        }
        if (!returned)
            throw std::runtime_error("Live file panel did not render, activate and return to dispatcher"
                + trace + describe_panel_state());
        refresh_map();
        if (word(0x75a6) != 0x3207 || bytes[0x75a8] != 12 || bytes[0x75ae] != 0)
            throw std::runtime_error("Live file panel did not install its owned hit list");
        bool cursor_return = false, status_return = false;
        for (unsigned step = 0; step < 4096 && !status_return; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction == 0xd3d8 && sequence.next_target == 0x7bcb
                && !sequence.map_navigation) {
                refresh_map();
                if (bytes[0x07d8] != 1)
                    throw std::runtime_error("File panel returned before its cursor became visible");
                cursor_return = true;
            }
            status_return = cursor_return
                && ((sequence.next_instruction == 0xd3db && sequence.next_target == 0x0f05)
                    || (sequence.next_instruction == 0x7be1
                        && (sequence.next_target == 0x7b72 || sequence.next_target == 0x7b7f)));
        }
        if (!status_return)
            throw std::runtime_error("File panel did not complete cursor and status return"
                + describe_panel_state());
        bool input_ready = false;
        for (unsigned step = 0; step < 8192 && !input_ready; ++step) {
            const auto sequence = drive_map();
            input_ready = sequence.next_instruction == 0x760f && sequence.next_target == 0x7610;
        }
        if (!input_ready) throw std::runtime_error("File panel did not return to map input");
        refresh_map();
        };
        open_file_panel();
        const bool round_trip = std::getenv("EON_TEST_EGA_FILE_SLOT_ROUNDTRIP") != nullptr;
        const char* missing_env = std::getenv("EON_TEST_EGA_FILE_SLOT_LOAD_MISSING");
        unsigned missing_slot = 0;
        if (missing_env) {
            const std::string value = missing_env;
            if (value != "2" && value != "3" && value != "4")
                throw std::runtime_error("Missing slot test requires slot 2, 3 or 4");
            missing_slot = static_cast<unsigned>(value[0] - '0');
        }
        bool test_load = std::getenv("EON_TEST_EGA_FILE_SLOT_LOAD") != nullptr || missing_slot || round_trip;
        if (test_load || std::getenv("EON_TEST_EGA_FILE_SLOT_SAVE") || std::getenv("EON_TEST_EGA_FILE_SLOT_SAVE_BOUNDARY")) {
          for (unsigned pass = 0; pass < (round_trip ? 3U : 1U); ++pass) {
            const unsigned callback = test_load ? 0x7519U : 0x7511U;
            std::optional<eon::MillenniumDosMouseState> slot;
            unsigned action = 0;
            const auto xmin = word(0x07e2), xmax = word(0x07e4);
            const auto ymin = word(0x07e6), ymax = word(0x07e8);
            if (!xmin || !xmax || !ymin || !ymax || *xmin > *xmax || *ymin > *ymax)
                throw std::runtime_error("File save slot lacks owned mouse bounds");
            // A sampled mouse position is clamped by $0ebb. Choose points
            // whose $75c8 grid coordinates survive that clamp unchanged.
            const unsigned first_x = (*xmin + 7U) / 8U, last_x = std::min(79U, *xmax / 8U);
            const unsigned first_y = *ymin, last_y = std::min(199U, *ymax);
            for (unsigned y = first_y; y <= last_y && !slot; ++y)
                for (unsigned x = first_x; x <= last_x && !slot; ++x) {
                    const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                        [&](unsigned offset) { return contains(offset, x, y); });
                    const eon::MillenniumDosMouseState point{static_cast<std::uint16_t>(x * 8U),
                        static_cast<std::uint16_t>(y), 0};
                    if (hit != rectangles.end() && word(*hit + 6U) == callback && bytes[*hit + 4U]
                        && *bytes[*hit + 4U] >= (test_load ? 0xf3 : 0xf7)
                        && *bytes[*hit + 4U] <= (test_load ? 0xf6 : 0xfa)
                        && (!round_trip ? (!test_load || *bytes[*hit + 4U] == 0xf2U + (missing_slot ? missing_slot : 1U))
                            : *bytes[*hit + 4U] == (pass == 0 ? 0xf3 : pass == 1 ? 0xf8 : 0xf4))) {
                        slot = point; action = *bytes[*hit + 4U];
                    }
                }
            if (!slot) {
                std::string details = " bounds=" + std::to_string(*xmin) + ".." + std::to_string(*xmax)
                    + "," + std::to_string(*ymin) + ".." + std::to_string(*ymax)
                    + " list=" + std::to_string(word(0x75a6).value_or(0xffff))
                    + "/" + std::to_string(bytes[0x75a8].value_or(0xff))
                    + " map=" + std::to_string(bytes[0xda3a].value_or(0xff))
                    + " slot=" + std::to_string(slot.has_value());
                for (unsigned at = 0x323f; at <= 0x3257; at += 8) {
                    details += " record=" + std::to_string(at) + " callback="
                        + std::to_string(word(at + 6U).value_or(0xffff))
                        + " action=" + std::to_string(bytes[at + 4U].value_or(0xff));
                    if (bytes[at] && bytes[at + 2U]) {
                        const unsigned x = *bytes[at], y = *bytes[at + 2U];
                        const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                            [&](unsigned offset) { return contains(offset, x, y); });
                        details += " origin=" + std::to_string(x) + "," + std::to_string(y)
                            + " first_hit=" + std::to_string(hit == rectangles.end() ? 0xffffU : *hit);
                    }
                }
                throw std::runtime_error("File save slot is unreachable" + details);
            }
            const auto hover_slot = [&](eon::MillenniumDosMouseState point, unsigned expected) {
                ega_runtime.set_millennium_dos_mouse_state(point);
                for (unsigned step = 0; step < 4096; ++step) {
                    if (drive_map().next_instruction != 0x760f) continue;
                    refresh_map();
                    if (word(0x07da) == point.x / 2U && word(0x07dc) == point.y
                        && bytes[0x75a9] == expected && (!expected || word(0x75aa) == callback)) return;
                }
                refresh_map();
                throw std::runtime_error("File save slot hover was not reached expected="
                    + std::to_string(expected) + " point=" + std::to_string(point.x) + ","
                    + std::to_string(point.y) + " cursor="
                    + std::to_string(word(0x07da).value_or(0xffff)) + ","
                    + std::to_string(word(0x07dc).value_or(0xffff))
                    + " action=" + std::to_string(bytes[0x75a9].value_or(0xff))
                    + " callback=" + std::to_string(word(0x75aa).value_or(0xffff))
                    + describe_panel_state());
            };
            hover_slot(*slot, action);
            slot->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*slot);
            bool selected = false, loaded = false, saved = false, returned_to_status = false;
            bool failure = false, error_rectangle = false, error_text = false;
            bool close = false, input = false, key_down = false, panel_restart = false;
            unsigned input_polls = 0, reinit_phase = 0;
            std::string slot_trace;
            std::pair<unsigned, unsigned> last_slot_location{0xffff, 0xffff};
            for (unsigned step = 0; step < 8192 && !returned_to_status; ++step) {
                if (std::getenv("EON_TEST_EGA_FILE_SLOT_SAVE_BOUNDARY")) {
                    const auto before = ega_runtime.millennium_dos_native_process_checkpoint();
                    if (before && before->post_gx_sequence
                        && before->post_gx_sequence->next_instruction == 0xc6e2
                        && before->post_gx_sequence->next_target == 0x0557) {
                        assert(selected);
                        const auto state = ega_runtime.native_runtime_memory_checkpoint();
                        assert(state);
                        std::array<bool, 12> owned{};
                        for (const auto& cell : state->initialized_bytes)
                            if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                                && cell.location.segment == cs && cell.location.offset >= 0xdb48
                                && cell.location.offset <= 0xdb53)
                                owned[cell.location.offset - 0xdb48] = true;
                        const auto missing = std::find(owned.begin(), owned.end(), false);
                        if (missing == owned.end())
                            throw std::runtime_error("File save boundary changed; run strict completion test");
                        const auto index = static_cast<unsigned>(missing - owned.begin());
                        const auto revision = ega_runtime.native_runtime_memory_revision();
                        const auto rejected = ega_runtime.drive_active_native_session(1);
                        const auto after = ega_runtime.millennium_dos_native_process_checkpoint();
                        const std::string expected = "first missing stream byte "
                            + std::to_string(0x21efU + index) + " at " + std::to_string(cs)
                            + ":" + std::to_string(0xdb48U + index);
                        if (rejected.error.find(expected) == std::string::npos
                            || ega_runtime.native_runtime_memory_revision() != revision
                            || !after || !after->post_gx_sequence
                            || after->post_gx_sequence->next_instruction != 0xc6e2)
                            throw std::runtime_error("File save did not preserve the missing-state boundary "
                                + expected + " actual=" + rejected.error);
                        std::clog << "File save rejected at the owned-state boundary: " << expected << '\n';
                        return;
                    }
                }
                if (missing_slot) {
                    const auto before = ega_runtime.millennium_dos_native_process_checkpoint();
                    if (before && before->post_gx_sequence
                        && before->post_gx_sequence->next_instruction == 0xc672 && !key_down) {
                        if (input_polls++ > 0) {
                            slot->buttons = 1;
                            ega_runtime.set_millennium_dos_mouse_state(*slot);
                            key_down = true;
                        }
                    }
                }
                const auto sequence = drive_map();
                if (missing_slot) {
                    if (sequence.next_instruction == 0xc657 && !sequence.next_target) {
                        refresh_map();
                        failure = word(0xda00) == 2 && bytes[0xda13] == missing_slot;
                    }
                    error_rectangle |= failure && sequence.next_instruction == 0xc668
                        && !sequence.next_target && sequence.ax == 0x18a;
                    if (error_rectangle && sequence.next_instruction == 0xc66f
                        && sequence.next_target == 0x0596) {
                        const auto view = ega_runtime.millennium_dos_f4_label_presentation();
                        error_text = view && std::ranges::any_of(view->selected_text, [](const auto& cell) {
                            return cell.complete && cell.text.id == "millennium.dos.file-panel.not-found";
                        });
                        close = true;
                    }
                    input |= close && sequence.next_instruction == 0xc672 && sequence.next_target == 0x0b9d;
                    if (input && key_down && sequence.next_instruction == 0xc980 && !sequence.next_target) {
                        slot->buttons = 0;
                        ega_runtime.set_millennium_dos_mouse_state(*slot);
                        key_down = false; panel_restart = true;
                    }
                    if (panel_restart) {
                        const std::array<std::pair<unsigned, unsigned>, 10> expected{{
                            {0xc980, 0}, {0xc989, 0x4d36}, {0xc98f, 0x4d36}, {0xc995, 0x0666},
                            {0xc9a4, 0x0666}, {0xc9a9, 0x06cf}, {0xc9bb, 0x053a},
                            {0xca37, 0}, {0x76e9, 0x0b76}, {0xd3d8, 0x7bcb}}};
                        if (reinit_phase < expected.size()
                            && expected[reinit_phase] == std::pair{static_cast<unsigned>(sequence.next_instruction),
                                static_cast<unsigned>(sequence.next_target)}) ++reinit_phase;
                    }
                }
                const auto location = std::pair{static_cast<unsigned>(sequence.next_instruction),
                    static_cast<unsigned>(sequence.next_target)};
                if (location != last_slot_location && slot_trace.size() < 1400) {
                    slot_trace += " " + std::to_string(location.first) + "/" + std::to_string(location.second);
                    last_slot_location = location;
                }
                if (sequence.next_instruction == 0x76e8 && sequence.next_target == callback) {
                    selected = true; slot->buttons = 0;
                    ega_runtime.set_millennium_dos_mouse_state(*slot);
                }
                if (test_load && sequence.next_instruction == 0xc955 && sequence.next_target == 0x9cdd) {
                    refresh_map();
                    for (unsigned at = 0xdb48; at < 0xdb54; ++at)
                        if (!bytes[at]) throw std::runtime_error("File load did not initialize its saved tail");
                    loaded = true;
                }
                if (!saved && sequence.next_instruction == 0xc974 && !sequence.next_target) {
                    if (round_trip && !eon::MillenniumDosEonSlotFiles(slot_directory.path).read(2))
                        throw std::runtime_error("Live save did not persist its Eon slot");
                    saved = true;
                }
                returned_to_status = selected && (missing_slot ? panel_restart && reinit_phase == 10 : (!test_load || loaded))
                    && (!round_trip || test_load || saved)
                    && sequence.next_instruction == 0xd3d8
                    && sequence.next_target == 0x7bcb;
            }
            if (std::getenv("EON_TEST_EGA_FILE_SLOT_SAVE_BOUNDARY"))
                throw std::runtime_error("File save did not reach the expected missing-state boundary"
                    + std::string(" selected=") + std::to_string(selected)
                    + " returned=" + std::to_string(returned_to_status) + " trace=" + slot_trace
                    + describe_panel_state());
            if (!returned_to_status) throw std::runtime_error("File save slot did not return to status");
            if (missing_slot && (!failure || !error_rectangle || !error_text || !close || !input || !panel_restart))
                throw std::runtime_error("Missing file slot did not display and dismiss its not-found message: " + slot_trace);
            if (test_load && loaded && std::getenv("EON_TEST_EGA_ORIGINAL_SAVE_DAY")) {
                bool completed = false;
                const auto generation = ega_runtime.active_runtime_generation();
                const auto driver = ega_runtime.millennium_dos_int1c_driver_state();
                if (!generation || !driver) throw std::runtime_error("Loaded save has no timer driver");
                if (!driver->bios_initialized) {
                    const auto init = ega_runtime.initialize_millennium_dos_int1c_bios(generation, 0);
                    if (!init.accepted) throw std::runtime_error(init.error);
                }
                for (unsigned day = 0; day < 5 && !completed; ++day) {
                    bool idle = false;
                    eon::MillenniumDosPostGxSequenceCheckpoint last{};
                    for (unsigned step = 0; step < 8192 && !idle; ++step) {
                        const auto q = drive_map();
                        last = q;
                        idle = q.next_instruction == 0x760f && q.next_target == 0x7610;
                    }
                    if (!idle) throw std::runtime_error("Loaded day did not return to map input day="
                        + std::to_string(day) + " ip=" + std::to_string(last.next_instruction)
                        + " target=" + std::to_string(last.next_target)
                        + " selector_one=" + std::to_string(last.status_update_selector_one));
                    refresh_map();
                    std::optional<eon::MillenniumDosMouseState> calendar, blank;
                    for (unsigned y = 8; y < 188 && (!calendar || !blank); ++y)
                        for (unsigned x = 0; x < 80 && (!calendar || !blank); ++x) {
                            if (x * 8U < word(0x07e2).value_or(0) || x * 8U > word(0x07e4).value_or(0xffff)
                                || y < word(0x07e6).value_or(0) || y > word(0x07e8).value_or(0xffff)) continue;
                            const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                                [&](unsigned r) { return contains(r, x, y); });
                            const eon::MillenniumDosMouseState point{static_cast<std::uint16_t>(x * 8U),
                                static_cast<std::uint16_t>(y), 0};
                            if (hit == rectangles.end()) blank = point;
                            else if (word(*hit + 6U) == 0x7384) calendar = point;
                        }
                    if (!calendar || !blank) throw std::runtime_error("Loaded save has no calendar target");
                    const auto hover = [&](eon::MillenniumDosMouseState point, bool selected) {
                        ega_runtime.set_millennium_dos_mouse_state(point);
                        for (unsigned step = 0; step < 4096; ++step) {
                            if (drive_map().next_instruction != 0x760f) continue;
                            refresh_map();
                            if (word(0x07da) == point.x / 2U && word(0x07dc) == point.y
                                && (selected ? word(0x75aa) == 0x7384 : bytes[0x75a9] == 0)) return;
                        }
                        throw std::runtime_error("Loaded calendar hover failed");
                    };
                    hover(*blank, false); hover(*calendar, true);
                    calendar->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*calendar);
                    bool entered = false, delivered = false;
                    for (unsigned step = 0; step < 32768 && !delivered; ++step) {
                        const auto q = drive_map();
                        entered |= q.next_instruction == 0x76e8 && q.next_target == 0x7384;
                        if (entered && q.map_function_ten && q.next_instruction == 0x73cc && q.next_target == 0x7bcb) {
                            const auto tick = ega_runtime.deliver_millennium_dos_int1c(generation, ++total_delivery);
                            if (!tick.accepted) throw std::runtime_error(tick.error);
                            if (tick.callback && tick.callback != 0x4fbb)
                                throw std::runtime_error("Loaded calendar dispatched an unexpected callback");
                            delivered = tick.callback == 0x4fbb;
                        }
                    }
                    if (!delivered) throw std::runtime_error("Loaded calendar did not deliver a day");
                    calendar->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*calendar);
                    refresh_map();
                    const auto project = word(0x1302);
                    if (!project || *project != 0xc5) throw std::runtime_error("Loaded secondary selection differs");
                    const unsigned record = 0x281bU + *project;
                    const auto progress = bytes[record + 6U], rate = bytes[record + 0x18U];
                    const auto fraction = bytes[record + 0x19U];
                    if (!progress || !rate || !fraction || *progress >= 100)
                        throw std::runtime_error("Loaded secondary day has no pending work");
                    const unsigned sum = static_cast<unsigned>(*rate) * 24U + *fraction;
                    const unsigned expected = std::min(100U, static_cast<unsigned>(*progress) + (sum >> 8U));
                    bool clocked = false;
                    for (unsigned step = 0; step < 8192 && !clocked; ++step) {
                        const auto q = drive_map();
                        clocked = q.next_instruction == 0x88a5 || (q.next_instruction == 0x7b8f && q.next_target == 0xa144);
                    }
                    if (!clocked) throw std::runtime_error("Loaded calendar did not clock Research");
                    refresh_map();
                    if (bytes[record + 0x19U] != static_cast<std::uint8_t>(sum)
                        || bytes[record + 6U] != expected || bytes[0x1306] != expected)
                        throw std::runtime_error("Loaded daily secondary clock differs");
                    if (expected == 100) {
                        (void)drive_map(); // Service the completion and resume the status pass.
                        refresh_map();
                        if (bytes[0x134a] != 1 || !(bytes[0xdb19].value_or(0) & 0x80)
                            || bytes[0x1306] != 100) throw std::runtime_error("Loaded kind-seven completion differs");
                        bool returned = false, bulletin = false, acknowledged = false, rendered = false;
                        for (unsigned step = 0; step < 32768 && !returned; ++step) {
                            const auto q = drive_map();
                            returned = q.next_instruction == 0x760f && q.next_target == 0x7610;
                            bulletin |= q.busy_bulletin_active && q.next_instruction == 0xbe3c;
                            if (q.busy_bulletin_active && q.next_instruction == 0x73f4
                                && q.busy_bulletin_wait_phase == 2 && !acknowledged) {
                                const auto view = ega_runtime.millennium_dos_f4_label_presentation();
                                if (view) {
                                    bool solar = false, orbit = false, research = false;
                                    for (const auto& cell : view->selected_text) {
                                        solar |= cell.complete && cell.text.id == "millennium.dos.solar-generator.name";
                                        orbit |= cell.complete && cell.text.id == "millennium.dos.f5.orbit-achieved";
                                        research |= cell.complete && cell.text.id == "millennium.dos.f5.research-complete";
                                    }
                                    rendered = solar && orbit && research;
                                }
                                blank->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*blank);
                            }
                            if (q.busy_bulletin_active && q.next_instruction == 0x73fe) {
                                acknowledged = true;
                                blank->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*blank);
                            }
                        }
                        if (!returned || !bulletin || !rendered || !acknowledged)
                            throw std::runtime_error("Completed research did not display and dismiss its busy bulletin");
                        refresh_map();
                        if (bytes[record + 6U] != 100 || bytes[0x1306] != 100 || bytes[0x134a] != 1)
                            throw std::runtime_error("Completed research changed on return to map");
                        completed = true;
                    }
                }
                if (!completed) throw std::runtime_error("Loaded secondary did not complete in five days");
                std::clog << "Loaded original slot I completed kind-seven Research through real calendar input\n";
                return;
            }
            if (test_load && loaded && std::getenv("EON_TEST_EGA_ORIGINAL_SAVE_HOUR")) {
                bool ready = false;
                for (unsigned step = 0; step < 8192 && !ready; ++step) {
                    const auto q = drive_map();
                    ready = q.next_instruction == 0x760f && q.next_target == 0x7610;
                }
                if (!ready) throw std::runtime_error("Loaded save did not return to map input");
                refresh_map();
                std::optional<eon::MillenniumDosMouseState> time, blank;
                for (unsigned y = 8; y < 188 && (!time || !blank); ++y)
                    for (unsigned x = 0; x < 80 && (!time || !blank); ++x) {
                        if (x * 8U < word(0x07e2).value_or(0) || x * 8U > word(0x07e4).value_or(0xffff)
                            || y < word(0x07e6).value_or(0) || y > word(0x07e8).value_or(0xffff)) continue;
                        const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                            [&](unsigned r) { return contains(r, x, y); });
                        const eon::MillenniumDosMouseState point{static_cast<std::uint16_t>(x * 8U),
                            static_cast<std::uint16_t>(y), 0};
                        if (hit == rectangles.end()) blank = point;
                        else if (word(*hit + 6U) == 0x7339) time = point;
                    }
                if (!time || !blank) throw std::runtime_error("Loaded save has no reachable Time target");
                const auto hover_time = [&](eon::MillenniumDosMouseState point, bool selected) {
                    ega_runtime.set_millennium_dos_mouse_state(point);
                    for (unsigned step = 0; step < 4096; ++step) {
                        if (drive_map().next_instruction != 0x760f) continue;
                        refresh_map();
                        if (word(0x07da) == point.x / 2U && word(0x07dc) == point.y
                            && (selected ? word(0x75aa) == 0x7339 : bytes[0x75a9] == 0)) return;
                    }
                    throw std::runtime_error("Loaded save Time hover failed selected=" + std::to_string(selected)
                        + " point=" + std::to_string(point.x) + "," + std::to_string(point.y)
                        + " cursor=" + std::to_string(word(0x07da).value_or(65535)) + ","
                        + std::to_string(word(0x07dc).value_or(65535))
                        + " callback=" + std::to_string(word(0x75aa).value_or(65535))
                        + " action=" + std::to_string(bytes[0x75a9].value_or(255)));
                };
                bool secondary_advanced = false;
                for (unsigned hour_step = 0; hour_step < 3 && !secondary_advanced; ++hour_step) {
                    if (hour_step) {
                        bool idle = false;
                        for (unsigned step = 0; step < 8192 && !idle; ++step) {
                            const auto q = drive_map();
                            idle = q.next_instruction == 0x760f && q.next_target == 0x7610;
                        }
                        if (!idle) throw std::runtime_error("Loaded Research did not return to map input");
                    }
                    time->buttons = 0;
                    hover_time(*blank, false); hover_time(*time, true);
                    time->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*time);
                    bool entered = false, delivered = false;
                    unsigned waits = 0, deliveries = 0;
                    eon::MillenniumDosPostGxSequenceCheckpoint last{};
                    const auto generation = ega_runtime.active_runtime_generation();
                    const auto driver = ega_runtime.millennium_dos_int1c_driver_state();
                    if (!generation || !driver) throw std::runtime_error("Loaded save has no timer driver");
                    if (!driver->bios_initialized) {
                        const auto init = ega_runtime.initialize_millennium_dos_int1c_bios(generation, 0);
                        if (!init.accepted) throw std::runtime_error(init.error);
                    }
                    for (unsigned step = 0; step < 32768 && !delivered; ++step) {
                        const auto q = drive_map();
                        last = q;
                        if (q.next_instruction == 0x76e8 && q.next_target == 0x7339) {
                            entered = true;
                        }
                        if (q.next_instruction == 0x73cc) ++waits;
                        if (entered && q.next_instruction == 0x73cc && q.next_target == 0x7bcb
                            && q.map_function_nine) {
                            const auto tick = ega_runtime.deliver_millennium_dos_int1c(generation, ++total_delivery);
                            if (!tick.accepted) throw std::runtime_error(tick.error);
                            ++deliveries;
                            if (tick.callback && tick.callback != 0x4fc4)
                                throw std::runtime_error("Loaded save dispatched an unexpected Time callback");
                            delivered = tick.callback == 0x4fc4;
                        }
                        if (delivered && q.next_instruction == 0x73d2) {
                            time->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*time);
                        }
                    }
                    if (!delivered) throw std::runtime_error("Loaded save did not deliver an hour tick entered="
                        + std::to_string(entered) + " waits=" + std::to_string(waits)
                        + " deliveries=" + std::to_string(deliveries) + " ip=" + std::to_string(last.next_instruction)
                        + " target=" + std::to_string(last.next_target) + " f9=" + std::to_string(last.map_function_nine));
                    refresh_map();
                    const auto project = word(0x12fa);
                    if (!project || *project < 1 || (*project - 1U) % 0x1cU
                        || (*project - 1U) / 0x1cU >= 23) throw std::runtime_error("Loaded project offset differs");
                    const unsigned record = 0x281bU + *project;
                    const auto progress = bytes[record + 7U], flags = bytes[record + 1U];
                    const auto rate = bytes[record + 0x18U], fraction = bytes[record + 0x19U];
                    if (!progress || !flags || !rate || !fraction)
                        throw std::runtime_error("Loaded project lacks an ordinary clock step");
                    const unsigned sum = (*progress && !(*flags & 0x40U) ? *rate : 0U) + *fraction;
                    if (*progress == 99 && sum > 255U)
                        throw std::runtime_error("Loaded project requires completion sound service");
                    bool advanced = false;
                    for (unsigned step = 0; step < 4096 && !advanced; ++step) {
                        const auto q = drive_map();
                        advanced = q.research_timer_phase == 2 && q.next_instruction == 0x8846;
                    }
                    if (!advanced) throw std::runtime_error("Loaded project did not complete its clock step");
                    refresh_map();
                    if (bytes[record + 0x19U] != static_cast<std::uint8_t>(sum)
                        || bytes[record + 7U] != static_cast<std::uint8_t>(*progress + (*progress < 100 && sum > 255U ? 1U : 0U)))
                        throw std::runtime_error("Loaded project clock differs from source arithmetic");
                    const auto second = word(0x1302);
                    if (!second || !*second || (*second - 1U) % 0x1cU
                        || (*second - 1U) / 0x1cU >= 23) throw std::runtime_error("Loaded secondary project differs");
                    const unsigned second_record = 0x281bU + *second;
                    const auto second_progress = bytes[second_record + 6U];
                    const auto second_rate = bytes[second_record + 0x18U];
                    const auto second_fraction = bytes[second_record + 0x19U];
                    if (!second_progress || !second_rate || !second_fraction || *second_progress >= 99
                        || bytes[0x1306] != *second_progress)
                        throw std::runtime_error("Loaded secondary project is not an ordinary clock step");
                    const unsigned second_sum = static_cast<unsigned>(*second_rate) + *second_fraction;
                    time->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*time);
                    (void)drive_map(); // $8846 processes the independently selected second event.
                    refresh_map();
                    if (bytes[second_record + 0x19U] != static_cast<std::uint8_t>(second_sum)
                        || bytes[second_record + 6U] != static_cast<std::uint8_t>(*second_progress + (second_sum > 255U ? 1U : 0U))
                        || bytes[0x1306] != bytes[second_record + 6U])
                        throw std::runtime_error("Loaded secondary clock differs from source arithmetic");
                    secondary_advanced = second_sum > 255U;
                }
                if (!secondary_advanced) throw std::runtime_error("Loaded secondary project did not advance");
                std::clog << "Loaded original slot I advanced a real secondary Research project\n";
                return;
            }
            if (test_load && loaded && std::getenv("EON_TEST_EGA_LOADED_RESEARCH")) {
                refresh_map();
                if (word(0x130a) != 33 || word(0x130c) != 229)
                    throw std::runtime_error("Reference load did not restore the owned resource stock");
                run_research(true);
                return;
            }
            if (round_trip && pass < 2) {
                bool ready = false;
                for (unsigned step = 0; step < 8192 && !ready; ++step) {
                    const auto sequence = drive_map();
                    ready = sequence.next_instruction == 0x760f && sequence.next_target == 0x7610;
                }
                if (!ready) throw std::runtime_error("Loaded file did not return to map input");
                // Discard the in-memory slot and reopen the Eon containers
                // before selecting the saved slot on the next pass.
                if (pass == 1) ega_runtime.configure_millennium_dos_save_directory(slot_directory.path);
                open_file_panel();
                if (pass == 1 && (!bytes[0xc646] || !*bytes[0xc646]
                    || !bytes[0xc647] || *bytes[0xc647] < 1 || *bytes[0xc647] > 12))
                    throw std::runtime_error("Saved session slot header was not displayed");
                test_load = pass == 1;
            }
          }
            return;
        }
        const auto initial_policy = bytes[0x0121];
        std::optional<eon::MillenniumDosMouseState> toggle;
        for (unsigned y = 8; y < 188 && !toggle; ++y)
            for (unsigned x = 0; x < 80 && !toggle; ++x) {
                const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                    [&](unsigned offset) { return contains(offset, x, y); });
                if (hit != rectangles.end() && *hit == 0x3207 && word(*hit + 6U) == 0x74ab)
                    toggle = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                        static_cast<std::uint16_t>(y), 0};
            }
        if (!initial_policy || !toggle) throw std::runtime_error("File panel toggle record is unreachable");
        ega_runtime.set_millennium_dos_mouse_state(*toggle);
        bool hovered = false;
        for (unsigned step = 0; step < 4096 && !hovered; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction != 0x760f) continue;
            refresh_map();
            hovered = word(0x75aa) == 0x74ab && bytes[0x75a9] == 0x8d && bytes[0xda13] == 0;
        }
        if (!hovered) throw std::runtime_error("File panel toggle did not hover");
        toggle->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*toggle);
        bool clicked = false, text_call = false, toggle_return = false;
        for (unsigned step = 0; step < 8192 && !toggle_return; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x74ab) {
                clicked = true; toggle->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*toggle);
            }
            text_call |= clicked && sequence.next_instruction == 0x74be && sequence.next_target == 0x0666;
            toggle_return = text_call && sequence.next_instruction == 0x76e9 && sequence.next_target == 0x0b76;
        }
        refresh_map();
        if (!toggle_return || bytes[0x0121] != ((*initial_policy & 1U) ^ 1U))
            throw std::runtime_error("File panel toggle did not return with the changed policy");
        return;
    }
    if (std::getenv("EON_TEST_EGA_MAP_RESEARCH_OBJECT") && try_research_object()) return;
    // Group 1 context 2 selects stream 2, which generates action 17.
    click_context(1, 2, false);

    // Choose a second, high-bit map entry from the current owned rectangles.
    // The selector is indexed by the current stream group and the hovered
    // rectangle's context byte.
    const auto high_memory = ega_runtime.native_runtime_memory_checkpoint();
    assert(high_memory);
    bytes.fill(std::nullopt);
    for (const auto& cell : high_memory->initialized_bytes)
        if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
            && cell.location.segment == cs && cell.location.offset < bytes.size())
            bytes[cell.location.offset] = cell.value;
    rectangles.clear();
    if (bytes[0xda3a] && !*bytes[0xda3a]) append_rectangles(0x2fbf, 10);
    if (const auto base = word(0x75a6); base && bytes[0x75a8])
        append_rectangles(*base, *bytes[0x75a8]);
    if (const auto base = word(0x75ac); base && bytes[0x75ae])
        append_rectangles(*base, *bytes[0x75ae]);
    std::optional<eon::MillenniumDosMouseState> high_point;
    unsigned high_context = 0;
    for (const auto offset : rectangles) {
        if (offset + 7U >= bytes.size() || !bytes[offset + 4U] || !bytes[offset + 5U]
            || word(offset + 6U) != 0x79fa) continue;
        if (!bytes[0xda06]) continue;
        const auto group = *bytes[0xda06], index = *bytes[offset + 5U];
        if (group >= 9 || index >= 10) continue;
        const auto selector = bytes[0x79a0U + group * 10U + index];
        if (!selector || *selector < 0x80 || *selector > 0xa5) continue;
        for (unsigned y = 8; y < 188 && !high_point; ++y)
            for (unsigned x = 0; x < 80 && !high_point; ++x) {
                if (!contains(offset, x, y)) continue;
                const auto hit = std::find_if(rectangles.begin(), rectangles.end(),
                    [&](unsigned candidate) { return contains(candidate, x, y); });
                if (hit != rectangles.end() && *hit == offset) {
                    high_point = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                        static_cast<std::uint16_t>(y), 0};
                    high_context = index;
                }
            }
    }
    if (!high_point) throw std::runtime_error("No reachable high-bit map rectangle");
    // The original hover routine updates the context only when the action
    // changes. Move through an empty area before selecting another rectangle
    // with the same action.
    std::optional<eon::MillenniumDosMouseState> empty_point;
    for (unsigned y = 8; y < 188 && !empty_point; ++y)
        for (unsigned x = 0; x < 80 && !empty_point; ++x)
            if (std::none_of(rectangles.begin(), rectangles.end(),
                    [&](unsigned offset) { return contains(offset, x, y); }))
                empty_point = eon::MillenniumDosMouseState{static_cast<std::uint16_t>(x * 8U),
                    static_cast<std::uint16_t>(y), 0};
    assert(empty_point);
    ega_runtime.set_millennium_dos_mouse_state(*empty_point);
    bool cleared_hover = false;
    for (unsigned step = 0; step < 4096 && !cleared_hover; ++step) {
        const auto drive = ega_runtime.drive_active_native_session(1);
        if (!drive.accepted() || !drive.error.empty())
            throw std::runtime_error("Empty map hover " + drive.error);
        const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
        if (!current || !current->post_gx_sequence
            || current->post_gx_sequence->next_instruction != 0x760f) continue;
        const auto state = ega_runtime.native_runtime_memory_checkpoint();
        assert(state);
        bool action_clear = false, positioned = false;
        unsigned x = 0, y = 0;
        for (const auto& cell : state->initialized_bytes) {
            if (cell.location.address_space != eon::NativeRuntimeAddressSpace::dos_segmented
                || cell.location.segment != cs) continue;
            if (cell.location.offset == 0x75a9) action_clear = cell.value == 0;
            if (cell.location.offset == 0x07da) x |= cell.value;
            if (cell.location.offset == 0x07db) x |= static_cast<unsigned>(cell.value) << 8U;
            if (cell.location.offset == 0x07dc) y |= cell.value;
            if (cell.location.offset == 0x07dd) y |= static_cast<unsigned>(cell.value) << 8U;
        }
        positioned = x == empty_point->x / 2U && y == empty_point->y;
        cleared_hover = action_clear && positioned;
    }
    assert(cleared_hover);
    ega_runtime.set_millennium_dos_mouse_state(*high_point);
    bool high_hovered = false;
    unsigned high_idle = 0;
    for (unsigned step = 0; step < 4096 && !high_hovered; ++step) {
        const auto drive = ega_runtime.drive_active_native_session(1);
        if (!drive.accepted() || !drive.error.empty())
            throw std::runtime_error("High map hover " + drive.error);
        const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
        if (!current || !current->post_gx_sequence
            || current->post_gx_sequence->next_instruction != 0x760f) continue;
        const auto state = ega_runtime.native_runtime_memory_checkpoint();
        assert(state);
        unsigned x = 0, y = 0, target = 0;
        std::optional<unsigned> context;
        for (const auto& cell : state->initialized_bytes) {
            if (cell.location.address_space != eon::NativeRuntimeAddressSpace::dos_segmented
                || cell.location.segment != cs) continue;
            if (cell.location.offset == 0x07da) x |= cell.value;
            if (cell.location.offset == 0x07db) x |= static_cast<unsigned>(cell.value) << 8U;
            if (cell.location.offset == 0x07dc) y |= cell.value;
            if (cell.location.offset == 0x07dd) y |= static_cast<unsigned>(cell.value) << 8U;
            if (cell.location.offset == 0x75aa) target |= cell.value;
            if (cell.location.offset == 0x75ab) target |= static_cast<unsigned>(cell.value) << 8U;
            if (cell.location.offset == 0xda13) context = cell.value;
        }
        if (target == 0x79fa && context == high_context
            && x == high_point->x / 2U && y == high_point->y)
            high_hovered = ++high_idle >= 2;
    }
    assert(high_hovered);
    high_point->buttons = 1;
    ega_runtime.set_millennium_dos_mouse_state(*high_point);
    bool high_entered = false, high_returned = false, int1c_checked = false;
    for (unsigned step = 0; step < 4096 && !high_returned; ++step) {
        // The map action can request the original SIBM sample before it
        // dispatches its drawing stream. Let the host finish that playback.
        if (ega_runtime.millennium_dos_sibm_sample_playback_active()) {
            const auto samples = ega_runtime.render_millennium_dos_sibm_sample_audio(10000);
            assert(samples && !samples->empty());
        }
        const auto drive = ega_runtime.drive_active_native_session(1);
        if (!drive.accepted() || !drive.error.empty())
            throw std::runtime_error("High map action " + drive.error);
        const auto current = ega_runtime.millennium_dos_native_process_checkpoint();
        if (!current || !current->post_gx_sequence) continue;
        const auto& sequence = *current->post_gx_sequence;
        if (sequence.next_instruction == 0x7a67) high_entered = true;
        if (high_entered && !int1c_checked && sequence.next_instruction == 0x76e9
            && sequence.next_target == 0x0b76) {
            // Explicit host deliveries at the actual map return. No timer
            // cadence or original BIOS execution is assumed by this test.
            const auto generation = ega_runtime.active_runtime_generation();
            assert(generation);
            const auto driver = ega_runtime.millennium_dos_int1c_driver_state();
            assert(driver && driver->runtime_generation == generation && !driver->bios_initialized);
            assert(!ega_runtime.deliver_millennium_dos_int1c(generation, 1).accepted);
            assert(!ega_runtime.initialize_millennium_dos_int1c_bios(generation + 1U, 0).accepted);
            const auto init = ega_runtime.initialize_millennium_dos_int1c_bios(generation, 0);
            if (!init.accepted) throw std::runtime_error("INT 1Ch BIOS initialization: " + init.error);
            const auto initialized_driver = ega_runtime.millennium_dos_int1c_driver_state();
            assert(initialized_driver && initialized_driver->bios_initialized);
            assert(!ega_runtime.initialize_millennium_dos_int1c_bios(generation, 0).accepted);
            refresh_map();
            const auto before_tick = word(0x40ed);
            const auto before_counter = word(0x40ef);
            assert(before_tick && before_counter && word(0x40f1) == 0x444 && word(0x40f3) == 0x4f45);
            assert(!ega_runtime.deliver_millennium_dos_int1c(generation + 1U, 1).accepted);
            assert(!ega_runtime.deliver_millennium_dos_int1c(generation, 2).accepted);
            const auto first = ega_runtime.deliver_millennium_dos_int1c(generation, 1);
            if (!first.accepted) throw std::runtime_error("INT 1Ch first delivery: " + first.error);
            assert(!first.callback && first.next_instruction == 0x4213);
            assert(!ega_runtime.deliver_millennium_dos_int1c(generation, 1).accepted);
            const auto second = ega_runtime.deliver_millennium_dos_int1c(generation, 2, 0x42);
            if (!second.accepted) throw std::runtime_error("INT 1Ch second delivery: " + second.error);
            const auto delivered_memory = ega_runtime.native_runtime_memory_checkpoint();
            assert(delivered_memory);
            const auto flags = std::find_if(delivered_memory->initialized_bytes.begin(),
                delivered_memory->initialized_bytes.end(), [](const auto& cell) {
                    return cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                        && cell.location.segment == 0 && cell.location.offset == 0x417;
                });
            assert(flags != delivered_memory->initialized_bytes.end() && flags->value == 0x42);
            refresh_map();
            assert(word(0x40ed) == static_cast<std::uint16_t>(*before_tick + 2U)
                && word(0x40ef) == static_cast<std::uint16_t>(*before_counter + 2U));
            int1c_checked = true;
        }
        if (high_entered && sequence.next_instruction == 0x76e9)
            ega_runtime.set_millennium_dos_mouse_state(
                eon::MillenniumDosMouseState{high_point->x, high_point->y, 0});
        if (high_entered && sequence.next_instruction == 0x760f
            && sequence.next_target == 0x7610) high_returned = true;
    }
    if (!high_entered || !high_returned) {
        const auto stopped = ega_runtime.millennium_dos_native_process_checkpoint();
        const auto sequence = stopped ? stopped->post_gx_sequence : std::nullopt;
        throw std::runtime_error("High map did not return entered=" + std::to_string(high_entered)
            + " instruction=" + std::to_string(sequence ? sequence->next_instruction : 0)
            + " target=" + std::to_string(sequence ? sequence->next_target : 0)
            + " ax=" + std::to_string(sequence ? sequence->ax : 0));
    }
    assert(int1c_checked);
    // The high stream leaves group 9 selected. Its unchanged layout
    // contains action 17, whose descriptor has status flag 1.
    if (std::getenv("EON_TEST_EGA_MAP_RESEARCH_OBJECT")) {
        if (try_research_object()) return;
        throw std::runtime_error("No reachable $af50 rectangle in the startup or high-map state");
    }
    assert(high_context == 0);
    click_context(9, 0, true);

    // The F8 rectangle returns to the selected Moon map through the live
    // status selection. It is a mouse target in the original interface.
    refresh_map();
    assert(bytes[0xda3a] == 0 && bytes[0xda39] == 0x11);
    eon::MillenniumDosMouseState moon_point{360, 18, 0};
    ega_runtime.set_millennium_dos_mouse_state(moon_point);
    bool moon_hovered = false;
    for (unsigned step = 0; step < 4096 && !moon_hovered; ++step) {
        const auto sequence = drive_map();
        if (sequence.next_instruction != 0x760f) continue;
        refresh_map();
        moon_hovered = bytes[0x75a9] == 0x37 && word(0x75aa) == 0x7306
            && bytes[0xda13] == 7 && word(0x07da) == moon_point.x / 2U
            && word(0x07dc) == moon_point.y;
    }
    if (!moon_hovered) throw std::runtime_error("Moon map rectangle did not hover");
    moon_point.buttons = 1;
    ega_runtime.set_millennium_dos_mouse_state(moon_point);
    bool moon_selected = false, moon_released = false, moon_returned = false;
    for (unsigned step = 0; step < 4096 && !moon_returned; ++step) {
        const auto sequence = drive_map();
        if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7306)
            moon_selected = true;
        if (moon_selected && sequence.next_instruction == 0x7312
            && sequence.next_target == 0x09fa && !moon_released) {
            moon_point.buttons = 0;
            ega_runtime.set_millennium_dos_mouse_state(moon_point);
            moon_released = true;
        }
        if (moon_released && sequence.next_instruction == 0x760f && sequence.next_target == 0x7610)
            moon_returned = true;
    }
    if (!moon_selected || !moon_released || !moon_returned)
        throw std::runtime_error("Moon map selection did not return");
    refresh_map();
    assert(bytes[0xda39] == 0 && bytes[0xda0a] == 3 && bytes[0xda06] == 9
        && bytes[0xdb4b] == 0 && bytes[0xdb4c] == 1
        && bytes[0xdb4d] == 2 && bytes[0xdb4e] == 0x89);

    if (std::getenv("EON_TEST_EGA_IDLE_CLOCK")) {
        const auto generation = ega_runtime.active_runtime_generation();
        const auto driver = ega_runtime.millennium_dos_int1c_driver_state();
        assert(generation && driver && driver->bios_initialized && driver->delivery_ready);
        const auto before_tick = word(0x40ed);
        const auto before_counter = word(0x40ef);
        assert(before_tick && before_counter);
        const auto tick = ega_runtime.deliver_millennium_dos_int1c(generation, 3);
        if (!tick.accepted) throw std::runtime_error("Idle map INT 1Ch: " + tick.error);
        refresh_map();
        assert(word(0x40ed) == static_cast<std::uint16_t>(*before_tick + 1U)
            && word(0x40ef) == static_cast<std::uint16_t>(*before_counter + 1U));
        assert(!ega_runtime.deliver_millennium_dos_int1c(generation, 3).accepted);
        return;
    }

    // F9 and F10 unwind the F8 map selection through their fixed rectangles.
    const bool ninth_function = std::getenv("EON_TEST_EGA_MAP_F9") != nullptr;
    const unsigned back_target = ninth_function ? 0x7339U : 0x7384U;
    const unsigned back_action = ninth_function ? 0x38U : 0x39U;
    refresh_map();
    const unsigned back_rectangle = 0x2fbfU + (ninth_function ? 8U : 9U) * 8U;
    assert(word(back_rectangle + 6U) == back_target);
    std::optional<eon::MillenniumDosMouseState> back_point;
    for (unsigned y = 0; y < 200 && !back_point; ++y)
        for (unsigned x = 0; x < 80 && !back_point; ++x)
            if (contains(back_rectangle, x, y))
                back_point = eon::MillenniumDosMouseState{
                    static_cast<std::uint16_t>(x * 8U), static_cast<std::uint16_t>(y), 0};
    assert(back_point);
    ega_runtime.set_millennium_dos_mouse_state(*back_point);
    bool back_hover = false;
    for (unsigned step = 0; step < 4096 && !back_hover; ++step) {
        const auto sequence = drive_map();
        if (sequence.next_instruction != 0x760f) continue;
        refresh_map();
        back_hover = bytes[0x75a9] == back_action && word(0x75aa) == back_target
            && word(0x07da) == back_point->x / 2U && word(0x07dc) == back_point->y;
    }
    if (!back_hover) throw std::runtime_error("Fixed back rectangle did not hover");
    back_point->buttons = 1;
    ega_runtime.set_millennium_dos_mouse_state(*back_point);
    if (!ninth_function && (std::getenv("EON_TEST_EGA_CALENDAR")
        || std::getenv("EON_TEST_EGA_CALENDAR_RESEARCH"))) {
        const auto generation = ega_runtime.active_runtime_generation();
        const auto driver = ega_runtime.millennium_dos_int1c_driver_state();
        assert(generation && driver);
        if (!driver->bios_initialized) {
            const auto init = ega_runtime.initialize_millennium_dos_int1c_bios(generation, 0);
            if (!init.accepted) throw std::runtime_error("F10 BIOS initialization: " + init.error);
        }
        bool delivered = false, dispatched = false, animated = false, clocked = false;
        bool cursor_started = false, cursor_restored = false;
        bool positioned = false, scanned = false, assigned = false, finished = false, boundary = false;
        std::optional<std::tuple<unsigned, unsigned, std::optional<std::uint64_t>>> previous_step;
        unsigned stationary = 0;
        // The high-map entry already delivered interrupts 1 and 2.
        total_delivery = 2;
        for (unsigned step = 0; step < 4096 && !finished && !boundary; ++step) {
            const auto sequence = drive_map();
            if (!delivered && sequence.map_function_ten && sequence.next_instruction == 0x73cc
                && sequence.next_target == 0x7bcb) {
                refresh_map();
                assert(word(0x40ef) == 0x17 && word(0x40f1) == 6 && word(0x40f3) == 0x4fbb);
                const auto tick = ega_runtime.deliver_millennium_dos_int1c(generation, ++total_delivery);
                if (!tick.accepted || tick.callback != 0x4fbb)
                    throw std::runtime_error("F10 calendar delivery: " + tick.error);
                refresh_map();
                assert(bytes[0xda1d] == 3 && bytes[0xda1b] == 1 && word(0x40ef) == 0);
                delivered = true;
            }
            if (delivered && sequence.next_instruction == 0x7be1 && sequence.next_target == 0x7b86)
                dispatched = true;
            if (dispatched && sequence.next_instruction == 0x7b89 && sequence.next_target == 0x6bc2)
                animated = true;
            if (animated && sequence.next_instruction == 0x6bca && sequence.status_sprite_restore_phase == 1)
                cursor_started = true;
            if (cursor_started && sequence.next_instruction == 0x7b8c && sequence.next_target == 0x86c7
                && sequence.status_sprite_restore_phase == 4)
                cursor_restored = true;
            if (animated && sequence.next_instruction == 0x7b8f && sequence.next_target == 0xa144)
                clocked = true;
            if (clocked && sequence.next_instruction == 0x7b92 && sequence.next_target == 0xb29f)
                positioned = true;
            if (positioned && sequence.next_instruction == 0x7b95 && sequence.next_target == 0xc3f7)
                scanned = true;
            if (scanned && sequence.next_instruction == 0x7b98 && sequence.next_target == 0xbf3f)
                assigned = true;
            if (assigned && sequence.next_instruction == 0x7be2 && !sequence.next_target)
                finished = true;
            if (animated) {
                const auto progress = std::tuple{static_cast<unsigned>(sequence.next_instruction),
                    static_cast<unsigned>(sequence.next_target), ega_runtime.native_runtime_memory_revision()};
                stationary = previous_step == progress ? stationary + 1U : 0U;
                previous_step = progress;
                if (stationary >= 3) {
                    refresh_map();
                    boundary = (clocked && sequence.next_instruction == 0xa19a && sequence.next_target == 0xd451)
                        || (positioned && sequence.next_instruction == 0xb2b4)
                        || (scanned && sequence.next_instruction == 0x7b98 && bytes[0xda42] == 0x80)
                        || (animated && ((sequence.next_instruction == 0x8823 && sequence.next_target == 0xbcf4)
                            || sequence.next_instruction == 0x88a5
                            || (sequence.next_instruction == 0x87d0 && sequence.next_target == 0xbcf4)));
                    if (!boundary)
                        throw std::runtime_error("Unexpected F10 selector-three stop at "
                            + std::to_string(sequence.next_instruction) + "/" + std::to_string(sequence.next_target));
                }
            }
        }
        if (!delivered || !dispatched || !animated || !finished)
            throw std::runtime_error("F10 calendar did not reach a selector-three return or verified boundary");
        if (cursor_started && !cursor_restored)
            throw std::runtime_error("F10 selector-three cursor restoration did not return");
        back_point->buttons = 0;
        ega_runtime.set_millennium_dos_mouse_state(*back_point);
        bool returned_to_map = false;
        for (unsigned step = 0; step < 4096 && !returned_to_map; ++step) {
            const auto sequence = drive_map();
            returned_to_map = sequence.next_instruction == 0x760f && sequence.next_target == 0x7610;
        }
        if (!returned_to_map)
            throw std::runtime_error("F10 calendar did not return to map input");
        refresh_map();
        if (bytes[0xda06] != 1)
            throw std::runtime_error("F10 did not restore the expected map group");
        click_context(1, 2, false);
        if (std::getenv("EON_TEST_EGA_CALENDAR_RESEARCH"))
            run_research(true);
        return;
    }
    bool back_entered = false, back_released = false, back_returned = false;
    std::vector<std::tuple<unsigned, unsigned, bool, unsigned>> back_instructions;
    for (unsigned step = 0; step < 4096 && !back_returned; ++step) {
        const auto sequence = drive_map();
        const auto instruction = static_cast<unsigned>(sequence.next_instruction);
        const auto target = static_cast<unsigned>(sequence.next_target);
        const bool back_active = sequence.map_function_ten || sequence.map_function_nine;
        if (back_instructions.size() < 40 && (back_instructions.empty()
            || std::get<0>(back_instructions.back()) != instruction
            || std::get<1>(back_instructions.back()) != target
            || std::get<2>(back_instructions.back()) != back_active)) {
            const auto process = ega_runtime.millennium_dos_native_process_checkpoint();
            back_instructions.emplace_back(instruction, target, back_active,
                process ? static_cast<unsigned>(process->state) : 0U);
        }
        if (sequence.next_instruction == 0x76e8 && sequence.next_target == back_target)
            back_entered = true;
        if (back_entered && sequence.next_instruction == 0x73d2 && !back_released) {
            back_point->buttons = 0;
            ega_runtime.set_millennium_dos_mouse_state(*back_point);
            back_released = true;
        }
        if (back_released && sequence.next_instruction == 0x760f
            && sequence.next_target == 0x7610) back_returned = true;
    }
    if (!back_entered || !back_released || !back_returned) {
        const auto stopped = ega_runtime.millennium_dos_native_process_checkpoint();
        const auto sequence = stopped ? stopped->post_gx_sequence : std::nullopt;
        std::string trace;
        for (const auto& [instruction, target, back, state] : back_instructions)
            trace += " " + std::to_string(instruction) + "/" + std::to_string(target)
                + "/" + std::to_string(back) + "/" + std::to_string(state);
        throw std::runtime_error("Fixed back action did not return entered=" + std::to_string(back_entered)
            + " released=" + std::to_string(back_released)
            + " instruction=" + std::to_string(sequence ? sequence->next_instruction : 0)
            + " target=" + std::to_string(sequence ? sequence->next_target : 0) + " trace=" + trace);
    }
    refresh_map();
    const unsigned expected_level = ninth_function ? 2U : 1U;
    if (bytes[0xda0a] != expected_level || bytes[0xda06] != expected_level)
        throw std::runtime_error("Fixed back returned with da0a="
            + std::to_string(bytes[0xda0a] ? static_cast<int>(*bytes[0xda0a]) : -1) + " da06="
            + std::to_string(bytes[0xda06] ? static_cast<int>(*bytes[0xda06]) : -1));

    // The fixed first function-key rectangle remains active after the
    // map's status panel. Select it through the real pointer hit test.
    refresh_map();
    assert(bytes[0xda3a] == 0);
    eon::MillenniumDosMouseState status_point{16, 18, 0};
    ega_runtime.set_millennium_dos_mouse_state(status_point);
    bool status_hover = false;
    for (unsigned step = 0; step < 4096 && !status_hover; ++step) {
        const auto sequence = drive_map();
        if (sequence.next_instruction != 0x760f) continue;
        refresh_map();
        status_hover = bytes[0x75a9] == 0x30 && word(0x75aa) == 0x6f9a
            && word(0x07da) == status_point.x / 2U && word(0x07dc) == status_point.y;
    }
    if (!status_hover) throw std::runtime_error("Fixed status rectangle did not hover");
    const auto before_status = visible_frame();
    status_point.buttons = 1;
    ega_runtime.set_millennium_dos_mouse_state(status_point);
    bool status_selected = false, status_polled = false, status_returned = false;
    bool status_visible_change = false;
    for (unsigned step = 0; step < 4096 && !status_returned; ++step) {
        const auto sequence = drive_map();
        if (sequence.next_instruction == 0x76e8 && sequence.next_target == 0x6f9a)
            status_selected = true;
        if (status_selected && sequence.next_instruction == 0x7782) {
            status_polled = true;
            refresh_map();
            assert(bytes[0xda1f] == 0 && word(0xda20) == 0x12cc);
            const auto frame = visible_frame();
            assert(frame.size() == before_status.size());
            for (std::size_t i = 0; i + 3 < frame.size(); i += 4)
                if (frame[i + 3] && !std::equal(frame.begin() + i, frame.begin() + i + 4,
                        before_status.begin() + i)) {
                    status_visible_change = true;
                    break;
                }
            status_point.buttons = 0;
            ega_runtime.set_millennium_dos_mouse_state(status_point);
        }
        if (status_polled && sequence.next_instruction == 0xd3d8) status_returned = true;
    }
    if (!status_selected || !status_polled || !status_returned || !status_visible_change)
        throw std::runtime_error("Fixed status action did not display and return");

    if (std::getenv("EON_TEST_EGA_MAP_F3")) {
        refresh_map();
        constexpr unsigned rectangle = 0x2fbfU + 2U * 8U;
        assert(word(rectangle + 6U) == 0x6faa);
        std::optional<eon::MillenniumDosMouseState> point;
        for (unsigned y = 0; y < 200 && !point; ++y)
            for (unsigned x = 0; x < 80 && !point; ++x)
                if (contains(rectangle, x, y))
                    point = eon::MillenniumDosMouseState{
                        static_cast<std::uint16_t>(x * 8U), static_cast<std::uint16_t>(y), 0};
        assert(point);
        ega_runtime.set_millennium_dos_mouse_state(*point);
        bool hovered = false;
        for (unsigned step = 0; step < 4096 && !hovered; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction != 0x760f) continue;
            refresh_map();
            hovered = bytes[0x75a9] == 0x32 && word(0x75aa) == 0x6faa
                && word(0x07da) == point->x / 2U && word(0x07dc) == point->y;
        }
        if (!hovered) throw std::runtime_error("F3 rectangle did not hover");
        point->buttons = 1;
        ega_runtime.set_millennium_dos_mouse_state(*point);
        bool waiting = false, released = false, returned = false;
        for (unsigned step = 0; step < 8192 && !returned; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction == 0x6fbe && sequence.next_target == 0x09fa) {
                if (waiting) {
                    point->buttons = 0;
                    ega_runtime.set_millennium_dos_mouse_state(*point);
                    released = true;
                }
                waiting = true;
            }
            returned = released && sequence.next_instruction == 0x760f && !sequence.map_navigation;
        }
        if (!returned) throw std::runtime_error("F3 empty queue did not return after release");
        return;
    }
    if (std::getenv("EON_TEST_EGA_MAP_F2")) {
        refresh_map();
        constexpr unsigned rectangle = 0x2fbfU + 8U;
        assert(word(rectangle + 6U) == 0x71ca);
        std::optional<eon::MillenniumDosMouseState> point;
        for (unsigned y = 0; y < 200 && !point; ++y)
            for (unsigned x = 0; x < 80 && !point; ++x)
                if (contains(rectangle, x, y))
                    point = eon::MillenniumDosMouseState{
                        static_cast<std::uint16_t>(x * 8U), static_cast<std::uint16_t>(y), 0};
        assert(point);
        ega_runtime.set_millennium_dos_mouse_state(*point);
        bool hovered = false;
        for (unsigned step = 0; step < 4096 && !hovered; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction != 0x760f) continue;
            refresh_map();
            hovered = bytes[0x75a9] == 0x31 && word(0x75aa) == 0x71ca
                && word(0x07da) == point->x / 2U && word(0x07dc) == point->y;
        }
        if (!hovered) throw std::runtime_error("F2 rectangle did not hover");
        point->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*point);
        bool waiting = false, heading = false, body = false, listed = false, returned = false;
        std::optional<std::vector<std::uint8_t>> before;
        for (unsigned step = 0; step < 8192 && !returned; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction == 0x71d9) {
                waiting = true;
                point->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*point);
            }
            if (sequence.next_instruction == 0x71ef) before = visible_frame();
            if (sequence.next_instruction == 0x71f5) {
                if (!before || visible_frame() == *before)
                    throw std::runtime_error("F2 heading did not render");
                heading = true;
            }
            if (sequence.next_instruction == 0x7218 && sequence.next_target == 0x72b5) {
                body = heading && visible_frame() != *before;
                refresh_map();
                assert(bytes[0x6e93] == 0xff && bytes[0x6e95] && *bytes[0x6e95] >= 1);
            }
            if (sequence.next_instruction == 0x72f3 && sequence.next_target == 0x0666)
                listed = true;
            if (sequence.next_instruction == 0x7220 && sequence.next_target == 0x0b76) {
                if (!body || !listed) throw std::runtime_error("F2 list did not render");
                point->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*point);
            }
            returned = (waiting || (body && listed))
                && sequence.next_instruction == 0x760f && !sequence.map_navigation;
        }
        if (!returned) throw std::runtime_error("F2 did not return to the map");
        return;
    }
    if (std::getenv("EON_TEST_EGA_MAP_F7")) {
        refresh_map();
        constexpr unsigned rectangle = 0x2fbfU + 6U * 8U;
        assert(word(rectangle + 6U) == 0x7521);
        std::optional<eon::MillenniumDosMouseState> point;
        for (unsigned y = 0; y < 200 && !point; ++y)
            for (unsigned x = 0; x < 80 && !point; ++x)
                if (contains(rectangle, x, y))
                    point = eon::MillenniumDosMouseState{
                        static_cast<std::uint16_t>(x * 8U), static_cast<std::uint16_t>(y), 0};
        assert(point);
        ega_runtime.set_millennium_dos_mouse_state(*point);
        bool hovered = false;
        for (unsigned step = 0; step < 4096 && !hovered; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction != 0x760f) continue;
            refresh_map();
            hovered = bytes[0x75a9] == 0x36 && word(0x75aa) == 0x7521
                && word(0x07da) == point->x / 2U && word(0x07dc) == point->y;
        }
        if (!hovered) throw std::runtime_error("F7 rectangle did not hover");
        for (unsigned opening = 0; opening < 2; ++opening) {
            point->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*point);
            std::optional<std::vector<std::uint8_t>> before;
            bool entered = false, rendered = false, released = false, pressed = false, restored = false, returned = false;
            unsigned polls = 0;
            std::uint16_t last_ip = 0, last_target = 0;
            for (unsigned step = 0; step < 16384 && !returned; ++step) {
                const auto sequence = drive_map();
                last_ip = sequence.next_instruction; last_target = sequence.next_target;
                if (last_ip == 0x76e8 && last_target == 0x7521) {
                    entered = true; before = visible_frame();
                }
                if (last_ip == 0x7593 && last_target == 0x0b9d) {
                    const auto labels = ega_runtime.millennium_dos_f4_label_presentation();
                    if (!before || !labels || labels->selected_text.empty() || visible_frame() == *before)
                        throw std::runtime_error("F7 control log did not render");
                    rendered = true;
                    if (++polls == 1) {
                        point->buttons = 0; released = true;
                        ega_runtime.set_millennium_dos_mouse_state(*point);
                    } else if (polls == 3) {
                        point->buttons = 1; pressed = true;
                        ega_runtime.set_millennium_dos_mouse_state(*point);
                    }
                }
                if (last_ip == 0x76e9 && entered && rendered && pressed) {
                    if (!before || visible_frame() != *before)
                        throw std::runtime_error("F7 did not restore the map");
                    restored = true;
                    point->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*point);
                }
                returned = restored && last_ip == 0x760f && !sequence.map_navigation;
            }
            if (!entered || !rendered || !released || !pressed || !restored || !returned)
                throw std::runtime_error("F7 incomplete at " + std::to_string(last_ip)
                    + "/" + std::to_string(last_target));
            // Re-enter through the same actual pointer hit test on the next pass.
            if (opening == 0) {
                bool hovered_again = false;
                for (unsigned step = 0; step < 4096 && !hovered_again; ++step) {
                    const auto sequence = drive_map();
                    if (sequence.next_instruction != 0x760f) continue;
                    refresh_map();
                    hovered_again = bytes[0x75a9] == 0x36 && word(0x75aa) == 0x7521;
                }
                if (!hovered_again) throw std::runtime_error("F7 rectangle did not rehover");
            }
        }
        return;
    }
    if (std::getenv("EON_TEST_EGA_MAP_F5")) {
        refresh_map();
        constexpr unsigned rectangle = 0x2fbfU + 4U * 8U;
        assert(word(rectangle + 6U) == 0x7597);
        std::optional<eon::MillenniumDosMouseState> point;
        for (unsigned y = 0; y < 200 && !point; ++y)
            for (unsigned x = 0; x < 80 && !point; ++x)
                if (contains(rectangle, x, y))
                    point = eon::MillenniumDosMouseState{
                        static_cast<std::uint16_t>(x * 8U), static_cast<std::uint16_t>(y), 0};
        assert(point);
        ega_runtime.set_millennium_dos_mouse_state(*point);
        bool hovered = false;
        for (unsigned step = 0; step < 4096 && !hovered; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction != 0x760f) continue;
            refresh_map();
            hovered = bytes[0x75a9] == 0x34 && word(0x75aa) == 0x7597
                && word(0x07da) == point->x / 2U && word(0x07dc) == point->y;
        }
        assert(hovered);
        for (unsigned opening = 0; opening < 2; ++opening) {
            point->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*point);
            std::optional<std::vector<std::uint8_t>> before_panel;
            bool entered = false, rendered = false, restored = false, released = false, returned = false;
            unsigned release_polls = 0;
            for (unsigned step = 0; step < 16384 && !returned; ++step) {
                const auto sequence = drive_map();
                entered |= sequence.next_instruction == 0x76e8 && sequence.next_target == 0x7597;
                if (sequence.next_instruction == 0xbe31 && sequence.map_function_five) {
                    assert(sequence.f5_bulletin_wait_phase == 0);
                    before_panel = visible_frame();
                }
                if (sequence.next_instruction == 0xbeae && sequence.map_function_five) {
                    assert(before_panel && visible_frame() != *before_panel);
                    const auto labels = ega_runtime.millennium_dos_f4_label_presentation();
                    assert(labels && labels->selected_text.size() == 2);
                    assert(labels->selected_text[0].text.id == "millennium.dos.f5.bulletin-board"
                        && labels->selected_text[0].complete);
                    assert(labels->selected_text[1].text.id == "millennium.dos.f5.left-continue"
                        && labels->selected_text[1].complete);
                    rendered = true;
                    point->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*point);
                }
                if (sequence.next_instruction == 0x759c && sequence.f5_bulletin_wait_phase == 2) {
                    point->buttons = 1; ega_runtime.set_millennium_dos_mouse_state(*point);
                }
                if (sequence.next_instruction == 0x75a2 && sequence.f5_bulletin_wait_phase == 4) {
                    assert(before_panel && visible_frame() == *before_panel);
                    restored = true;
                    if (++release_polls == 2) {
                        point->buttons = 0; ega_runtime.set_millennium_dos_mouse_state(*point);
                        released = true;
                    }
                }
                returned = released && sequence.next_instruction == 0x760f && !sequence.map_function_five;
            }
            assert(entered && rendered && restored && released && returned);
        }
        return;
    }
    if (std::getenv("EON_TEST_EGA_MAP_F4")) {
        refresh_map();
        constexpr unsigned rectangle = 0x2fbfU + 3U * 8U;
        assert(word(rectangle + 6U) == 0x72f9);
        std::optional<eon::MillenniumDosMouseState> point;
        for (unsigned y = 0; y < 200 && !point; ++y)
            for (unsigned x = 0; x < 80 && !point; ++x)
                if (contains(rectangle, x, y))
                    point = eon::MillenniumDosMouseState{
                        static_cast<std::uint16_t>(x * 8U), static_cast<std::uint16_t>(y), 0};
        assert(point);
        ega_runtime.set_millennium_dos_mouse_state(*point);
        bool hovered = false;
        for (unsigned step = 0; step < 4096 && !hovered; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction != 0x760f) continue;
            refresh_map();
            hovered = bytes[0x75a9] == 0x33 && word(0x75aa) == 0x72f9
                && word(0x07da) == point->x / 2U && word(0x07dc) == point->y;
        }
        if (!hovered) throw std::runtime_error("F4 rectangle did not hover");
        const auto before = visible_frame();
        point->buttons = 1;
        ega_runtime.set_millennium_dos_mouse_state(*point);
        bool entered = false, drawing = false, visible = false, released = false, returned = false;
        std::uint16_t last_ip = 0, last_target = 0;
        for (unsigned step = 0; step < 16384 && !returned; ++step) {
            const auto sequence = drive_map();
            last_ip = sequence.next_instruction;
            last_target = sequence.next_target;
            if (sequence.next_instruction == 0xba61 && sequence.next_target == 0x4d2c)
                entered = true;
            if (entered && sequence.map_function_four && sequence.next_instruction == 0x067b) {
                drawing = true;
                const auto frame = visible_frame();
                visible = visible || (frame.size() == before.size() && frame != before);
            }
            if (drawing && sequence.next_instruction == 0x9ea6 && sequence.next_target == 0x0b76
                && !released) {
                point->buttons = 0;
                ega_runtime.set_millennium_dos_mouse_state(*point);
                released = true;
            }
            if (released && sequence.next_instruction == 0xd3d8 && sequence.next_target == 0x7bcb
                && !sequence.map_navigation)
                returned = true;
        }
        if (!entered || !drawing || !visible || !released || !returned)
            throw std::runtime_error("F4 list did not display and return entered=" + std::to_string(entered)
                + " drawing=" + std::to_string(drawing) + " visible=" + std::to_string(visible)
                + " released=" + std::to_string(released) + " returned=" + std::to_string(returned)
                + " ip=" + std::to_string(last_ip) + " target=" + std::to_string(last_target));
        refresh_map();
        assert(bytes[0xda13] == 7 && bytes[0xda1e] == 9 && word(0x9726) == 0 && bytes[0x75a9] == 0);
        const auto labels = ega_runtime.millennium_dos_f4_label_presentation();
        assert(labels && labels->labels.size() == 38 && !labels->preview);
        assert(labels->labels.front().drawn && labels->labels.front().text.id == "millennium.dos.celestial.02-mercury");
        const auto preview_before = visible_frame();
        ega_runtime.set_millennium_dos_mouse_state(eon::MillenniumDosMouseState{160, 64, 0});
        bool preview_returned = false;
        for (unsigned step = 0; step < 4096 && !preview_returned; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction != 0xd3d8 || sequence.f4_navigation_active) continue;
            const auto view = ega_runtime.millennium_dos_f4_label_presentation();
            preview_returned = view && view->preview
                && view->preview->text.id == "millennium.dos.celestial.02-mercury";
        }
        assert(preview_returned);
        const auto preview_after = visible_frame();
        bool preview_pixels_changed = false;
        for (unsigned y = 0; y < 8; ++y) for (unsigned x = 416; x < 640; ++x) {
            const auto offset = (y * 640U + x) * 4U;
            preview_pixels_changed |= !std::equal(preview_before.begin() + offset,
                preview_before.begin() + offset + 4U, preview_after.begin() + offset);
        }
        assert(preview_pixels_changed);
        ega_runtime.set_millennium_dos_mouse_state(eon::MillenniumDosMouseState{160, 72, 0});
        preview_returned = false;
        for (unsigned step = 0; step < 4096 && !preview_returned; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction != 0xd3d8 || sequence.f4_navigation_active) continue;
            const auto view = ega_runtime.millennium_dos_f4_label_presentation();
            preview_returned = view && view->preview
                && view->preview->text.id == "millennium.dos.celestial.03-venus";
        }
        assert(preview_returned);
        if (std::getenv("EON_TEST_EGA_MAP_F4_RIGHT_CANCEL")) {
            const auto selected_frame = visible_frame();
            ega_runtime.set_millennium_dos_mouse_state(eon::MillenniumDosMouseState{160, 72, 2});
            bool cancelled = false, cleared = false, released = false, restored = false, returned = false;
            std::uint16_t ip = 0, target = 0;
            for (unsigned step = 0; step < 8192 && !returned; ++step) {
                const auto sequence = drive_map();
                ip = sequence.next_instruction; target = sequence.next_target;
                if (sequence.f4_cancel_phase == 1 && ip == 0x9ebf && target == 0x0bd7) {
                    cancelled = true;
                    refresh_map();
                    cleared = word(0x9726) == 0;
                    ega_runtime.set_millennium_dos_mouse_state(eon::MillenniumDosMouseState{160, 72, 0});
                    released = true;
                }
                if (sequence.f4_cancel_phase == 2 && ip == 0xbac2 && target == 0x09fa) {
                    restored = visible_frame() != selected_frame;
                }
                returned = released && ip == 0xd3d8 && !sequence.map_navigation;
            }
            if (!cancelled || !cleared || !released || !restored || !returned)
                throw std::runtime_error("F4 right cancel entered=" + std::to_string(cancelled)
                    + " cleared=" + std::to_string(cleared) + " released=" + std::to_string(released)
                    + " restored=" + std::to_string(restored) + " returned=" + std::to_string(returned)
                    + " ip=" + std::to_string(ip) + " target=" + std::to_string(target));
            refresh_map();
            assert(bytes[0xda13] == 0 && bytes[0xda1e] == 0 && bytes[0x07d8] == 1);
            assert(!ega_runtime.millennium_dos_f4_label_presentation());
            return;
        }
        if (std::getenv("EON_TEST_EGA_MAP_F4_SELECT")) {
            unsigned selected_row = 1;
            if (std::getenv("EON_TEST_EGA_MAP_F4_SELECT_NONZERO")) {
                refresh_map();
                bool found = false;
                for (unsigned row = 0; row < 38 && !found; ++row) {
                    const unsigned record = 0x2aa6U + row * 0x1cU;
                    const auto index = word(record + 2U);
                    if (!index || *index < 8 || *index > 45 || !bytes[record + 7U]
                        || !*bytes[record + 7U] || *bytes[record + 7U] >= 100) continue;
                    const auto body = word(0x5f9aU + (*index - 8U) * 2U);
                    if (!body || *body == 0xffffU || !bytes[*body + 1U]) continue;
                    const auto flags = *bytes[*body + 1U];
                    if ((flags & 0x40U) && !(flags & 0x80U)) continue;
                    selected_row = row;
                    found = true;
                }
                assert(found);
            }
            const auto& selected_label = labels->labels[selected_row].text.id;
            const eon::MillenniumDosMouseState selected_point{
                static_cast<std::uint16_t>(160U + 160U * (selected_row / 13U)),
                static_cast<std::uint16_t>(64U + 8U * (selected_row % 13U)), 0};
            if (selected_row != 1) {
                ega_runtime.set_millennium_dos_mouse_state(selected_point);
                bool hovered = false;
                for (unsigned step = 0; step < 4096 && !hovered; ++step) {
                    const auto sequence = drive_map();
                    if (sequence.next_instruction != 0xd3d8 || sequence.f4_navigation_active) continue;
                    const auto view = ega_runtime.millennium_dos_f4_label_presentation();
                    hovered = view && view->preview && view->preview->text.id == selected_label;
                }
                assert(hovered);
            }
            const auto before_select = visible_frame();
            auto pressed = selected_point;
            pressed.buttons = 1;
            ega_runtime.set_millennium_dos_mouse_state(pressed);
            bool hidden = false, highlighted = false, text_boundary = false, changed = false;
            bool partial_text = false, finished_text = false, text_pixels = false;
            std::vector<std::uint8_t> highlighted_frame;
            std::uint16_t ip = 0, target = 0;
            for (unsigned step = 0; step < 8192 && !finished_text; ++step) {
                const auto sequence = drive_map();
                ip = sequence.next_instruction; target = sequence.next_target;
                hidden |= sequence.f4_cancel_phase == 4 && ip == 0x4d3a && target == 0x0bd7;
                if (sequence.f4_cancel_phase == 5 && ip == 0xba98 && target == 0x4d36) {
                    highlighted = true;
                    highlighted_frame = visible_frame();
                    for (unsigned y = 36; y < 188; ++y) for (unsigned x = 92; x < 300; ++x) {
                        const auto offset = (y * 640U + x) * 4U;
                        changed |= !std::equal(before_select.begin() + offset, before_select.begin() + offset + 4U,
                            highlighted_frame.begin() + offset);
                    }
                }
                text_boundary |= sequence.f4_cancel_phase == 6 && ip == 0xbb18 && target == 0x05f1;
                if (sequence.f4_cancel_phase == 7 && sequence.f4_text_drawn[0] > 0
                    && sequence.f4_text_drawn[0] < 9 && !partial_text) {
                    const auto view = ega_runtime.millennium_dos_f4_label_presentation();
                    assert(view && view->selection_active && !view->selected_text.empty());
                    const auto& cell = view->selected_text.front();
                    assert(cell.text.id == "millennium.dos.f4.analysis" && cell.x == 208 && cell.y == 48
                        && cell.visible_width == sequence.f4_text_drawn[0] * 16U
                        && cell.visible_width < cell.width && !cell.complete);
                    partial_text = true;
                }
                if (sequence.f4_cancel_phase == 8 && ip == 0xbaa5 && target == 0x0b9d) {
                    const auto view = ega_runtime.millennium_dos_f4_label_presentation();
                    assert(view && view->selection_active && view->selected_text.size() >= 3);
                    const auto& cells = view->selected_text;
                    assert(cells[0].text.id == "millennium.dos.f4.analysis" && cells[0].complete
                        && cells[0].visible_width == 144 && cells[0].x == 208 && cells[0].y == 48);
                    assert(cells[1].text.id == selected_label && cells[1].complete
                        && cells[1].x == 352 && cells[1].y == 48);
                    refresh_map();
                    const bool nonzero = bytes[0xbada] && *bytes[0xbada] != 0;
                    if (std::getenv("EON_TEST_EGA_MAP_F4_SELECT_NONZERO")) assert(nonzero);
                    assert(cells[2].complete && cells[2].x == 208 && cells[2].y == 56
                        && cells[2].text.id == (nonzero ? "millennium.dos.f4.collating-data" : "millennium.dos.f4.terra-incognita"));
                    if (!nonzero) assert(cells.size() == 4 && cells[3].complete
                        && cells[3].text.id == "millennium.dos.f4.probe-required" && cells[3].y == 64);
                    else assert(cells.size() == 3);
                    assert(sequence.f4_text_drawn[0] == 9 && sequence.f4_text_drawn[1] == cells[1].text.source_size
                        && sequence.f4_text_drawn[2] == cells[2].text.source_size);
                    const auto final_frame = visible_frame();
                    assert(!highlighted_frame.empty());
                    for (unsigned y = 48; y < 72; ++y) for (unsigned x = 208; x < 352; ++x) {
                        const auto offset = (y * 640U + x) * 4U;
                        text_pixels |= !std::equal(highlighted_frame.begin() + offset,
                            highlighted_frame.begin() + offset + 4U, final_frame.begin() + offset);
                    }
                    finished_text = true;
                }
            }
            if (!hidden || !highlighted || !changed || !text_boundary || !partial_text || !finished_text || !text_pixels)
                throw std::runtime_error("F4 selection hidden=" + std::to_string(hidden)
                    + " highlighted=" + std::to_string(highlighted) + " pixels=" + std::to_string(changed)
                    + " text=" + std::to_string(text_boundary) + " partial=" + std::to_string(partial_text)
                    + " finished=" + std::to_string(finished_text) + " text_pixels=" + std::to_string(text_pixels)
                    + " ip=" + std::to_string(ip)
                    + " target=" + std::to_string(target));
            const auto selected_frame = visible_frame();
            bool released_first = false, pressed_again = false, restored = false, released_again = false, reopen = false;
            for (unsigned step = 0; step < 64 && !reopen; ++step) {
                const auto sequence = drive_map();
                if (sequence.f4_cancel_phase == 8 && !released_first) {
                    pressed.buttons = 0; ega_runtime.set_millennium_dos_mouse_state(pressed); released_first = true;
                } else if (sequence.f4_cancel_phase == 9 && !pressed_again) {
                    pressed.buttons = 1; ega_runtime.set_millennium_dos_mouse_state(pressed); pressed_again = true;
                } else if (sequence.f4_cancel_phase == 11) {
                    restored = true;
                    const auto frame = visible_frame();
                    assert(frame != selected_frame && !ega_runtime.millennium_dos_f4_label_presentation());
                    pressed.buttons = 0; ega_runtime.set_millennium_dos_mouse_state(pressed); released_again = true;
                } else if (sequence.f4_cancel_phase == 12 && sequence.next_instruction == 0xbaae
                    && sequence.next_target == 0xba5e) reopen = true;
            }
            assert(released_first && pressed_again && restored && released_again && reopen);
            refresh_map();
            assert(bytes[0xda13] == 7 && bytes[0xda1e] == 9);
            bool saving_again = false, drawing_again = false, list_reopened = false;
            for (unsigned step = 0; step < 16384 && !list_reopened; ++step) {
                const auto sequence = drive_map();
                saving_again |= sequence.next_instruction == 0xba61 && sequence.next_target == 0x4d2c;
                drawing_again |= saving_again && sequence.map_function_four && sequence.next_instruction == 0x067b;
                list_reopened = drawing_again && sequence.next_instruction == 0xd3d8 && !sequence.map_navigation;
            }
            assert(saving_again && drawing_again && list_reopened);
            const auto reopened = ega_runtime.millennium_dos_f4_label_presentation();
            assert(reopened && !reopened->selection_active && reopened->labels.size() == 38
                && reopened->labels.back().drawn);
            assert(visible_frame() != selected_frame);
            return;
        }
        // Move into the unoccupied fourth column so $9726 is zero, then
        // exercise the real $ba90 -> $bab4 cancel and button-release path.
        ega_runtime.set_millennium_dos_mouse_state(eon::MillenniumDosMouseState{560, 64, 0});
        bool cleared = false;
        for (unsigned step = 0; step < 4096 && !cleared; ++step) {
            const auto sequence = drive_map();
            if (sequence.next_instruction != 0xd3d8) continue;
            refresh_map();
            cleared = word(0x9726) == 0;
        }
        assert(cleared);
        ega_runtime.set_millennium_dos_mouse_state(eon::MillenniumDosMouseState{560, 64, 1});
        bool restoring = false, released_cancel = false, cancelled = false;
        std::uint16_t cancel_ip = 0, cancel_target = 0;
        unsigned cancel_phase = 0;
        for (unsigned step = 0; step < 8192 && !cancelled; ++step) {
            const auto sequence = drive_map();
            cancel_ip = sequence.next_instruction; cancel_target = sequence.next_target;
            cancel_phase = sequence.f4_cancel_phase;
            restoring |= sequence.next_instruction == 0xbaba && sequence.next_target == 0x4bf7;
            if (sequence.next_instruction == 0xbac2 && !released_cancel) {
                ega_runtime.set_millennium_dos_mouse_state(eon::MillenniumDosMouseState{560, 64, 0});
                released_cancel = true;
            }
            cancelled = released_cancel && sequence.next_instruction == 0xd3d8 && !sequence.map_navigation;
        }
        if (!restoring || !released_cancel || !cancelled)
            throw std::runtime_error("F4 cancel restoring=" + std::to_string(restoring)
                + " released=" + std::to_string(released_cancel) + " returned=" + std::to_string(cancelled)
                + " ip=" + std::to_string(cancel_ip) + " target=" + std::to_string(cancel_target)
                + " phase=" + std::to_string(cancel_phase));
        refresh_map();
        assert(bytes[0xda13] == 0 && bytes[0xda1e] == 0 && bytes[0x07d8] == 1);
        assert(!ega_runtime.millennium_dos_f4_label_presentation());
    }

}

// Genuine direct media. Observation-only cases use typed synthetic service
// inputs; the separate Eon compatibility route is not captured DOS/BIOS
// execution.
#if defined(_MSC_VER)
__declspec(noinline)
#elif defined(__GNUC__)
__attribute__((noinline))
#endif
static int test_millennium_dos_title_runtime_full(const std::filesystem::path& root) {
    const auto releases = eon::find_release_archives(root);
    const auto release = std::ranges::find_if(releases, [](const auto& item) {
        return item.sha256 == "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123";
    });
    assert(release != releases.end());
    const auto media = eon::VerifiedReleaseMedia::open(*release);
    {
        const auto game = media.borrow("427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
        assert(game);
        {
            const auto sound = media.borrow("f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1");
            const auto video = media.borrow("ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a");
            assert(sound && video);
            eon::NativeRuntimeMemory memory;
            using Space = eon::NativeRuntimeAddressSpace;
            eon::NativeRuntimeEffectBatch seed{"status-setup-test", true, {}};
            const auto put = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
                seed.effects.push_back({seed.effects.size() + 1U, {Space::dos_segmented, segment, offset},
                    eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, value});
            };
            for (const auto& [start, size] : {std::pair{0xd3aeU, 3U}, {0x52f9U, 0x24U}, {0xd0c9U, 0x5fU},
                {0xcfd4U, 9U}, {0xcf8fU, 0x10U}, {0x0edbU, 0x0fU}, {0x0bd7U, 8U},
                {0x0498U, 0x20U}, {0x540fU, 0x45U}})
                for (unsigned i = 0; i < size; ++i) put(0x3000, start + i, (*game)[start - 0x100U + i]);
            for (const auto& [start, size] : {std::pair{0U, 0x14U}, {0x40U, 2U}, {0xb33U, 4U}})
                for (unsigned i = 0; i < size; ++i) put(0x7000, start + i, (*sound)[start + i]);
            for (const auto& [start, size] : {std::pair{0x127U, 3U}, {0xd37U, 13U}})
                for (unsigned i = 0; i < size; ++i) put(0x6000, start + i, (*video)[start + i]);
            for (const auto offset : {0x121, 0x7d8, 0xd0c7, 0xd0c8, 0x52c1, 0x52c2, 0x52c3, 0x52c4, 0x107, 0x108})
                put(0x3000, offset, 0);
            put(0x3000, 0xda05, 4);
            assert(memory.apply(seed).accepted);
            eon::NativeRuntimeEffectBatch coordinates{"status-coordinates", true, {
                {1, {Space::dos_segmented, 0x3000, 0x52c1}, eon::MemoryTransferElementWidth::word,
                    eon::NativeRuntimeByteOrder::little_endian, 15},
                {2, {Space::dos_segmented, 0x3000, 0x52c3}, eon::MemoryTransferElementWidth::word,
                    eon::NativeRuntimeByteOrder::little_endian, 7},
                {3, {Space::dos_segmented, 0x3000, 0x107}, eon::MemoryTransferElementWidth::word,
                    eon::NativeRuntimeByteOrder::little_endian, 0x9000}}};
            assert(memory.apply(coordinates).accepted);
            eon::MillenniumDosPostGxSequenceCheckpoint sequence;
            sequence.generation = 1;
            sequence.game_segment = 0x3000;
            sequence.next_instruction = 0xd3ae;
            sequence.next_target = 0x52f9;
            assert(!eon::millennium_dos_mcga_status_geometry(*game, sequence, memory));
            auto mcga_memory = memory;
            eon::NativeRuntimeEffectBatch mcga_mode{"status-mcga-mode", true, {{1,
                {Space::dos_segmented, 0x3000, 0xda05}, eon::MemoryTransferElementWidth::byte,
                eon::NativeRuntimeByteOrder::little_endian, 1}}};
            assert(mcga_memory.apply(mcga_mode).accepted);
            const auto geometry = eon::millennium_dos_mcga_status_geometry(*game, sequence, mcga_memory);
            assert(geometry && geometry->destination == 7 * 320 + 15 && geometry->video_segment == 0x9000);
            const auto mcga = media.borrow("bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228");
            assert(mcga);
            {
                const auto vga_text = media.borrow("c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318");
                assert(vga_text);
                eon::NativeRuntimeMemory glyph_memory;
                eon::NativeRuntimeEffectBatch glyph_seed{"vga-glyph-fixture", true, {}};
                const auto byte = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
                    glyph_seed.effects.push_back({glyph_seed.effects.size() + 1U,
                        {Space::dos_segmented, segment, offset}, eon::MemoryTransferElementWidth::byte,
                        eon::NativeRuntimeByteOrder::little_endian, value});
                };
                for (unsigned i = 0; i < vga_text->size(); ++i) {
                    auto value = (*vga_text)[i];
                    if (i == 0x20) value = 0;
                    if (i == 0x21) value = 1;
                    if (i == 0x24) value = 0x0c;
                    if (i == 0x25) value = 2;
                    byte(0x6000, i, value);
                }
                for (const auto& [start, size] : {std::pair{0x131U, 13U}, {0x5f7U, 27U}, {0x6c3U, 12U}})
                    for (unsigned i = 0; i < size; ++i) byte(0x3000, start + i, (*game)[start - 0x100 + i]);
                byte(0, 0x24c, 0); byte(0, 0x24d, 0); byte(0, 0x24e, 0); byte(0, 0x24f, 0x60);
                byte(0x3000, 0x5c8, 0); byte(0x8000, 0x100, 'A');
                assert(glyph_memory.apply(glyph_seed).accepted);
                eon::MillenniumDosPostGxSequenceCheckpoint glyph_sequence;
                glyph_sequence.generation = 1; glyph_sequence.game_segment = 0x3000;
                glyph_sequence.next_instruction = 0x67b; glyph_sequence.next_target = 0x5f7;
                glyph_sequence.helper_segment = 0x8000; glyph_sequence.helper_offset = 0x100;
                glyph_sequence.remaining = 1;
                eon::MillenniumDosVirtualVgaEonCheckpoint glyph_vga;
                glyph_vga.generation = 1; glyph_vga.function_zero_complete = true; glyph_vga.current_mode = 0x13;
                const auto glyph = eon::advance_millennium_dos_post_gx_stream(
                    *game, glyph_sequence, glyph_memory, *vga_text, 0x6000, &glyph_vga);
                assert(glyph.accepted && glyph_memory.apply(glyph.effects).accepted);
                assert(glyph_memory.read_dos_owned_byte(0x6000, 0x20) == 8);
                for (unsigned row = 0; row < 8; ++row)
                    for (unsigned col = 0; col < 8; ++col)
                        assert(glyph_memory.read_dos_owned_byte(0xa000, 0x100 + row * 320 + col)
                            == (((*vga_text)[0x58 + ('A' - 0x20) * 8 + row] & (0x80U >> col)) ? 0x0c : 2));
                eon::NativeRuntimeEffectBatch colour_input{"vga-colour-fixture", true, {
                    {1, {Space::dos_segmented, 0x8000, 0x100}, eon::MemoryTransferElementWidth::byte,
                        eon::NativeRuntimeByteOrder::little_endian, 0x10},
                    {2, {Space::dos_segmented, 0x8000, 0x101}, eon::MemoryTransferElementWidth::byte,
                        eon::NativeRuntimeByteOrder::little_endian, 0x0e}}};
                assert(glyph_memory.apply(colour_input).accepted);
                const auto colour = eon::advance_millennium_dos_post_gx_stream(
                    *game, glyph_sequence, glyph_memory, *vga_text, 0x6000, &glyph_vga);
                assert(colour.accepted && colour.checkpoint.helper_offset == 0x102
                    && glyph_memory.apply(colour.effects).accepted);
                assert(glyph_memory.read_dos_owned_byte(0x6000, 0x24) == 0x0e);
                assert(glyph_memory.read_dos_owned_byte(0x3000, 0x11e) == 0x0e);
                bool detached_sprite_rejected = false;
                try {
                    eon::MillenniumDosPostGxSequenceCheckpoint sprite;
                    sprite.generation = 1; sprite.game_segment = 0x3000;
                    sprite.next_instruction = 0x6b0f; sprite.next_target = 0x124;
                    sprite.ax = 6; sprite.helper_segment = 0x3000; sprite.helper_offset = 0x6a62;
                    static_cast<void>(eon::execute_millennium_dos_post_gx_mcga_sprite_prefix(
                        *game, *mcga, sprite, 0x6000, {}, glyph_memory));
                } catch (const std::runtime_error&) { detached_sprite_rejected = true; }
                assert(detached_sprite_rejected);
            }
            eon::NativeRuntimeEffectBatch disabled{"status-mcga-sound-disabled", true, {{1,
                {Space::dos_segmented, 0x3000, 0x121}, eon::MemoryTransferElementWidth::byte,
                eon::NativeRuntimeByteOrder::little_endian, 1}}};
            assert(mcga_memory.apply(disabled).accepted);
            eon::MillenniumDosVirtualVgaEonCheckpoint mcga_vga;
            mcga_vga.generation = 1;
            mcga_vga.function_zero_complete = true;
            mcga_vga.current_mode = 0x13;
            const auto mcga_setup = eon::prepare_millennium_dos_status_setup(
                *game, sequence, mcga_memory, *sound, 0x7000, *mcga, 0x6000, mcga_vga);
            assert(mcga_setup.accepted && mcga_setup.checkpoint.status_destination == 7 * 320 + 15);
            assert(mcga_memory.apply(mcga_setup.effects).accepted);
            assert(!mcga_memory.read_dos_owned_byte(0x3000, 0x540e));
            auto sound_enabled_memory = mcga_memory;
            eon::NativeRuntimeEffectBatch mcga_device{"status-mcga-device", true, {}};
            const auto device_byte = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
                mcga_device.effects.push_back({mcga_device.effects.size() + 1U,
                    {Space::dos_segmented, segment, offset}, eon::MemoryTransferElementWidth::byte,
                    eon::NativeRuntimeByteOrder::little_endian, value});
            };
            for (const auto& [start, size] : {std::pair{0x127U, 3U}, {0x908U, 10U}})
                for (unsigned i = 0; i < size; ++i) device_byte(0x6000, start + i, (*mcga)[start + i]);
            device_byte(0x6000, 0x1e5, 0);
            device_byte(0x3000, 0x121, 0);
            assert(sound_enabled_memory.apply(mcga_device).accepted);
            assert(eon::prepare_millennium_dos_status_setup(*game, sequence, sound_enabled_memory,
                *sound, 0x7000, *mcga, 0x6000, mcga_vga).accepted);
            mcga_device.id = "status-mcga-invalid-callback";
            mcga_device.effects = {{1, {Space::dos_segmented, 0x6000, 0x1e5},
                eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, 1}};
            assert(sound_enabled_memory.apply(mcga_device).accepted);
            assert(!eon::prepare_millennium_dos_status_setup(*game, sequence, sound_enabled_memory,
                *sound, 0x7000, *mcga, 0x6000, mcga_vga).accepted);
            eon::MillenniumDosVirtualVgaEonCheckpoint vga;
            vga.generation = 1;
            vga.function_zero_complete = true;
            vga.current_mode = 0x0e;
            const auto setup = eon::prepare_millennium_dos_status_setup(
                *game, sequence, memory, *sound, 0x7000, *video, 0x6000, vga);
            assert(setup.accepted && setup.checkpoint.next_instruction == 0x531d
                && setup.checkpoint.status_destination == 563 && setup.checkpoint.status_pixel_shift == 3
                && setup.checkpoint.status_video_segment == 0x9000);
            assert(memory.apply(setup.effects).accepted);
            assert(memory.read_dos_owned_byte(0x3000, 0x540e) == 3);
            vga.current_mode = 0x13;
            assert(!eon::prepare_millennium_dos_status_setup(
                *game, sequence, memory, *sound, 0x7000, *video, 0x6000, vga).accepted);
            vga.current_mode = 0x0e;
            const auto render = [&] { return eon::render_millennium_dos_status(*game, setup.checkpoint, memory, vga); };
            assert(!render().accepted);
            eon::NativeRuntimeEffectBatch drawing{"status-drawing-input", true, {}};
            const auto draw_byte = [&](Space space, std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
                drawing.effects.push_back({drawing.effects.size() + 1U, {space, segment, offset},
                    eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, value});
            };
            for (const auto& [start, size] : {std::pair{0x531dU, 0xf1U}, {0x5480U, 0x79U},
                {0x5505U, 0x5dU}, {0x0eeaU, 0x15U}, {0x50c9U, 0x1f8U}, {0x54f9U, 0x0cU}, {0xd3aeU, 6U}})
                for (unsigned i = 0; i < size; ++i) draw_byte(Space::dos_segmented, 0x3000, start + i, (*game)[start - 0x100U + i]);
            draw_byte(Space::dos_segmented, 0x3000, 0x116, 0);
            draw_byte(Space::dos_segmented, 0x3000, 0x117, 0x70);
            for (const auto offset : {0xda14, 0xda15, 0xda16, 0xda17}) draw_byte(Space::dos_segmented, 0x3000, offset, 0);
            draw_byte(Space::dos_segmented, 0x3000, 0xda18, 0xd2);
            draw_byte(Space::dos_segmented, 0x3000, 0xda19, 4);
            draw_byte(Space::dos_segmented, 0x7000, 0x344, 0);
            draw_byte(Space::dos_segmented, 0x7000, 0x345, 8);
            for (unsigned i = 0; i < 3; ++i) draw_byte(Space::dos_segmented, 0x7000, 0x800 + i, 0x37 + i);
            for (unsigned n = 0; n < 14; ++n) {
                if (n) {
                    for (unsigned i = 0; i < 4; ++i)
                        draw_byte(Space::dos_segmented, 0x3000, 0x52c1 + n * 4 + i,
                            i == 2 ? static_cast<std::uint8_t>(n * 8 + 16) : 0);
                }
                const unsigned destination = n ? (n * 8 + 16) * 80 : 563;
                for (unsigned row = 0; row < 7; ++row)
                    for (unsigned col = 0; col < 3; ++col)
                        draw_byte(Space::dos_segmented, 0x9000, destination + row * 80 + col, 0);
            }
            assert(memory.apply(drawing).accepted);
            // EGA reads use the graphics-controller read-map plane. A prior
            // map draw can leave plane 3 selected when the status is redrawn.
            auto planar_memory = memory;
            eon::NativeRuntimeEffectBatch planes{"status-read-map-fixture", true, {}};
            for (unsigned n = 0; n < 14; ++n) {
                const unsigned destination = n ? (n * 8 + 16) * 80 : 563;
                for (unsigned row = 0; row < 7; ++row)
                    for (unsigned col = 0; col < 3; ++col)
                        for (unsigned plane = 0; plane < 4; ++plane)
                            planes.effects.push_back({planes.effects.size() + 1U,
                                {Space::ega_planar, static_cast<std::uint16_t>(plane),
                                    destination + row * 80 + col},
                                eon::MemoryTransferElementWidth::byte,
                                eon::NativeRuntimeByteOrder::little_endian,
                                static_cast<std::uint16_t>(plane == 3 ? 0xff : 0)});
            }
            assert(planar_memory.apply(planes).accepted);
            auto planar_setup = setup.checkpoint;
            planar_setup.status_video_segment = 0xa000;
            auto planar_vga = vga;
            planar_vga.ega_mode_graphics_controller_known_mask = 0x13a;
            planar_vga.ega_mode_graphics_controller_registers[4] = 3;
            planar_vga.ega_mode_graphics_controller_registers[8] = 0xff;
            planar_vga.ega_sequencer_known_mask = 4;
            planar_vga.ega_sequencer_registers[2] = 0x0f;
            auto plane_zero_memory = planar_memory;
            const auto plane_three = eon::render_millennium_dos_status(
                *game, planar_setup, planar_memory, planar_vga);
            planar_vga.ega_mode_graphics_controller_registers[4] = 0;
            const auto plane_zero = eon::render_millennium_dos_status(
                *game, planar_setup, plane_zero_memory, planar_vga);
            assert(plane_three.accepted && plane_zero.accepted);
            assert(planar_memory.apply(plane_three.effects).accepted);
            assert(plane_zero_memory.apply(plane_zero.effects).accepted);
            bool read_map_changed_output = false;
            for (const auto& effect : plane_three.effects.effects) {
                if (effect.location.address_space != Space::ega_planar || effect.location.segment != 0) continue;
                if (planar_memory.read_byte(effect.location) != plane_zero_memory.read_byte(effect.location))
                    read_map_changed_output = true;
            }
            assert(read_map_changed_output);
            for (unsigned i = 0; i < 0xfc; ++i)
                draw_byte(Space::dos_segmented, 0x3000, 0x4fcd + i, (*game)[0x4fcd - 0x100 + i]);
            assert(mcga_memory.apply(drawing).accepted);
            const auto mcga_drawn = eon::render_millennium_dos_status(
                *game, mcga_setup.checkpoint, mcga_memory, mcga_vga);
            assert(mcga_drawn.accepted && mcga_memory.apply(mcga_drawn.effects).accepted);
            assert(mcga_memory.read_dos_owned_byte(0x9000, 7 * 320 + 15).has_value());
            const auto rendered = render();
            assert(rendered.accepted && rendered.checkpoint.next_instruction == 0xd3b1
                && rendered.checkpoint.next_target == 0x7b7f && memory.apply(rendered.effects).accepted);
            assert(memory.read_dos_owned_byte(0x9000, 9600) == (*game)[0x50c9 - 0x100 + 4 * 14 + 1]);
        }
        {
            // Genuine code with controlled object records exercises both
            // matching and skipped entries in the special layout scan.
            eon::NativeRuntimeMemory memory;
            using Space = eon::NativeRuntimeAddressSpace;
            using Width = eon::MemoryTransferElementWidth;
            using Order = eon::NativeRuntimeByteOrder;
            eon::NativeRuntimeEffectBatch seed{"layout-special-input", true, {}};
            const auto put = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
                seed.effects.push_back({seed.effects.size() + 1U,
                    {Space::dos_segmented, segment, offset}, Width::byte, Order::little_endian, value});
            };
            for (unsigned i = 0; i < 0x68U; ++i) put(0x3000, 0x5cb5 + i, (*game)[0x5bb5 + i]);
            for (unsigned i = 0; i < 0x1eU; ++i) put(0x3000, 0x5d1d + i, (*game)[0x5c1d + i]);
            for (const auto& [start, size] : {std::pair{0x3d8aU, 0x1fU}, {0x3da9U, 0x1fU},
                {0x3ff4U, 0x42U}, {0x5d3bU, 0x47U}, {0x5d86U, 0x4cU}, {0x05f1U, 0x21U},
                {0x7997U, 9U}, {0xd3abU, 6U}})
                for (unsigned i = 0; i < size; ++i) put(0x3000, start + i, (*game)[start - 0x100U + i]);
            put(0x3000, 0x5caf, 0);
            put(0x3000, 0x5c9e, 0x20);
            put(0x3000, 0x5c9f, 0x12);
            put(0x3000, 0x5ca0, 0x30);
            put(0x3000, 0x5ca1, 0x12);
            put(0x5000, 0x1001, 'A');
            put(0x5000, 0x1002, 'B');
            put(0x5000, 0x1003, 0);
            put(0x5000, 0x10a1, 0);
            put(0x3000, 0x336e, 0x00);
            put(0x3000, 0x336f, 0x80);
            put(0x3000, 0x3560, 0x00);
            put(0x3000, 0x3561, 0x40);
            put(0x3000, 0xda05, 2);
            put(0x3000, 0x5c7e, 0x34);
            put(0x3000, 0x5c7f, 0x12);
            put(0x3000, 0x5c80, 0x78);
            put(0x3000, 0x5c81, 0x56);
            put(0x3000, 0x0107, 0x00);
            put(0x3000, 0x0108, 0x30);
            put(0x3000, 0xdb1f, 2);
            put(0x3000, 0x0112, 0x00);
            put(0x3000, 0x0113, 0x10);
            put(0x3000, 0x0114, 0x00);
            put(0x3000, 0x0115, 0x50);
            for (const auto& [offset, kind, category, type] : {
                std::array<std::uint16_t, 4>{0x1000, 1, 2, 6},
                std::array<std::uint16_t, 4>{0x1050, 2, 3, 6},
                std::array<std::uint16_t, 4>{0x10a0, 4, 2, 1}}) {
                put(0x5000, offset, kind);
                put(0x5000, offset + 0x0e, category);
                put(0x5000, offset + 0x1a, type);
            }
            assert(memory.apply(seed).accepted);
            eon::MillenniumDosPostGxSequenceCheckpoint sequence;
            sequence.generation = 1;
            sequence.game_segment = 0x3000;
            sequence.next_instruction = 0x5cb5;
            sequence.ax = 9;
            sequence.cx = 0x0b;
            const auto special = eon::advance_millennium_dos_post_gx_layout_special(*game, sequence, memory);
            assert(special.accepted && special.checkpoint.next_instruction == 0x5d1d
                && special.checkpoint.cx == 2 && special.checkpoint.helper_offset == 0x10a0);
            assert(memory.apply(special.effects).accepted);
            assert(memory.read_dos_owned_byte(0x3000, 0x8ce9) == 0x00
                && memory.read_dos_owned_byte(0x3000, 0x8ceb) == 0xa0
                && memory.read_dos_owned_byte(0x3000, 0x31cb) == 0x42
                && memory.read_dos_owned_byte(0x3000, 0x31d3) == 0x45);
            const auto sprite = eon::prepare_millennium_dos_post_gx_special_sprite(*game, special.checkpoint, memory);
            assert(sprite.accepted && sprite.checkpoint.next_instruction == 0x5d38
                && sprite.checkpoint.next_target == 0x3ff4 && sprite.checkpoint.cx == 0x1234
                && sprite.checkpoint.dx == 0x091a && sprite.checkpoint.ax == 0x5678
                && sprite.checkpoint.remaining == 2);
            auto input = sprite.checkpoint;
            input.ax = 0x0203;
            input.cx = 0x8000;
            input.dx = 0x4000;
            const auto transformed = eon::transform_millennium_dos_post_gx_special_sprite(*game, input, memory);
            assert(transformed.accepted && transformed.checkpoint.next_instruction == 0x5d7f);
            assert(memory.apply(transformed.effects).accepted);
            assert(memory.read_dos_owned_byte(0x3000, 0x3eca) == 0xc0
                && memory.read_dos_owned_byte(0x3000, 0x6a68) == 0x6f
                && memory.read_dos_owned_byte(0x3000, 0x6a69) == 0x10
                && memory.read_dos_owned_byte(0x3000, 0x6a6a) == 0x9c
                && memory.read_dos_owned_byte(0x3000, 0x6a6b) == 0x60
                && memory.read_dos_owned_byte(0x3000, 0x6a5a) == 0xfe
                && memory.read_dos_owned_byte(0x3000, 0x6a5b) == 0x66);
            auto text_input = special.checkpoint;
            text_input.next_instruction = 0x5d86;
            const auto prepared_text = eon::prepare_millennium_dos_post_gx_special_text(*game, text_input, memory);
            assert(prepared_text.accepted && prepared_text.checkpoint.next_target == 0x05f1
                && prepared_text.checkpoint.special_text_offset == 0x1001
                && prepared_text.checkpoint.special_text_remaining == 2);
            assert(memory.apply(prepared_text.effects).accepted);
            assert(memory.read_dos_owned_byte(0x3000, 0x5cb2) == 0x1f
                && memory.read_dos_owned_byte(0x3000, 0x5cb3) == 0x12);
            const auto entered = eon::enter_millennium_dos_post_gx_special_text(
                *game, prepared_text.checkpoint, memory);
            assert(entered.accepted && memory.apply(entered.effects).accepted);
            const auto returned = eon::advance_millennium_dos_post_gx_stream(
                *game, entered.checkpoint, memory, {}, 0, nullptr);
            assert(returned.accepted && returned.checkpoint.next_instruction == 0x5dc7
                && returned.checkpoint.helper_offset == 0x1001);
            assert(memory.apply(returned.effects).accepted);
            const auto second = eon::enter_millennium_dos_post_gx_special_text(*game, returned.checkpoint, memory);
            assert(second.accepted && second.checkpoint.special_text_phase == 2
                && memory.apply(second.effects).accepted);
            eon::NativeRuntimeEffectBatch terminate{"special-text-test-terminator", true, {{1,
                {Space::dos_segmented, 0x5000, 0x1001}, Width::byte, Order::little_endian, 0}}};
            assert(memory.apply(terminate).accepted);
            const auto next = eon::advance_millennium_dos_post_gx_stream(*game, second.checkpoint, memory, {}, 0, nullptr);
            assert(next.accepted && next.checkpoint.next_instruction == 0x5d94
                && next.checkpoint.special_text_index == 1 && memory.apply(next.effects).accepted);
            const auto last = eon::prepare_millennium_dos_post_gx_special_text(*game, next.checkpoint, memory);
            assert(last.accepted && last.checkpoint.special_text_offset == 0x10a1
                && last.checkpoint.special_text_remaining == 1);
            assert(memory.apply(last.effects).accepted);
            const auto first_entry = eon::enter_millennium_dos_post_gx_special_text(*game, last.checkpoint, memory);
            assert(first_entry.accepted && memory.apply(first_entry.effects).accepted);
            const auto first_return = eon::advance_millennium_dos_post_gx_stream(
                *game, first_entry.checkpoint, memory, {}, 0, nullptr);
            assert(first_return.accepted && memory.apply(first_return.effects).accepted);
            const auto second_entry = eon::enter_millennium_dos_post_gx_special_text(
                *game, first_return.checkpoint, memory);
            assert(second_entry.accepted && memory.apply(second_entry.effects).accepted);
            const auto last_return = eon::advance_millennium_dos_post_gx_stream(
                *game, second_entry.checkpoint, memory, {}, 0, nullptr);
            assert(last_return.accepted && last_return.checkpoint.next_instruction == 0x5dd1);
            const auto finished = eon::finish_millennium_dos_post_gx_special_layout(
                *game, last_return.checkpoint, memory);
            assert(finished.accepted && finished.checkpoint.next_instruction == 0x799a);
            const auto caller = eon::resume_millennium_dos_post_gx_caller(*game, finished.checkpoint, memory);
            assert(caller.accepted && caller.checkpoint.next_instruction == 0xd3ae
                && caller.checkpoint.next_target == 0x52f9);
        }
        const auto text_driver = media.borrow("063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20");
        assert(text_driver);
        test_millennium_dos_post_gx_page_commands(*game, *text_driver);
        test_millennium_dos_post_gx_mode_check(*game);
        test_millennium_dos_post_gx_palette(*game);
        test_millennium_dos_post_gx_palette_return(*game);
        test_millennium_dos_post_gx_buffer_setup(*game);
        test_millennium_dos_post_gx_buffer_return(*game);
        test_millennium_dos_post_gx_index_setup(*game);
        const auto library = media.borrow("4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f");
        assert(library);
        test_millennium_dos_post_gx_record_load(*game, *library);
        const auto gx = media.borrow("093f8416de6d23837d2faf82360ef79777c2c2bf146619aafad87626c61ab6fb");
        assert(gx);
        for (const std::uint16_t ax : {0x0e, 0x12, 0x14, 0x0f}) {
            const auto local = eon::evaluate_millennium_dos_gx_overlay_local_dispatch(*game, *gx, ax);
            assert(local.selected_ax == ax && local.boundary_address == 0xd376
                && !local.observed_private_return_ax && !local.observed_mode_byte
                && local.overlay_writes.size() == (ax == 0x0f ? 10U : 9U));
        }
        for (const bool ega : {false, true}) {
            const auto bytes = media.borrow(ega
                ? "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"
                : "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228");
            assert(bytes);
            test_millennium_dos_post_gx_video_setup(*game, *bytes,
                ega ? eon::MillenniumDosVideoDriverKind::ega640
                    : eon::MillenniumDosVideoDriverKind::mcga);
            eon::MillenniumDosVideoDriverEonCheckpoint driver;
            driver.driver_kind = ega ? eon::MillenniumDosVideoDriverKind::ega640
                                    : eon::MillenniumDosVideoDriverKind::mcga;
            driver.load_segment = driver.vector_segment = 0x9000;
            driver.exact_leaf_hash_admitted = driver.driver_bytes_loaded
                = driver.eon_owned_vector_installed = true;
            const auto result = eon::MillenniumDosPostGxVideoDispatchEon::execute(
                *game, *bytes, driver, 1, 0x4000, 0);
            assert(result.accepted && result.checkpoint.handler_address == (ega ? 0x1199 : 0x10b9)
                && result.checkpoint.helper_address == (ega ? 0x678 : 0x666)
                && !result.checkpoint.original_interrupt_observed);
            auto altered = std::vector<std::uint8_t>(bytes->begin(), bytes->end());
            altered[result.checkpoint.handler_address] ^= 1;
            assert(!eon::MillenniumDosPostGxVideoDispatchEon::execute(
                *game, altered, driver, 1, 0x4000, 0).accepted);
            eon::NativeRuntimeMemory memory;
            eon::NativeRuntimeEffectBatch load{"test-video-leaf", true, {}};
            for (std::size_t i = 0; i < bytes->size(); ++i)
                load.effects.push_back({i + 1U,
                    {eon::NativeRuntimeAddressSpace::dos_segmented, driver.load_segment, i},
                    eon::MemoryTransferElementWidth::byte,
                    eon::NativeRuntimeByteOrder::little_endian, (*bytes)[i]});
            assert(memory.apply(load).accepted);
            const auto carry = eon::MillenniumDosPostGxVideoDispatchEon::resolve_helper(
                result.checkpoint, memory);
            assert(carry.accepted && carry.checkpoint.carry && !carry.checkpoint.returned_ax);
            assert(memory.apply({"test-game-mode", true, {{1,
                {eon::NativeRuntimeAddressSpace::dos_segmented, std::uint16_t{0x4000}, 0xda05},
                eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, 4}}}).accepted);
            const auto selector = eon::MillenniumDosPostGxVideoDispatchEon::complete_video_return(
                *game, result.checkpoint, carry.checkpoint, memory);
            assert(selector.accepted && selector.checkpoint.selected_ax == 0x14
                && selector.checkpoint.selected_dx == 0xa0
                && !selector.checkpoint.original_interrupt_observed);
            eon::NativeRuntimeEffectBatch enable{"test-video-limit", true, {{1,
                {eon::NativeRuntimeAddressSpace::dos_segmented, driver.load_segment, ega ? 0x8aU : 0xacU},
                eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, 1}}};
            assert(memory.apply(enable).accepted);
            const auto resolved = eon::MillenniumDosPostGxVideoDispatchEon::resolve_helper(
                result.checkpoint, memory);
            assert(resolved.accepted && !resolved.checkpoint.carry
                && resolved.checkpoint.returned_ax && resolved.checkpoint.returned_dx);
            assert(!eon::MillenniumDosPostGxVideoDispatchEon::complete_video_return(
                *game, result.checkpoint, resolved.checkpoint, memory).accepted);
            const auto clear = eon::MillenniumDosPostGxVideoDispatchEon::clear_display(
                result.checkpoint, resolved.checkpoint);
            assert(clear.accepted && clear.checkpoint.byte_count == 64000
                && clear.effects.effects.size() == 64000);
        }
    }
    {
        const auto game = media.borrow("427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
        const auto driver = media.borrow("f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1");
        assert(game && driver);
        assert(eon::admit_millennium_dos_post_voice_file_loader(*game, 4, 0x63b6, 0x60, 0xffff));
        assert(!eon::admit_millennium_dos_post_voice_file_loader(*game, 4, 0x63b6, 0x40, 0xffff));
        assert(!eon::admit_millennium_dos_post_voice_file_loader(game->first(100), 4, 0x63b6, 0x60, 0xffff));
        const auto request = eon::parse_millennium_dos_startup_int95_request_profile(*game, 4);
        eon::MillenniumDosCompatibilityRunner runner(1, 1, 0x4567);
        eon::MillenniumDosSibmStartupEonCompatibilityService service;
        const auto result = service.execute(*game, *driver, 1, 0x4567, 0x9000,
            request, 3, 0x1234, 0x5678, runner);
        assert(result.accepted && result.checkpoint.stopped_before_function_b);
        const auto& checkpoint = result.checkpoint;
        eon::NativeRuntimeMemory owned_driver;
        eon::NativeRuntimeEffectBatch driver_seed{"sibm-irq0-owned-fixture", true, {}};
        for (unsigned at = 0; at < driver->size(); ++at)
            driver_seed.effects.push_back({at + 1U,
                {eon::NativeRuntimeAddressSpace::dos_segmented, 0x9000, at},
                eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian,
                (*driver)[at]});
        assert(!eon::capture_millennium_dos_sibm_irq0_initial_state(owned_driver, 0x9000, *driver));
        assert(owned_driver.apply(driver_seed).accepted);
        eon::NativeRuntimeEffectBatch operand_seed{"sibm-pit-operand-fixture", true, {{1,
            {eon::NativeRuntimeAddressSpace::dos_segmented, 0x8000, 0x1c},
            eon::MemoryTransferElementWidth::word, eon::NativeRuntimeByteOrder::little_endian, 11025}}};
        assert(!eon::capture_millennium_dos_sibm_playback_pit_setup(owned_driver, 0x9000, *driver, 0x8000, 0x10));
        assert(owned_driver.apply(operand_seed).accepted);
        const auto pit = eon::capture_millennium_dos_sibm_playback_pit_setup(
            owned_driver, 0x9000, *driver, 0x8000, 0x10);
        assert(pit && pit->divisor == 108 && pit->accumulator_increment == 108);
        assert(!eon::capture_millennium_dos_sibm_playback_pit_setup(owned_driver, 0x9000, *driver, 0x8000, 0xfff3));
        const auto verified = service.execute(*game, *driver, 1, 0x4567, 0x9000,
            request, 3, 0x1234, 0x5678, runner, &owned_driver);
        assert(verified.accepted && verified.checkpoint.owned_irq0_initial_state
            && verified.checkpoint.owned_irq0_initial_state->accumulator == 0
            && verified.checkpoint.owned_irq0_initial_state->increment == 0xffff
            && !verified.checkpoint.pit_channel0_programmed);
        eon::NativeRuntimeEffectBatch damaged_driver{"sibm-irq0-damaged-fixture", true, {{1,
            {eon::NativeRuntimeAddressSpace::dos_segmented, 0x9000, 0xc9},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, 0}}};
        assert(owned_driver.apply(damaged_driver).accepted);
        assert(!service.execute(*game, *driver, 1, 0x4567, 0x9000,
            request, 3, 0x1234, 0x5678, runner, &owned_driver).accepted);
        assert(checkpoint.installed_int08_segment == 0x9000
            && checkpoint.pc_speaker_port_61_after_reset == 0
            && checkpoint.eon_prior_int08_offset == 0x1234
            && checkpoint.eon_prior_int08_segment == 0x5678
            && checkpoint.allocations.size() == 4
            && checkpoint.next_function_b_request.filename == "SFX1.VOC"
            && !checkpoint.original_dos_equivalence_claimed);
        assert(checkpoint.allocations[0].paragraph_count == 1);
        for (std::size_t index = 1; index < 4; ++index)
            assert(checkpoint.allocations[index].paragraph_count == 4);
        auto altered = std::vector<std::uint8_t>(driver->begin(), driver->end());
        altered[0x0a27] ^= 1;
        const auto before = runner.paragraph_arena_checkpoint().next_segment;
        assert(!service.execute(*game, altered, 1, 0x4567, 0x9000,
            request, 0, 0, 0, runner).accepted);
        assert(runner.paragraph_arena_checkpoint().next_segment == before);
    }
    const auto launcher = media.borrow(
        "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e");
    assert(launcher && launcher->size() == 1445);
    {
        const auto game = media.borrow(eon::MillenniumDosGameComCompatibilityService::game_sha256);
        assert(game);
        const eon::MillenniumDosParagraphAllocation process{1, 1, 0x3000, 0x1000};
        const eon::MillenniumDosParagraphAllocation environment{1, 2, 0x4000, 2};
        const eon::MillenniumDosGameComCompatibilityService child(
            *game, *launcher, process, environment, 1);
        const auto psp = [&](const std::uint16_t offset) -> std::optional<std::uint8_t> {
            for (const auto& effect : child.effects())
                if (effect.segment == process.segment && effect.offset == offset) return effect.value;
            return std::nullopt;
        };
        // DOS 2 SETMEM clamps the difference to $fff. The reserved byte is
        // explicitly inherited from Eon's zero-initialized virtual parent.
        assert(psp(4) == 0 && psp(5) == 0x9a && psp(6) == 0xf0
            && psp(7) == 0xff && psp(8) == 0x0d && psp(9) == 0xf0);
    }
    const auto parent_stack = eon::parse_millennium_dos_exec_parent_stack_profile(*launcher);
    assert(parent_stack.entry_stack_pointer == 0x0100
        && parent_stack.helper_call_address == 0x0240
        && parent_stack.helper_entry_address == 0x031c
        && parent_stack.stack_store_address == 0x032f
        && parent_stack.stack_store_destination == 0x05f7
        && parent_stack.stack_at_store == 0x00fe
        && parent_stack.helper_return_address == 0x0243);
    std::vector<std::uint8_t> altered_launcher(launcher->begin(), launcher->end());
    altered_launcher[0x0140] ^= 0x01;
    bool altered_stack_path_rejected = false;
    try {
        static_cast<void>(eon::parse_millennium_dos_exec_parent_stack_profile(
            altered_launcher));
    } catch (const std::runtime_error&) {
        altered_stack_path_rejected = true;
    }
    assert(altered_stack_path_rejected);
    const auto library = media.borrow(
        "6bc6484fbea66a8e4eaf61b53d7eeab62a358b2c76a40897cca9f80c861b7678");
    assert(library && library->size() == 18907);
    const auto titles = media.borrow(
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6");
    assert(titles && titles->size() == 7022);
    const auto int15 = eon::MillenniumDosTitleInt15EonNoCassetteService{}.execute(*titles);
    assert(int15.accepted && int15.first_request_ax == 0x011b
        && int15.first_result_ax == 0x8600
        && int15.first_result_ax_known_mask == 0xff00
        && int15.first_request_bx == 0x1146
        && int15.eon_result_bx == 0x1146 && int15.eon_result_bx_known_mask == 0xffff
        && int15.second_request_ax == 0x011c
        && int15.second_result_ax == 0x8600
        && int15.second_result_ax_known_mask == 0xff00
        && int15.second_request_bx == 0x1146
        && int15.first_result_flags_value == 1 && int15.first_result_flags_known_mask == 1
        && int15.second_result_flags_value == 1 && int15.second_result_flags_known_mask == 1
        && int15.first_carry && int15.second_carry
        && int15.bx_preserved_by_eon_policy
        && int15.other_bios_outputs_unknown
        && int15.returned_ip == 0x1bf2
        && int15.stop_before_call == 0x1bf2);
    auto altered_titles = std::vector<std::uint8_t>(titles->begin(), titles->end());
    altered_titles[0x19b3] ^= 1;
    assert(!eon::MillenniumDosTitleInt15EonNoCassetteService{}
        .execute(altered_titles).accepted);
    eon::ResolvedLaunchRequest launch;
    launch.release = *release;
    launch.request.game = eon::Game::millennium;
    launch.request.platform = eon::Platform::dos;
    launch.request.release_language = "en";
    launch.request.release_sha256 = release->sha256;
    eon::ReleaseRuntimeCoordinator runtime;
    assert(runtime.acquire(launch));
    const auto startup = runtime.millennium_dos_startup_input();
    assert(startup && startup->sound_selection_active
        && !startup->selected_original_filename);
    assert(runtime.observe_input(eon::RuntimeInputObservation::ascii('1'))
        == eon::RuntimeInputDisposition::boundary_reached);
    const auto title_request = runtime.tick_millennium_dos_compatibility_runner();
    assert(title_request && title_request->boundary.instruction_address == 0x0336
        && title_request->title_exec_requested
        && title_request->last_sequence == 10
        && title_request->automatic_operation_count == 9);
    assert(!runtime.observe_millennium_dos_sound_driver_load(
        eon::MillenniumDosSoundDriverStackObservation{
            title_request->last_sequence + 1, 0x032f, 0x05f7, 0xabcd}).accepted);
    assert(!runtime.millennium_dos_title_exec_entry_checkpoint());
    assert(runtime.session_snapshot()
        && runtime.session_snapshot()->kind
            == eon::RuntimeSessionKind::millennium_dos_sound_driver_boundary);
    const auto memory = runtime.native_runtime_memory_diagnostics();
    assert(memory && memory->initialized_byte_count > 0);
    assert(runtime.observe_millennium_dos_title_child_process_entry(
        {title_request->last_sequence + 2, 0x0336, 0x4b00, 0x068f, 0x067a,
            0x0100, 0x4567, 0x4567, 0xfffe,
            eon::MillenniumDosTitleExecEntryProvenance::observed_process_entry}).accepted);
    assert(runtime.advance_millennium_dos_title_entry_prefix(
        {title_request->last_sequence + 3, 0x0100, 0x0104, 0x1b80}).accepted);
    assert(runtime.session_snapshot()
        && runtime.session_snapshot()->kind
            == eon::RuntimeSessionKind::millennium_dos_title);
    const auto child = runtime.millennium_dos_title_exec_entry_checkpoint();
    assert(child && child->entry.state
        == eon::MillenniumDosTitleExecEntryState::title_entry_boundary
        && child->entry.child_code_segment == 0x4567
        && child->entry.initial_stack_segment == 0x4567
        && child->entry.initial_stack_pointer == 0xfffe
        && child->title_initialization
        && child->title_initialization->state
            == eon::MillenniumDosTitleInitializationState::private_interrupt_result_boundary
        && child->title_initialization->boundary.interrupt == 0x91
        && !child->title_initialization->boundary.result_observed
        && !child->title_initialization->boundary.stack_storage_modeled);
    const auto child_memory = runtime.native_runtime_memory_checkpoint();
    assert(child_memory);
    assert(std::any_of(child_memory->initialized_bytes.begin(),
        child_memory->initialized_bytes.end(), [](const auto& cell) {
            return cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                && cell.location.segment == 0x4567
                && cell.location.offset == 0x0100;
        }));
    assert(std::any_of(child_memory->initialized_bytes.begin(),
        child_memory->initialized_bytes.end(), [](const auto& cell) {
            return cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                && cell.location.segment == 0x4567
                && cell.location.offset == 0xfffc
                && cell.value == 0x67;
        }));

    eon::ReleaseRuntimeCoordinator compatible_runtime;
    auto compatible_mcga_launch = launch;
    compatible_mcga_launch.request.dos_video_profile = eon::MillenniumDosVideoProfilePreference::mcga;
    compatible_mcga_launch.request.dos_video_profile_explicit = true;
    assert(compatible_runtime.acquire(compatible_mcga_launch));
    assert(compatible_runtime.observe_input(eon::RuntimeInputObservation::ascii('1'))
        == eon::RuntimeInputDisposition::boundary_reached);
    const auto compatible_request =
        compatible_runtime.tick_millennium_dos_compatibility_runner();
    assert(compatible_request && compatible_request->title_exec_requested
        && compatible_request->boundary.instruction_address == 0x0336);
    const auto compatibility_stop = compatible_runtime.drive_millennium_dos_session(4096);
    const auto title_input = compatible_runtime.millennium_dos_startup_input();
    assert(title_input && title_input->title_active && !title_input->sound_selection_active);
    assert(compatibility_stop.accepted
        && compatibility_stop.stop_reason
            == eon::MillenniumDosSessionStopReason::external_observation
        && compatibility_stop.stop_before_address == 0x0127
        && compatibility_stop.external_observation_requirement
        && compatibility_stop.eon_setup_int15_no_cassette
        && compatibility_stop.eon_setup_int15_no_cassette->provenance
            == eon::MillenniumDosTitleInt15EonProvenance::eon_absent_cassette_policy
        && compatibility_stop.eon_setup_int15_no_cassette->first_result_ax_known_mask
            == 0xff00
        && compatibility_stop.eon_setup_int15_no_cassette->first_result_flags_known_mask
            == 0x0001
        && compatibility_stop.eon_setup_int15_no_cassette->second_result_ax_known_mask
            == 0xff00
        && compatibility_stop.eon_setup_int15_no_cassette->second_result_flags_known_mask
            == 0x0001
        && compatibility_stop.eon_setup_int15_no_cassette->returned_ip == 0x1bf2);
    const auto progressed_initialization =
        compatible_runtime.millennium_dos_title_compatibility_checkpoint();
    const auto compatible_process =
        compatible_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(progressed_initialization && progressed_initialization->title_initialization
        && progressed_initialization->title_initialization->state
            == eon::MillenniumDosTitleInitializationState::descriptor_loop_wait_private_interrupt_boundary
        && progressed_initialization->title_initialization->eon_private_int91_ax
            == 0x0101
        && progressed_initialization->title_initialization->eon_private_int91_flags
            == 0x0202
        && progressed_initialization->title_initialization->eon_private_int91_generation
            == compatible_process->eon_video_function_zero->generation
        && progressed_initialization->title_initialization->observed_ax == 0
        && progressed_initialization->title_initialization->observed_flags == 0
        && progressed_initialization->title_initialization->selected_callee_boundary.function
            == 0x0004
        && progressed_initialization->title_initialization->selected_callee_boundary.record_offset
            == 0x1ac5
        && !progressed_initialization->title_initialization->selected_callee_boundary.result_observed
        && progressed_initialization->title_initialization->boundary.function == 0x0013
        && progressed_initialization->title_initialization->eon_mcga_function_nineteen
        && !progressed_initialization->title_initialization->boundary.result_observed
        && progressed_initialization->title_initialization->eon_timer_vector_policy_applied
        && progressed_initialization->title_initialization->eon_keyboard_vector_policy_applied
        && !progressed_initialization->title_initialization->far_word_observations.empty()
        && progressed_initialization->title_initialization->last_sequence
            > compatible_request->last_sequence
        && progressed_initialization->title_initialization->eon_setup_bios_policy_results.size()
            == 1
        && progressed_initialization->title_initialization->setup_bios_results.empty());
    assert(compatible_process
        && compatible_process->process.provenance
            == eon::MillenniumDosTitleComCompatibilityProvenance::
                eon_owned_com_process_contract
        && compatible_process->process.state
            == eon::MillenniumDosTitleComCompatibilityState::title_entry_prefix_executed
        && compatible_process->process.cs == 0x3000
        && compatible_process->process.ss == 0x3000
        && compatible_process->process.ip == 0x1b80
        && compatible_process->process.sp == 0xfffc
        && !compatible_process->process.parent_exec_return_modeled
        && !compatible_process->process.inherited_dos_state_modeled
        && !compatible_process->process.historical_dos_equivalence_claimed
        && compatible_process->title_initialization
        && compatible_process->title_initialization->state
            == eon::MillenniumDosTitleInitializationState::descriptor_loop_wait_private_interrupt_boundary
        && compatible_process->title_initialization->eon_timer_vector_policy_applied
        && compatible_process->title_initialization->eon_keyboard_vector_policy_applied
        && compatible_process->title_initialization->last_sequence > 0
        && compatible_process->title_initialization->eon_setup_bios_policy_results.size() == 1
        && compatible_process->title_initialization->setup_bios_results.empty()
        && compatible_process->title_initialization->boundary.interrupt == 0x91
        && !compatible_process->title_initialization->boundary.result_observed);
    assert(compatible_process->eon_video_driver
        && compatible_process->eon_video_driver->provenance
            == eon::MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference
        && compatible_process->eon_video_driver->driver_kind
            == eon::MillenniumDosVideoDriverKind::mcga
        && compatible_process->eon_video_driver->exact_leaf_hash_admitted
        && compatible_process->eon_video_driver->driver_bytes_loaded
        && compatible_process->eon_video_driver->eon_owned_vector_installed
        && !compatible_process->eon_video_driver->mill_com_selector_observed
        && !compatible_process->eon_video_driver->dos_setvect_observed
        && compatible_process->eon_video_driver->admitted_byte_count == 4366
        && compatible_process->eon_video_driver->video_mode_request.eon_provenance
        && compatible_process->eon_video_driver->video_mode_request.mode == 0x13
        && compatible_process->eon_video_driver->video_mode_request.width == 320
        && compatible_process->eon_video_driver->video_mode_request.height == 200
        && !compatible_process->eon_video_driver->video_mode_request.sdl_applied);
    assert(compatible_process->eon_video_function_zero
        && compatible_process->eon_video_function_zero->generation != 0
        && compatible_process->eon_video_function_zero->provenance
            == eon::MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference
        && compatible_process->eon_video_function_zero->driver_kind
            == eon::MillenniumDosVideoDriverKind::mcga
        && compatible_process->eon_video_function_zero->requested_mode == 0x13
        && compatible_process->eon_video_function_zero->completed_call_count
            == (compatible_process->eon_video_function_zero->cached_mode_query_required
                ? 3U : 2U)
        && compatible_process->eon_video_function_zero->initial_mode == 0x03
        && compatible_process->eon_video_function_zero->effective_mode == 0x13
        && compatible_process->eon_video_function_zero->cached_mode_write.has_value()
            == compatible_process->eon_video_function_zero->cached_mode_query_required
        && compatible_process->eon_video_function_zero->outcome
            == eon::MillenniumDosVideoFunctionZeroEonOutcome::mode_match
        && compatible_process->eon_video_function_zero->mode_set_applied
        && !compatible_process->eon_video_function_zero->display_backend_applied
        && !compatible_process->eon_video_function_zero->original_bios_observed
        && compatible_process->eon_video_function_zero->calls[0].kind
            == eon::MillenniumDosVideoFunctionZeroEonCallKind::cached_mode_query
        && compatible_process->eon_video_function_zero->calls[0].instruction_address == 0x01f4
        && compatible_process->eon_video_function_zero->calls[0].input_ax_known_mask == 0xff00
        && compatible_process->eon_video_function_zero->calls[0].will_execute
            == compatible_process->eon_video_function_zero->cached_mode_query_required
        && compatible_process->eon_video_function_zero->calls[0].result_al.has_value()
            == compatible_process->eon_video_function_zero->cached_mode_query_required
        && compatible_process->eon_video_function_zero->calls[1].kind
            == eon::MillenniumDosVideoFunctionZeroEonCallKind::set_mode
        && compatible_process->eon_video_function_zero->calls[1].instruction_address == 0x01fc
        && compatible_process->eon_video_function_zero->calls[1].input_ax == 0x0013
        && compatible_process->eon_video_function_zero->calls[1].input_ax_known_mask == 0xffff
        && compatible_process->eon_video_function_zero->calls[2].kind
            == eon::MillenniumDosVideoFunctionZeroEonCallKind::verify_mode_query
        && compatible_process->eon_video_function_zero->calls[2].instruction_address == 0x0200
        && compatible_process->eon_video_function_zero->calls[2].input_ax_known_mask == 0xffff
        && compatible_process->eon_video_function_zero->calls[2].result_al == 0x13);
    assert(compatible_process->eon_virtual_vga
        && compatible_process->eon_virtual_vga->generation
            == compatible_process->eon_video_function_zero->generation
        && compatible_process->eon_virtual_vga->startup_contract
            == eon::MillenniumDosVirtualVgaEonStartupContract::eon_host_initial_text_mode_03
        && compatible_process->eon_virtual_vga->startup_flags_contract
            == eon::MillenniumDosVirtualVgaEonStartupFlagsContract::eon_com_entry_flags_0202
        && compatible_process->eon_virtual_vga->int10_register_contract
            == eon::MillenniumDosVirtualVgaEonInt10RegisterContract::eon_preserve_cx_count_one
        && compatible_process->eon_virtual_vga->initial_mode == 0x03
        && compatible_process->eon_virtual_vga->current_mode == 0x13
        && compatible_process->eon_virtual_vga->active_text_columns == 40
        && compatible_process->eon_virtual_vga->active_display_page == 0
        && compatible_process->eon_virtual_vga->function_zero_complete
        && !compatible_process->eon_virtual_vga->original_bios_observed
        && !compatible_process->eon_virtual_vga->sdl_renderer_attached
        && compatible_process->eon_virtual_vga->private_int91_return_created
        && compatible_process->eon_virtual_vga->private_int91_return
        && compatible_process->eon_virtual_vga->private_int91_return->driver_return_ax == 0x0101
        && compatible_process->eon_virtual_vga->private_int91_return->driver_return_flags == 0x0202
        && compatible_process->eon_virtual_vga->private_int91_return->selected_mode_callee == 0x1ac6
        && !compatible_process->eon_virtual_vga->private_int91_return->observer_api_advanced);
    assert(compatible_process->eon_video_function_four
        && compatible_process->eon_video_function_four->generation
            == compatible_process->eon_virtual_vga->generation
        && compatible_process->eon_video_function_four->driver_kind
            == eon::MillenniumDosVideoDriverKind::mcga
        && compatible_process->eon_video_function_four->interrupt_address == 0x0127
        && compatible_process->eon_video_function_four->request_ax == 4
        && compatible_process->eon_video_function_four->request_bx == 0x1ac5
        && compatible_process->eon_video_function_four->wrapper_return_address == 0x1ad1
        && compatible_process->eon_video_function_four->function_address == 0x0815
        && compatible_process->eon_video_function_four->driver_return_ax == 0
        && compatible_process->eon_video_function_four->first_int10
        && compatible_process->eon_video_function_four->first_int10->instruction_address == 0x046d
        && compatible_process->eon_video_function_four->first_int10->ah == 0x10
        && compatible_process->eon_video_function_four->first_int10->al == 0x10
        && !compatible_process->eon_video_function_four->original_bios_observed
        && !compatible_process->eon_video_function_four->observer_api_advanced);
    assert(compatible_process->eon_virtual_vga_palette
        && compatible_process->eon_virtual_vga_palette->generation
            == compatible_process->eon_video_function_four->generation
        && compatible_process->eon_virtual_vga_palette->service_provenance
            == eon::MillenniumDosVirtualVgaEonPaletteProvenance::eon_virtual_vga_palette_service
        && compatible_process->eon_virtual_vga_palette->driver_kind
            == eon::MillenniumDosVideoDriverKind::mcga
        && compatible_process->eon_virtual_vga_palette->request_count == 16
        && compatible_process->eon_virtual_vga_palette->remaining_loop_iterations_executed == 15
        && compatible_process->eon_virtual_vga_palette->eon_palette_updated
        && !compatible_process->eon_virtual_vga_palette->sdl_renderer_applied
        && !compatible_process->eon_virtual_vga_palette->original_bios_observed
        && !compatible_process->eon_virtual_vga_palette->observer_api_advanced
        && compatible_process->eon_virtual_vga_palette->next_dos_boundary
        && compatible_process->eon_virtual_vga_palette->next_dos_boundary->instruction_address
            == 0x1b26
        && compatible_process->eon_virtual_vga_palette->next_dos_boundary->ah == 0x4a
        && compatible_process->eon_virtual_vga_palette->next_dos_boundary->bx == 0x1000);
    assert(compatible_process->eon_dos_memory_chain
        && compatible_process->eon_dos_memory_chain->generation
            == compatible_process->eon_virtual_vga_palette->generation
        && compatible_process->eon_dos_memory_chain->title_segment == 0x3000
        && compatible_process->eon_dos_memory_chain->process_paragraphs == 0x1000
        && compatible_process->eon_dos_memory_chain->completed_call_count == 5
        && compatible_process->eon_dos_memory_chain->resize_matched_eon_process_block
        && compatible_process->eon_dos_memory_chain->oversized_allocation_failed_in_eon_arena
        && compatible_process->eon_dos_memory_chain->invalid_free_failure_ignored
        && compatible_process->eon_dos_memory_chain->calls[0].ah == 0x4a
        && compatible_process->eon_dos_memory_chain->calls[1].ah == 0x48
        && compatible_process->eon_dos_memory_chain->calls[1].result_ax == 8
        && compatible_process->eon_dos_memory_chain->calls[1].carry
        && compatible_process->eon_dos_memory_chain->calls[2].ah == 0x49
        && compatible_process->eon_dos_memory_chain->calls[2].caller_ignores_carry
        && compatible_process->eon_dos_memory_chain->first_buffer_segment
        && compatible_process->eon_dos_memory_chain->second_buffer_segment
        && compatible_process->eon_dos_memory_chain->next_open_boundary
        && compatible_process->eon_dos_memory_chain->next_open_boundary->instruction_address
            == 0x1af9
        && compatible_process->eon_dos_memory_chain->next_open_boundary->ax == 0x3d00
        && compatible_process->eon_dos_memory_chain->next_open_boundary->dx == 0x0e4e
        && !compatible_process->eon_dos_memory_chain->original_dos_observed
        && !compatible_process->eon_dos_memory_chain->observer_api_advanced);
    assert(compatible_process->eon_dos_file_chain
        && compatible_process->eon_dos_file_chain->generation
            == compatible_process->eon_dos_memory_chain->generation
        && compatible_process->eon_dos_file_chain->selected_mode == 1
        && compatible_process->eon_dos_file_chain->exact_title_hash_admitted
        && compatible_process->eon_dos_file_chain->exact_title_library_hash_admitted
        && compatible_process->eon_dos_file_chain->exact_caller_hashes_admitted
        && compatible_process->eon_dos_file_chain->exact_title_library_name_admitted
        && compatible_process->eon_dos_file_chain->eon_handles_only
        && compatible_process->eon_dos_file_chain->title_library_read_only
        && compatible_process->eon_dos_file_chain->verified_library_size == 18907
        && compatible_process->eon_dos_file_chain->rounded_library_size == 0x49ea
        && compatible_process->eon_dos_file_chain->requested_library_paragraphs == 0x049e
        && compatible_process->eon_dos_file_chain->first_open_eon_handle == 1
        && compatible_process->eon_dos_file_chain->loader_open_eon_handle == 1
        && compatible_process->eon_dos_file_chain->completed_call_count == 8
        && compatible_process->eon_dos_file_chain->calls[0].ax == 0x3d00
        && compatible_process->eon_dos_file_chain->calls[1].ax == 0x4202
        && compatible_process->eon_dos_file_chain->calls[1].result_ax == 0x49db
        && compatible_process->eon_dos_file_chain->calls[1].result_dx == 0
        && compatible_process->eon_dos_file_chain->calls[2].ax == 0x3e00
        && compatible_process->eon_dos_file_chain->calls[2].caller_ignores_carry
        && compatible_process->eon_dos_file_chain->calls[3].bx == 0x049e
        && compatible_process->eon_dos_file_chain->calls[5].bx == 0xfa00
        && compatible_process->eon_dos_file_chain->calls[5].carry
        && compatible_process->eon_dos_file_chain->calls[6].ax == 0x4908
        && compatible_process->eon_dos_file_chain->calls[6].caller_ignores_carry
        && compatible_process->eon_dos_file_chain->calls[7].ax == 0x3d02
        && compatible_process->eon_dos_file_chain->next_read_boundary
        && compatible_process->eon_dos_file_chain->next_read_boundary->instruction_address
            == 0x057c
        && compatible_process->eon_dos_file_chain->next_read_boundary->ax == 0x3f00
        && compatible_process->eon_dos_file_chain->next_read_boundary->cx == 0x8000
        && compatible_process->eon_dos_file_chain->next_read_boundary->ds
            == compatible_process->eon_dos_file_chain->title_library_segment
        && !compatible_process->eon_dos_file_chain->original_dos_observed
        && !compatible_process->eon_dos_file_chain->observer_api_advanced);
    assert(compatible_process->eon_dos_library_read_chain
        && compatible_process->eon_dos_library_read_chain->generation
            == compatible_process->eon_dos_file_chain->generation
        && compatible_process->eon_dos_library_read_chain->selected_mode == 1
        && compatible_process->eon_dos_library_read_chain->completed_call_count == 10
        && compatible_process->eon_dos_library_read_chain->source_bytes_returned == 18907
        && compatible_process->eon_dos_library_read_chain->eof_zero_return_count == 8
        && compatible_process->eon_dos_library_read_chain->fixed_nine_read_calls_executed
        && compatible_process->eon_dos_library_read_chain->all_read_destinations_bounded
        && compatible_process->eon_dos_library_read_chain->close_return_eon_owned
        && compatible_process->eon_dos_library_read_chain->calls[0].ax == 0x3f00
        && compatible_process->eon_dos_library_read_chain->calls[0].cx == 0x8000
        && compatible_process->eon_dos_library_read_chain->calls[0].result_ax == 18907
        && compatible_process->eon_dos_library_read_chain->calls[8].cx == 0xa000
        && compatible_process->eon_dos_library_read_chain->calls[8].result_ax == 0
        && compatible_process->eon_dos_library_read_chain->calls[9].ax == 0x3e00
        && compatible_process->eon_dos_library_read_chain->calls[9].caller_ignores_carry
        && compatible_process->eon_dos_library_read_chain->next_boundary
        && compatible_process->eon_dos_library_read_chain->next_boundary->instruction_address
            == 0x0fd8
        && compatible_process->eon_dos_library_read_chain->next_boundary->ax == 0x1012
        && compatible_process->eon_dos_library_read_chain->next_boundary->cx == 0x00ff
        && !compatible_process->eon_dos_library_read_chain->original_dos_observed
        && !compatible_process->eon_dos_library_read_chain->original_bios_observed
        && !compatible_process->eon_dos_library_read_chain->observer_api_advanced);
    assert(compatible_process->eon_vga_palette_block
        && compatible_process->eon_vga_palette_block->exact_request_admitted
        && compatible_process->eon_vga_palette_block->exact_loaded_palette_admitted
        && compatible_process->eon_vga_palette_block->exact_local_return_admitted
        && compatible_process->eon_vga_palette_block->writes.size() == 255
        && compatible_process->eon_vga_palette_block->eon_palette_updated
        && compatible_process->eon_vga_palette_block->local_return_executed
        && compatible_process->eon_vga_palette_block->instruction_address == 0x0fd8
        && compatible_process->eon_vga_palette_block->bios_return_address == 0x0fda
        && compatible_process->eon_vga_palette_block->next_boundary == 0x1bef
        && compatible_process->eon_vga_palette_block->ax == 0x1012
        && compatible_process->eon_vga_palette_block->bx == 0
        && compatible_process->eon_vga_palette_block->cx == 0x00ff
        && compatible_process->eon_vga_palette_block->dx == 0x014c
        && compatible_process->eon_vga_palette_block->es
            == compatible_process->eon_dos_library_read_chain->title_segment
        && compatible_process->eon_vga_palette_block->palette[255] == std::nullopt
        && compatible_process->eon_vga_palette_block->local_register_effects[0].first
            == 0x0fdb
        && compatible_process->eon_vga_palette_block->local_register_effects[0].second
            == compatible_process->eon_dos_library_read_chain->title_segment
        && compatible_process->eon_vga_palette_block->local_register_effects[1].first
            == 0x0fdd
        && compatible_process->eon_vga_palette_block->local_register_effects[1].second
            == compatible_process->eon_dos_library_read_chain->title_segment
        && !compatible_process->eon_vga_palette_block->original_bios_observed
        && !compatible_process->eon_vga_palette_block->observer_api_advanced
        && !compatible_process->eon_vga_palette_block->sdl_renderer_applied);
    for (std::size_t index = 0; index < 255; ++index) {
        const auto source = 0x25f9U + index * 3U;
        const auto& write = compatible_process->eon_vga_palette_block->writes[index];
        assert(write.index == index
            && write.source_offset == 0x014cU + index * 3U
            && write.color.red == (*library)[source]
            && write.color.green == (*library)[source + 1U]
            && write.color.blue == (*library)[source + 2U]
            && compatible_process->eon_vga_palette_block->palette[index]
                == write.color);
    }
    assert(compatible_process->eon_dos_vector_zero_prefix
        && compatible_process->eon_dos_vector_zero_prefix->generation
            == compatible_process->eon_dos_library_read_chain->generation
        && compatible_process->eon_dos_vector_zero_prefix->driver_kind
            == eon::MillenniumDosVideoDriverKind::mcga
        && compatible_process->eon_dos_vector_zero_prefix->selected_mode == 1
        && compatible_process->eon_dos_vector_zero_prefix->exact_title_leaf_admitted
        && compatible_process->eon_dos_vector_zero_prefix->caller_return_hash_admitted
        && compatible_process->eon_dos_vector_zero_prefix->setup_entry_hash_admitted
        && compatible_process->eon_dos_vector_zero_prefix->get_vector_helper_hash_admitted
        && compatible_process->eon_dos_vector_zero_prefix->ds_es_restored_from_cs
        && compatible_process->eon_dos_vector_zero_prefix->direction_flag_cleared
        && compatible_process->eon_dos_vector_zero_prefix->local_register_effects.size() == 4
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->instruction_address
            == 0x10f4
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->return_address
            == 0x10f6
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->interrupt_number
            == 0x21
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->ax == 0x3500
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->ah == 0x35
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->al == 0
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->ds
            == compatible_process->process.cs
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->es
            == compatible_process->process.cs
        && compatible_process->eon_dos_vector_zero_prefix->next_boundary->helper_return_address
            == 0x1ab3
        && !compatible_process->eon_dos_vector_zero_prefix->dos_vector_result_supplied
        && !compatible_process->eon_dos_vector_zero_prefix->vector_table_mutated
        && !compatible_process->eon_dos_vector_zero_prefix->original_dos_observed
        && !compatible_process->eon_dos_vector_zero_prefix->observer_api_advanced);
    assert(compatible_process->eon_virtual_dos_vector_policy
        && compatible_process->eon_virtual_dos_vector_policy->generation
        && compatible_process->eon_virtual_dos_vector_policy
            ->preceding_eon_setup_boundaries_superseded
            == compatible_process->process.generation
        && compatible_process->eon_virtual_dos_vector_policy->explicit_eon_vector_policy
        && compatible_process->eon_virtual_dos_vector_policy->initial_ivt0_was_empty
        && compatible_process->eon_virtual_dos_vector_policy->initial_ivt4_was_empty
        && compatible_process->eon_virtual_dos_vector_policy->exact_handler_loaded_and_hash_bound
        && compatible_process->eon_virtual_dos_vector_policy->exact_handler_sha256
            == "d224a2b11c7f7ab9a156c622b00ec0de019dc5b127ea9ab73b868e6ac341d67e"
        && compatible_process->eon_virtual_dos_vector_policy->completed_call_count == 4
        && compatible_process->eon_virtual_dos_vector_policy->vector0_get_result_eon_owned
        && compatible_process->eon_virtual_dos_vector_policy->vector4_get_result_eon_owned
        && compatible_process->eon_virtual_dos_vector_policy->vector0_set_applied
        && compatible_process->eon_virtual_dos_vector_policy->vector4_set_applied
        && compatible_process->eon_virtual_dos_vector_policy->ah25_preserves_bx_eon_contract
        && compatible_process->eon_virtual_dos_vector_policy->handler_invocations_remain_boundary
        && compatible_process->eon_virtual_dos_vector_policy->final_ivt0_offset == 0x1124
        && compatible_process->eon_virtual_dos_vector_policy->final_ivt0_segment
            == compatible_process->process.cs
        && compatible_process->eon_virtual_dos_vector_policy->final_ivt4_offset == 0x1124
        && compatible_process->eon_virtual_dos_vector_policy->final_ivt4_segment
            == compatible_process->process.cs
        && compatible_process->eon_virtual_dos_vector_policy->memory_writes.size() == 12
        && compatible_process->eon_virtual_dos_vector_policy->calls[0].ax == 0x3500
        && compatible_process->eon_virtual_dos_vector_policy->calls[0].vector_number == 0
        && compatible_process->eon_virtual_dos_vector_policy->calls[0].returned_bx == 0x1124
        && compatible_process->eon_virtual_dos_vector_policy->calls[0].returned_es
            == compatible_process->process.cs
        && compatible_process->eon_virtual_dos_vector_policy->calls[1].ax == 0x2500
        && compatible_process->eon_virtual_dos_vector_policy->calls[2].ax == 0x3504
        && compatible_process->eon_virtual_dos_vector_policy->calls[2].vector_number == 4
        && compatible_process->eon_virtual_dos_vector_policy->calls[3].ax == 0x2504
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->instruction_address
            == 0x1ab9
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->return_address
            == 0x1abb
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->ax == 0x011b
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->bx == 0x1146
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->ah == 0x01
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->al == 0x1b
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->bh == 0x11
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->bl == 0x46
        && !compatible_process->eon_virtual_dos_vector_policy->next_boundary->cx
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->dx == 0x1124
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->ds
            == compatible_process->process.cs
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->es
            == compatible_process->process.cs
        && compatible_process->eon_virtual_dos_vector_policy->next_boundary->known_flags_mask
            == 0x0400
        && !compatible_process->eon_virtual_dos_vector_policy->original_dos_observed
        && !compatible_process->eon_virtual_dos_vector_policy->observer_api_advanced
        && !compatible_process->eon_virtual_dos_vector_policy->bios_result_supplied);
    for (std::size_t index = 0; index < library->size(); ++index) {
        const auto& write = compatible_process->eon_dos_library_read_chain->memory_writes[index];
        assert(write.segment == compatible_process->eon_dos_library_read_chain->title_library_segment
            && write.offset == index && write.width == eon::MillenniumDosTitleFileEonWriteWidth::byte
            && write.value == (*library)[index]);
    }
    assert(!compatible_runtime.millennium_dos_video_driver_load_checkpoint());
    assert(!compatible_runtime.millennium_dos_title_exec_entry_checkpoint());
    assert(compatible_runtime.session_snapshot()
        && compatible_runtime.session_snapshot()->kind
            == eon::RuntimeSessionKind::millennium_dos_title);
    const auto compatible_memory = compatible_runtime.native_runtime_memory_checkpoint();
    assert(compatible_memory);
    const auto mcga_leaf = media.borrow(
        "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228");
    const auto ega_leaf = media.borrow(
        "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a");
    assert(mcga_leaf && ega_leaf);
    {
        const eon::MillenniumDosVideoDriverEonCompatibilityService default_ega(
            *ega_leaf, eon::MillenniumDosVideoProfilePreference::ega640, false, 0x2300);
        const eon::MillenniumDosVideoDriverEonCompatibilityService explicit_ega(
            *ega_leaf, eon::MillenniumDosVideoProfilePreference::ega640, true, 0x2300);
        assert(default_ega.checkpoint().provenance
            == eon::MillenniumDosVideoDriverEonProvenance::eon_default_ega640);
        assert(explicit_ega.checkpoint().provenance
            == eon::MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference);
        bool rejected = false;
        try {
            const eon::MillenniumDosVideoDriverEonCompatibilityService implicit_mcga(
                *mcga_leaf, eon::MillenniumDosVideoProfilePreference::mcga, false, 0x2300);
        } catch (const std::runtime_error&) { rejected = true; }
        assert(rejected);
    }
    assert(mcga_leaf && mcga_leaf->size() == 4366
        && compatible_process->eon_video_driver->load_segment != 0
        && compatible_process->eon_video_driver->vector_offset == 0
        && compatible_process->eon_video_driver->vector_segment
            == compatible_process->eon_video_driver->load_segment);
    const auto pending_service = eon::MillenniumDosVideoFunctionZeroEonCompatibilityService(
        *mcga_leaf, eon::MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference,
        eon::MillenniumDosVideoDriverKind::mcga, 17,
        compatible_process->eon_video_driver->load_segment);
    assert(!pending_service.checkpoint().backend_result
        && !pending_service.checkpoint().outcome
        && !pending_service.checkpoint().cached_mode_write
        && !pending_service.checkpoint().display_backend_applied
        && !pending_service.checkpoint().original_bios_observed);
    const auto matched_service = eon::MillenniumDosVideoFunctionZeroEonCompatibilityService(
        *mcga_leaf, eon::MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference,
        eon::MillenniumDosVideoDriverKind::mcga, 18,
        compatible_process->eon_video_driver->load_segment,
        eon::MillenniumDosVideoFunctionZeroEonBackendResult{0x03, 0x13, true});
    assert(matched_service.checkpoint().completed_call_count
            == (pending_service.checkpoint().cached_mode_query_required ? 3U : 2U)
        && matched_service.checkpoint().initial_mode == 0x03
        && matched_service.checkpoint().effective_mode == 0x13
        && matched_service.checkpoint().outcome
            == eon::MillenniumDosVideoFunctionZeroEonOutcome::mode_match
        && matched_service.checkpoint().mode_set_applied
        && !matched_service.checkpoint().display_backend_applied
        && !matched_service.checkpoint().original_bios_observed
        && matched_service.checkpoint().cached_mode_write.has_value()
            == pending_service.checkpoint().cached_mode_query_required
        && (!matched_service.checkpoint().cached_mode_write
            || (matched_service.checkpoint().cached_mode_write->value == 0x03
                && matched_service.checkpoint().cached_mode_write->offset == 0x00ae))
        && matched_service.checkpoint().calls[2].result_al == 0x13);
    const auto mismatch_service = eon::MillenniumDosVideoFunctionZeroEonCompatibilityService(
        *mcga_leaf, eon::MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference,
        eon::MillenniumDosVideoDriverKind::mcga, 19,
        compatible_process->eon_video_driver->load_segment,
        eon::MillenniumDosVideoFunctionZeroEonBackendResult{0x03, 0x03, false});
    assert(mismatch_service.checkpoint().completed_call_count
            == (pending_service.checkpoint().cached_mode_query_required ? 3U : 2U)
        && mismatch_service.checkpoint().outcome
            == eon::MillenniumDosVideoFunctionZeroEonOutcome::mode_mismatch
        && !mismatch_service.checkpoint().mode_set_applied
        && mismatch_service.checkpoint().cached_mode_write.has_value()
            == pending_service.checkpoint().cached_mode_query_required
        && (!mismatch_service.checkpoint().cached_mode_write
            || mismatch_service.checkpoint().cached_mode_write->value == 0x03)
        && mismatch_service.checkpoint().calls[2].result_al == 0x03);
    const auto has_byte = [&](const std::uint16_t segment,
        const std::uint16_t offset, const std::uint8_t expected) {
        return std::ranges::any_of(compatible_memory->initialized_bytes,
            [&](const auto& cell) {
                return cell.location.address_space
                        == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == segment
                    && cell.location.offset == offset && cell.value == expected;
            });
    };
    assert(has_byte(0x3000,0x0000,0xcd)&&has_byte(0x3000,0x0001,0x20)
        &&has_byte(0x3000,0x0100,0x0e)&&has_byte(0x4000,0,0)
        &&has_byte(0x4000,1,0)&&has_byte(0x3000,0xfffc,0)
        &&has_byte(0x3000,0xfffd,0x30));
    const auto title_segment = compatible_process->process.cs;
    assert(has_byte(0,0x0000,0x24)&&has_byte(0,0x0001,0x11)
        &&has_byte(0,0x0002,static_cast<std::uint8_t>(title_segment & 0xffU))
        &&has_byte(0,0x0003,static_cast<std::uint8_t>(title_segment >> 8U))
        &&has_byte(0,0x0010,0x24)&&has_byte(0,0x0011,0x11)
        &&has_byte(0,0x0012,static_cast<std::uint8_t>(title_segment & 0xffU))
        &&has_byte(0,0x0013,static_cast<std::uint8_t>(title_segment >> 8U))
        &&has_byte(title_segment,0x10e4,0x24)&&has_byte(title_segment,0x10e5,0x11)
        &&has_byte(title_segment,0x10e6,static_cast<std::uint8_t>(title_segment & 0xffU))
        &&has_byte(title_segment,0x10e7,static_cast<std::uint8_t>(title_segment >> 8U))
        &&has_byte(title_segment,0x10e8,0x24)&&has_byte(title_segment,0x10e9,0x11)
        &&has_byte(title_segment,0x10ea,static_cast<std::uint8_t>(title_segment & 0xffU))
        &&has_byte(title_segment,0x10eb,static_cast<std::uint8_t>(title_segment >> 8U))
        &&has_byte(title_segment,0x1124,0x33)&&has_byte(title_segment,0x1125,0xc0)
        &&has_byte(title_segment,0x1126,0x33)&&has_byte(title_segment,0x1127,0xd2)
        &&has_byte(title_segment,0x1128,0xb9)&&has_byte(title_segment,0x1129,0xff)
        &&has_byte(title_segment,0x112a,0xff)&&has_byte(title_segment,0x112b,0xcf));
    for (std::size_t offset = 0; offset < mcga_leaf->size(); ++offset) {
        // The owned MCGA $19 handler updates its workspace in this range.
        if ((offset >= 0x9bc && offset < 0x9ee) || offset == 0x1e4 || offset == 0xb5c
            || offset == 0xb5d) continue;
        auto expected = (*mcga_leaf)[offset];
        if (compatible_process->eon_video_function_zero->cached_mode_write
            && compatible_process->eon_video_function_zero->cached_mode_write->offset
                == offset) {
            expected = compatible_process->eon_video_function_zero
                ->cached_mode_write->value;
        }
        if (compatible_process->eon_virtual_vga->private_int91_return
            && compatible_process->eon_virtual_vga->private_int91_return->driver_store_offset
                == offset) {
            expected = compatible_process->eon_virtual_vga->private_int91_return
                ->driver_store_value;
        }
        assert(has_byte(compatible_process->eon_video_driver->load_segment,
            static_cast<std::uint16_t>(offset), expected));
    }
    const auto one_paragraph_segment =
        compatible_process->eon_dos_file_chain->calls[4].result_ax;
    assert(has_byte(0x3000,0x1a9c,
            static_cast<std::uint8_t>(one_paragraph_segment & 0xffU))
        &&has_byte(0x3000,0x1a9d,
            static_cast<std::uint8_t>(one_paragraph_segment >> 8U))
        &&has_byte(0x3000,0x1aaa,0x01)&&has_byte(0x3000,0x0107,0x01)
        &&has_byte(0x3000,0x1aa0,0x00)&&has_byte(0x3000,0x1aa1,0xda));
    if (compatible_process->eon_video_function_zero->cached_mode_write) {
        const auto& write = *compatible_process->eon_video_function_zero->cached_mode_write;
        assert(has_byte(write.segment, write.offset, 0x03));
    }
    const auto ivt = 0x91U * 4U;
    const auto vector_segment = compatible_process->eon_video_driver->vector_segment;
    const auto vector_offset = compatible_process->eon_video_driver->vector_offset;
    assert(has_byte(0, static_cast<std::uint16_t>(ivt),
            static_cast<std::uint8_t>(vector_offset & 0xffU))
        && has_byte(0, static_cast<std::uint16_t>(ivt + 1U),
            static_cast<std::uint8_t>(vector_offset >> 8U))
        && has_byte(0, static_cast<std::uint16_t>(ivt + 2U),
            static_cast<std::uint8_t>(vector_segment & 0xffU))
        && has_byte(0, static_cast<std::uint16_t>(ivt + 3U),
            static_cast<std::uint8_t>(vector_segment >> 8U)));

    {
        eon::ReleaseRuntimeCoordinator mcga_runtime;
        auto mcga_launch = launch;
        mcga_launch.request.dos_video_profile = eon::MillenniumDosVideoProfilePreference::mcga;
        mcga_launch.request.dos_video_profile_explicit = true;
        assert(mcga_runtime.acquire(mcga_launch));
        assert(mcga_runtime.observe_input(eon::RuntimeInputObservation::ascii('0'))
            == eon::RuntimeInputDisposition::boundary_reached);
        assert(mcga_runtime.tick_millennium_dos_compatibility_runner());
        const auto stop = mcga_runtime.drive_millennium_dos_session(256);
        assert(stop.accepted);
        const auto title = mcga_runtime.millennium_dos_title_compatibility_checkpoint();
        assert(title && title->title_initialization
            && title->title_initialization->eon_mcga_function_nineteen
            && title->title_initialization->eon_mcga_function_nineteen->dac_writes.size() == 255
            && title->eon_virtual_vga && title->eon_virtual_vga->mcga_mode_memory_clear_completed
            && title->eon_virtual_vga->mcga_mode_memory_clear_byte_count == 0x10000U);
        const auto cleared_memory = mcga_runtime.native_runtime_memory_checkpoint();
        assert(cleared_memory);
        for (const auto offset : {0U, 39'708U, 63'999U, 65'535U}) {
            const auto matches = [&](const eon::NativeRuntimeAddressSpace space,
                                     const std::optional<std::uint16_t> segment,
                                     const std::uint64_t address) {
                return std::any_of(cleared_memory->initialized_bytes.begin(),
                    cleared_memory->initialized_bytes.end(), [&](const auto& cell) {
                        return cell.location == eon::NativeRuntimeLocation{space, segment, address}
                            && cell.value == 0;
                    });
            };
            assert(matches(eon::NativeRuntimeAddressSpace::dos_segmented, 0xa000, offset));
            assert(matches(eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0xa0000U + offset));
        }
        const auto presentation = mcga_runtime.millennium_dos_mcga_presentation_state();
        assert(presentation && presentation->native_dac_active && !presentation->palette[255]);
        for (std::size_t i = 0; i < 255; ++i)
            assert(presentation->palette[i] && presentation->palette[i]->red == 0
                && presentation->palette[i]->green == 0 && presentation->palette[i]->blue == 0);
        const auto generation = title->generation;
        assert(mcga_runtime.observe_input(eon::RuntimeInputObservation::available_character())
            == eon::RuntimeInputDisposition::ignored);
        assert(mcga_runtime.millennium_dos_title_retrace_driver()
            == eon::MillenniumDosVideoDriverKind::mcga);
        assert(!mcga_runtime.tick_millennium_dos_title_mcga_retrace(generation + 1U, 1).accepted);
        const auto retrace = mcga_runtime.tick_millennium_dos_title_mcga_retrace(generation, 1);
        if (!retrace.accepted) throw std::runtime_error(retrace.error);
        assert(mcga_runtime.millennium_dos_title_retrace_driver()
            == eon::MillenniumDosVideoDriverKind::mcga);
        const auto after = mcga_runtime.millennium_dos_title_compatibility_checkpoint();
        if (after && after->title_initialization) {
            const auto& t = *after->title_initialization;
            if (!t.eon_mcga_retrace_result || !t.eon_mcga_draw_prefix || !t.eon_mcga_dispatch_setup
                || !t.eon_mcga_draw || t.continuation_address != 0x0127
                || t.state != eon::MillenniumDosTitleInitializationState::descriptor_loop_wait_private_interrupt_boundary)
                throw std::runtime_error("MCGA pass continuation " + std::to_string(t.continuation_address)
                    + " state " + std::to_string(static_cast<int>(t.state)));
            if (!t.eon_mcga_helper || t.eon_mcga_helper->return_ip != 0x0772)
                throw std::runtime_error("MCGA last helper return mismatch");
            if (t.eon_mcga_completed_passes != 1 || t.eon_mcga_completed_rows != 0)
                throw std::runtime_error("MCGA pass count " + std::to_string(t.eon_mcga_completed_passes)
                    + " rows " + std::to_string(t.eon_mcga_completed_rows));
            if (!t.eon_mcga_loop_tail || t.eon_mcga_loop_tail->next_si != 0x17a4
                || t.eon_mcga_loop_tail->next_cx != 0)
                throw std::runtime_error("MCGA terminal loop tail mismatch");
        }
        assert(after && after->title_initialization
            && after->title_initialization->eon_mcga_retrace_result
            && after->title_initialization->eon_mcga_draw_prefix
            && after->title_initialization->eon_mcga_dispatch_setup
            && after->title_initialization->eon_mcga_dispatch_setup->word_reads.size() == 5
            && after->title_initialization->eon_mcga_helper
            && after->title_initialization->eon_mcga_helper->return_ip == 0x0772
            && after->title_initialization->eon_mcga_draw
            && after->title_initialization->eon_mcga_loop_tail
            && after->title_initialization->eon_mcga_completed_passes == 1
            && after->title_initialization->eon_mcga_completed_rows == 0
            && after->title_initialization->eon_mcga_loop_tail->next_si == 0x17a4
            && after->title_initialization->eon_mcga_loop_tail->next_cx == 0
            && after->title_initialization->continuation_address == 0x0127
            && after->title_initialization->state
                == eon::MillenniumDosTitleInitializationState::descriptor_loop_wait_private_interrupt_boundary);
        const auto& draw = *after->title_initialization->eon_mcga_draw;
        assert((draw.copy_loop || draw.overlay_registers || draw.caller_return_ip == 0x1767));
        if (draw.overlay_registers) {
            const auto& overlay = *draw.overlay_registers;
            assert(after->title_initialization->eon_mcga_draw_bytes
                == static_cast<std::uint64_t>(overlay.ax) * overlay.bp);
        }
        const auto cells = mcga_runtime.native_runtime_display_cells();
        assert(cells && draw.mode_read);
        const auto pixel = std::find_if(cells->begin(), cells->end(), [&](const auto& cell) {
            const auto physical = cell.location.offset
                + (cell.location.segment ? static_cast<std::uint64_t>(*cell.location.segment) * 16U : 0U);
            return (cell.location.address_space == eon::NativeRuntimeAddressSpace::linear
                    || cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented)
                && physical >= 0xa0000 && physical < 0xafa00 && cell.value != 0;
        });
        assert(pixel != cells->end());
        assert(!mcga_runtime.tick_millennium_dos_title_mcga_retrace(generation, 1).accepted);
        if (std::getenv("EON_TEST_MCGA_FULL_TITLE_LOOP")) {
            for (std::uint64_t tick = 2; tick <= 5; ++tick) {
                const auto pass = mcga_runtime.tick_millennium_dos_title_mcga_retrace(generation, tick);
                if (!pass.accepted) throw std::runtime_error(pass.error);
            }
            const auto complete = mcga_runtime.millennium_dos_title_compatibility_checkpoint();
            assert(complete && complete->title_initialization
                && complete->title_initialization->eon_mcga_completed_passes == 5
                && complete->title_initialization->continuation_address == 0x1c28);
            assert(mcga_runtime.observe_input(eon::RuntimeInputObservation::available_character())
                == eon::RuntimeInputDisposition::boundary_reached);
            const auto handoff = mcga_runtime.millennium_dos_title_compatibility_checkpoint();
            assert(handoff && handoff->title_initialization
                && handoff->title_initialization->continuation_address == 0x0127
                && handoff->title_initialization->state
                    == eon::MillenniumDosTitleInitializationState::descriptor_loop_wait_private_interrupt_boundary);
            for (std::uint64_t tick = 6; tick <= 10; ++tick) {
                const auto pass = mcga_runtime.tick_millennium_dos_title_mcga_retrace(generation, tick);
                if (!pass.accepted) throw std::runtime_error(pass.error);
            }
            const auto loading = mcga_runtime.millennium_dos_title_compatibility_checkpoint();
            assert(loading && loading->title_initialization
                && loading->title_initialization->eon_mcga_completed_passes == 5
                && loading->title_initialization->eon_mcga_completed_rows == 0
                && loading->title_initialization->continuation_address == 0x18b7
                && loading->title_initialization->state
                    == eon::MillenniumDosTitleInitializationState::descriptor_loop_loading_string_boundary);
            const auto glyphs = mcga_runtime.advance_millennium_dos_title_mcga_loading_string();
            if (!glyphs.accepted) throw std::runtime_error(glyphs.error);
            const auto glyph_end = mcga_runtime.millennium_dos_title_compatibility_checkpoint();
            assert(glyph_end && glyph_end->title_initialization
                && glyph_end->title_initialization->eon_loading_string_next_glyph_index == 15
                && glyph_end->title_initialization->eon_mcga_draw_prefix
                && glyph_end->title_initialization->eon_mcga_draw_prefix->loading_glyph
                && glyph_end->title_initialization->continuation_address == 0x1c57
                && glyph_end->title_initialization->state
                    == eon::MillenniumDosTitleInitializationState::descriptor_loop_loading_string_complete_boundary);
            const auto memory = mcga_runtime.native_runtime_memory_checkpoint();
            assert(memory);
            for (const auto& [offset, value] : {std::pair{0x1896U, 0x32U}, {0x1897U, 0U}})
                assert(std::ranges::any_of(memory->initialized_bytes, [&](const auto& cell) {
                    return cell.location == eon::NativeRuntimeLocation{
                        eon::NativeRuntimeAddressSpace::dos_segmented,
                        glyph_end->title_initialization->child_code_segment, offset}
                        && cell.value == value;
                }));
            const auto restore = mcga_runtime.advance_millennium_dos_title_keyboard_vector_restore();
            if (!restore.accepted) throw std::runtime_error(restore.error);
            const auto restored = mcga_runtime.millennium_dos_title_compatibility_checkpoint();
            assert(restored && restored->title_initialization
                && restored->title_initialization->eon_keyboard_vector_restore_completed
                && restored->title_initialization->continuation_address == 0x1c5a
                && restored->title_initialization->state
                    == eon::MillenniumDosTitleInitializationState::descriptor_loop_keyboard_vector_restored_boundary);
            const auto restored_memory = mcga_runtime.native_runtime_memory_checkpoint();
            assert(restored_memory);
            for (unsigned offset = 0x24; offset < 0x28; ++offset)
                assert(std::ranges::any_of(restored_memory->initialized_bytes, [&](const auto& cell) {
                    return cell.location == eon::NativeRuntimeLocation{
                        eon::NativeRuntimeAddressSpace::dos_segmented, std::uint16_t{0}, offset}
                        && cell.value == 0;
                }));
            const auto cleanup = mcga_runtime.drive_active_native_session();
            if (!cleanup.millennium_dos || !cleanup.millennium_dos->accepted)
                throw std::runtime_error(cleanup.error.empty() ? "MCGA cleanup did not advance" : cleanup.error);
            const auto exited = mcga_runtime.millennium_dos_title_compatibility_checkpoint();
            assert(exited && exited->title_initialization
                && exited->title_initialization->eon_keyboard_vector_restore_completed
                && exited->title_initialization->eon_title_exit_code_initialized
                && exited->title_initialization->eon_title_cleanup_stack_pointer == std::optional<std::uint16_t>{0xda00}
                && exited->title_initialization->eon_mouse_reset_completed
                && exited->title_initialization->eon_title_exit_timer_vector_restored
                && exited->title_initialization->eon_title_exit_dos_interrupt_ax == std::optional<std::uint16_t>{0x4c00}
                && exited->title_initialization->continuation_address == 0x1a18
                && exited->title_initialization->state
                    == eon::MillenniumDosTitleInitializationState::descriptor_loop_exit_dos_interrupt_boundary);
            assert(mcga_runtime.session_snapshot()
                && mcga_runtime.session_snapshot()->kind
                    == eon::RuntimeSessionKind::millennium_dos_title_handoff_boundary);
            auto manager = mcga_runtime.millennium_dos_title_to_game_checkpoint();
            assert(manager && manager->eon_title_exit_adopted
                && manager->state == eon::MillenniumDosTitleToGameState::awaiting_parent_exec_return);
            for (const auto state : {
                    eon::MillenniumDosTitleToGameState::awaiting_child_status,
                    eon::MillenniumDosTitleToGameState::game_exec_boundary,
                    eon::MillenniumDosTitleToGameState::awaiting_game_process_entry,
                    eon::MillenniumDosTitleToGameState::game_startup_call_boundary}) {
                const auto drive = mcga_runtime.drive_active_native_session();
                if (!drive.accepted()) throw std::runtime_error(drive.error);
                manager = mcga_runtime.millennium_dos_title_to_game_checkpoint();
                assert(manager && manager->state == state);
            }
            assert(manager->eon_game_process && manager->eon_game_process->exact_leaf_admitted
                && manager->eon_game_process->command_tail_mode_byte == 0x01);
            const auto game = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(game && game->observed_child_process_entry
                && game->boundary.address == 0x0129);
            const auto startup = mcga_runtime.drive_active_native_session();
            if (!startup.accepted()) throw std::runtime_error(startup.error);
            const auto mcga_manager = mcga_runtime.millennium_dos_title_to_game_checkpoint();
            const auto mcga_game = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(startup.boundary_reached && mcga_manager && mcga_manager->eon_game_function_four
                && mcga_manager->eon_game_function_four->exact_driver_hash_admitted
                && mcga_manager->eon_game_function_four->eon_owned_result
                && mcga_game && mcga_game->state
                    == eon::MillenniumDosNativeProcessState::startup_local_return_boundary
                && mcga_game->boundary.address == 0x0455);
            const auto caller = mcga_runtime.drive_active_native_session();
            if (!caller.accepted()) throw std::runtime_error(caller.error);
            const auto after_caller = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_caller && after_caller->startup_palette_caller
                && after_caller->startup_palette_caller->selector_value == 0x01
                && after_caller->boundary.address == 0xd1b4);
            const auto memory_prefix = mcga_runtime.drive_active_native_session();
            if (!memory_prefix.accepted()) throw std::runtime_error(memory_prefix.error);
            const auto after_prefix = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_prefix && after_prefix->state
                == eon::MillenniumDosNativeProcessState::startup_dos_memory_interrupt_boundary);
            const auto allocations = mcga_runtime.drive_active_native_session();
            if (!allocations.accepted()) throw std::runtime_error(allocations.error);
            const auto after_allocations = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_allocations && after_allocations->startup_memory_eon_checkpoint
                && after_allocations->startup_memory_eon_checkpoint->calls.size() == 4);
            const auto static_data = mcga_runtime.drive_active_native_session();
            if (!static_data.accepted()) throw std::runtime_error(static_data.error);
            const auto after_static = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_static && after_static->startup_static_data_eon_checkpoint
                && after_static->startup_static_data_eon_checkpoint->source_size == 12'494
                && after_static->state == eon::MillenniumDosNativeProcessState::startup_game_data_allocation_boundary);
            const auto mode_open = mcga_runtime.drive_active_native_session();
            if (!mode_open.accepted()) throw std::runtime_error(mode_open.error);
            const auto after_mode_open = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_mode_open && after_mode_open->startup_allocations_eon_checkpoint
                && after_mode_open->startup_allocations_eon_checkpoint->mode_byte_value
                    == std::optional<std::uint8_t>{1});
            const auto mode_read = mcga_runtime.drive_active_native_session();
            if (!mode_read.accepted()) throw std::runtime_error(mode_read.error);
            const auto after_mode_read = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_mode_read && after_mode_read->startup_allocations_eon_checkpoint
                && after_mode_read->startup_allocations_eon_checkpoint->mode_file_payload_copied_to_eon_memory
                && after_mode_read->startup_allocations_eon_checkpoint->mode_file_bytes_read == 1024);
            const auto mode_close = mcga_runtime.drive_active_native_session();
            if (!mode_close.accepted()) throw std::runtime_error(mode_close.error);
            const auto after_mode_close = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_mode_close && after_mode_close->startup_allocations_eon_checkpoint
                && after_mode_close->startup_allocations_eon_checkpoint->mode_file_eon_handle_closed);
            const auto vector = mcga_runtime.drive_active_native_session();
            if (!vector.accepted()) throw std::runtime_error(vector.error);
            const auto tail = mcga_runtime.drive_active_native_session();
            if (!tail.accepted()) throw std::runtime_error(tail.error);
            const auto after_tail = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_tail && after_tail->startup_allocations_eon_checkpoint
                && after_tail->startup_allocations_eon_checkpoint->startup_tail_decoded_mode == 1
                && after_tail->startup_allocations_eon_checkpoint->mode_file_bytes_read == 1024);
            const auto private_request = mcga_runtime.drive_active_native_session();
            if (!private_request.accepted()) throw std::runtime_error(private_request.error);
            const auto after_private = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_private && after_private->state == eon::MillenniumDosNativeProcessState::startup_int95_boundary
                && after_private->startup_int95_request
                && after_private->startup_int95_request->selector_value == 1);
            const auto sibm = mcga_runtime.drive_active_native_session();
            if (!sibm.accepted()) throw std::runtime_error(sibm.error);
            const auto after_sibm = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_sibm && after_sibm->state
                == eon::MillenniumDosNativeProcessState::startup_sibm_voice_load_boundary
                && after_sibm->sibm_startup_eon_checkpoint
                && after_sibm->sibm_startup_eon_checkpoint->allocations.size() == 4);
            const auto voices = mcga_runtime.drive_active_native_session();
            if (!voices.accepted()) throw std::runtime_error(voices.error);
            const auto after_voices = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_voices && after_voices->state
                == eon::MillenniumDosNativeProcessState::startup_sibm_voices_loaded);
            const auto post_voice = mcga_runtime.drive_active_native_session();
            if (!post_voice.accepted()) throw std::runtime_error(post_voice.error);
            const auto after_post_voice = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_post_voice && after_post_voice->state
                == eon::MillenniumDosNativeProcessState::startup_post_voice_call);
            const auto video_setup = mcga_runtime.drive_active_native_session();
            if (!video_setup.accepted()) throw std::runtime_error(video_setup.error);
            const auto after_video_setup = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_video_setup && after_video_setup->state
                == eon::MillenniumDosNativeProcessState::startup_post_voice_video_return);
            for (const auto state : {
                    eon::MillenniumDosNativeProcessState::startup_post_voice_static_data_loaded,
                    eon::MillenniumDosNativeProcessState::startup_post_voice_gx_loaded,
                    eon::MillenniumDosNativeProcessState::startup_post_gx_private_interrupt}) {
                const auto drive = mcga_runtime.drive_active_native_session();
                if (!drive.accepted()) throw std::runtime_error(drive.error);
                const auto process = mcga_runtime.millennium_dos_native_process_checkpoint();
                assert(process && process->state == state);
            }
            bool mcga_loader_prepared = false;
            for (unsigned step = 0; step < 20; ++step) {
                const auto drive = mcga_runtime.drive_active_native_session();
                if (!drive.accepted()) throw std::runtime_error(drive.error);
                const auto process = mcga_runtime.millennium_dos_native_process_checkpoint();
                if (process && process->post_gx_mode && process->post_gx_mode->mcga_first_source_offset) {
                    assert(process->post_gx_mode->mode == 1
                        && *process->post_gx_mode->mcga_first_source_offset == 6
                        && process->post_gx_mode->mcga_filename_offset == 0x104a);
                    mcga_loader_prepared = true;
                    break;
                }
            }
            assert(mcga_loader_prepared);
            const auto open = mcga_runtime.drive_active_native_session();
            if (!open.accepted()) throw std::runtime_error(open.error);
            const auto opened = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(opened && opened->post_gx_mode
                && opened->post_gx_mode->mcga_eon_file_handle == 1
                && opened->post_gx_mode->mcga_eon_seek_offset == 6);
            const auto header = mcga_runtime.drive_active_native_session();
            if (!header.accepted()) throw std::runtime_error(header.error);
            const auto loaded_header = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(loaded_header && loaded_header->post_gx_mode
                && loaded_header->post_gx_mode->mcga_eon_record_segment
                && loaded_header->post_gx_mode->mcga_eon_payload_bytes == 3433
                && loaded_header->post_gx_mode->mcga_eon_seek_offset == 34
                && !loaded_header->post_gx_mode->mcga_eon_file_closed);
            const auto payload = mcga_runtime.drive_active_native_session();
            if (!payload.accepted()) throw std::runtime_error(payload.error);
            const auto closed = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(closed && closed->post_gx_mode
                && closed->post_gx_mode->mcga_eon_record_segment == loaded_header->post_gx_mode->mcga_eon_record_segment
                && closed->post_gx_mode->mcga_eon_payload_bytes == 3433
                && closed->post_gx_mode->mcga_eon_seek_offset == 3467
                && closed->post_gx_mode->mcga_eon_file_closed);
            const auto post_gx_palette = mcga_runtime.drive_active_native_session();
            if (!post_gx_palette.accepted()) throw std::runtime_error(post_gx_palette.error);
            const auto prepared_palette = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(prepared_palette && prepared_palette->post_gx_mode
                && prepared_palette->post_gx_mode->mcga_eon_palette_prepared
                && prepared_palette->post_gx_mode->mcga_eon_file_closed);
            const auto bios = mcga_runtime.drive_active_native_session();
            if (!bios.accepted()) throw std::runtime_error(bios.error);
            const auto applied_palette = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(applied_palette && applied_palette->post_gx_mode
                && applied_palette->post_gx_mode->mcga_eon_bios_returned
                && applied_palette->post_gx_mode->mcga_eon_dac_writes.size() == 255);
            const auto presentation = mcga_runtime.millennium_dos_mcga_presentation_state();
            assert(presentation && presentation->native_dac_active && presentation->palette[0]
                && presentation->palette[254] && !presentation->palette[255]);
            for (const auto i : {0U, 254U}) {
                const auto& color = applied_palette->post_gx_mode->mcga_eon_dac_writes[i].color;
                assert(presentation->palette[i]->red == color.red
                    && presentation->palette[i]->green == color.green
                    && presentation->palette[i]->blue == color.blue);
            }
            const auto returned = mcga_runtime.drive_active_native_session();
            if (!returned.accepted()) throw std::runtime_error(returned.error);
            const auto loader_return = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(loader_return && loader_return->post_gx_mode
                && loader_return->post_gx_mode->mcga_eon_loader_return == 0x10e1);
            const auto mode_caller = mcga_runtime.drive_active_native_session();
            if (!mode_caller.accepted()) throw std::runtime_error(mode_caller.error);
            const auto caller_return = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(caller_return && caller_return->post_gx_mode
                && caller_return->post_gx_mode->mcga_eon_caller_return == 0xd394
                && caller_return->state == eon::MillenniumDosNativeProcessState::startup_post_gx_mode_checked);
            const auto setup = mcga_runtime.drive_active_native_session();
            if (!setup.accepted()) throw std::runtime_error(setup.error);
            const auto after_setup = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_setup && after_setup->post_gx_video_setup
                && after_setup->post_gx_video_setup->mode == 1
                && after_setup->state == eon::MillenniumDosNativeProcessState::startup_post_gx_video_setup);
            const auto palette = mcga_runtime.drive_active_native_session();
            if (!palette.accepted()) throw std::runtime_error(palette.error);
            const auto after_palette = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_palette && after_palette->post_gx_palette
                && after_palette->post_gx_palette->mode == 1
                && after_palette->state == eon::MillenniumDosNativeProcessState::startup_post_gx_palette_complete);
            const auto palette_return = mcga_runtime.drive_active_native_session();
            if (!palette_return.accepted()) throw std::runtime_error(palette_return.error);
            const auto after_return = mcga_runtime.millennium_dos_native_process_checkpoint();
            assert(after_return && after_return->post_gx_palette_return
                && after_return->post_gx_palette_return->ax == 0x1001
                && after_return->post_gx_palette_return->next_call == 0xd39d
                && after_return->state == eon::MillenniumDosNativeProcessState::startup_post_gx_palette_return);
            // A title handoff alone cannot authorize a DAC retrace.
            assert(!mcga_runtime.millennium_dos_title_retrace_driver());
            assert(!mcga_runtime.tick_millennium_dos_title_mcga_retrace(generation, 11).accepted);
            if (std::getenv("EON_TEST_MCGA_FULL_TITLE_LOOP")) {
                bool pending_dac = false;
                for (unsigned step = 0; step < 64; ++step) {
                    const auto drive = mcga_runtime.drive_active_native_session(1);
                    if (!drive.accepted()) throw std::runtime_error(drive.error);
                    const auto process = mcga_runtime.millennium_dos_native_process_checkpoint();
                    if (process && process->state
                        == eon::MillenniumDosNativeProcessState::startup_post_gx_mcga_dac_pending) {
                        pending_dac = true;
                        break;
                    }
                }
                assert(pending_dac && mcga_runtime.millennium_dos_title_retrace_driver()
                    == eon::MillenniumDosVideoDriverKind::mcga);
                assert(!mcga_runtime.tick_millennium_dos_title_mcga_retrace(generation + 1U, 11).accepted);
                assert(!mcga_runtime.tick_millennium_dos_title_mcga_retrace(generation, 0).accepted);
                assert(mcga_runtime.tick_millennium_dos_title_mcga_retrace(generation, 11).accepted);
                const auto resumed = mcga_runtime.millennium_dos_native_process_checkpoint();
                assert(resumed && resumed->post_gx_mcga_workspace
                    && resumed->post_gx_mcga_workspace->next_address == 0xc82);
                assert(!mcga_runtime.tick_millennium_dos_title_mcga_retrace(generation, 12).accepted);
                for (const auto& [state, address] : {
                        std::pair{eon::MillenniumDosNativeProcessState::startup_post_gx_mcga_handler_return, 0xc87},
                        std::pair{eon::MillenniumDosNativeProcessState::startup_post_gx_mcga_dispatcher_return, 0x12}}) {
                    const auto drive = mcga_runtime.drive_active_native_session(1);
                    if (!drive.accepted()) throw std::runtime_error(drive.error);
                    const auto checkpoint = mcga_runtime.millennium_dos_native_process_checkpoint();
                    assert(checkpoint && checkpoint->state == state && checkpoint->post_gx_mcga_workspace
                        && checkpoint->post_gx_mcga_workspace->next_address == address);
                }
                assert(!mcga_runtime.millennium_dos_title_retrace_driver());
                const auto interrupt = mcga_runtime.drive_active_native_session(1);
                if (!interrupt.accepted()) throw std::runtime_error(interrupt.error);
                const auto resumed_caller = mcga_runtime.millennium_dos_native_process_checkpoint();
                assert(resumed_caller && resumed_caller->state
                    == eon::MillenniumDosNativeProcessState::startup_post_gx_table_call_prepared
                    && resumed_caller->post_gx_mcga_workspace
                    && resumed_caller->post_gx_mcga_workspace->next_address == 0xd52b
                    && resumed_caller->post_gx_table_call && !resumed_caller->post_gx_table_call->ax_known);
                for (const auto state : {
                        eon::MillenniumDosNativeProcessState::startup_post_gx_table_prefix_executed,
                        eon::MillenniumDosNativeProcessState::startup_post_gx_drawing_prefix_executed,
                        eon::MillenniumDosNativeProcessState::startup_post_gx_table_loop_executed,
                        eon::MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared}) {
                    const auto drive = mcga_runtime.drive_active_native_session(1);
                    if (!drive.accepted()) throw std::runtime_error(drive.error);
                    const auto checkpoint = mcga_runtime.millennium_dos_native_process_checkpoint();
                    assert(checkpoint && checkpoint->state == state);
                }
                bool status_ready = false;
                for (unsigned step = 0; step < 2048; ++step) {
                    const auto checkpoint = mcga_runtime.millennium_dos_native_process_checkpoint();
                    if (checkpoint && checkpoint->post_gx_sequence
                        && checkpoint->post_gx_sequence->next_instruction == 0x531d) {
                        status_ready = true;
                        break;
                    }
                    const auto drive = mcga_runtime.drive_active_native_session(1);
                    if (!drive.accepted()) throw std::runtime_error(drive.error);
                }
                if (!status_ready) {
                    const auto stopped = mcga_runtime.millennium_dos_native_process_checkpoint();
                    const auto memory = mcga_runtime.native_runtime_memory_checkpoint();
                    int opcode = -1;
                    if (stopped && stopped->post_gx_sequence && memory) {
                        const auto& sequence = *stopped->post_gx_sequence;
                        const auto physical = static_cast<unsigned>(sequence.helper_segment) * 16U + sequence.helper_offset;
                        for (const auto& cell : memory->initialized_bytes)
                            if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                                && cell.location.segment && *cell.location.segment * 16U + cell.location.offset == physical)
                                opcode = cell.value;
                    }
                    throw std::runtime_error("MCGA status not reached: state="
                        + std::to_string(stopped ? static_cast<int>(stopped->state) : -1)
                        + " instruction=" + std::to_string(stopped && stopped->post_gx_sequence
                            ? stopped->post_gx_sequence->next_instruction : 0)
                        + " target=" + std::to_string(stopped && stopped->post_gx_sequence
                            ? stopped->post_gx_sequence->next_target : 0)
                        + " opcode=" + std::to_string(opcode)
                        + " phase=" + std::to_string(stopped && stopped->post_gx_sequence
                            ? stopped->post_gx_sequence->status_panel_init_phase : 0));
                }
                const auto before_status = mcga_runtime.millennium_dos_native_process_checkpoint();
                assert(before_status && before_status->post_gx_sequence);
                const auto before_pixels = mcga_runtime.native_runtime_display_cells();
                const auto draw_status = mcga_runtime.drive_active_native_session(1);
                if (!draw_status.accepted()) throw std::runtime_error(draw_status.error);
                const auto after_status = mcga_runtime.millennium_dos_native_process_checkpoint();
                assert(after_status && after_status->post_gx_sequence
                    && after_status->post_gx_sequence->next_instruction == 0xd3b1);
                if (before_status->post_gx_sequence->status_video_segment == 0xa000) {
                    const auto after_pixels = mcga_runtime.native_runtime_display_cells();
                    assert(before_pixels && after_pixels && *before_pixels != *after_pixels);
                }
            }
        }
    }
    auto ega_launch = launch;
    // Exercise the default profile through the actual controller and map
    // session. Explicit EGA and MCGA selections are covered separately.
    assert(ega_launch.request.dos_video_profile == eon::MillenniumDosVideoProfilePreference::ega640);
    assert(!ega_launch.request.dos_video_profile_explicit);
    // Exercise the same transition through the controller used by SDL.
    // The coordinator alone cannot detect a missing controller drive state.
    {
        eon::NativeSessionController controller;
        assert(controller.launch_direct(ega_launch.request, releases).accepted());
        assert(controller.observe_input(eon::RuntimeInputObservation::ascii('0'))
            == eon::RuntimeInputDisposition::boundary_reached);
        assert(controller.tick_millennium_dos_compatibility_runner());
        assert(controller.drive_millennium_dos_session(256).accepted);
        const auto title = controller.millennium_dos_title_compatibility_checkpoint();
        assert(title);
        for (std::uint64_t tick = 1; tick <= 5; ++tick)
            assert(controller.tick_millennium_dos_title_ega_retrace(title->generation, tick).accepted);
        assert(controller.observe_input(eon::RuntimeInputObservation::available_character())
            == eon::RuntimeInputDisposition::boundary_reached);
        for (std::uint64_t tick = 6; tick <= 10; ++tick)
            assert(controller.tick_millennium_dos_title_ega_retrace(title->generation, tick).accepted);
        assert(controller.drive_active_native_session().accepted());
        assert(controller.state() == eon::NativeSessionState::millennium_dos_title_handoff_boundary);
        const auto handoff = controller.drive_active_native_session();
        assert(handoff.accepted() && handoff.boundary_reached);
        const auto process = controller.millennium_dos_title_to_game_checkpoint();
        assert(process && process->eon_parent_exec_return_applied);
        for (int step = 0; step < 3; ++step) {
            const auto next = controller.drive_active_native_session();
            assert(next.accepted() && next.boundary_reached);
        }
        const auto game = controller.millennium_dos_title_to_game_checkpoint();
        assert(game && game->eon_child_status_applied && game->eon_game_exec_requested
            && game->eon_game_process && game->eon_game_process->exact_leaf_admitted);
    }
    eon::ReleaseRuntimeCoordinator ega_runtime;
    assert(ega_runtime.acquire(ega_launch));
    assert(ega_runtime.observe_input(eon::RuntimeInputObservation::ascii('0'))
        == eon::RuntimeInputDisposition::boundary_reached);
    assert(ega_runtime.tick_millennium_dos_compatibility_runner());
    const auto ega_stop = ega_runtime.drive_millennium_dos_session(256);
    const auto ega_runtime_checkpoint = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(ega_stop.accepted
        && ega_stop.stop_reason
            == eon::MillenniumDosSessionStopReason::eon_compatibility_boundary
        && ega_stop.stop_before_address == 0x0127
        && ega_stop.eon_setup_int15_no_cassette
        && !ega_stop.external_observation_requirement
        && ega_runtime_checkpoint && ega_runtime_checkpoint->title_initialization
        && ega_runtime_checkpoint->title_initialization->descriptor_loop_owned
        && ega_runtime_checkpoint->title_initialization->descriptor_loop_iteration == 37
        && ega_runtime_checkpoint->title_initialization->state
            == eon::MillenniumDosTitleInitializationState::
                descriptor_loop_wait_private_interrupt_boundary);
    const auto generation = ega_runtime_checkpoint->generation;
    const auto early_input = ega_runtime.observe_input(
        eon::RuntimeInputObservation::available_character());
    if (early_input != eon::RuntimeInputDisposition::ignored) {
        const auto snapshot = ega_runtime.session_snapshot();
        throw std::runtime_error("Early EGA title input was not ignored; disposition="
            + std::to_string(static_cast<int>(early_input)) + ", session="
            + (snapshot ? std::to_string(static_cast<int>(snapshot->kind)) : "none")
            + ", contract=" + (snapshot
                ? std::to_string(static_cast<int>(snapshot->input_contract)) : "none"));
    }
    const auto early_input_checkpoint = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(early_input_checkpoint && early_input_checkpoint->title_initialization
        && early_input_checkpoint->title_initialization->continuation_address == 0x0127
        && !ega_runtime.millennium_dos_title_to_game_checkpoint());
    assert(!ega_runtime.millennium_dos_ega_presentation_state());
    const auto stale_retrace = ega_runtime.tick_millennium_dos_title_ega_retrace(
        generation + 1U, 1);
    assert(!stale_retrace.accepted && stale_retrace.generation == generation + 1U);
    const auto accepted_retrace = ega_runtime.tick_millennium_dos_title_ega_retrace(
        generation, 1);
    if (!accepted_retrace.accepted) {
        throw std::runtime_error(accepted_retrace.error);
    }
    assert(accepted_retrace.accepted && accepted_retrace.generation == generation
        && accepted_retrace.host_tick == 1);
    const auto first_pass_checkpoint = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(first_pass_checkpoint && first_pass_checkpoint->title_initialization
        && first_pass_checkpoint->title_initialization->eon_ega_draw_rows.size() == 15
        && first_pass_checkpoint->title_initialization->eon_draw_outer_cx_initial == 5
        && first_pass_checkpoint->title_initialization->eon_draw_outer_cx_remaining == 4
        && first_pass_checkpoint->title_initialization->eon_draw_outer_pass_count == 1
        && !first_pass_checkpoint->title_initialization->eon_draw_outer_loop_completed
        && first_pass_checkpoint->title_initialization->continuation_address == 0x0127);
    for (std::uint64_t host_tick = 2; host_tick <= 5; ++host_tick) {
        const auto repeated_pass = ega_runtime.tick_millennium_dos_title_ega_retrace(
            generation, host_tick);
        if (!repeated_pass.accepted) throw std::runtime_error(repeated_pass.error);
        assert(repeated_pass.accepted && repeated_pass.host_tick == host_tick);
    }
    const auto retrace_checkpoint = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    const eon::MillenniumDosTitleEgaDrawCallerCheckpoint* unaligned_draw = nullptr;
    if (retrace_checkpoint && retrace_checkpoint->title_initialization) {
        const auto& rows = retrace_checkpoint->title_initialization->eon_ega_draw_rows;
        const auto found = std::ranges::find_if(rows, [](const auto& row) {
            return row.table_word_zero == 0x002e;
        });
        if (found != rows.end()) unaligned_draw = &*found;
    }
    const auto has_completed_first_ega_row = [&] {
        if (!retrace_checkpoint || !retrace_checkpoint->title_initialization
            || retrace_checkpoint->title_initialization->eon_ega_draw_rows.empty())
            return false;
        const auto& row = retrace_checkpoint->title_initialization->eon_ega_draw_rows.front();
        return row.table_word_zero == 0x001c && row.table_word_two == 0x007c
            && row.eon_function_six_next_instruction == 0x09fd
            && row.eon_function_six_aligned_setup_completed
            && row.eon_function_six_setup_next_instruction == 0x099a
            && row.eon_function_six_planar_copy_completed
            && row.eon_function_six_copy_byte_count == 4
            && row.eon_function_six_copy_height == 23
            && row.eon_function_six_plane_write_count == 4U * 4U * 23U
            && row.eon_function_six_unknown_masked_write_count == 0
            && row.eon_function_six_plane_write_sha256.size() == 64
            && row.eon_draw_loop_return_chain_completed
            && row.eon_draw_loop_saved_si == 0x1768
            && row.eon_draw_loop_saved_cx == 0x000f
            && row.eon_draw_loop_next_si == 0x176c
            && row.eon_draw_loop_next_cx == 0x000e
            && row.eon_draw_loop_next_instruction == 0x191f
            && row.eon_draw_loop_iteration == 1;
    }();
    assert(retrace_checkpoint && retrace_checkpoint->title_initialization
        && retrace_checkpoint->title_initialization->eon_ega_retrace_result
        && retrace_checkpoint->title_initialization->eon_ega_retrace_result->generation
            == generation
        && retrace_checkpoint->title_initialization->eon_ega_draw_rows.size() == 75
        && has_completed_first_ega_row
        && unaligned_draw
        && unaligned_draw->table_word_zero == 0x002e
        && unaligned_draw->eon_function_six_alignment_next_instruction == 0x0a5d
        && unaligned_draw->eon_function_six_next_instruction == 0x09fd
        && unaligned_draw->eon_function_six_unaligned_entry
        && unaligned_draw->eon_function_six_unaligned_entry->entry_instruction_address == 0x0a5d
        && unaligned_draw->eon_function_six_unaligned_entry->next_instruction_address == 0x0aae
        && unaligned_draw->eon_function_six_unaligned_entry->stack_pointer_before == 0xd9dc
        && unaligned_draw->eon_function_six_unaligned_entry->stack_pointer_after_pops == 0xd9e4
        && unaligned_draw->eon_function_six_unaligned_entry->height == 23
        && unaligned_draw->eon_function_six_unaligned_entry->interior_full_byte_count == 3
        && unaligned_draw->eon_function_six_unaligned_entry->plane_bitmap == 0x0f
        && unaligned_draw->eon_function_six_unaligned_entry->destination_xchg_count == 5
        && unaligned_draw->eon_function_six_unaligned_entry->selected_plane
        && unaligned_draw->eon_function_six_unaligned_first_xchg
        && unaligned_draw->eon_function_six_unaligned_first_xchg->xchg_instruction_address == 0x0ae4
        && unaligned_draw->eon_function_six_unaligned_first_xchg->xchg.memory_applied
        && unaligned_draw->eon_function_six_unaligned_second_xchg
        && unaligned_draw->eon_function_six_unaligned_second_xchg->xchg_instruction_address == 0x0af8
        && unaligned_draw->eon_function_six_unaligned_full_byte_xchg_count == 3
        && unaligned_draw->eon_function_six_unaligned_trailing_edge_xchg
        && unaligned_draw->eon_function_six_unaligned_trailing_edge_xchg->xchg_instruction_address == 0x0b10
        && unaligned_draw->eon_function_six_unaligned_completed_row_count == 92
        && unaligned_draw->eon_function_six_unaligned_completed_plane_count == 4
        && unaligned_draw->eon_function_six_unaligned_repeated_xchgs.size() == 455
        && unaligned_draw->eon_draw_loop_tail_completed
        && retrace_checkpoint->title_initialization->continuation_address == 0x1c28
        && retrace_checkpoint->title_initialization->eon_draw_outer_cx_initial == 5
        && retrace_checkpoint->title_initialization->eon_draw_outer_cx_remaining == 0
        && retrace_checkpoint->title_initialization->eon_draw_outer_pass_count == 5
        && retrace_checkpoint->title_initialization->eon_draw_outer_loop_completed
        && retrace_checkpoint->eon_virtual_vga
        && retrace_checkpoint->eon_virtual_vga->ega_mode_memory_clear_completed
        && retrace_checkpoint->eon_virtual_vga->ega_mode_memory_clear_byte_count
            == 4U * 16'000U
        && retrace_checkpoint->eon_virtual_vga->ega_sequencer_registers[2] == 0x0f
        && retrace_checkpoint->eon_virtual_vga->ega_graphics_controller_write_is_eon_owned
        && std::ranges::any_of(
            retrace_checkpoint->title_initialization->register_effects, [](const auto& effect) {
                return effect.instruction_address == 0x09ec
                    && effect.register_name == "GC3_RESTORE" && effect.value == 0;
            })
        && std::ranges::any_of(
            retrace_checkpoint->title_initialization->register_effects, [](const auto& effect) {
                return effect.instruction_address == 0x09f3
                    && effect.register_name == "GC8_RESTORE" && effect.value == 0xff;
            })
        && std::ranges::any_of(
            retrace_checkpoint->title_initialization->register_effects, [](const auto& effect) {
                return effect.instruction_address == 0x09f7
                    && effect.register_name == "SEQUENCER_MAP_MASK_RESTORE"
                    && effect.value == 0x0f;
            })
        && retrace_checkpoint->title_initialization->boundary.call_address == 0x1764
        && retrace_checkpoint->title_initialization->boundary.interrupt_address == 0x0127
        && retrace_checkpoint->title_initialization->boundary.function == 0x0006
        && !retrace_checkpoint->title_initialization->boundary.result_observed);

    const auto repeated_retrace = ega_runtime.tick_millennium_dos_title_ega_retrace(
        generation, 5);
    assert(!repeated_retrace.accepted);
    const auto ega_native_memory = ega_runtime.native_runtime_memory_checkpoint();
    assert(ega_native_memory);
    std::array<std::size_t, 4> ega_written_bytes_by_plane{};
    for (const auto& cell : ega_native_memory->initialized_bytes) {
        if (cell.location.address_space == eon::NativeRuntimeAddressSpace::ega_planar
            && cell.location.segment && *cell.location.segment < ega_written_bytes_by_plane.size()) {
            ++ega_written_bytes_by_plane[*cell.location.segment];
        }
    }
    assert((ega_written_bytes_by_plane
        == std::array<std::size_t, 4>{16'000, 16'000, 16'000, 16'000}));
    for (std::uint8_t plane = 0; plane < 4U; ++plane) {
        for (const auto offset : {0U, 15'999U}) {
            const auto cleared = std::ranges::find_if(ega_native_memory->initialized_bytes,
                [plane, offset](const auto& cell) {
                    return cell.location.address_space
                            == eon::NativeRuntimeAddressSpace::ega_planar
                        && cell.location.segment == plane
                        && cell.location.offset == offset;
                });
            assert(cleared != ega_native_memory->initialized_bytes.end()
                && cleared->value == 0);
        }
    }
    const auto& ega_planar = *ega_runtime_checkpoint->title_initialization;
    assert(ega_planar.eon_planar_output_present
        && ega_planar.eon_planar_output_segment != 0
        && ega_planar.eon_planar_transform_width != 0
        && ega_planar.eon_planar_transform_height != 0
        && ega_planar.eon_planar_plane_stride != 0
        && ega_planar.eon_planar_output_byte_count
            == 4U * ega_planar.eon_planar_plane_stride
        && static_cast<std::uint32_t>(ega_planar.eon_planar_output_offset)
            + ega_planar.eon_planar_output_byte_count <= 0x10000U
        && ega_planar.eon_planar_descriptor_iteration > 0
        && ega_planar.eon_planar_descriptor_iteration <= 37
        && ega_planar.eon_planar_lookup_file_offset
            < ega_planar.title_library_first_read_count
        && ega_planar.eon_planar_output_sha256.size() == 64
        && !ega_planar.eon_planar_outputs.empty()
        && ega_planar.eon_planar_outputs.back().segment
            == ega_planar.eon_planar_output_segment
        && ega_planar.eon_planar_outputs.back().bytes_sha256
            == ega_planar.eon_planar_output_sha256
        && ega_planar.eon_planar_outputs.size() == 38
        && ega_planar.eon_planar_outputs.front().descriptor_iteration == 0
        && ega_planar.eon_planar_outputs.front().transform_width == 200
        && ega_planar.eon_planar_outputs.front().transform_height == 320
        && ega_planar.eon_planar_outputs.front().plane_stride == 16000
        && ega_planar.eon_planar_outputs.front().byte_count == 64000);
    const auto ega_compatibility = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(ega_compatibility && ega_compatibility->eon_video_driver
        && ega_compatibility->eon_video_driver->provenance
            == eon::MillenniumDosVideoDriverEonProvenance::eon_default_ega640
        && ega_compatibility->eon_video_driver->driver_kind
            == eon::MillenniumDosVideoDriverKind::ega640
        && ega_compatibility->eon_video_driver->admitted_byte_count == 4632
        && ega_compatibility->eon_video_driver->video_mode_request.eon_provenance
        && ega_compatibility->eon_video_driver->video_mode_request.mode == 0x0e
        && ega_compatibility->eon_video_driver->video_mode_request.width == 640
        && ega_compatibility->eon_video_driver->video_mode_request.height == 200
        && !ega_compatibility->eon_video_driver->video_mode_request.sdl_applied
        && !ega_compatibility->eon_video_driver->mill_com_selector_observed
        && !ega_compatibility->eon_video_driver->dos_setvect_observed);
    assert(ega_compatibility->eon_video_function_four
        && ega_compatibility->eon_video_function_four->driver_kind
            == eon::MillenniumDosVideoDriverKind::ega640
        && ega_compatibility->eon_video_function_four->wrapper_return_address == 0x1ad1
        && ega_compatibility->eon_video_function_four->function_address == 0x0c17
        && ega_compatibility->eon_video_function_four->first_int10
        && ega_compatibility->eon_video_function_four->first_int10->instruction_address == 0x046d
        && !ega_compatibility->eon_video_function_four->original_bios_observed);
    assert(ega_compatibility->eon_virtual_vga_palette
        && ega_compatibility->eon_virtual_vga_palette->driver_kind
            == eon::MillenniumDosVideoDriverKind::ega640
        && ega_compatibility->eon_virtual_vga_palette->request_count == 16
        && ega_compatibility->eon_virtual_vga_palette->remaining_loop_iterations_executed == 15
        && ega_compatibility->eon_virtual_vga_palette->next_dos_boundary
        && ega_compatibility->eon_virtual_vga_palette->next_dos_boundary->instruction_address
            == 0x1b26);
    assert(ega_compatibility->eon_dos_memory_chain
        && ega_compatibility->eon_dos_memory_chain->stop
            == eon::MillenniumDosTitleMemoryEonStop::next_file_open_request
        && ega_compatibility->eon_dos_memory_chain->next_open_boundary
        && ega_compatibility->eon_dos_memory_chain->next_open_boundary->instruction_address
            == 0x1af9);
    assert(ega_compatibility->eon_dos_file_chain
        && ega_compatibility->eon_dos_file_chain->selected_mode == 4
        && ega_compatibility->eon_dos_file_chain->next_read_boundary
        && ega_compatibility->eon_dos_file_chain->next_read_boundary->instruction_address
            == 0x057c);
    assert(ega_compatibility->eon_dos_library_read_chain
        && ega_compatibility->eon_dos_library_read_chain->selected_mode == 4
        && ega_compatibility->eon_dos_library_read_chain->completed_call_count == 10
        && ega_compatibility->eon_dos_library_read_chain->source_bytes_returned == 18907
        && ega_compatibility->eon_dos_library_read_chain->eof_zero_return_count == 8
        && ega_compatibility->eon_dos_library_read_chain->next_boundary
        && ega_compatibility->eon_dos_library_read_chain->next_boundary->instruction_address
            == 0x1bef);
    assert(!ega_compatibility->eon_vga_palette_block
        && ega_compatibility->eon_dos_vector_zero_prefix
        && ega_compatibility->eon_dos_vector_zero_prefix->driver_kind
            == eon::MillenniumDosVideoDriverKind::ega640
        && ega_compatibility->eon_dos_vector_zero_prefix->selected_mode == 4
        && ega_compatibility->eon_dos_vector_zero_prefix->next_boundary
        && ega_compatibility->eon_dos_vector_zero_prefix->next_boundary->instruction_address
            == 0x10f4
        && !ega_compatibility->eon_dos_vector_zero_prefix->dos_vector_result_supplied
        && !ega_compatibility->eon_dos_vector_zero_prefix->vector_table_mutated
        && !ega_compatibility->eon_dos_vector_zero_prefix->original_dos_observed);
    assert(ega_compatibility->eon_virtual_dos_vector_policy
        && ega_compatibility->eon_virtual_dos_vector_policy->driver_kind
            == eon::MillenniumDosVideoDriverKind::ega640
        && ega_compatibility->eon_virtual_dos_vector_policy->selected_mode == 4
        && ega_compatibility->eon_virtual_dos_vector_policy->completed_call_count == 4
        && ega_compatibility->eon_virtual_dos_vector_policy->next_boundary
        && ega_compatibility->eon_virtual_dos_vector_policy->next_boundary->instruction_address
            == 0x1ab9
        && ega_compatibility->eon_virtual_dos_vector_policy->next_boundary->bx == 0x1146
        && !ega_compatibility->eon_virtual_dos_vector_policy->original_dos_observed);
    const auto ega_memory = ega_runtime.native_runtime_memory_checkpoint();
    assert(ega_memory);
    const auto ega_has_byte = [&](const std::uint16_t segment,
        const std::uint16_t offset, const std::uint8_t expected) {
        return std::ranges::any_of(ega_memory->initialized_bytes,
            [&](const auto& cell) {
                return cell.location.address_space
                        == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == segment
                    && cell.location.offset == offset && cell.value == expected;
            });
    };
    const auto ega_title_segment = ega_compatibility->process.cs;
    const auto ega_read_word = [&](const std::uint16_t segment,
        const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto low = std::ranges::find_if(ega_memory->initialized_bytes,
            [&](const auto& cell) {
                return cell.location.address_space
                        == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == segment
                    && cell.location.offset == offset;
            });
        const auto high = std::ranges::find_if(ega_memory->initialized_bytes,
            [&](const auto& cell) {
                return cell.location.address_space
                        == eon::NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment == segment
                    && cell.location.offset == static_cast<std::uint16_t>(offset + 1U);
            });
        if (low == ega_memory->initialized_bytes.end()
            || high == ega_memory->initialized_bytes.end()) return std::nullopt;
        return static_cast<std::uint16_t>(low->value
            | (static_cast<std::uint16_t>(high->value) << 8U));
    };
    assert(ega_has_byte(0,0x0000,0x24)&&ega_has_byte(0,0x0001,0x11)
        &&ega_has_byte(0,0x0002,static_cast<std::uint8_t>(ega_title_segment & 0xffU))
        &&ega_has_byte(0,0x0003,static_cast<std::uint8_t>(ega_title_segment >> 8U))
        &&ega_has_byte(0,0x0010,0x24)&&ega_has_byte(0,0x0011,0x11)
        &&ega_has_byte(0,0x0012,static_cast<std::uint8_t>(ega_title_segment & 0xffU))
        &&ega_has_byte(0,0x0013,static_cast<std::uint8_t>(ega_title_segment >> 8U)));
    const auto ega_source_offset = ega_read_word(ega_title_segment, 0x1341);
    const auto ega_source_segment = ega_read_word(ega_title_segment, 0x1343);
    assert(ega_source_offset == 0x1420 && ega_source_segment
        && ega_read_word(ega_title_segment, 0x1768) == 0x001c
        && ega_read_word(ega_title_segment, 0x176a) == 0x007c);
    assert(ega_read_word(ega_title_segment, 0x1349) == 0x133d
        && ega_read_word(ega_title_segment, 0x134b) == ega_title_segment);
    assert(ega_read_word(ega_title_segment, 0x135b).has_value());
    const auto& ega_draw_state = *retrace_checkpoint->title_initialization;
    assert(ega_draw_state.eon_ega_draw_caller
        && ega_draw_state.eon_ega_draw_caller->descriptor_height
            == ega_read_word(ega_title_segment, 0x1357)
        && ega_draw_state.eon_ega_draw_caller->descriptor_width
            == ega_read_word(ega_title_segment, 0x1359)
        && ega_draw_state.eon_ega_draw_caller->descriptor_height != 0
        && ega_draw_state.eon_ega_draw_caller->descriptor_width != 0);
    const auto ega_attribute = ega_read_word(ega_title_segment, 0x135b);
    assert(ega_attribute && ega_draw_state.eon_ega_draw_caller->eon_function_six_descriptor_width
            == ega_read_word(ega_title_segment, 0x1359)
        && ega_draw_state.eon_ega_draw_caller->eon_function_six_attribute
            == static_cast<std::uint8_t>(*ega_attribute)
        && ega_draw_state.eon_ega_draw_caller->eon_function_six_port_value
            == static_cast<std::uint16_t>((static_cast<std::uint16_t>(
                static_cast<std::uint8_t>(static_cast<std::uint8_t>(*ega_attribute) << 3U)) << 8U)
                | 0x0003U));
    assert(ega_draw_state.eon_ega_draw_caller->eon_function_six_source_segment != 0
        && ega_draw_state.eon_ega_draw_caller->eon_function_six_source_offset != 0
        && ega_draw_state.eon_ega_draw_caller->eon_function_six_source_width != 0
        && ega_draw_state.eon_ega_draw_caller->eon_function_six_source_height != 0);
    assert(ega_draw_state.eon_ega_draw_caller->eon_function_six_source_segment
        == ega_read_word(ega_title_segment, 0x1343));
    assert(ega_draw_state.eon_ega_draw_caller->eon_function_six_lookup_table_offset != 0
        && ega_read_word(ega_compatibility->eon_video_driver->load_segment,
            static_cast<std::uint16_t>(ega_draw_state.eon_ega_draw_caller
                ->eon_function_six_lookup_table_offset + 2U))
            == ega_draw_state.eon_ega_draw_caller->eon_function_six_lookup_dx);
    assert(ega_has_byte(ega_title_segment,0xd9e2,
        static_cast<std::uint8_t>(ega_draw_state.eon_ega_draw_caller
            ->eon_function_six_flags_push & 0xffU)));
    const auto ega_source_output = std::ranges::find_if(
        ega_draw_state.eon_planar_outputs, [&](const auto& output) {
            return output.segment == *ega_source_segment
                && output.offset == *ega_source_offset
                && output.byte_count == 0x0170;
        });
    assert(ega_source_output != ega_draw_state.eon_planar_outputs.end());
    std::vector<std::uint8_t> ega_source_bytes;
    ega_source_bytes.reserve(ega_source_output->byte_count);
    for (std::uint32_t index = 0; index < ega_source_output->byte_count; ++index) {
        const auto cell = std::ranges::find_if(ega_memory->initialized_bytes,
            [&](const auto& candidate) {
                return candidate.location.address_space
                        == eon::NativeRuntimeAddressSpace::dos_segmented
                    && candidate.location.segment == *ega_source_segment
                    && candidate.location.offset
                        == static_cast<std::uint16_t>(*ega_source_offset + index);
            });
        assert(cell != ega_memory->initialized_bytes.end());
        ega_source_bytes.push_back(cell->value);
    }
    assert(eon::to_hex(eon::sha256(ega_source_bytes))
        == ega_source_output->bytes_sha256);

    // A detached result must leave the owned MCGA retrace boundary unchanged.
    const auto compatibility_title_checkpoint = [&]() {
        const auto value = compatible_runtime.millennium_dos_title_compatibility_checkpoint();
        assert(value && value->title_initialization);
        return *value->title_initialization;
    };
    const auto compatibility_sequence = [&]() {
        return compatibility_title_checkpoint().last_sequence + 1;
    };
    const auto before_private_result = compatibility_title_checkpoint();
    const auto before_private_memory = compatible_runtime.native_runtime_memory_diagnostics();
    assert(before_private_memory);
    const auto rejected_private_result =
        compatible_runtime.observe_millennium_dos_title_private_interrupt_result(
            {compatibility_sequence() + 1U,0x0127,0x0129,0x0101,0x7202});
    assert(!rejected_private_result.accepted
        &&!rejected_private_result.error.empty());
    const auto after_private_result = compatibility_title_checkpoint();
    const auto after_private_memory = compatible_runtime.native_runtime_memory_diagnostics();
    assert(after_private_memory
        &&after_private_result.state==before_private_result.state
        &&after_private_result.last_sequence==before_private_result.last_sequence
        &&after_private_result.boundary.call_address
            ==before_private_result.boundary.call_address
        &&after_private_result.boundary.wrapper_address
            ==before_private_result.boundary.wrapper_address
        &&after_private_result.boundary.interrupt_address
            ==before_private_result.boundary.interrupt_address
        &&after_private_result.boundary.interrupt
            ==before_private_result.boundary.interrupt
        &&after_private_result.boundary.function==before_private_result.boundary.function
        &&after_private_result.boundary.record_segment
            ==before_private_result.boundary.record_segment
        &&after_private_result.boundary.record_offset
            ==before_private_result.boundary.record_offset
        &&after_private_result.boundary.result_observed
            ==before_private_result.boundary.result_observed
        &&after_private_result.boundary.stack_storage_modeled
            ==before_private_result.boundary.stack_storage_modeled
        &&after_private_result.register_effects.size()
            ==before_private_result.register_effects.size()
        &&after_private_result.memory_effects.size()
            ==before_private_result.memory_effects.size()
        &&after_private_memory->initialized_byte_count
            ==before_private_memory->initialized_byte_count
        &&after_private_memory->checksum==before_private_memory->checksum);
    const auto still_stopped = compatible_runtime.drive_millennium_dos_session();
    assert(still_stopped.accepted
        &&still_stopped.stop_reason
            ==eon::MillenniumDosSessionStopReason::external_observation
        &&still_stopped.stop_before_address==0x0127
        &&still_stopped.external_observation_requirement
        &&still_stopped.eon_setup_int15_no_cassette
        &&still_stopped.steps==0);
    const auto still_checkpoint =
        compatible_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(still_checkpoint && still_checkpoint->title_initialization
        && still_checkpoint->title_initialization->state
            == progressed_initialization->title_initialization->state
        && still_checkpoint->title_initialization->last_sequence
            == progressed_initialization->title_initialization->last_sequence);

    eon::ReleaseRuntimeCoordinator colliding_runtime;
    assert(colliding_runtime.acquire(launch));
    assert(colliding_runtime.observe_input(eon::RuntimeInputObservation::ascii('1'))
        == eon::RuntimeInputDisposition::boundary_reached);
    const auto collision_request =
        colliding_runtime.tick_millennium_dos_compatibility_runner();
    assert(collision_request && collision_request->title_exec_requested);
    assert(colliding_runtime.observe_millennium_dos_title_child_process_entry(
        {collision_request->last_sequence + 1, 0x0336, 0x4b00, 0x068f,
            0x067a, 0x0100, 0x4568, 0x4568, 0x0102,
            eon::MillenniumDosTitleExecEntryProvenance::observed_process_entry}).accepted);
    const auto before_collision = colliding_runtime.native_runtime_memory_diagnostics();
    assert(before_collision);
    const auto collision = colliding_runtime.advance_millennium_dos_title_entry_prefix(
        {collision_request->last_sequence + 2, 0x0100, 0x0104, 0x1b80});
    assert(!collision.accepted && !collision.error.empty());
    const auto after_collision = colliding_runtime.native_runtime_memory_diagnostics();
    assert(after_collision
        && after_collision->initialized_byte_count
            == before_collision->initialized_byte_count
        && after_collision->checksum == before_collision->checksum);
    assert(colliding_runtime.session_snapshot()
        && colliding_runtime.session_snapshot()->kind
            == eon::RuntimeSessionKind::millennium_dos_sound_driver_boundary);
    assert(ega_runtime.observe_input(eon::RuntimeInputObservation::available_character())
        == eon::RuntimeInputDisposition::boundary_reached);
    const auto handed_off_input = ega_runtime.millennium_dos_startup_input();
    assert(handed_off_input && handed_off_input->title_handed_off
        && !handed_off_input->sound_selection_active);
    auto post_input = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(post_input && post_input->title_initialization
        && post_input->title_initialization->continuation_address == 0x0127
        && post_input->title_initialization->eon_draw_outer_cx_initial == 5
        && post_input->title_initialization->eon_draw_outer_pass_count == 0
        && !post_input->title_initialization->eon_draw_outer_loop_completed
        && ega_runtime.session_snapshot()
        && ega_runtime.session_snapshot()->kind == eon::RuntimeSessionKind::millennium_dos_title
        && !ega_runtime.millennium_dos_title_to_game_checkpoint());
    for (std::uint64_t host_tick = 6; host_tick <= 10; ++host_tick) {
        const auto repeated_pass = ega_runtime.tick_millennium_dos_title_ega_retrace(
            generation, host_tick);
        if (!repeated_pass.accepted) throw std::runtime_error(repeated_pass.error);
    }
    const auto title_drive = ega_runtime.drive_active_native_session();
    if (!title_drive.millennium_dos || !title_drive.millennium_dos->accepted)
        throw std::runtime_error(title_drive.error.empty()
            ? "EGA loading helper did not advance from drive_active_native_session"
            : title_drive.error);
    post_input = ega_runtime.millennium_dos_title_compatibility_checkpoint();
    assert(post_input && post_input->title_initialization
        && post_input->title_initialization->state
            == eon::MillenniumDosTitleInitializationState::
                descriptor_loop_exit_dos_interrupt_boundary
        && post_input->title_initialization->continuation_address == 0x1a18
        && post_input->title_initialization->eon_keyboard_vector_restore_completed
        && post_input->title_initialization->eon_title_exit_code_initialized
        && post_input->title_initialization->eon_title_cleanup_stack_pointer
            == std::optional<std::uint16_t>{0xda00}
        && post_input->title_initialization->eon_mouse_reset_completed
        && post_input->title_initialization->eon_mouse_reset_ax
            == std::optional<std::uint16_t>{0xffff}
        && post_input->title_initialization->eon_mouse_reset_button_count
            == std::optional<std::uint16_t>{2}
        && post_input->title_initialization->eon_title_exit_timer_vector_restored
        && post_input->title_initialization->eon_title_exit_dos_interrupt_ax
            == std::optional<std::uint16_t>{0x4c00}
        && post_input->title_initialization->eon_draw_outer_cx_initial == 5
        && post_input->title_initialization->eon_draw_outer_cx_remaining == 0
        && post_input->title_initialization->eon_draw_outer_pass_count == 5
        && post_input->title_initialization->eon_draw_outer_loop_completed
        && post_input->title_initialization->eon_ega_loading_glyphs.size() == 15
        && post_input->title_initialization->eon_ega_draw_rows.size() == 165
        && post_input->title_initialization->eon_loading_string_next_glyph_index == 15
        && ega_runtime.session_snapshot()
        && ega_runtime.session_snapshot()->kind
            == eon::RuntimeSessionKind::millennium_dos_title_handoff_boundary);
    const auto title_to_game = ega_runtime.millennium_dos_title_to_game_checkpoint();
    assert(title_to_game
        && title_to_game->eon_title_exit_adopted
        && title_to_game->eon_title_exit_ax == 0x4c00
        && title_to_game->eon_title_exit_sequence
            == post_input->title_initialization->last_sequence
        && title_to_game->last_sequence == title_to_game->eon_title_exit_sequence
        && title_to_game->restored_stack_pointer == 0xda00
        && title_to_game->state
            == eon::MillenniumDosTitleToGameState::awaiting_parent_exec_return
        && title_to_game->boundary.kind
            == eon::MillenniumDosTitleToGameBoundaryKind::dos_interrupt_return
        && title_to_game->boundary.instruction_address == 0x0337);
    const auto handoff_drive = ega_runtime.drive_active_native_session();
    assert(handoff_drive.accepted() && handoff_drive.boundary_reached
        && handoff_drive.driver == eon::ActiveNativeSessionDriver::millennium_dos);
    auto process_manager = ega_runtime.millennium_dos_title_to_game_checkpoint();
    assert(process_manager && process_manager->eon_parent_exec_return_applied
        && process_manager->state
            == eon::MillenniumDosTitleToGameState::awaiting_child_status
        && process_manager->boundary.instruction_address == 0x0348);
    const auto child_status_drive = ega_runtime.drive_active_native_session();
    assert(child_status_drive.accepted() && child_status_drive.boundary_reached);
    process_manager = ega_runtime.millennium_dos_title_to_game_checkpoint();
    assert(process_manager && process_manager->eon_child_status_applied
        && process_manager->eon_child_status_ax == 0
        && process_manager->state == eon::MillenniumDosTitleToGameState::game_exec_boundary
        && process_manager->boundary.instruction_address == 0x024c
        && process_manager->boundary.dx == 0x069a);
    const auto game_exec_drive = ega_runtime.drive_active_native_session();
    assert(game_exec_drive.accepted() && game_exec_drive.boundary_reached);
    process_manager = ega_runtime.millennium_dos_title_to_game_checkpoint();
    assert(process_manager && process_manager->eon_game_exec_requested
        && process_manager->state
            == eon::MillenniumDosTitleToGameState::awaiting_game_process_entry
        && process_manager->boundary.kind
            == eon::MillenniumDosTitleToGameBoundaryKind::game_process_entry);
    const auto game_process_drive = ega_runtime.drive_active_native_session();
    assert(game_process_drive.accepted() && game_process_drive.boundary_reached);
    process_manager = ega_runtime.millennium_dos_title_to_game_checkpoint();
    const std::array<std::uint8_t, 9> expected_game_command_tail{
        0x08, 0x20, 0x34, 0x20, 0x31, 0x4e, 0x0d, 0x54, 0x49};
    assert(process_manager && process_manager->eon_game_process
        && process_manager->eon_game_process->exact_leaf_admitted
        && process_manager->eon_game_process->minimal_psp_initialized
        && process_manager->eon_game_process->empty_environment_initialized
        && process_manager->eon_game_process->initial_com_return_word_initialized
        && process_manager->eon_game_process->dos2_com_entry_register_contract_applied
        && process_manager->eon_game_process->exact_launcher_tail_prefix_admitted
        && process_manager->eon_game_process->eon_command_tail_mode_policy_applied
        && process_manager->eon_game_process->command_tail_source_sha256
            == "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e"
        && process_manager->eon_game_process->command_tail_mode_byte == 0x04
        && process_manager->eon_game_process->psp_command_tail_prefix
            == expected_game_command_tail
        && process_manager->eon_game_process->admitted_image_byte_count
            == eon::MillenniumDosGameComCompatibilityService::game_size
        && process_manager->eon_game_process->image_sha256
            == eon::MillenniumDosGameComCompatibilityService::game_sha256
        && process_manager->eon_game_process->historical_dos_equivalence_claimed == false
        && process_manager->child_entry_provenance
            == eon::MillenniumDosTitleToGameEntryProvenance::eon_dos_compatibility_service
        && process_manager->child_code_segment == process_manager->eon_game_process->cs
        && process_manager->eon_game_process->dx == process_manager->eon_game_process->cs
        && process_manager->initial_stack_segment == process_manager->eon_game_process->ss
        && process_manager->initial_stack_pointer == 0xfffe
        && process_manager->state
            == eon::MillenniumDosTitleToGameState::game_startup_call_boundary);
    const auto native_game = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(native_game && native_game->observed_child_process_entry
        && native_game->child_code_segment == process_manager->child_code_segment
        && native_game->boundary.kind == eon::MillenniumDosNativeBoundaryKind::private_interrupt
        && native_game->boundary.address == 0x0129);
    const auto game_startup_drive = ega_runtime.drive_active_native_session();
    assert(game_startup_drive.accepted() && game_startup_drive.boundary_reached);
    process_manager = ega_runtime.millennium_dos_title_to_game_checkpoint();
    const auto game_function_four = process_manager
        ? process_manager->eon_game_function_four : std::nullopt;
    const auto native_game_after_function_four =
        ega_runtime.millennium_dos_native_process_checkpoint();
    assert(game_function_four
        && game_function_four->exact_game_hash_admitted
        && game_function_four->exact_driver_hash_admitted
        && game_function_four->caller_bytes_admitted
        && game_function_four->loaded_record_and_state_used
        && game_function_four->eon_owned_result
        && !game_function_four->original_private_return_observed
        && game_function_four->function_address == 0x0c17
        && game_function_four->private_call_address == 0xd1bd
        && game_function_four->next_call_target == 0x0466
        && native_game_after_function_four
        && native_game_after_function_four->state
            == eon::MillenniumDosNativeProcessState::startup_palette_interrupt_boundary
        && native_game_after_function_four->boundary.kind
            == eon::MillenniumDosNativeBoundaryKind::bios_interrupt
        && native_game_after_function_four->boundary.address == 0x0476);
    const auto palette_drive = ega_runtime.drive_active_native_session();
    const auto native_game_after_palette =
        ega_runtime.millennium_dos_native_process_checkpoint();
    assert(palette_drive.accepted() && palette_drive.boundary_reached
        && native_game_after_palette
        && native_game_after_palette->state == eon::MillenniumDosNativeProcessState::
            startup_palette_loop_return_boundary
        && native_game_after_palette->boundary.kind
            == eon::MillenniumDosNativeBoundaryKind::local_return
        && native_game_after_palette->boundary.address == 0x047c
        && native_game_after_palette->startup_palette_register_writes_eon_owned
        && native_game_after_palette->startup_palette_register_writes
        && native_game_after_palette->startup_palette_register_writes->size() == 16
        && !native_game_after_palette->startup_bios_return);
    for (std::size_t index = 0; index < 16; ++index) {
        const auto& write = (*native_game_after_palette->
            startup_palette_register_writes)[index];
        assert(write.register_index == index
            && write.color_value == (index < 8 ? index : 0x30U + index));
    }
    const auto palette_return_drive = ega_runtime.drive_active_native_session();
    const auto native_game_after_palette_caller =
        ega_runtime.millennium_dos_native_process_checkpoint();
    assert(palette_return_drive.accepted() && palette_return_drive.boundary_reached
        && native_game_after_palette_caller
        && native_game_after_palette_caller->state ==
            eon::MillenniumDosNativeProcessState::startup_palette_caller_return_boundary
        && native_game_after_palette_caller->boundary.kind
            == eon::MillenniumDosNativeBoundaryKind::local_return
        && native_game_after_palette_caller->boundary.address == 0xd1d0
        && native_game_after_palette_caller->startup_palette_caller
        && native_game_after_palette_caller->startup_palette_caller->exact_caller_admitted
        && native_game_after_palette_caller->startup_palette_caller->eon_owned_input
        && native_game_after_palette_caller->startup_palette_caller->selector_address == 0xda05
        && native_game_after_palette_caller->startup_palette_caller->selector_value == 0x04
        && native_game_after_palette_caller->startup_palette_caller->compare_value == 0x02
        && !native_game_after_palette_caller->startup_palette_caller->optional_store_value);
    {
        const auto memory = ega_runtime.native_runtime_memory_checkpoint();
        assert(memory);
        const auto byte = [&](const std::uint16_t offset) -> std::optional<std::uint8_t> {
            const auto cell = std::find_if(memory->initialized_bytes.begin(), memory->initialized_bytes.end(),
                [&](const auto& candidate) {
                    return candidate.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                        && candidate.location.segment == native_game_after_palette_caller->child_code_segment
                        && candidate.location.offset == offset;
                });
            if (cell == memory->initialized_bytes.end()) return std::nullopt;
            return cell->value;
        };
        assert(byte(0xd128) == 1 && byte(0xd129) == 4 && byte(0x4368) == 4
            && byte(0xda05) == 4 && byte(0xd12c) == 0 && byte(0xd12d) == 0xda);
    }
    const auto caller_return_drive = ega_runtime.drive_active_native_session();
    assert(caller_return_drive.accepted() && caller_return_drive.boundary_reached);
    const auto native_game_at_dos_memory =
        ega_runtime.millennium_dos_native_process_checkpoint();
    assert(native_game_at_dos_memory
        && native_game_at_dos_memory->state
            == eon::MillenniumDosNativeProcessState::startup_dos_memory_interrupt_boundary
        && native_game_at_dos_memory->boundary.kind
            == eon::MillenniumDosNativeBoundaryKind::dos_interrupt
        && native_game_at_dos_memory->boundary.address == 0xd201
        && native_game_at_dos_memory->boundary.interrupt == 0x21
        && native_game_at_dos_memory->startup_dos_memory_request
        && native_game_at_dos_memory->startup_dos_memory_request->caller_instruction_address
            == 0xd2e8
        && native_game_at_dos_memory->startup_dos_memory_request->callee_entry_address
            == 0xd1fa
        && native_game_at_dos_memory->startup_dos_memory_request->ah == 0x4a
        && !native_game_at_dos_memory->startup_dos_memory_request->al
        && native_game_at_dos_memory->startup_dos_memory_request->bx == 0x1000
        && native_game_at_dos_memory->startup_dos_memory_request->es
            == native_game_at_dos_memory->child_code_segment
        && native_game_at_dos_memory->startup_dos_memory_request->exact_executable_admitted
        && native_game_at_dos_memory->startup_dos_memory_request->exact_continuation_admitted
        && !native_game_at_dos_memory->startup_dos_memory_request->original_dos_return_observed);
    const auto game_memory_drive = ega_runtime.drive_active_native_session();
    const auto native_game_at_game_data_open =
        ega_runtime.millennium_dos_native_process_checkpoint();
    assert(game_memory_drive.accepted() && game_memory_drive.boundary_reached
        && native_game_at_game_data_open
        && native_game_at_game_data_open->state
            == eon::MillenniumDosNativeProcessState::startup_game_data_open_boundary
        && native_game_at_game_data_open->boundary.kind
            == eon::MillenniumDosNativeBoundaryKind::dos_interrupt
        && native_game_at_game_data_open->boundary.address == 0xd1d4
        && native_game_at_game_data_open->boundary.interrupt == 0x21
        && native_game_at_game_data_open->startup_memory_eon_checkpoint
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->calls.size() == 4
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->calls[0].ah == 0x4a
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->calls[1].ah == 0x48
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->calls[1].bx == 0xfa00
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->calls[1].carry
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->calls[2].ah == 0x49
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->calls[2].carry
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->calls[3].ah == 0x48
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->calls[3].bx == 0x00a6
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->next_open.ah == 0x3d
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->next_open.al == 0
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->next_open.ds
            == native_game_at_game_data_open->child_code_segment
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->next_open.dx == 0x100d
        && native_game_at_game_data_open->startup_memory_eon_checkpoint->next_open.filename
            == "2200AD4.BIN"
        && !native_game_at_game_data_open->startup_memory_eon_checkpoint->next_open.file_bytes_read
        && !native_game_at_game_data_open->startup_memory_eon_checkpoint->historical_dos_equivalence_claimed);
    const auto game_static_data_drive = ega_runtime.drive_active_native_session();
    const auto native_game_at_static_data_allocation =
        ega_runtime.millennium_dos_native_process_checkpoint();
    assert(game_static_data_drive.accepted() && game_static_data_drive.boundary_reached
        && native_game_at_static_data_allocation
        && native_game_at_static_data_allocation->state
            == eon::MillenniumDosNativeProcessState::startup_game_data_allocation_boundary
        && native_game_at_static_data_allocation->boundary.address == 0xd23e
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->source_size == 12'494
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->source_sha256
            == "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->helper_sha256
            == "41c565c5d5d9ae18b2692a02db5f9fff552fb66b1bb6144404899135f4d85013"
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->rounded_paragraphs
            == 0x030d
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->rounded_byte_capacity
            == 12'496
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->destination_allocation
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->calls.size() == 4
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->calls[0].request_ax
            == 0x3d00
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->calls[0].result_ax
            == 1
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->calls[1].request_ax
            == 0x4202
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->calls[1].result_ax
            == 12'494
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->calls[2].request_ax
            == 0x3e00
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->calls[3].request_ax
            == 0x480d
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->calls[3].result_ax
            == native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->destination_allocation->segment
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->next_dos_request.ax
            == static_cast<std::uint16_t>(0x4800U
                | (native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->calls[3].result_ax
                    & 0x00ffU))
        && native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->next_dos_request.bx
            == 0x00c0
        && !native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->source_bytes_copied
        && !native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->dos_read_performed
        && !native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->historical_dos_equivalence_claimed);
    const auto stopped_static_data_drive = ega_runtime.drive_active_native_session();
    if (!stopped_static_data_drive.accepted())
        throw std::runtime_error("Eon startup allocation continuation failed: "
            + stopped_static_data_drive.error);
    assert(stopped_static_data_drive.boundary_reached);
    const auto native_game_at_allocation_call =
        ega_runtime.millennium_dos_native_process_checkpoint();
    assert(native_game_at_allocation_call);
    assert(native_game_at_allocation_call->state
        == eon::MillenniumDosNativeProcessState::startup_mode_file_open_boundary);
    assert(native_game_at_allocation_call->boundary.kind
        == eon::MillenniumDosNativeBoundaryKind::dos_interrupt);
    assert(native_game_at_allocation_call->boundary.address == 0x054d
        && native_game_at_allocation_call->boundary.interrupt == 0x21);
    assert(native_game_at_allocation_call->startup_allocations_eon_checkpoint);
    const auto& allocation_checkpoint =
        *native_game_at_allocation_call->startup_allocations_eon_checkpoint;
    assert(allocation_checkpoint.gx_source_size == 46'634
        && allocation_checkpoint.gx_source_sha256
            == "093f8416de6d23837d2faf82360ef79777c2c2bf146619aafad87626c61ab6fb"
        && allocation_checkpoint.gx_rounded_paragraphs == 0x0b63);
    assert(allocation_checkpoint.calls.size() == 10
        && allocation_checkpoint.allocations.size() == 7
        && allocation_checkpoint.memory_writes.size() == 9);
    assert(allocation_checkpoint.next_call_address == 0xd2f5
        && allocation_checkpoint.next_call_target == 0x1161);
    assert(allocation_checkpoint.calls[0].instruction_address == 0xd23e
        && allocation_checkpoint.calls[1].request_dx == 0x11c2
        && allocation_checkpoint.calls[1].request_ax == 0x3d00
        && allocation_checkpoint.calls[2].result_ax == 46'634
        && allocation_checkpoint.calls[4].instruction_address == 0xd24f);
    assert(allocation_checkpoint.allocations[1].paragraph_count == 0x0b63
        && allocation_checkpoint.allocations[1].segment
            == allocation_checkpoint.memory_writes[1].value
        && allocation_checkpoint.memory_writes[3].offset == 0x0110);
    assert(allocation_checkpoint.mode_byte_value == std::optional<std::uint8_t>{0x04}
        && allocation_checkpoint.mode_byte_eon_owned
        && allocation_checkpoint.selected_name_address == 0x1149);
    assert(allocation_checkpoint.next_open.request_ax == 0x3d02
        && allocation_checkpoint.next_open.dx == 0x1149
        && allocation_checkpoint.next_open.filename == "EG6TXT.BIN");
    assert(allocation_checkpoint.returned_dx == 0
        && !allocation_checkpoint.original_dos_observed
        && !allocation_checkpoint.historical_dos_equivalence_claimed);
    const auto mode_file_read_drive = ega_runtime.drive_active_native_session();
    assert(mode_file_read_drive.accepted() && mode_file_read_drive.boundary_reached);
    const auto native_game_at_mode_file_close =
        ega_runtime.millennium_dos_native_process_checkpoint();
    assert(native_game_at_mode_file_close
        && native_game_at_mode_file_close->state
            == eon::MillenniumDosNativeProcessState::startup_mode_file_close_call_boundary
        && native_game_at_mode_file_close->boundary.kind
            == eon::MillenniumDosNativeBoundaryKind::native_call
        && native_game_at_mode_file_close->boundary.address == 0x1194
        && native_game_at_mode_file_close->startup_allocations_eon_checkpoint);
    const auto& mode_file_checkpoint =
        *native_game_at_mode_file_close->startup_allocations_eon_checkpoint;
    assert(mode_file_checkpoint.mode_file_destination_segment
            == allocation_checkpoint.allocations.front().segment
        && mode_file_checkpoint.mode_file_bytes_read == 2'040
        && mode_file_checkpoint.mode_file_sha256
            == "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"
        && mode_file_checkpoint.mode_file_payload_copied_to_eon_memory
        && mode_file_checkpoint.mode_file_eon_handle == 1
        && mode_file_checkpoint.mode_file_eon_handle_open
        && !mode_file_checkpoint.next_open.file_bytes_read
        && mode_file_checkpoint.next_local_call_address == 0x1194
        && mode_file_checkpoint.next_local_call_target == 0x0596
        && !mode_file_checkpoint.original_dos_observed
        && !mode_file_checkpoint.historical_dos_equivalence_claimed);
    const auto eg6txt = media.borrow(
        "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20");
    assert(eg6txt && eg6txt->size() == 2'040);
    const auto read_memory = ega_runtime.native_runtime_memory_checkpoint();
    assert(read_memory);
    for (std::size_t i = 0; i < eg6txt->size(); ++i) {
        const auto cell = std::find_if(read_memory->initialized_bytes.begin(),
            read_memory->initialized_bytes.end(), [&](const auto& candidate) {
                return candidate.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                    && candidate.location.segment == mode_file_checkpoint.mode_file_destination_segment
                    && candidate.location.offset == i;
            });
        assert(cell != read_memory->initialized_bytes.end() && cell->value == (*eg6txt)[i]);
    }
    const auto eon_handle_low = std::find_if(read_memory->initialized_bytes.begin(),
        read_memory->initialized_bytes.end(), [&](const auto& candidate) {
            return candidate.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                && candidate.location.segment == mode_file_checkpoint.next_open.ds
                && candidate.location.offset == 0xda00;
        });
    const auto eon_handle_high = std::find_if(read_memory->initialized_bytes.begin(),
        read_memory->initialized_bytes.end(), [&](const auto& candidate) {
            return candidate.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                && candidate.location.segment == mode_file_checkpoint.next_open.ds
                && candidate.location.offset == 0xda01;
        });
    assert(eon_handle_low != read_memory->initialized_bytes.end()
        && eon_handle_low->value == 1
        && eon_handle_high != read_memory->initialized_bytes.end()
        && eon_handle_high->value == 0);
    const auto repeated_mode_file_close_drive = ega_runtime.drive_active_native_session();
    assert(repeated_mode_file_close_drive.accepted()
        && repeated_mode_file_close_drive.boundary_reached
        && ega_runtime.millennium_dos_native_process_checkpoint()->state
            == eon::MillenniumDosNativeProcessState::startup_mode_file_get_vector_boundary
        && ega_runtime.millennium_dos_native_process_checkpoint()->boundary.kind
            == eon::MillenniumDosNativeBoundaryKind::dos_interrupt
        && ega_runtime.millennium_dos_native_process_checkpoint()->boundary.address == 0x4260);
    const auto installed_int93_drive = ega_runtime.drive_active_native_session();
    assert(installed_int93_drive.accepted() && installed_int93_drive.boundary_reached
        && ega_runtime.millennium_dos_native_process_checkpoint()->state
            == eon::MillenniumDosNativeProcessState::startup_mode_file_vector_installed
        && ega_runtime.millennium_dos_native_process_checkpoint()->boundary.kind
            == eon::MillenniumDosNativeBoundaryKind::local_return
        && ega_runtime.millennium_dos_native_process_checkpoint()->boundary.address == 0x11a3);
    const auto tail_mode_drive = ega_runtime.drive_active_native_session();
    assert(tail_mode_drive.accepted() && tail_mode_drive.boundary_reached
        && ega_runtime.millennium_dos_native_process_checkpoint()->state
            == eon::MillenniumDosNativeProcessState::startup_tail_mode_call_boundary
        && ega_runtime.millennium_dos_native_process_checkpoint()->boundary.kind
            == eon::MillenniumDosNativeBoundaryKind::native_call
        && ega_runtime.millennium_dos_native_process_checkpoint()->boundary.address == 0xd305);
    const auto startup_int95_drive = ega_runtime.drive_active_native_session();
    assert(startup_int95_drive.accepted() && startup_int95_drive.boundary_reached
        && ega_runtime.millennium_dos_native_process_checkpoint()->state
            == eon::MillenniumDosNativeProcessState::startup_int95_boundary
        && ega_runtime.millennium_dos_native_process_checkpoint()->boundary.kind
            == eon::MillenniumDosNativeBoundaryKind::private_interrupt
        && ega_runtime.millennium_dos_native_process_checkpoint()->boundary.address == 0xcf98
        && ega_runtime.millennium_dos_native_process_checkpoint()->boundary.interrupt
            == std::optional<std::uint8_t>{0x95});
    const auto native_game_at_int95 = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(native_game_at_int95 && native_game_at_int95->startup_allocations_eon_checkpoint
        && native_game_at_int95->startup_int95_request);
    const auto& int95_request = *native_game_at_int95->startup_int95_request;
    assert(int95_request.selector_value == 0x04
        && int95_request.first_request_call_address == 0xd099
        && int95_request.first_request_helper_address == 0xcf9f
        && int95_request.interrupt_wrapper_address == 0xcf8f
        && int95_request.interrupt_instruction_address == 0xcf98
        && int95_request.interrupt_return_address == 0xcf9a
        && int95_request.interrupt_number == 0x95
        && int95_request.ax_at_interrupt == 0
        && int95_request.bx_at_interrupt == 1
        && int95_request.cx_at_interrupt == 7
        && (int95_request.stack_words_after_wrapper_return_ip
            == std::array<std::uint16_t, 4>{{0, 0x0220, 7, 1}})
        && !int95_request.interrupt_vector_target_observed
        && !int95_request.interrupt_return_observed);
    const auto& closed_mode_file_checkpoint =
        *native_game_at_int95->startup_allocations_eon_checkpoint;
    assert(closed_mode_file_checkpoint.mode_file_eon_handle == 1
        && !closed_mode_file_checkpoint.mode_file_eon_handle_open
        && closed_mode_file_checkpoint.mode_file_eon_handle_closed
        && closed_mode_file_checkpoint.mode_file_eon_close_succeeded
        && closed_mode_file_checkpoint.mode_file_int93_vector_installed_by_eon
        && !closed_mode_file_checkpoint.mode_file_previous_int93_vector_known
        && closed_mode_file_checkpoint.mode_file_int93_handler_offset == 0
        && closed_mode_file_checkpoint.mode_file_int93_handler_segment
            == closed_mode_file_checkpoint.mode_file_destination_segment
        && closed_mode_file_checkpoint.startup_tail_mode_decoded_by_eon
        && closed_mode_file_checkpoint.startup_tail_psp_byte
            == static_cast<std::uint8_t>('4')
        && closed_mode_file_checkpoint.startup_tail_decoded_mode == 4
        && closed_mode_file_checkpoint.next_eon_continuation_address == 0xd305
        && closed_mode_file_checkpoint.next_dos_interrupt_address == 0xd30d
        && !closed_mode_file_checkpoint.next_dos_ax
        && closed_mode_file_checkpoint.next_dos_ah == 0x48
        && !closed_mode_file_checkpoint.next_dos_al_known
        && closed_mode_file_checkpoint.next_dos_interrupt_number == 0x21
        && !closed_mode_file_checkpoint.original_dos_observed
        && !closed_mode_file_checkpoint.historical_dos_equivalence_claimed);
    const auto sibm_drive = ega_runtime.drive_active_native_session();
    if (!sibm_drive.accepted() || !sibm_drive.boundary_reached)
        throw std::runtime_error(sibm_drive.error.empty()
            ? "SIBM startup did not reach its voice loading boundary" : sibm_drive.error);
    const auto sibm_process = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(sibm_process && sibm_process->state
            == eon::MillenniumDosNativeProcessState::startup_sibm_voice_load_boundary
        && sibm_process->sibm_startup_eon_checkpoint);
    const auto& sibm = *sibm_process->sibm_startup_eon_checkpoint;
    assert(sibm.allocations.size() == 4 && sibm.stopped_before_function_b
        && sibm.int08_vector_installed_eon_owned && !sibm.original_dos_equivalence_claimed);
    const auto voices_drive = ega_runtime.drive_active_native_session();
    if (!voices_drive.accepted() || !voices_drive.boundary_reached)
        throw std::runtime_error(voices_drive.error.empty()
            ? "SIBM voice loading did not finish" : voices_drive.error);
    const auto voices_process = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(voices_process && voices_process->state
            == eon::MillenniumDosNativeProcessState::startup_sibm_voices_loaded
        && voices_process->sibm_voices_eon_checkpoint);
    const auto& voices = *voices_process->sibm_voices_eon_checkpoint;
    assert(voices.entries.size() == 14 && voices.entries.front().sample_byte_count == 738
        && voices.entries.back().filename == "SFXE.VOC"
        && voices.memory_writes.empty() && !voices.original_dos_results_observed);
    const auto voice_memory = ega_runtime.native_runtime_memory_checkpoint();
    const auto first_voice = media.borrow(voices.entries.front().sha256);
    assert(voice_memory && first_voice);
    const auto voice_byte = [&](std::uint16_t segment, std::uint16_t offset) {
        const auto cell = std::find_if(voice_memory->initialized_bytes.begin(),
            voice_memory->initialized_bytes.end(), [&](const auto& candidate) {
                return candidate.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                    && candidate.location.segment == segment && candidate.location.offset == offset;
            });
        return cell == voice_memory->initialized_bytes.end()
            ? std::optional<std::uint8_t>{} : std::optional<std::uint8_t>{cell->value};
    };
    assert(voice_byte(voices.entries.front().header.segment, 0) == (*first_voice)[0]
        && voice_byte(voices.entries.front().block_header.segment, 0) == 1
        && voice_byte(voices.entries.front().samples.segment, 0) == (*first_voice)[32]
        && voice_byte(voices.entries.front().samples.segment, 737) == (*first_voice)[769]
        && voice_byte(sibm.allocations[0].segment, 1) == 1
        && voice_byte(sibm.allocations[0].segment, 14) == 1);
    const auto post_voice_drive = ega_runtime.drive_active_native_session();
    if (!post_voice_drive.accepted() || !post_voice_drive.boundary_reached)
        throw std::runtime_error(post_voice_drive.error.empty()
            ? "Post-voice startup did not advance" : post_voice_drive.error);
    const auto post_voice = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(post_voice && post_voice->state
            == eon::MillenniumDosNativeProcessState::startup_post_voice_call
        && post_voice->post_voice_eon_checkpoint
        && post_voice->post_voice_eon_checkpoint->allocation_failed_by_eon_policy
        && !post_voice->post_voice_eon_checkpoint->original_dos_results_observed);
    const auto video_setup_drive = ega_runtime.drive_active_native_session();
    if (!video_setup_drive.accepted() || !video_setup_drive.boundary_reached)
        throw std::runtime_error(video_setup_drive.error.empty()
            ? "Post-voice video setup did not advance" : video_setup_drive.error);
    const auto video_setup = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(video_setup && video_setup->state
            == eon::MillenniumDosNativeProcessState::startup_post_voice_video_return
        && video_setup->post_voice_video_setup
        && video_setup->boundary.address == 0xd332);
    {
        const auto static_read_drive = ega_runtime.drive_active_native_session();
        if (!static_read_drive.accepted() || !static_read_drive.boundary_reached)
            throw std::runtime_error(static_read_drive.error.empty()
                ? "Post-voice static data did not load" : static_read_drive.error);
        const auto static_read = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(static_read && static_read->post_voice_static_data
            && static_read->boundary.address == 0xd335);
        const auto static_memory = ega_runtime.native_runtime_memory_checkpoint();
        assert(static_memory);
        const auto& file_read = *static_read->post_voice_static_data;
        std::vector<std::uint8_t> loaded_static(file_read.byte_count);
        std::size_t loaded_count = 0;
        for (const auto& cell : static_memory->initialized_bytes) {
            if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                && cell.location.segment == file_read.destination_segment
                && cell.location.offset < loaded_static.size()) {
                loaded_static[cell.location.offset] = cell.value;
                ++loaded_count;
            }
        }
        assert(loaded_count == loaded_static.size()
            && eon::to_hex(eon::sha256(loaded_static)) == file_read.source_sha256
            && file_read.eon_handle_closed && !file_read.original_dos_results_observed);
    }
    {
        const auto gx_read_drive = ega_runtime.drive_active_native_session();
        if (!gx_read_drive.accepted() || !gx_read_drive.boundary_reached)
            throw std::runtime_error(gx_read_drive.error.empty()
                ? "Post-voice GX did not load" : gx_read_drive.error);
        const auto gx_read = ega_runtime.millennium_dos_native_process_checkpoint();
        const auto gx_memory = ega_runtime.native_runtime_memory_checkpoint();
        assert(gx_read && gx_read->post_voice_gx && gx_read->boundary.address == 0xd340 && gx_memory);
        const auto& gx_file = *gx_read->post_voice_gx;
        std::vector<std::uint8_t> loaded_gx(gx_file.byte_count);
        std::size_t gx_count = 0;
        for (const auto& cell : gx_memory->initialized_bytes) {
            if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                && cell.location.segment == gx_file.destination_segment
                && cell.location.offset < loaded_gx.size()) {
                loaded_gx[cell.location.offset] = cell.value;
                ++gx_count;
            }
        }
        assert(gx_count == loaded_gx.size() && loaded_gx.size() == 46634
            && eon::to_hex(eon::sha256(loaded_gx)) == gx_file.source_sha256
            && gx_file.eon_handle_closed && !gx_file.original_dos_results_observed);
    }
    const auto private_drive = ega_runtime.drive_active_native_session();
    if (!private_drive.accepted() || !private_drive.boundary_reached)
        throw std::runtime_error(private_drive.error.empty()
            ? "Post-GX private interrupt was not reached" : private_drive.error);
    const auto private_boundary = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(private_boundary && private_boundary->state
        == eon::MillenniumDosNativeProcessState::startup_post_gx_private_interrupt
        && private_boundary->boundary.address == 0x0129
        && private_boundary->boundary.interrupt == 0x91);
    const auto dispatch_drive = ega_runtime.drive_active_native_session();
    if (!dispatch_drive.accepted() || !dispatch_drive.boundary_reached)
        throw std::runtime_error(dispatch_drive.error.empty()
            ? "Post-GX video dispatch did not advance" : dispatch_drive.error);
    const auto dispatch = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(dispatch && dispatch->post_gx_video_dispatch
        && dispatch->post_gx_video_dispatch->handler_address == 0x1199
        && dispatch->post_gx_video_dispatch->helper_call_address == 0x119c
        && !dispatch->post_gx_video_dispatch->original_interrupt_observed
        && dispatch->boundary.address == 0x119c);
    const auto helper_drive = ega_runtime.drive_active_native_session();
    if (!helper_drive.accepted() || !helper_drive.boundary_reached)
        throw std::runtime_error(helper_drive.error.empty()
            ? "Post-GX video helper did not advance" : helper_drive.error);
    const auto helper = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(helper && helper->post_gx_video_helper
        && helper->post_gx_video_helper->next_address == 0x119f
        && !helper->post_gx_video_helper->display_effects_applied);
    assert(!helper->post_gx_video_helper->carry);
    {
        const auto clear_drive = ega_runtime.drive_active_native_session();
        if (!clear_drive.accepted() || !clear_drive.boundary_reached)
            throw std::runtime_error(clear_drive.error.empty()
                ? "Post-GX display clear did not advance" : clear_drive.error);
        const auto clear = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(clear && clear->post_gx_display_clear && clear->post_gx_display_clear->ega
            && clear->post_gx_display_clear->byte_count == 64000);
    }
    bool drawing_completed = false;
    {
        const auto selector_drive = ega_runtime.drive_active_native_session();
        if (!selector_drive.accepted() || !selector_drive.boundary_reached)
            throw std::runtime_error(selector_drive.error.empty()
                ? "Post-GX selector did not advance" : selector_drive.error);
        const auto selector = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(selector && selector->post_gx_selector && selector->boundary.address == 0xd373
            && selector->post_gx_selector->mode == 4
            && selector->post_gx_selector->selected_ax == 0x14
            && !selector->post_gx_selector->original_interrupt_observed);
        const auto overlay_drive = ega_runtime.drive_active_native_session();
        if (!overlay_drive.accepted() || !overlay_drive.boundary_reached)
            throw std::runtime_error(overlay_drive.error.empty()
                ? "Post-GX overlay did not advance" : overlay_drive.error);
        const auto overlay = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(overlay && overlay->post_gx_overlay && overlay->boundary.address == 0xd376
            && !overlay->post_gx_overlay->original_adapter_return_observed);
        const auto init_drive = ega_runtime.drive_active_native_session();
        if (!init_drive.accepted() || !init_drive.boundary_reached)
            throw std::runtime_error(init_drive.error.empty()
                ? "Post-GX game initialization did not advance" : init_drive.error);
        const auto init = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(init && init->post_gx_game_init && init->boundary.address == 0xd17c
            && init->post_gx_game_init->preserved_mode == 4
            && !init->post_gx_game_init->original_dos_observed);
        const auto buffer_drive = ega_runtime.drive_active_native_session();
        if (!buffer_drive.accepted() || !buffer_drive.boundary_reached)
            throw std::runtime_error(buffer_drive.error.empty()
                ? "Post-GX buffer did not advance" : buffer_drive.error);
        const auto buffer = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(buffer && buffer->post_gx_buffer && buffer->boundary.address == 0xd193
            && buffer->post_gx_buffer->cleared_bytes == 0xa00
            && !buffer->post_gx_buffer->original_bios_observed);
        const auto cassette_drive = ega_runtime.drive_active_native_session();
        if (!cassette_drive.accepted() || !cassette_drive.boundary_reached)
            throw std::runtime_error(cassette_drive.error.empty()
                ? "Post-GX cassette policy did not advance" : cassette_drive.error);
        const auto cassette = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(cassette && cassette->post_gx_cassette && cassette->boundary.address == 0xd379
            && cassette->post_gx_cassette->carry && !cassette->post_gx_cassette->original_bios_observed);
        const auto local_drive = ega_runtime.drive_active_native_session();
        if (!local_drive.accepted() || !local_drive.boundary_reached)
            throw std::runtime_error(local_drive.error.empty()
                ? "Post-GX local state did not advance" : local_drive.error);
        const auto local = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(local && local->post_gx_local_state && local->boundary.address == 0xd37c
            && local->post_gx_local_state->copied_bytes == 6);
        const auto record_drive = ega_runtime.drive_active_native_session();
        if (!record_drive.accepted() || !record_drive.boundary_reached)
            throw std::runtime_error(record_drive.error.empty()
                ? "Post-GX local record did not advance" : record_drive.error);
        const auto record = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(record && record->post_gx_local_record && record->boundary.address == 0xd37f
            && record->post_gx_local_record->copied_bytes == 4);
        const auto hook_drive = ega_runtime.drive_active_native_session();
        if (!hook_drive.accepted() || !hook_drive.boundary_reached)
            throw std::runtime_error(hook_drive.error.empty()
                ? "Post-GX timer hook did not advance" : hook_drive.error);
        const auto hook = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(hook && hook->post_gx_timer_hook && hook->boundary.address == 0xd382
            && hook->post_gx_timer_hook->next_target == 0x42b2
            && !hook->post_gx_timer_hook->original_bios_observed);
        const auto keyboard_drive = ega_runtime.drive_active_native_session();
        if (!keyboard_drive.accepted() || !keyboard_drive.boundary_reached)
            throw std::runtime_error(keyboard_drive.error.empty()
                ? "Post-GX keyboard hook did not advance" : keyboard_drive.error);
        const auto keyboard = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(keyboard && keyboard->post_gx_keyboard_hook && keyboard->boundary.address == 0xd385
            && keyboard->post_gx_keyboard_hook->next_target == 0x107a
            && !keyboard->post_gx_keyboard_hook->original_interrupt_observed);
        const auto directory_drive = ega_runtime.drive_active_native_session();
        if (!directory_drive.accepted() || !directory_drive.boundary_reached)
            throw std::runtime_error(directory_drive.error.empty()
                ? "Post-GX directory did not advance" : directory_drive.error);
        const auto directory = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(directory && directory->post_gx_directory && directory->boundary.address == 0x10d3
            && directory->post_gx_directory->entry_count == 180
            && directory->post_gx_directory->directory_bytes == 2160
            && !directory->post_gx_directory->original_dos_observed);
        const auto mode_drive = ega_runtime.drive_active_native_session();
        if (!mode_drive.accepted() || !mode_drive.boundary_reached)
            throw std::runtime_error(mode_drive.error.empty()
                ? "Post-GX mode check did not advance" : mode_drive.error);
        const auto mode = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(mode && mode->post_gx_mode && mode->post_gx_mode->mode == 4
            && mode->boundary.address == 0xd1bd && mode->post_gx_mode->next_target == 0x0124
            && !mode->post_gx_mode->original_private_interrupt_observed);
        const auto setup_drive = ega_runtime.drive_active_native_session();
        if (!setup_drive.accepted() || !setup_drive.boundary_reached)
            throw std::runtime_error(setup_drive.error.empty()
                ? "Post-GX video setup did not advance" : setup_drive.error);
        const auto setup = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(setup && setup->post_gx_video_setup && setup->boundary.address == 0x0476
            && setup->post_gx_video_setup->bios_ax == 0x1000
            && !setup->post_gx_video_setup->original_bios_observed);
        const auto palette_drive = ega_runtime.drive_active_native_session();
        if (!palette_drive.accepted() || !palette_drive.boundary_reached)
            throw std::runtime_error(palette_drive.error.empty()
                ? "Post-GX palette did not advance" : palette_drive.error);
        const auto palette = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(palette && palette->post_gx_palette && palette->boundary.address == 0xd1c3
            && palette->post_gx_palette->writes[15].register_index == 15
            && !palette->post_gx_palette->original_bios_observed);
        const auto return_drive = ega_runtime.drive_active_native_session();
        if (!return_drive.accepted() || !return_drive.boundary_reached)
            throw std::runtime_error(return_drive.error.empty()
                ? "Post-GX palette return did not advance" : return_drive.error);
        const auto returned = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(returned && returned->post_gx_palette_return && returned->boundary.address == 0xd39d
            && returned->post_gx_palette_return->next_target == 0x446a
            && returned->post_gx_palette_return->ax == 0x1004);
        const auto buffer_setup_drive = ega_runtime.drive_active_native_session();
        if (!buffer_setup_drive.accepted() || !buffer_setup_drive.boundary_reached)
            throw std::runtime_error(buffer_setup_drive.error.empty()
                ? "Post-GX buffer setup did not advance" : buffer_setup_drive.error);
        const auto buffer_setup = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(buffer_setup && buffer_setup->post_gx_buffer_setup && buffer_setup->boundary.address == 0x4497
            && buffer_setup->post_gx_buffer_setup->ax == buffer_setup->post_gx_buffer_setup->source_segment
            && !buffer_setup->post_gx_buffer_setup->original_execution_observed);
        const auto buffer_return_drive = ega_runtime.drive_active_native_session();
        if (!buffer_return_drive.accepted() || !buffer_return_drive.boundary_reached)
            throw std::runtime_error(buffer_return_drive.error.empty()
                ? "Post-GX buffer return did not advance" : buffer_return_drive.error);
        const auto buffer_return = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(buffer_return && buffer_return->post_gx_buffer_return
            && buffer_return->boundary.address == 0xd3a3
            && buffer_return->post_gx_buffer_return->next_target == 0x5b1f);
        const auto index_setup_drive = ega_runtime.drive_active_native_session();
        if (!index_setup_drive.accepted() || !index_setup_drive.boundary_reached)
            throw std::runtime_error(index_setup_drive.error.empty()
                ? "Post-GX index setup did not advance" : index_setup_drive.error);
        const auto index_setup = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(index_setup && index_setup->post_gx_index_setup && index_setup->boundary.address == 0x5b37
            && index_setup->post_gx_index_setup->count == 180
            && index_setup->post_gx_index_setup->scaled_offset == 0);
        const auto gx_record_drive = ega_runtime.drive_active_native_session();
        if (!gx_record_drive.accepted() || !gx_record_drive.boundary_reached)
            throw std::runtime_error(gx_record_drive.error.empty()
                ? "Post-GX record load did not advance" : gx_record_drive.error);
        const auto gx_record = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(gx_record && gx_record->post_gx_record_load && gx_record->boundary.address == 0x44a9
            && gx_record->post_gx_record_load->source_offset == 6
            && gx_record->post_gx_record_load->payload_bytes == 3433);
        const auto render_drive = ega_runtime.drive_active_native_session();
        if (!render_drive.accepted() || !render_drive.boundary_reached)
            throw std::runtime_error(render_drive.error.empty()
                ? "Post-GX record rendering did not advance" : render_drive.error);
        const auto rendered = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(rendered && rendered->post_gx_record_render && rendered->boundary.address == 0x5b3a
            && rendered->post_gx_record_render->width == 33
            && rendered->post_gx_record_render->height == 240
            && rendered->post_gx_record_render->plane_stride == 1980);
        const auto rendered_memory = ega_runtime.native_runtime_memory_checkpoint();
        assert(rendered_memory);
        std::vector<std::uint8_t> decoded(7920), planar(7920);
        std::vector<bool> decoded_known(7920), planar_known(7920);
        for (const auto& cell : rendered_memory->initialized_bytes) {
            if (cell.location.address_space != eon::NativeRuntimeAddressSpace::dos_segmented
                || !cell.location.segment || cell.location.offset >= decoded.size()) continue;
            const auto offset = static_cast<std::size_t>(cell.location.offset);
            if (*cell.location.segment == rendered->post_gx_record_render->decoded_segment) {
                decoded[offset] = cell.value;
                decoded_known[offset] = true;
            }
            if (*cell.location.segment == rendered->post_gx_record_render->planar_segment) {
                planar[offset] = cell.value;
                planar_known[offset] = true;
            }
        }
        assert(std::all_of(decoded_known.begin(), decoded_known.end(), [](bool b) { return b; })
            && std::all_of(planar_known.begin(), planar_known.end(), [](bool b) { return b; }));
        assert(eon::to_hex(eon::sha256(decoded))
            == "c0ffac56689363df6c0ac5b63a4efe4cbd16ceb9997a2efdf9b5b9288c358f08");
        assert(eon::to_hex(eon::sha256(planar))
            == "a72878aacedc281f0f21430552168d769c0fe90b8eeb629329c92f1c9d56da48");
        const auto caller_drive = ega_runtime.drive_active_native_session();
        if (!caller_drive.accepted() || !caller_drive.boundary_reached)
            throw std::runtime_error(caller_drive.error.empty()
                ? "Post-GX caller preparation did not advance" : caller_drive.error);
        const auto caller = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(caller && caller->post_gx_caller_preparation && caller->boundary.address == 0x5b82
            && caller->post_gx_caller_preparation->ax == 6);
        const auto game_presentation = ega_runtime.millennium_dos_ega_presentation_state();
        assert(game_presentation && game_presentation->game_active);
        const auto bridge_drive = ega_runtime.drive_active_native_session();
        if (!bridge_drive.accepted() || !bridge_drive.boundary_reached)
            throw std::runtime_error(bridge_drive.error.empty()
                ? "Post-GX EGA bridge did not advance" : bridge_drive.error);
        const auto bridged = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(bridged && bridged->post_gx_ega_bridge
            && bridged->state == eon::MillenniumDosNativeProcessState::startup_post_gx_ega_bridged
            && bridged->boundary.address == 0x0959
            && bridged->post_gx_ega_bridge->alignment.endpoint
                == eon::MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary
            && bridged->post_gx_ega_bridge->scratch.paragraph_count == 0x100
            && bridged->post_gx_ega_bridge->eon_owned
            && !bridged->post_gx_ega_bridge->original_execution_observed);
        const auto copy_drive = ega_runtime.drive_active_native_session();
        if (!copy_drive.accepted() || !copy_drive.boundary_reached)
            throw std::runtime_error(copy_drive.error.empty()
                ? "Post-GX EGA copy did not advance" : copy_drive.error);
        const auto copied = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(copied && copied->post_gx_ega_copy && copied->boundary.address == 0x09fd
            && copied->post_gx_ega_copy->planar_write_count == 7920
            && copied->post_gx_ega_copy->port_write_count == 8U + 4U * 33U);
        const auto copy_memory = ega_runtime.native_runtime_memory_checkpoint();
        assert(copy_memory);
        std::size_t verified_pixels = 0;
        for (const auto& cell : copy_memory->initialized_bytes) {
            if (cell.location.address_space != eon::NativeRuntimeAddressSpace::ega_planar
                || !cell.location.segment || *cell.location.segment >= 4
                || cell.location.offset >= 33U * 80U || cell.location.offset % 80U >= 60U) continue;
            const auto row = cell.location.offset / 80U, col = cell.location.offset % 80U;
            assert(cell.value == planar[*cell.location.segment * 1980U + row * 60U + col]);
            ++verified_pixels;
        }
        assert(verified_pixels == 7920);
        const auto copied_vga = ega_runtime.millennium_dos_title_compatibility_checkpoint();
        assert(copied_vga && copied_vga->eon_virtual_vga
            && copied_vga->eon_virtual_vga->last_ega_graphics_controller_instruction == 0x09fc
            && copied_vga->eon_virtual_vga->ega_sequencer_registers[2] == 0x0f);
        const auto ega_return_drive = ega_runtime.drive_active_native_session();
        if (!ega_return_drive.accepted() || !ega_return_drive.boundary_reached)
            throw std::runtime_error(ega_return_drive.error.empty()
                ? "Post-GX EGA return did not advance" : ega_return_drive.error);
        const auto ega_returned = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(ega_returned && ega_returned->post_gx_ega_return
            && ega_returned->state == eon::MillenniumDosNativeProcessState::startup_post_gx_ega_returned
            && ega_returned->boundary.address == 0xd52c
            && ega_returned->post_gx_ega_return->ax == 1
            && ega_returned->post_gx_ega_return->previous_value == 0
            && ega_returned->post_gx_ega_return->value_changed
            && !ega_returned->post_gx_ega_return->original_execution_observed);
        const auto dispatch_drive = ega_runtime.drive_active_native_session();
        if (!dispatch_drive.accepted() || !dispatch_drive.boundary_reached)
            throw std::runtime_error(dispatch_drive.error.empty()
                ? "Post-GX changed dispatch did not advance" : dispatch_drive.error);
        const auto dispatched = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(dispatched && dispatched->post_gx_changed_dispatch
            && dispatched->state == eon::MillenniumDosNativeProcessState::startup_post_gx_changed_dispatched
            && dispatched->boundary.address == 0xd518
            && dispatched->post_gx_changed_dispatch->ax == 0x21
            && dispatched->post_gx_changed_dispatch->next_target == 0x0124);
        const auto video_return_drive = ega_runtime.drive_active_native_session();
        if (!video_return_drive.accepted() || !video_return_drive.boundary_reached)
            throw std::runtime_error(video_return_drive.error.empty()
                ? "Post-GX changed video return did not advance" : video_return_drive.error);
        const auto video_returned = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(video_returned && video_returned->post_gx_changed_video_return
            && video_returned->state == eon::MillenniumDosNativeProcessState::startup_post_gx_changed_video_returned
            && video_returned->boundary.address == 0xd528
            && video_returned->post_gx_changed_video_return->returned_ax == 0x42
            && video_returned->post_gx_changed_video_return->ax == 0x1a);
        const auto final_video_drive = ega_runtime.drive_active_native_session();
        if (!final_video_drive.accepted() || !final_video_drive.boundary_reached)
            throw std::runtime_error(final_video_drive.error.empty()
                ? "Post-GX final video return did not advance" : final_video_drive.error);
        const auto final_video_returned = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(final_video_returned && final_video_returned->post_gx_final_video_return
            && final_video_returned->state == eon::MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
            && final_video_returned->boundary.address == 0xd52b
            && final_video_returned->post_gx_final_video_return->returned_ax == 0x34);
        const auto local_return_drive = ega_runtime.drive_active_native_session();
        if (!local_return_drive.accepted() || !local_return_drive.boundary_reached)
            throw std::runtime_error(local_return_drive.error.empty()
                ? "Post-GX local return did not advance" : local_return_drive.error);
        const auto local_returned = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(local_returned && local_returned->post_gx_local_return
            && local_returned->state == eon::MillenniumDosNativeProcessState::startup_post_gx_local_returned
            && local_returned->boundary.address == 0xd3a6
            && local_returned->post_gx_local_return->ax == 0x34
            && local_returned->post_gx_local_return->next_target == 0x6178);
        const auto table_call_drive = ega_runtime.drive_active_native_session();
        if (!table_call_drive.accepted() || !table_call_drive.boundary_reached)
            throw std::runtime_error(table_call_drive.error.empty()
                ? "Post-GX table call did not advance" : table_call_drive.error);
        const auto table_call = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(table_call && table_call->post_gx_table_call
            && table_call->state == eon::MillenniumDosNativeProcessState::startup_post_gx_table_call_prepared
            && table_call->boundary.address == 0x6184
            && table_call->post_gx_table_call->next_target == 0x613c
            && table_call->post_gx_table_call->cx == 9);
        const auto prefix_drive = ega_runtime.drive_active_native_session();
        if (!prefix_drive.accepted() || !prefix_drive.boundary_reached)
            throw std::runtime_error(prefix_drive.error.empty()
                ? "Post-GX table prefix did not advance" : prefix_drive.error);
        const auto prefix = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(prefix && prefix->post_gx_table_prefix
            && prefix->state == eon::MillenniumDosNativeProcessState::startup_post_gx_table_prefix_executed
            && prefix->boundary.address == 0x6167 && prefix->post_gx_table_prefix->si == 0x5f9c
            && prefix->post_gx_table_prefix->bx == 0x5fe6
            && prefix->post_gx_table_prefix->next_target == 0x3f6a);
        const auto drawing_drive = ega_runtime.drive_active_native_session();
        if (!drawing_drive.accepted())
            throw std::runtime_error(drawing_drive.error.empty()
                ? "Post-GX drawing prefix did not advance" : drawing_drive.error);
        {
        drawing_completed = true;
        assert(drawing_drive.boundary_reached);
        const auto drawing = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(drawing && drawing->post_gx_drawing_prefix
            && drawing->state == eon::MillenniumDosNativeProcessState::startup_post_gx_drawing_prefix_executed
            && drawing->boundary.address == 0x3fc0
            && drawing->post_gx_drawing_prefix->direction <= 3);
        const auto loop_drive = ega_runtime.drive_active_native_session();
        if (!loop_drive.accepted() || !loop_drive.boundary_reached)
            throw std::runtime_error(loop_drive.error.empty()
                ? "Post-GX table loop did not advance" : loop_drive.error);
        const auto loop = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(loop && loop->post_gx_table_loop
            && loop->state == eon::MillenniumDosNativeProcessState::startup_post_gx_table_loop_executed
            && loop->boundary.address == 0xd3ab && loop->post_gx_table_loop->iterations == 9
            && loop->post_gx_table_loop->next_target == 0x799c
            && loop->post_gx_table_loop->si == 0x5fac && loop->post_gx_table_loop->bx == 0x600a);
        const auto sequence_drive = ega_runtime.drive_active_native_session();
        if (!sequence_drive.accepted() || !sequence_drive.boundary_reached)
            throw std::runtime_error(sequence_drive.error.empty()
                ? "Post-GX sequence did not advance" : sequence_drive.error);
        const auto sequence = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(sequence && sequence->post_gx_sequence
            && sequence->state == eon::MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
            && sequence->boundary.address == 0x7943 && sequence->post_gx_sequence->next_target == 0x5b1f
            && sequence->post_gx_sequence->remaining == 1);
        const auto drive_sequence_step = [&]() {
            const auto drive = ega_runtime.drive_active_native_session(1);
            if (!drive.accepted() || !drive.boundary_reached)
                throw std::runtime_error(drive.error.empty() ? "Post-GX sequence step did not advance" : drive.error);
            return ega_runtime.millennium_dos_native_process_checkpoint();
        };
        const auto selected_index = drive_sequence_step();
        assert(selected_index && selected_index->post_gx_index_setup
            && selected_index->post_gx_index_setup->index == 2);
        const auto selected_record = drive_sequence_step();
        assert(selected_record && selected_record->post_gx_record_load
            && selected_record->post_gx_record_load->index == 2
            && selected_record->post_gx_record_load->source_offset == 17546);
        const auto selected_render = drive_sequence_step();
        assert(selected_render && selected_render->post_gx_record_render
            && selected_render->post_gx_record_render->index == 2
            && selected_render->post_gx_record_render->width == 167
            && selected_render->post_gx_record_render->height == 320
            && selected_render->post_gx_record_render->plane_stride == 13360);
        const auto selected_caller = drive_sequence_step();
        assert(selected_caller && selected_caller->post_gx_caller_preparation
            && selected_caller->post_gx_caller_preparation->index == 2
            && selected_caller->boundary.address == 0x5b82);
        const auto selected_bridge = drive_sequence_step();
        assert(selected_bridge && selected_bridge->post_gx_ega_bridge
            && selected_bridge->state == eon::MillenniumDosNativeProcessState::startup_post_gx_ega_bridged);
        const auto selected_copy = drive_sequence_step();
        assert(selected_copy && selected_copy->post_gx_ega_copy
            && selected_copy->post_gx_ega_copy->index == 2
            && selected_copy->post_gx_ega_copy->destination_offset == 2640
            && selected_copy->post_gx_ega_copy->width_bytes == 80
            && selected_copy->post_gx_ega_copy->height == 167
            && selected_copy->post_gx_ega_copy->planar_write_count == 53440);
        const auto selected_return = drive_sequence_step();
        assert(selected_return && selected_return->post_gx_ega_return
            && !selected_return->post_gx_ega_return->value_changed
            && selected_return->boundary.address == 0x5b94);
        const auto resumed = drive_sequence_step();
        assert(resumed && resumed->post_gx_sequence && resumed->boundary.address == 0x7985
            && resumed->post_gx_sequence->remaining == 0);
        const auto next_stream = drive_sequence_step();
        assert(next_stream && next_stream->post_gx_sequence
            && next_stream->boundary.address == 0x798e
            && next_stream->post_gx_sequence->next_target == 0x0666
            && next_stream->post_gx_sequence->remaining == 1);
        const auto helper = drive_sequence_step();
        assert(helper && helper->post_gx_sequence && helper->boundary.address == 0x067b
            && helper->post_gx_sequence->next_target == 0x05f7
            && helper->post_gx_sequence->helper_segment);
        const auto drained = ega_runtime.drive_active_native_session(2);
        assert(drained.accepted() && drained.boundary_reached);
        const auto background = ega_runtime.millennium_dos_native_process_checkpoint();
        assert(background && background->post_gx_sequence && background->boundary.address == 0x067b
            && background->post_gx_sequence->helper_offset
                == static_cast<std::uint16_t>(helper->post_gx_sequence->helper_offset + 4U));
        const auto cursor = drive_sequence_step();
        assert(cursor && cursor->post_gx_sequence && cursor->boundary.address == 0x067b
            && cursor->post_gx_sequence->helper_offset
                == static_cast<std::uint16_t>(background->post_gx_sequence->helper_offset + 3U));
        const auto first_glyph = drive_sequence_step();
        assert(first_glyph && first_glyph->post_gx_sequence && first_glyph->boundary.address == 0x067b
            && first_glyph->post_gx_sequence->helper_offset
                == static_cast<std::uint16_t>(cursor->post_gx_sequence->helper_offset + 1U));
        auto glyph_offset = first_glyph->post_gx_sequence->helper_offset;
        for (unsigned i = 0; i < 12; ++i) {
            const auto glyph = drive_sequence_step();
            assert(glyph && glyph->post_gx_sequence && glyph->boundary.address == 0x067b
                && glyph->post_gx_sequence->helper_offset == static_cast<std::uint16_t>(glyph_offset + 1U));
            glyph_offset = glyph->post_gx_sequence->helper_offset;
        }
        const auto repeated = drive_sequence_step();
        assert(repeated && repeated->post_gx_sequence && repeated->boundary.address == 0x067b
            && repeated->post_gx_sequence->helper_offset == static_cast<std::uint16_t>(glyph_offset + 3U));
        const auto terminated = drive_sequence_step();
        assert(terminated && terminated->post_gx_sequence
            && terminated->boundary.address == 0x7994 && terminated->post_gx_sequence->remaining == 0
            && terminated->post_gx_sequence->next_target == 0x6a76);
        const auto sprite_prefix = drive_sequence_step();
        assert(sprite_prefix && sprite_prefix->post_gx_sequence
            && sprite_prefix->boundary.address == 0x6b0f
            && sprite_prefix->post_gx_sequence->next_target == 0x0124
            && sprite_prefix->post_gx_sequence->helper_segment == sprite_prefix->post_gx_sequence->game_segment
            && sprite_prefix->post_gx_sequence->helper_offset == 0x6a62
            && sprite_prefix->post_gx_sequence->remaining);
        const auto sprite_memory = ega_runtime.native_runtime_memory_checkpoint();
        assert(sprite_memory);
        const auto sprite_byte = [&](std::uint16_t offset) {
            const auto cell = std::ranges::find_if(sprite_memory->initialized_bytes, [&](const auto& entry) {
                return entry.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                    && entry.location.segment == sprite_prefix->post_gx_sequence->game_segment
                    && entry.location.offset == offset;
            });
            assert(cell != sprite_memory->initialized_bytes.end());
            return cell->value;
        };
        assert(sprite_byte(0xda07) == (terminated->post_gx_sequence->si & 0xffU));
        assert(sprite_byte(0xda08) == (terminated->post_gx_sequence->si >> 8U));
        assert(sprite_byte(0xda09) == 1 && sprite_byte(0x6a74) == 3);
        assert(sprite_byte(0x6132) == 0xe6 && sprite_byte(0x6133) == 0x5f);
        const auto before_private_call = ega_runtime.native_runtime_memory_revision();
        const auto private_call = drive_sequence_step();
        assert(private_call && private_call->post_gx_sequence
            && (private_call->boundary.address == 0x099a || private_call->boundary.address == 0x09e0
                || private_call->boundary.address == 0x09fe || private_call->boundary.address == 0x09ec
                || private_call->boundary.address == 0x0a5d)
            && private_call->post_gx_ega_bridge
            && private_call->post_gx_ega_bridge->register_select.port == 0x03ce
            && private_call->post_gx_ega_bridge->register_select.port_value == 0x1803
            && (private_call->post_gx_ega_bridge->alignment.endpoint
                    != eon::MillenniumDosVideoFunctionSixEgaAlignmentEndpoint::aligned_setup_boundary
                || private_call->post_gx_ega_bridge->sprite_setup.has_value())
            && ega_runtime.native_runtime_memory_revision() > before_private_call);
        if (private_call->boundary.address == 0x09fe) {
            const auto before_copy = ega_runtime.native_runtime_memory_revision();
            const auto sprite_copy = drive_sequence_step();
            assert(sprite_copy && sprite_copy->post_gx_sequence
                && (sprite_copy->boundary.address == 0x09fd || sprite_copy->boundary.address == 0x09fe));
            if (sprite_copy->boundary.address == 0x09fd) {
                assert(sprite_copy->post_gx_ega_copy && sprite_copy->post_gx_ega_copy->planar_write_count
                    && ega_runtime.native_runtime_memory_revision() > before_copy);
            }
        }
        if (private_call->boundary.address == 0x0a5d) {
            assert(private_call->post_gx_ega_bridge->sprite_unaligned);
            const auto before_copy = ega_runtime.native_runtime_memory_revision();
            const auto before_pixels = ega_runtime.native_runtime_display_cells();
            const auto sprite_copy = drive_sequence_step();
            assert(sprite_copy && sprite_copy->post_gx_sequence && sprite_copy->boundary.address == 0x09fd
                && sprite_copy->post_gx_ega_copy && sprite_copy->post_gx_ega_copy->planar_write_count);
            const auto& entry = *private_call->post_gx_ega_bridge->sprite_unaligned;
            // This arena layout places the sprite inside the initialized EGA
            // clear. Verify the actual bounded writes rather than assuming
            // every unaligned sprite lies outside the visible aperture.
            assert(entry.destination_offset == 728
                && sprite_copy->post_gx_ega_copy->planar_write_count == 96
                && sprite_copy->post_gx_ega_copy->unknown_planar_write_count == 0
                && ega_runtime.native_runtime_memory_revision().value()
                    == before_copy.value() + 1U);
            const auto after_pixels = ega_runtime.native_runtime_display_cells();
            assert(before_pixels && after_pixels);
            const auto pixel_value = [](const auto& cells, unsigned plane, unsigned offset) {
                const auto it = std::ranges::find_if(cells, [&](const auto& cell) {
                    return cell.location.address_space == eon::NativeRuntimeAddressSpace::ega_planar
                        && cell.location.segment == plane && cell.location.offset == offset;
                });
                assert(it != cells.end());
                return it->value;
            };
            unsigned changed = 0;
            for (unsigned plane = 0; plane < 4; ++plane) {
                if (!(entry.plane_bitmap & (1U << plane))) continue;
                for (unsigned row = 0; row < entry.height; ++row)
                    for (unsigned col = 0; col < entry.destination_xchg_count; ++col) {
                        const auto offset = entry.destination_offset + row * 80U + col;
                        changed += pixel_value(*before_pixels, plane, offset)
                            != pixel_value(*after_pixels, plane, offset);
                    }
            }
            assert(changed > 0);
            const auto sprite_return = drive_sequence_step();
            assert(sprite_return && sprite_return->post_gx_sequence
                && sprite_return->post_gx_sequence->remaining + 1U
                    == private_call->post_gx_sequence->remaining
                && sprite_return->boundary.address
                    == (sprite_return->post_gx_sequence->remaining ? 0x6b0f : 0x7997));
            if (sprite_return->boundary.address == 0x7997) {
                const auto layout = drive_sequence_step();
                assert(layout && layout->post_gx_sequence
                    && (layout->boundary.address == 0x799a || layout->boundary.address == 0x5cb5));
                const auto layout_memory = ega_runtime.native_runtime_memory_checkpoint();
                assert(layout_memory && std::ranges::any_of(layout_memory->initialized_bytes, [&](const auto& cell) {
                    return cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                        && cell.location.segment == entry.descriptor_segment
                        && cell.location.offset == 0x75a6 && cell.value == 0x95;
                }));
            }
        }
        const auto display = ega_runtime.millennium_dos_ega_presentation_state();
        assert(display && display->game_palette && display->generation
            && (*display->game_palette)[0].register_index == 0
            && (*display->game_palette)[15].register_index == 15);
        const auto press = ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x1e, true);
        const auto release_key = ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x1e, false);
        const auto press_again = ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x1e, true);
        const auto release_again = ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x1e, false);
        assert(press.accepted && release_key.accepted && press_again.accepted && release_again.accepted
            && press.checkpoint.state_address == 0x2f08 && !press.checkpoint.original_interrupt_observed);
        const auto escape_down = ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x01, true);
        const auto escape_up = ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x01, false);
        assert(escape_down.accepted && escape_up.accepted && escape_down.checkpoint.key_down
            && !escape_up.checkpoint.key_down && escape_down.checkpoint.state_address == 0x2eeb
            && escape_up.checkpoint.state_address == 0x2eeb);
        // The game handler receives E0 followed by the navigation byte.
        // Its high-bit branch records the prefix at scan $60.
        const auto navigation_prefix = ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x60, false);
        const auto navigation_down = ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x48, true);
        const auto release_prefix = ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x60, false);
        const auto navigation_up = ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x48, false);
        assert(navigation_prefix.accepted && navigation_prefix.checkpoint.state_address == 0x2f4a
            && navigation_down.accepted && navigation_down.checkpoint.state_address == 0x2f32
            && release_prefix.accepted && navigation_up.accepted && !navigation_up.checkpoint.key_down);
        // Restore the last scan used by the existing owned-state assertions.
        assert(ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x1e, false).accepted);
        const auto before_invalid = ega_runtime.native_runtime_memory_revision();
        assert(!ega_runtime.observe_millennium_dos_game_sdl_scan_code(0x80, true).accepted
            && ega_runtime.native_runtime_memory_revision() == before_invalid);
        }
    }
    const auto memory_diagnostics = ega_runtime.native_runtime_memory_diagnostics();
    assert(memory_diagnostics);
    const auto owned_memory = ega_runtime.native_runtime_memory_checkpoint();
    assert(owned_memory);
    // The title image has since been replaced by the game. Its writes are
    // preserved in the title checkpoint, whose offsets belong to that lifetime.
    const auto& title_effects = post_input->title_initialization->memory_effects;
    const auto title_write = [&](const std::uint16_t ip, const std::uint16_t offset,
        const eon::MillenniumDosTitleInitializationEffectWidth width, const std::uint16_t value) {
        return std::ranges::any_of(title_effects, [&](const auto& effect) {
            return effect.instruction_address == ip && effect.offset == offset
                && effect.width == width && effect.value == value;
        });
    };
    using TitleWidth = eon::MillenniumDosTitleInitializationEffectWidth;
    assert(title_write(0x18f3, 0x1896, TitleWidth::word, 0x0032)
        && title_write(0x1c5c, 0x1a0e, TitleWidth::byte, 0));
    const auto game_owned_byte = [&](const std::uint16_t offset)
        -> std::optional<std::uint8_t> {
        const auto cell = std::find_if(owned_memory->initialized_bytes.begin(),
            owned_memory->initialized_bytes.end(), [&](const auto& candidate) {
                return candidate.location.address_space
                        == eon::NativeRuntimeAddressSpace::dos_segmented
                    && candidate.location.segment == native_game_at_game_data_open->child_code_segment
                    && candidate.location.offset == offset;
            });
        return cell == owned_memory->initialized_bytes.end()
            ? std::nullopt : std::optional<std::uint8_t>{cell->value};
    };
    for (std::uint16_t i = 0; i < 6; ++i) {
        const auto source = game_owned_byte(static_cast<std::uint16_t>(0x4f01U + i));
        assert(source && source == game_owned_byte(static_cast<std::uint16_t>(0xda14U + i)));
    }
    assert(game_owned_byte(0xda1b) == std::optional<std::uint8_t>{0}
        && game_owned_byte(0xda1c) == std::optional<std::uint8_t>{0x1f});
    assert(game_owned_byte(0x4088) == std::optional<std::uint8_t>{1});
    if (drawing_completed)
        assert(game_owned_byte(0x2f08) == std::optional<std::uint8_t>{0}
            && game_owned_byte(0x4036) == std::optional<std::uint8_t>{0x1e});
    assert(game_owned_byte(0x105c) == std::optional<std::uint8_t>{180}
        && game_owned_byte(0x105d) == std::optional<std::uint8_t>{0}
        && game_owned_byte(0xda00) == std::optional<std::uint8_t>{1});
    const auto directory_state = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(directory_state && directory_state->post_gx_directory);
    std::vector<std::uint8_t> directory_bytes;
    for (const auto& cell : owned_memory->initialized_bytes) {
        if (cell.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
            && cell.location.segment == directory_state->post_gx_directory->buffer_segment
            && cell.location.offset < directory_state->post_gx_directory->directory_bytes) {
            assert(cell.location.offset == directory_bytes.size());
            directory_bytes.push_back(cell.value);
        }
    }
    assert(directory_bytes.size() == 2160 && eon::to_hex(eon::sha256(directory_bytes))
        == "35d6582d61ee8cf79fcd00c35235532192c37286bac7a628c027619ea13107df");
    for (std::uint16_t i = 0; i < 4; ++i) {
        const auto source = game_owned_byte(static_cast<std::uint16_t>(0x40d9U + i));
        assert(source && source == game_owned_byte(static_cast<std::uint16_t>(0x40f1U + i)));
    }
    assert(game_owned_byte(0x0122) == std::optional<std::uint8_t>{0x04});
    assert(native_game_at_game_data_open->startup_memory_eon_checkpoint->small_allocation
        && game_owned_byte(0x0114) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            native_game_at_game_data_open->startup_memory_eon_checkpoint->small_allocation->segment)}
        && game_owned_byte(0x0115) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            native_game_at_game_data_open->startup_memory_eon_checkpoint->small_allocation->segment >> 8U)});
    assert(native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->destination_allocation
        && game_owned_byte(0x0116) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->destination_allocation->segment)}
        && game_owned_byte(0x0117) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            native_game_at_static_data_allocation->startup_static_data_eon_checkpoint->destination_allocation->segment >> 8U)});
    assert(native_game_at_allocation_call->startup_allocations_eon_checkpoint->allocations.size() == 7
        && game_owned_byte(0x0110) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            native_game_at_allocation_call->startup_allocations_eon_checkpoint->allocations[3].segment)}
        && game_owned_byte(0x0111) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            native_game_at_allocation_call->startup_allocations_eon_checkpoint->allocations[3].segment >> 8U)});
    const auto restored_vector_byte = [&](const std::uint16_t offset)
        -> std::optional<std::uint8_t> {
        const auto cell = std::find_if(owned_memory->initialized_bytes.begin(),
            owned_memory->initialized_bytes.end(), [&](const auto& candidate) {
                return candidate.location.address_space == eon::NativeRuntimeAddressSpace::dos_segmented
                    && candidate.location.segment == std::optional<std::uint16_t>{0}
                    && candidate.location.offset == offset;
            });
        return cell == owned_memory->initialized_bytes.end()
            ? std::nullopt : std::optional<std::uint8_t>{cell->value};
    };
    const auto timer_hook = ega_runtime.millennium_dos_native_process_checkpoint();
    assert(timer_hook && timer_hook->post_gx_timer_hook);
    assert(restored_vector_byte(0x70) == std::optional<std::uint8_t>{0xac}
        && restored_vector_byte(0x71) == std::optional<std::uint8_t>{0x41}
        && restored_vector_byte(0x72) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            timer_hook->post_gx_timer_hook->game_segment)}
        && restored_vector_byte(0x73) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            timer_hook->post_gx_timer_hook->game_segment >> 8U)});
    assert(restored_vector_byte(0x24) == std::optional<std::uint8_t>{0x7c}
        && restored_vector_byte(0x25) == std::optional<std::uint8_t>{0x42}
        && restored_vector_byte(0x26) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            timer_hook->post_gx_timer_hook->game_segment)}
        && restored_vector_byte(0x27) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            timer_hook->post_gx_timer_hook->game_segment >> 8U)});
    assert(restored_vector_byte(0x024c) == std::optional<std::uint8_t>{0}
        && restored_vector_byte(0x024d) == std::optional<std::uint8_t>{0}
        && restored_vector_byte(0x024e) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            closed_mode_file_checkpoint.mode_file_int93_handler_segment)}
        && restored_vector_byte(0x024f) == std::optional<std::uint8_t>{static_cast<std::uint8_t>(
            closed_mode_file_checkpoint.mode_file_int93_handler_segment >> 8U)});
    assert(timer_hook->post_gx_timer_hook->prior_offset == 0
        && timer_hook->post_gx_timer_hook->prior_segment == 0);
    if (drawing_completed)
        for (std::uint16_t offset = 0x4038; offset < 0x403c; ++offset)
            assert(game_owned_byte(offset) == std::optional<std::uint8_t>{0});
    constexpr std::array<std::uint8_t,15> loading_selectors{
        1,1,1,1,13,16,2,5,10,15,8,1,1,1,1};
    constexpr std::string_view loading_glyphs = "    LOADING    ";
    for (std::size_t glyph = 0; glyph < loading_selectors.size(); ++glyph) {
        const auto& checkpoint = post_input->title_initialization->eon_ega_loading_glyphs[glyph];
        assert(checkpoint.loading_string_glyph
            && checkpoint.loading_string_glyph_index == glyph
            && checkpoint.loading_string_character
                == static_cast<std::uint8_t>(loading_glyphs[glyph])
            && checkpoint.loading_string_selector == loading_selectors[glyph]
            && checkpoint.selected_buffer_offset
                == static_cast<std::uint16_t>(loading_selectors[glyph] * 0x0170U)
            && checkpoint.eon_call_stack_pointer == 0xd9f6
            && checkpoint.eon_dispatch_stack_pointer == 0xd9e4
            && checkpoint.eon_function_six_handler_initial_sp == 0xd9e2
            && checkpoint.eon_draw_loop_tail_completed);
    }
    assert(ega_runtime.observe_input(eon::RuntimeInputObservation::available_character())
        == eon::RuntimeInputDisposition::ignored);
    if (drawing_completed && std::getenv("EON_TEST_EGA_MAP_START"))
        check_ega_map_start(ega_runtime);
    return 0;
}

// Keep the full-title fixture off the EGA map test's stack.
static int test_millennium_dos_ega_map_start(const std::filesystem::path& root) {
    const auto releases = eon::find_release_archives(root);
    const auto release = std::ranges::find_if(releases, [](const auto& item) {
        return item.sha256 == "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123";
    });
    assert(release != releases.end());
    eon::ResolvedLaunchRequest launch;
    launch.release = *release;
    launch.request.game = eon::Game::millennium;
    launch.request.platform = eon::Platform::dos;
    launch.request.release_language = "en";
    launch.request.release_sha256 = release->sha256;
    launch.request.dos_video_profile = eon::MillenniumDosVideoProfilePreference::ega640;
    launch.request.dos_video_profile_explicit = true;
    eon::ReleaseRuntimeCoordinator runtime;
    assert(runtime.acquire(launch));
    assert(runtime.observe_input(eon::RuntimeInputObservation::ascii('0'))
        == eon::RuntimeInputDisposition::boundary_reached);
    assert(runtime.tick_millennium_dos_compatibility_runner());
    assert(runtime.drive_millennium_dos_session(256).accepted);
    const auto title = runtime.millennium_dos_title_compatibility_checkpoint();
    assert(title);
    for (std::uint64_t tick = 1; tick <= 5; ++tick) {
        const auto result = runtime.tick_millennium_dos_title_ega_retrace(title->generation, tick);
        if (!result.accepted) throw std::runtime_error(result.error);
    }
    assert(runtime.observe_input(eon::RuntimeInputObservation::available_character())
        == eon::RuntimeInputDisposition::boundary_reached);
    for (std::uint64_t tick = 6; tick <= 10; ++tick) {
        const auto result = runtime.tick_millennium_dos_title_ega_retrace(title->generation, tick);
        if (!result.accepted) throw std::runtime_error(result.error);
    }
    for (unsigned step = 0; step < 256; ++step) {
        const auto process = runtime.millennium_dos_native_process_checkpoint();
        if (process && process->post_gx_sequence) {
            check_ega_map_start(runtime);
            return 0;
        }
        const auto drive = runtime.drive_active_native_session(1);
        if (!drive.accepted()) throw std::runtime_error(drive.error);
    }
    throw std::runtime_error("EGA game sequence was not reached");
}

int test_millennium_dos_title_runtime(const std::filesystem::path& root) {
    if (std::getenv("EON_TEST_MCGA_HOME_LIVE") || std::getenv("EON_TEST_MCGA_MAP_LIVE") || std::getenv("EON_TEST_MCGA_INDUSTRY_PANEL") || std::getenv("EON_TEST_MCGA_COLONY") || std::getenv("EON_TEST_MCGA_MOON_DAC")
        || std::getenv("EON_TEST_MCGA_RESEARCH_RETURN") || std::getenv("EON_TEST_MCGA_FILE_PANEL_RETRACE")
        || std::getenv("EON_TEST_MCGA_FILE_PANEL_SCREEN") || std::getenv("EON_TEST_MCGA_FILE_PANEL_LIST")
        || std::getenv("EON_TEST_MCGA_FILE_PANEL_SELECTION")) {
        check_millennium_dos_mcga_map_live(root, std::getenv("EON_TEST_MCGA_MOON_DAC") != nullptr,
            std::getenv("EON_TEST_MCGA_INDUSTRY_PANEL") != nullptr || std::getenv("EON_TEST_MCGA_COLONY") != nullptr || std::getenv("EON_TEST_MCGA_RESEARCH_RETURN") != nullptr
                || std::getenv("EON_TEST_MCGA_FILE_PANEL_RETRACE") != nullptr
                || std::getenv("EON_TEST_MCGA_FILE_PANEL_SCREEN") != nullptr
                || std::getenv("EON_TEST_MCGA_FILE_PANEL_LIST") != nullptr
                || std::getenv("EON_TEST_MCGA_FILE_PANEL_SELECTION") != nullptr);
        return 0;
    }
    if (std::getenv("EON_TEST_EGA_ONLY") && std::getenv("EON_TEST_EGA_MAP_START"))
        return test_millennium_dos_ega_map_start(root);
    return test_millennium_dos_title_runtime_full(root);
}
