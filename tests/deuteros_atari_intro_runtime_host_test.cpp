#include "engine/runtime_host.hpp"
#include "data/zip_archive.hpp"
#include "platform/game_data.hpp"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <chrono>
#include <thread>

int test_deuteros_atari_intro_runtime_host(const std::filesystem::path& root) {
    using namespace eon;
    for (unsigned header = 0xf8; header <= 0xfb; ++header) {
        const auto buttons = project_deuteros_atari_mouse_buttons(
            static_cast<std::uint8_t>(header), 0x55);
        assert(buttons && buttons->status_1356c ==
            (((header & 1U) << 1U) | ((header & 2U) >> 1U)));
        assert(buttons->flags_13574 == (header == 0xf8 ? 0x55 : 0xd5));
    }
    assert(!project_deuteros_atari_mouse_buttons(0xf7, 0));
    assert(!project_deuteros_atari_mouse_buttons(0xfc, 0));
    ReleaseScanner scanner(root);
    while (!scanner.advance(64)) {}
    const auto release = std::find_if(scanner.releases().begin(), scanner.releases().end(),
        [](const auto& r) {
            return r.game == Game::deuteros && r.platform == Platform::atari_st
                && r.sha256 == "c6856d0a7ccda925289c60f0675e7aaed616f8a0289c74698e87e1ee11e6c653";
        });
    if (release == scanner.releases().end()) return 77;
    const auto disk = extract_verified_asset_by_sha256(
        root / "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip",
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    const auto credits = admit_all_game_text_from_source(Game::deuteros, Platform::atari_st,
        "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", *disk);
    unsigned credit_count = 0;
    for (const auto& credit : credits) {
        if (!credit.id.starts_with("deuteros.atari.start.credit-")) continue;
        ++credit_count;
        const auto localized = localize_admitted_game_text(Game::deuteros, Platform::atari_st,
            credit, "sv", Translator::from_language("sv"));
        assert(localized.id == credit.id && localized.original_bytes_preserved);
    }
    assert(credit_count == 6);
    RuntimeHost host;
    assert(!host.deuteros_atari_native_snapshot());
    assert(!host.begin_deuteros_atari_native());
    LaunchRequest request;
    request.game = release->game;
    request.platform = release->platform;
    request.release_language = release->language;
    request.release_sha256 = release->sha256;
    const auto launch = host.launch_direct(request, scanner.releases());
    if (!launch.accepted()) std::fprintf(stderr, "Atari launch rejected at %s\n",
        release_runtime_rejection_label(launch.rejection).data());
    assert(launch.accepted());
    const auto drive = host.drive_active_native_session();
    assert(drive.driver == ActiveNativeSessionDriver::deuteros_atari && drive.error.empty());
    assert(!host.deuteros_atari_native_snapshot());
    host.set_input_suppressed(true);
    assert(!host.begin_deuteros_atari_native());
    host.set_input_suppressed(false);
    assert(host.begin_deuteros_atari_native());
    const auto initial = host.deuteros_atari_native_snapshot();
    assert(initial && initial->sequence > 0 && initial->entry.entry == 0x13200
        && initial->entry.target == 0x1387e && initial->entry.trap_address == 0x1346a
        && initial->stop_before_address == 0x1390e);
    assert(initial->frame.width == 320 && initial->frame.height == 200
        && initial->frame.rgba.size() == 320U * 200U * 4U);
    assert(eon::to_hex(eon::sha256(initial->frame.rgba)) ==
        "846f860302bb0486601324e073c35fb69c413b5c9237cf1152bf151a055d3f90");
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    host.set_input_suppressed(true);
    static_cast<void>(host.drive_active_native_session());
    assert(host.deuteros_atari_native_snapshot()->sequence == 1);
    host.set_input_suppressed(false);
    static_cast<void>(host.drive_active_native_session());
    assert(host.deuteros_atari_native_snapshot()->sequence == 2);
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto drawn = host.deuteros_atari_native_snapshot();
    assert(drawn && drawn->sequence == 3 && drawn->stop_before_address == 0x1390e
        && drawn->frame.rgba != initial->frame.rgba);
    for (unsigned pass = 3; pass < 81; ++pass) {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        const auto step = host.drive_active_native_session();
        assert(step.error.empty());
        const auto frame = host.deuteros_atari_native_snapshot();
        assert(frame && frame->sequence == pass + 1U);
    }
    // The last loop iteration already drove pass 81. A further drive may
    // legitimately reach pass 82 if the host was descheduled for a tick.
    assert(host.deuteros_atari_native_snapshot()->sequence == 81);
    assert(host.observe_deuteros_atari_mouse_buttons(true, false));
    assert(host.deuteros_atari_native_snapshot()->mouse_buttons.status_1356c == 1);
    assert(host.observe_deuteros_atari_mouse_buttons(false, true));
    assert(host.deuteros_atari_native_snapshot()->mouse_buttons.status_1356c == 2);
    assert(host.observe_deuteros_atari_mouse_buttons(true, true));
    assert(host.deuteros_atari_native_snapshot()->mouse_buttons.status_1356c == 3);
    // The source's gated button latch admits the wait-text slot on pass 82.
    assert(host.observe_deuteros_atari_mouse_buttons(true, false));
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto wait = host.deuteros_atari_native_snapshot();
    assert(wait && wait->sequence == 82 && wait->wait_text
        && wait->wait_text->id == "deuteros.atari.prompt.please-wait");
    assert(host.observe_deuteros_atari_mouse_buttons(false, false));
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    assert(host.deuteros_atari_native_snapshot()->sequence == 83);
    assert(!host.begin_deuteros_atari_native());
    host.set_input_suppressed(true);
    assert(host.deuteros_atari_native_snapshot());
    assert(host.deuteros_atari_native_snapshot()->mouse_buttons.status_1356c == 0);
    assert(!host.observe_deuteros_atari_mouse_buttons(true, false));
    host.set_input_suppressed(false);
    // The left latch from pass 82 survives release until the source's
    // even-clock input dispatch at pass 84.
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto at_input = host.deuteros_atari_native_snapshot();
    assert(at_input && at_input->sequence == 84);
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto exiting = host.deuteros_atari_native_snapshot();
    assert(exiting && exiting->sequence == 84 && exiting->stop_before_address == 0x139f2);
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto blocked = host.deuteros_atari_native_snapshot();
    assert(blocked && blocked->sequence == 84 && blocked->stop_before_address == 0x1f70
        && blocked->required_workspace_address == 0x57a00
        && blocked->required_workspace_bytes == 0x9392
        && blocked->presentation_revision > exiting->presentation_revision);
    std::this_thread::sleep_for(std::chrono::milliseconds(25));
    static_cast<void>(host.drive_active_native_session());
    const auto still_blocked = host.deuteros_atari_native_snapshot();
    assert(still_blocked && still_blocked->stop_before_address == 0x1f70
        && still_blocked->presentation_revision == blocked->presentation_revision);
    host.begin_source_revocation();
    assert(!host.deuteros_atari_native_snapshot() && !host.begin_deuteros_atari_native());
    host.finish_source_revocation();
    assert(!host.deuteros_atari_native_snapshot());

    // Exercise the same admitted media through the host, including the
    // right-button release, explicit Disk 2 selection and a fresh Return.
    for (unsigned language = 1; language <= 3; ++language) {
        RuntimeHost right;
        assert(right.launch_direct(request, scanner.releases()).accepted());
        assert(right.drive_active_native_session().error.empty());
        assert(right.begin_deuteros_atari_native());
        const auto tick = [&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            assert(right.drive_active_native_session().error.empty());
            return right.deuteros_atari_native_snapshot();
        };
        for (unsigned attempt = 0; attempt < 100
            && right.deuteros_atari_native_snapshot()->sequence < 83; ++attempt) assert(tick());
        assert(right.deuteros_atari_native_snapshot()->sequence == 83);
        assert(right.observe_deuteros_atari_mouse_buttons(false, true));
        assert(tick()->sequence == 84);
        assert(right.observe_deuteros_atari_mouse_buttons(false, false));
        assert(tick()->sequence == 85);
        // The first right click selects the next scene. A second click exits it.
        assert(right.observe_deuteros_atari_mouse_buttons(false, true));
        assert(tick()->sequence == 86);
        assert(right.observe_deuteros_atari_mouse_buttons(false, false));
        unsigned attempts = 0;
        while (right.deuteros_atari_native_snapshot()->stop_before_address != 0xb000 && attempts++ < 769)
            assert(tick());
        if (right.deuteros_atari_native_snapshot()->stop_before_address != 0xb000)
            std::fprintf(stderr, "right exit stopped at %x sequence %llu attempts %u\n",
                right.deuteros_atari_native_snapshot()->stop_before_address,
                static_cast<unsigned long long>(right.deuteros_atari_native_snapshot()->sequence), attempts);
        assert(right.deuteros_atari_native_snapshot()->stop_before_address == 0xb000);
        const auto menu = tick();
        assert(menu && menu->menu_phase == DeuterosAtariMenuPhase::language
            && menu->menu_labels.size() == 3 && menu->stop_before_address == 0x27b28);
        assert(!right.select_deuteros_atari_disk2());
        assert(right.observe_deuteros_atari_key(language + 1));
        const auto prompt = tick();
        assert(prompt && prompt->menu_phase == DeuterosAtariMenuPhase::disk_prompt
            && prompt->menu_text.size() == 3 && prompt->stop_before_address == 0x279aa);
        assert(right.observe_deuteros_atari_key(0x1c)); // No disk inserted.
        assert(tick()->menu_phase == DeuterosAtariMenuPhase::disk_prompt);
        assert(right.select_deuteros_atari_disk2());
        assert(right.observe_deuteros_atari_key(0x1c)); // Still held at insertion.
        assert(tick()->menu_phase == DeuterosAtariMenuPhase::disk_prompt);
        right.set_input_suppressed(true);
        assert(!right.select_deuteros_atari_disk2() && !right.observe_deuteros_atari_key(0x1c));
        right.set_input_suppressed(false);
        assert(right.observe_deuteros_atari_key(0));
        assert(right.observe_deuteros_atari_key(0x1c));
        const auto loaded = tick();
        assert(loaded && loaded->menu_phase == DeuterosAtariMenuPhase::source_boundary
            && loaded->stop_before_address == 0x171a2 && !loaded->vbl_projection);
        assert(!right.select_deuteros_atari_disk2());
        assert(!right.observe_deuteros_atari_key(0x1c));
        assert(!right.observe_deuteros_atari_mouse_buttons(true, false));
        const auto foreground = tick();
        assert(foreground && foreground->stop_before_address == 0x18fc6
            && !foreground->vbl_projection
            && foreground->presentation_revision == loaded->presentation_revision);
        const auto interrupted = tick();
        assert(interrupted && interrupted->stop_before_address == 0x18952
            && interrupted->vbl_projection
            && interrupted->vbl_projection->stop_before_address == 0x18952
            && interrupted->vbl_projection->foreground_resume_address == 0x18fc6
            && interrupted->vbl_projection->d1_low == 0x0504
            && interrupted->vbl_projection->game_clock_200hz == 4
            && !interrupted->vbl_projection->palette
            && interrupted->presentation_revision == loaded->presentation_revision);
        const auto pending = tick();
        assert(pending && pending->stop_before_address == 0x18a26
            && pending->vbl_projection
            && pending->vbl_projection->stop_before_address == 0x18a26
            && pending->vbl_projection->game_clock_200hz == 4
            && pending->presentation_revision == loaded->presentation_revision);
        const auto sound_boundary = tick();
        assert(sound_boundary && sound_boundary->stop_before_address == 0x18a2c
            && sound_boundary->vbl_projection
            && sound_boundary->vbl_projection->stop_before_address == 0x18a2c);
        const auto input_boundary = tick();
        assert(input_boundary && input_boundary->stop_before_address == 0x18fc6);
        const auto compressed = tick();
        assert(compressed && compressed->stop_before_address == 0x18fd6);
        const auto score = tick();
        assert(score && score->stop_before_address == 0x29fe2);
        const auto palette = tick();
        assert(palette && palette->stop_before_address == 0x29fe2
            && palette->startup_palette_delivered);
        for (const auto address : {0x18eaaU, 0x18f58U, 0x171e4U, 0x26466U}) {
            const auto next = tick();
            if (!next || next->stop_before_address != address)
                std::fprintf(stderr, "Atari startup expected %x, got %x\n", address,
                    next ? next->stop_before_address : 0U);
            assert(next && next->stop_before_address == address);
        }
        const auto map = tick();
        assert(map && map->stop_before_address == 0x17224);
        const auto map_text = tick();
        assert(map_text && map_text->stop_before_address == 0x1722a
            && map_text->menu_labels.size() == 2 && map_text->menu_text.size() == 2);
        for (std::size_t i=0;i<map_text->menu_labels.size();++i) {
            const auto& cell=map_text->menu_labels[i];
            const auto& token=map_text->menu_text[i];
            assert(cell.id==token.id && cell.y==4 && cell.height==8
                && cell.width==token.source_size*8);
            const auto localized=localize_admitted_game_text(Game::deuteros,Platform::atari_st,
                token,"sv",Translator::from_language("sv"));
            assert(localized.id==token.id && localized.original_bytes_preserved);
        }
        const auto map_services = tick();
        assert(map_services && map_services->stop_before_address == 0x17236);
        assert(tick()->stop_before_address == 0x1722a);
        assert(!right.observe_deuteros_atari_mouse_position(0, 0));
        assert(right.observe_deuteros_atari_mouse_position(340, 100));
        const auto moved = tick();
        assert(moved->stop_before_address == 0x17236
            && moved->presentation_revision > map_services->presentation_revision
            && moved->frame.rgba != map_services->frame.rgba);
        assert(tick()->stop_before_address == 0x1722a);
        // The next stationary pass must also accept the new X coordinate.
        assert(tick()->stop_before_address == 0x17236);
        const auto initial_foreground=tick();
        assert(initial_foreground && initial_foreground->stop_before_address == 0x1722a);
        assert(right.observe_deuteros_atari_mouse_position(0,16));
        const auto active_sidebar=tick();
        assert(active_sidebar && active_sidebar->stop_before_address==0x17236
            && active_sidebar->sidebar_text
            && active_sidebar->sidebar_text->id.starts_with("deuteros.atari.sidebar.advance-time-"));
        const auto sidebar_localized=localize_admitted_game_text(Game::deuteros,Platform::atari_st,
            *active_sidebar->sidebar_text,"sv",Translator::from_language("sv"));
        assert(sidebar_localized.original_bytes_preserved && !sidebar_localized.displayed_text.empty());
        assert(tick()->stop_before_address==0x1722a);
        assert(right.observe_deuteros_atari_mouse_position(320,96));
        const auto sidebar_return=tick();
        assert(sidebar_return && sidebar_return->stop_before_address==0x17236
            && !sidebar_return->sidebar_text);
        assert(tick()->stop_before_address==0x1722a);
        assert(right.observe_deuteros_atari_mouse_position(34,32));
        assert(right.observe_deuteros_atari_mouse_buttons(true,false));
        assert(!right.observe_deuteros_atari_mouse_buttons(false,true));
        const auto sidebar=tick();
        assert(sidebar && sidebar->stop_before_address==0x17236
            && sidebar->presentation_revision>initial_foreground->presentation_revision
            && sidebar->frame.rgba!=initial_foreground->frame.rgba);
        assert(tick()->stop_before_address==0x1722a);
        assert(right.observe_deuteros_atari_mouse_buttons(false,false));
        assert(right.observe_deuteros_atari_mouse_position(320,96));
        assert(tick()->stop_before_address==0x17236);
        assert(tick()->stop_before_address==0x1722a);
        assert(!right.observe_deuteros_atari_mouse_position(1,16));
        assert(!right.observe_deuteros_atari_mouse_position(226,186));
        assert(right.observe_deuteros_atari_console_key('x'));
        assert(right.observe_deuteros_atari_console_key('C'));
        assert(tick()->stop_before_address == 0x17236);
        assert(tick()->stop_before_address == 0x1722a);
        assert(tick()->stop_before_address == 0x17236);
        assert(tick()->stop_before_address == 0x172ee);
        assert(right.observe_deuteros_atari_console_key('c'));
        assert(right.observe_deuteros_atari_console_key('C'));
        assert(tick()->stop_before_address == 0x172ee);
        assert(tick()->stop_before_address == 0x1722a);
        // The resumed source has an active animation flag. Its next
        // foreground pass remains an explicit boundary.
        assert(tick()->stop_before_address == 0x1722a);
        for (unsigned i = 0; i < 32; ++i) assert(right.observe_deuteros_atari_console_key('x'));
        assert(!right.observe_deuteros_atari_console_key('x'));
        right.begin_source_revocation();
        assert(!right.observe_deuteros_atari_key(0) && !right.select_deuteros_atari_disk2()
            && !right.observe_deuteros_atari_console_key('C'));
        right.finish_source_revocation();
    }
    // The first active sidebar action enters a modal selection loop.
    // Exercise its source waits and cursor restoration with actual media.
    for (unsigned language=1;language<=3;++language) {
        RuntimeHost modal;
        assert(modal.launch_direct(request,scanner.releases()).accepted());
        assert(modal.drive_active_native_session().error.empty());
        assert(modal.begin_deuteros_atari_native());
        const auto tick=[&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            assert(modal.drive_active_native_session().error.empty());
            return modal.deuteros_atari_native_snapshot();
        };
        for(unsigned n=0;n<100 && modal.deuteros_atari_native_snapshot()->sequence<83;++n)
            assert(tick());
        assert(modal.observe_deuteros_atari_mouse_buttons(false,true));
        assert(tick()->sequence==84);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
        assert(tick()->sequence==85);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,true));
        assert(tick()->sequence==86);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
        unsigned attempts=0;
        while(modal.deuteros_atari_native_snapshot()->stop_before_address!=0xb000 && attempts++<769)
            assert(tick());
        assert(modal.deuteros_atari_native_snapshot()->stop_before_address==0xb000);
        assert(tick()->menu_phase==DeuterosAtariMenuPhase::language);
        assert(modal.observe_deuteros_atari_key(language+1));
        assert(tick()->menu_phase==DeuterosAtariMenuPhase::disk_prompt);
        assert(modal.select_deuteros_atari_disk2());
        assert(modal.observe_deuteros_atari_key(0));
        assert(modal.observe_deuteros_atari_key(0x1c));
        attempts=0;
        while(modal.deuteros_atari_native_snapshot()->stop_before_address!=0x1722a && attempts++<50)
            assert(tick());
        assert(modal.deuteros_atari_native_snapshot()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_position(0,16));
        const auto hovered=tick();
        assert(hovered && hovered->stop_before_address==0x17236 && hovered->sidebar_text);
        assert(tick()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
        const auto pressed=tick();
        assert(pressed && pressed->stop_before_address==0x1c10c
            && pressed->presentation_revision>hovered->presentation_revision);
        const auto advanced=tick();
        assert(advanced && advanced->stop_before_address==0x1c10c
            && advanced->presentation_revision>pressed->presentation_revision
            && advanced->frame.rgba!=pressed->frame.rgba);
        for (unsigned i=0;i<14;++i) {
            const auto waiting=tick();
            assert(waiting && waiting->stop_before_address==0x1c10c
                && waiting->presentation_revision==advanced->presentation_revision);
        }
        const auto produced=tick();
        assert(produced && produced->stop_before_address==0x1c10c
            && produced->presentation_revision>advanced->presentation_revision
            && produced->frame.rgba!=advanced->frame.rgba);
        for (unsigned i=0;i<14;++i) {
            const auto waiting=tick();
            assert(waiting && waiting->stop_before_address==0x1c10c
                && waiting->presentation_revision==produced->presentation_revision);
        }
        const auto third=tick();
        assert(third && third->stop_before_address==0x1c10c
            && third->presentation_revision>produced->presentation_revision
            && third->frame.rgba!=produced->frame.rgba);
        for (unsigned i=0;i<14;++i) {
            const auto waiting=tick();
            assert(waiting && waiting->stop_before_address==0x1c10c
                && waiting->presentation_revision==third->presentation_revision);
        }
        const auto fourth=tick();
        assert(fourth && fourth->stop_before_address==0x1c10c
            && fourth->presentation_revision>third->presentation_revision
            && fourth->frame.rgba!=third->frame.rgba);
        auto previous=fourth;
        for (unsigned step=0;step<6;++step) {
            for (unsigned i=0;i<14;++i) {
                const auto waiting=tick();
                assert(waiting && waiting->stop_before_address==0x1c10c
                    && waiting->presentation_revision==previous->presentation_revision);
            }
            const auto update=tick();
            assert(update && update->stop_before_address==0x1c10c
                && update->presentation_revision>previous->presentation_revision
                && update->frame.rgba!=previous->frame.rgba);
            previous=update;
        }
        assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
        assert(tick()->stop_before_address==0x1c110);
        assert(modal.observe_deuteros_atari_mouse_position(400,96));
        assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
        assert(tick()->stop_before_address==0x1c12a);
        const auto confirmed=tick();
        assert(confirmed && confirmed->stop_before_address==0x18342
            && confirmed->presentation_revision>pressed->presentation_revision);
        assert(tick()->stop_before_address==0x1a4f8);
        const auto status=tick();
        assert(status && status->stop_before_address==0x16e78
            && status->menu_labels.size()==2 && status->menu_text.size()==2);
        assert(status->menu_text[0].id.starts_with("deuteros.atari.status.earth-")
            && status->menu_text[1].id.starts_with("deuteros.atari.status.city-"));
        for (const auto& token:status->menu_text) {
            const auto localized=localize_admitted_game_text(Game::deuteros,Platform::atari_st,
                token,"sv",Translator::from_language("sv"));
            assert(localized.original_bytes_preserved && !localized.displayed_text.empty());
        }
        assert(tick()->stop_before_address==0x16e78);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,true));
        assert(tick()->stop_before_address==0x16e78);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
        assert(tick()->stop_before_address==0x17236);
        assert(tick()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_position(320,96));
        assert(tick()->stop_before_address==0x17236);
        assert(tick()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_position(20,144));
        const auto training_hover=tick();
        assert(training_hover && training_hover->sidebar_text
            && training_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.training-"));
        assert(tick()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
        const auto training_frame=tick();
        assert(training_frame && training_frame->stop_before_address==0x1722a
            && training_frame->frame.rgba!=training_hover->frame.rgba);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
        assert(tick()->stop_before_address==0x17236);
        assert(tick()->stop_before_address==0x1722a);
        if (language==1) {
            for (const auto [x,key] : {
                    std::pair{550U,"deuteros.atari.training.recruit-"},
                    std::pair{520U,"deuteros.atari.training.return-to-pool-"}}) {
                assert(modal.observe_deuteros_atari_mouse_position(x,128));
                auto hover=tick();
                for (unsigned n=0;n<8 && !(hover && hover->sidebar_text
                        && hover->sidebar_text->id.starts_with(key));++n) hover=tick();
                assert(hover && hover->sidebar_text && hover->sidebar_text->id.starts_with(key));
                assert(tick()->stop_before_address==0x1722a);
                assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
                const auto clicked=tick();
                assert(clicked && clicked->stop_before_address==0x1722a
                    && clicked->frame.rgba!=hover->frame.rgba);
                assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
                assert(tick()->stop_before_address==0x17236);
                assert(tick()->stop_before_address==0x1722a);
            }
        }
        assert(modal.observe_deuteros_atari_mouse_position(420,128));
        const auto recruit_hover=tick();
        assert(recruit_hover && recruit_hover->sidebar_text
            && recruit_hover->sidebar_text->id.starts_with("deuteros.atari.training.recruit-"));
        assert(tick()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
        const auto recruited=tick();
        assert(recruited && recruited->stop_before_address==0x1722a
            && recruited->presentation_revision>recruit_hover->presentation_revision
            && recruited->frame.rgba!=recruit_hover->frame.rgba);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
        assert(tick()->stop_before_address==0x17236);
        assert(tick()->stop_before_address==0x1722a);
        // $1c4aa queues one person per press before the training timer runs.
        // Twenty queued people produce a team with nineteen members.
        if (language==1) {
            assert(modal.observe_deuteros_atari_mouse_position(390,128));
            const auto pool_hover=tick();
            assert(pool_hover && pool_hover->sidebar_text
                && pool_hover->sidebar_text->id.starts_with("deuteros.atari.training.return-to-pool-"));
            const auto localized_pool=localize_admitted_game_text(Game::deuteros,Platform::atari_st,
                *pool_hover->sidebar_text,"sv",Translator::from_language("sv"));
            assert(localized_pool.original_bytes_preserved && !localized_pool.displayed_text.empty());
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            const auto returned=tick();
            assert(returned && returned->stop_before_address==0x1722a
                && returned->frame.rgba!=pool_hover->frame.rgba);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17236);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(420,128));
            const auto recruit_again=tick();
            assert(recruit_again->sidebar_text
                && recruit_again->sidebar_text->id.starts_with("deuteros.atari.training.recruit-"));
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17236);
            assert(tick()->stop_before_address==0x1722a);
        }
        if (language==1) for (unsigned i=1;i<20;++i) {
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            const auto added=tick();
            assert(added && added->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17236);
            assert(tick()->stop_before_address==0x1722a);
        }
        // Reopening Advance Time retains the world and resumes production.
        assert(modal.observe_deuteros_atari_mouse_position(0,16));
        const auto second_hover=tick();
        assert(second_hover && second_hover->sidebar_text
            && second_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.advance-time-"));
        assert(tick()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
        const auto reopened=tick();
        assert(reopened && reopened->stop_before_address==0x1c10c);
        bool resumed_production=false;
        for (unsigned i=0;i<32 && !resumed_production;++i) {
            const auto second_step=tick();
            assert(second_step && second_step->stop_before_address==0x1c10c);
            resumed_production=second_step->presentation_revision>reopened->presentation_revision
                && second_step->frame.rgba!=reopened->frame.rgba;
        }
        assert(resumed_production);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
        assert(tick()->stop_before_address==0x1c110);
        assert(modal.observe_deuteros_atari_mouse_position(400,96));
        assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
        assert(tick()->stop_before_address==0x1c12a);
        assert(tick()->stop_before_address==0x18342);
        assert(tick()->stop_before_address==0x1a4f8);
        assert(tick()->stop_before_address==0x16e78);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
        assert(tick()->stop_before_address==0x17236);
        assert(tick()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_position(20,96));
        const auto production_hover=tick();
        assert(production_hover && production_hover->sidebar_text
            && production_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.production-"));
        const auto production_label=localize_admitted_game_text(Game::deuteros,Platform::atari_st,
            *production_hover->sidebar_text,"sv",Translator::from_language("sv"));
        assert(production_label.original_bytes_preserved && !production_label.displayed_text.empty());
        assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
        assert(tick()->stop_before_address==0x1722a);
        const auto production_dispatch=tick();
        assert(production_dispatch && production_dispatch->stop_before_address==0x1cdb4);
        const auto production_prefix=tick();
        assert(production_prefix && production_prefix->stop_before_address==0x1cdd2
            && production_prefix->presentation_revision==production_hover->presentation_revision);
        const auto production_resources=tick();
        assert(production_resources && production_resources->stop_before_address==0x1cdf6
            && production_resources->presentation_revision==production_hover->presentation_revision);
        const auto production_marker=tick();
        assert(production_marker && production_marker->stop_before_address==0x1ce2e
            && production_marker->presentation_revision==production_hover->presentation_revision);
        const auto production_panel=tick();
        assert(production_panel && production_panel->stop_before_address==0x1ce5c
            && production_panel->presentation_revision==production_hover->presentation_revision);
        const auto production_default=tick();
        assert(production_default && production_default->stop_before_address==0x1cef0
            && production_default->presentation_revision==production_hover->presentation_revision);
        const auto production_label_step=tick();
        assert(production_label_step && production_label_step->stop_before_address==0x1d268
            && production_label_step->presentation_revision==production_hover->presentation_revision);
        const auto production_return=tick();
        assert(production_return && production_return->stop_before_address==0x1d29a
            && production_return->presentation_revision==production_hover->presentation_revision);
        const auto production_resume=tick();
        assert(production_resume && production_resume->stop_before_address==0x1a552
            && production_resume->presentation_revision==production_hover->presentation_revision);
        const auto production_frame=tick();
        assert(production_frame && production_frame->stop_before_address==0x16e78
            && production_frame->presentation_revision>production_hover->presentation_revision
            && production_frame->menu_text.back().id.starts_with("deuteros.atari.production.none-"));
        const auto none=localize_admitted_game_text(Game::deuteros,Platform::atari_st,
            production_frame->menu_text.back(),"sv",Translator::from_language("sv"));
        assert(none.original_bytes_preserved && !none.displayed_text.empty());
        assert(tick()->stop_before_address==0x16e78);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,true));
        assert(tick()->stop_before_address==0x16e78);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
        const auto released=tick();
        assert(released && released->stop_before_address==0x17230
            && released->presentation_revision>production_frame->presentation_revision);
        assert(tick()->stop_before_address==0x1722a);
        assert(tick()->stop_before_address==0x17236);
        assert(tick()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_position(330,168));
        const auto send_team_hover=tick();
        assert(send_team_hover && send_team_hover->stop_before_address==0x17236
            && send_team_hover->sidebar_text
            && send_team_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.send-team-to-bay-"));
        assert(tick()->stop_before_address==0x1722a);
        const auto send_team_idle=tick();
        assert(send_team_idle && send_team_idle->stop_before_address==0x17236
            && send_team_idle->sidebar_text
            && send_team_idle->sidebar_text->id==send_team_hover->sidebar_text->id);
        assert(tick()->stop_before_address==0x1722a);
        // Production can be reopened after the cursor and world have advanced.
        assert(modal.observe_deuteros_atari_mouse_position(20,96));
        const auto reopen_hover=tick();
        assert(reopen_hover && reopen_hover->stop_before_address==0x17236);
        assert(tick()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
        for (const auto pc:{0x1cdb4U,0x1cdd2U,0x1cdf6U,0x1ce2eU,
                0x1ce5cU,0x1cef0U,0x1d268U,0x1d29aU,0x1a552U}) {
            const auto stage=tick();
            assert(stage && stage->stop_before_address==pc);
        }
        const auto reopened_production=tick();
        assert(reopened_production && reopened_production->stop_before_address==0x16e78
            && reopened_production->frame.rgba!=reopen_hover->frame.rgba
            && reopened_production->menu_text.back().id==production_frame->menu_text.back().id);
        assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
        assert(tick()->stop_before_address==0x17230);
        assert(tick()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_position(16,24));
        const auto advance_hover=tick();
        assert(advance_hover && advance_hover->stop_before_address==0x17236
            && advance_hover->sidebar_text
            && advance_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.advance-time-"));
        assert(tick()->stop_before_address==0x1722a);
        assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
        assert(tick()->stop_before_address==0x1c10c);
        if (language==1) {
            for(unsigned i=0;i<400;++i) assert(tick()->stop_before_address==0x1c10c);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x1c110);
            assert(modal.observe_deuteros_atari_mouse_position(400,96));
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            for(const auto pc:{0x1c12aU,0x18342U,0x1a4f8U,0x16e78U})
                assert(tick()->stop_before_address==pc);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17236);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(20,96));
            assert(tick()->stop_before_address==0x17236);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto dispatched=tick();
            if(dispatched->stop_before_address==0x1722a) dispatched=tick();
            if(dispatched->stop_before_address!=0x1cdb4)
                std::fprintf(stderr,"Occupied production dispatch: %x\n",dispatched->stop_before_address);
            assert(dispatched->stop_before_address==0x1cdb4);
            for(const auto pc:{0x1cdd2U,0x1cdf6U,0x1ce2eU,0x1ce5cU,0x1cef0U,
                    0x1d268U,0x1d29aU,0x1a552U}) assert(tick()->stop_before_address==pc);
            const auto occupied=tick();
            assert(occupied->stop_before_address==0x16e78
                && occupied->menu_text.back().id.starts_with("deuteros.atari.production.apprentice-"));
            const auto localized=localize_admitted_game_text(Game::deuteros,Platform::atari_st,
                occupied->menu_text.back(),"sv",Translator::from_language("sv"));
            assert(localized.original_bytes_preserved && !localized.displayed_text.empty());
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17230);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(20,144));
            auto training_again=tick();
            for(unsigned n=0;n<8 && !(training_again->sidebar_text
                && training_again->sidebar_text->id.starts_with("deuteros.atari.sidebar.training-"));++n) training_again=tick();
            assert(training_again->sidebar_text && training_again->sidebar_text->id.starts_with("deuteros.atari.sidebar.training-"));
            if(training_again->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17236);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(420,128));
            auto recruit_again=tick();
            for(unsigned n=0;n<8 && !(recruit_again->sidebar_text
                && recruit_again->sidebar_text->id.starts_with("deuteros.atari.training.recruit-"));++n) recruit_again=tick();
            assert(recruit_again->sidebar_text && recruit_again->sidebar_text->id.starts_with("deuteros.atari.training.recruit-"));
            if(recruit_again->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17236);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(0,16));
            auto time_again=tick();
            for(unsigned n=0;n<8 && !(time_again->sidebar_text
                && time_again->sidebar_text->id.starts_with("deuteros.atari.sidebar.advance-time-"));++n) time_again=tick();
            assert(time_again->sidebar_text && time_again->sidebar_text->id.starts_with("deuteros.atari.sidebar.advance-time-"));
            if(time_again->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto advance_again=tick();
            for(unsigned n=0;n<6 && advance_again->stop_before_address!=0x1c10c;++n) advance_again=tick();
            assert(advance_again->stop_before_address==0x1c10c);
            for(unsigned n=0;n<1600;++n) assert(tick()->stop_before_address==0x1c10c);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x1c110);
            assert(modal.observe_deuteros_atari_mouse_position(400,96));
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            for(const auto pc:{0x1c12aU,0x18342U,0x1a4f8U,0x16e78U}) assert(tick()->stop_before_address==pc);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17236);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(20,96));
            auto reopened_production=tick();
            for(unsigned n=0;n<8 && !(reopened_production->sidebar_text
                && reopened_production->sidebar_text->id.starts_with("deuteros.atari.sidebar.production-"));++n)
                reopened_production=tick();
            assert(reopened_production->sidebar_text
                && reopened_production->sidebar_text->id.starts_with("deuteros.atari.sidebar.production-"));
            if(reopened_production->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto opened=tick();
            for(unsigned n=0;n<8 && opened->stop_before_address!=0x1cdb4;++n) opened=tick();
            assert(opened->stop_before_address==0x1cdb4);
            for(const auto pc:{0x1cdd2U,0x1cdf6U,0x1ce2eU,0x1ce5cU,0x1cef0U,
                    0x1d268U,0x1d29aU,0x1a552U}) assert(tick()->stop_before_address==pc);
            assert(tick()->stop_before_address==0x16e78);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17230);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(540,24));
            auto mining_hover=tick();
            for(unsigned n=0;n<8 && !(mining_hover->sidebar_text
                && mining_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.resource-mining-rig-"));++n)
                mining_hover=tick();
            assert(mining_hover->sidebar_text
                && mining_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.resource-mining-rig-"));
            if(mining_hover->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto ordered_dispatch=tick();
            for(unsigned n=0;n<6 && ordered_dispatch->stop_before_address!=0x1cdb4;++n)
                ordered_dispatch=tick();
            assert(ordered_dispatch->stop_before_address==0x1cdb4);
            for(const auto pc:{0x1cdd2U,0x1cdf6U,0x1ce2eU,0x1ce5cU,0x1cef0U,
                    0x1d268U,0x1d29aU,0x1a552U}) assert(tick()->stop_before_address==pc);
            const auto ordered=tick();
            assert(ordered->stop_before_address==0x16e78
                && ordered->menu_text.back().id.starts_with("deuteros.atari.production.apprentice-"));
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17230);
            assert(tick()->stop_before_address==0x1722a);
            // Advance the staffed order before sending it to the bay.
            {
            assert(modal.observe_deuteros_atari_mouse_position(0,16));
            auto time_hover=tick();
            for(unsigned n=0;n<8 && !(time_hover->sidebar_text
                && time_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.advance-time-"));++n)
                time_hover=tick();
            assert(time_hover->sidebar_text
                && time_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.advance-time-"));
            if(time_hover->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto time_entry=tick();
            for(unsigned n=0;n<6 && time_entry->stop_before_address!=0x1c10c;++n)
                time_entry=tick();
            assert(time_entry->stop_before_address==0x1c10c);
            // Advance long enough for the first order to complete. The
            // first team becomes available again on the completion branch.
            for(unsigned i=0;i<4400;++i) assert(tick()->stop_before_address==0x1c10c);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x1c110);
            assert(modal.observe_deuteros_atari_mouse_position(400,96));
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            for(const auto pc:{0x1c12aU,0x18342U,0x1a4f8U,0x16e78U})
                assert(tick()->stop_before_address==pc);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17236);
            assert(tick()->stop_before_address==0x1722a);
            }
            assert(modal.observe_deuteros_atari_mouse_position(330,168));
            auto send_hover=tick();
            for(unsigned n=0;n<8 && !(send_hover->sidebar_text
                && send_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.send-team-to-bay-"));++n)
                send_hover=tick();
            assert(send_hover->sidebar_text
                && send_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.send-team-to-bay-"));
            if(send_hover->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto sent_dispatch=tick();
            for(unsigned n=0;n<6 && sent_dispatch->stop_before_address!=0x1cdb4;++n)
                sent_dispatch=tick();
            assert(sent_dispatch->stop_before_address==0x1cdb4);
            for(const auto pc:{0x1cdd2U,0x1cdf6U,0x1ce2eU,0x1ce5cU,0x1cef0U,
                    0x1d268U,0x1d29aU,0x1a552U}) assert(tick()->stop_before_address==pc);
            const auto sent=tick();
            assert(sent->stop_before_address==0x16e78
                && sent->menu_text.back().id.starts_with("deuteros.atari.production.none-"));
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17230);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(16,24));
            auto time_hover=tick();
            for(unsigned n=0;n<8 && !(time_hover->sidebar_text
                && time_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.advance-time-"));++n)
                time_hover=tick();
            assert(time_hover->sidebar_text
                && time_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.advance-time-"));
            if(time_hover->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            assert(tick()->stop_before_address==0x1c10c);
            for(unsigned i=0;i<160;++i) assert(tick()->stop_before_address==0x1c10c);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x1c110);
            assert(modal.observe_deuteros_atari_mouse_position(400,96));
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            for(const auto pc:{0x1c12aU,0x18342U,0x1a4f8U,0x16e78U})
                assert(tick()->stop_before_address==pc);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17236);
            assert(tick()->stop_before_address==0x1722a);
            // The bay transfer remains effective after another world step.
            assert(modal.observe_deuteros_atari_mouse_position(20,96));
            auto bay_production_hover=tick();
            for(unsigned n=0;n<8 && !(bay_production_hover->sidebar_text
                && bay_production_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.production-"));++n)
                bay_production_hover=tick();
            assert(bay_production_hover->sidebar_text
                && bay_production_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.production-"));
            if(bay_production_hover->stop_before_address==0x17236)
                assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto bay_dispatch=tick();
            for(unsigned n=0;n<6 && bay_dispatch->stop_before_address!=0x1cdb4;++n)
                bay_dispatch=tick();
            assert(bay_dispatch->stop_before_address==0x1cdb4);
            for(const auto pc:{0x1cdd2U,0x1cdf6U,0x1ce2eU,0x1ce5cU,0x1cef0U,
                    0x1d268U,0x1d29aU,0x1a552U}) assert(tick()->stop_before_address==pc);
            const auto vacant=tick();
            assert(vacant->stop_before_address==0x16e78
                && vacant->menu_text.back().id.starts_with("deuteros.atari.production.none-"));
            // Return the transferred team through the source Teams panel.
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17230);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(20,152));
            auto teams_hover=tick();
            for(unsigned n=0;n<8 && !(teams_hover->sidebar_text
                && teams_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.bay-"));++n)
                teams_hover=tick();
            assert(teams_hover->sidebar_text && teams_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.bay-"));
            if(teams_hover->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            const auto teams=tick();
            assert(teams->stop_before_address==0x1722a);
            assert(std::any_of(teams->menu_text.begin(),teams->menu_text.end(),
                [](const auto& t){return t.id=="deuteros.atari.teams.artisan-en";}));
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(146,60));
            const auto bay_hover=tick();
            assert(bay_hover->sidebar_text && bay_hover->sidebar_text->id=="deuteros.atari.teams.assign-en");
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            const auto returned=tick();
            assert(returned->stop_before_address==0x1722a);
            assert(std::none_of(returned->menu_text.begin(),returned->menu_text.end(),
                [](const auto& t){return t.id=="deuteros.atari.teams.artisan-en";}));
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(20,96));
            auto production_hover=tick();
            for(unsigned n=0;n<8 && !(production_hover->sidebar_text
                && production_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.production-"));++n)
                production_hover=tick();
            assert(production_hover->sidebar_text
                && production_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.production-"));
            if(production_hover->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto production=tick();
            for(unsigned n=0;n<8 && production->stop_before_address!=0x1cdb4;++n) production=tick();
            assert(production->stop_before_address==0x1cdb4);
            for(const auto pc:{0x1cdd2U,0x1cdf6U,0x1ce2eU,0x1ce5cU,0x1cef0U,
                    0x1d268U,0x1d29aU,0x1a552U}) assert(tick()->stop_before_address==pc);
            const auto occupied_again=tick();
            assert(occupied_again->stop_before_address==0x16e78
                && occupied_again->menu_text.back().id=="deuteros.atari.production.apprentice-en");
            // The returned team can place another order and complete it.
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17230);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(540,24));
            auto second_hover=tick();
            for(unsigned n=0;n<8 && !(second_hover->sidebar_text
                && second_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.resource-mining-rig-"));++n)
                second_hover=tick();
            assert(second_hover->sidebar_text
                && second_hover->sidebar_text->id.starts_with("deuteros.atari.sidebar.resource-mining-rig-"));
            if(second_hover->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto second_order=tick();
            for(unsigned n=0;n<6 && second_order->stop_before_address!=0x1cdb4;++n) second_order=tick();
            assert(second_order->stop_before_address==0x1cdb4);
            for(const auto pc:{0x1cdd2U,0x1cdf6U,0x1ce2eU,0x1ce5cU,0x1cef0U,
                    0x1d268U,0x1d29aU,0x1a552U}) assert(tick()->stop_before_address==pc);
            assert(tick()->stop_before_address==0x16e78);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17230);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(0,16));
            auto second_time=tick();
            for(unsigned n=0;n<8 && !(second_time->sidebar_text
                && second_time->sidebar_text->id.starts_with("deuteros.atari.sidebar.advance-time-"));++n)
                second_time=tick();
            assert(second_time->sidebar_text
                && second_time->sidebar_text->id.starts_with("deuteros.atari.sidebar.advance-time-"));
            if(second_time->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto second_entry=tick();
            for(unsigned n=0;n<6 && second_entry->stop_before_address!=0x1c10c;++n) second_entry=tick();
            assert(second_entry->stop_before_address==0x1c10c);
            for(unsigned i=0;i<4400;++i) assert(tick()->stop_before_address==0x1c10c);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x1c110);
            assert(modal.observe_deuteros_atari_mouse_position(400,96));
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            for(const auto pc:{0x1c12aU,0x18342U,0x1a4f8U,0x16e78U})
                assert(tick()->stop_before_address==pc);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17236);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(330,168));
            auto second_send=tick();
            for(unsigned n=0;n<8 && !(second_send->sidebar_text
                && second_send->sidebar_text->id.starts_with("deuteros.atari.sidebar.send-team-to-bay-"));++n)
                second_send=tick();
            assert(second_send->sidebar_text
                && second_send->sidebar_text->id.starts_with("deuteros.atari.sidebar.send-team-to-bay-"));
            if(second_send->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto second_sent=tick();
            for(unsigned n=0;n<6 && second_sent->stop_before_address!=0x1cdb4;++n) second_sent=tick();
            assert(second_sent->stop_before_address==0x1cdb4);
            for(const auto pc:{0x1cdd2U,0x1cdf6U,0x1ce2eU,0x1ce5cU,0x1cef0U,
                    0x1d268U,0x1d29aU,0x1a552U}) assert(tick()->stop_before_address==pc);
            assert(tick()->stop_before_address==0x16e78);
            // Return the same team from the bay after its second order.
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x17230);
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(20,152));
            auto teams_again=tick();
            for(unsigned n=0;n<8 && !(teams_again->sidebar_text
                && teams_again->sidebar_text->id.starts_with("deuteros.atari.sidebar.bay-"));++n)
                teams_again=tick();
            assert(teams_again->sidebar_text
                && teams_again->sidebar_text->id.starts_with("deuteros.atari.sidebar.bay-"));
            if(teams_again->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(146,60));
            const auto second_bay=tick();
            assert(second_bay->sidebar_text && second_bay->sidebar_text->id=="deuteros.atari.teams.assign-en");
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            const auto second_return=tick();
            assert(second_return->stop_before_address==0x1722a);
            assert(std::none_of(second_return->menu_text.begin(),second_return->menu_text.end(),
                [](const auto& t){return t.id=="deuteros.atari.teams.artisan-en";}));
            assert(modal.observe_deuteros_atari_mouse_buttons(false,false));
            assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_position(20,96));
            auto third_production=tick();
            for(unsigned n=0;n<8 && !(third_production->sidebar_text
                && third_production->sidebar_text->id.starts_with("deuteros.atari.sidebar.production-"));++n)
                third_production=tick();
            assert(third_production->sidebar_text
                && third_production->sidebar_text->id.starts_with("deuteros.atari.sidebar.production-"));
            if(third_production->stop_before_address==0x17236) assert(tick()->stop_before_address==0x1722a);
            assert(modal.observe_deuteros_atari_mouse_buttons(true,false));
            auto third_dispatch=tick();
            for(unsigned n=0;n<8 && third_dispatch->stop_before_address!=0x1cdb4;++n) third_dispatch=tick();
            assert(third_dispatch->stop_before_address==0x1cdb4);
            for(const auto pc:{0x1cdd2U,0x1cdf6U,0x1ce2eU,0x1ce5cU,0x1cef0U,
                    0x1d268U,0x1d29aU,0x1a552U}) assert(tick()->stop_before_address==pc);
            assert(tick()->stop_before_address==0x16e78);
        }
        modal.begin_source_revocation();
        modal.finish_source_revocation();
    }
    return 0;
}
