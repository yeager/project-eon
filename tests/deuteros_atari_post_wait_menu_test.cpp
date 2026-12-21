#include "engine/deuteros_atari_post_wait_menu.hpp"
#include "platform/deuteros_atari_start_menu_sdl.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 3 || !std::filesystem::exists(argv[1]) || !std::filesystem::exists(argv[2])) return 77;
    const auto d1 = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    const auto d2 = eon::extract_verified_asset_by_sha256(argv[2],
        "7842adb599dbc4cf79827e31e912740f259af45718c124d5806e1c8860f2253d",
        "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193");
    assert(d1 && d2);
    const eon::AtariPostWaitExit exit{9, 4, 0x1000, 1, 0x1e00, 0, 0x80, 0, {}};
    const auto wait = eon::reload_atari_post_wait_intro(*d1, exit, 0xb000, 0x71100);
    assert(wait);
    using Continuation = eon::AtariReloadMenuContinuation;
    using Ram = eon::AtariRamConfiguration;
    constexpr std::size_t bank_sizes[] = {0x20000, 0x80000, 0x200000};
    for (unsigned a = 0; a < 4; ++a) {
        for (unsigned b = 0; b < 4; ++b) {
            const auto code = static_cast<std::uint8_t>(a * 4 + b);
            const auto ram = Ram::from_register(code);
            if (a == 3 || b == 3) { assert(!ram); continue; }
            assert(ram && ram->read_byte(0xff8001) == code);
            assert(!ram->read_byte(0xff8000));
            const auto size = bank_sizes[a] + bank_sizes[b];
            assert(ram->capacity() == size && ram->contains(0, size));
            assert(ram->contains(static_cast<std::uint32_t>(size), 0));
            assert(!ram->contains(static_cast<std::uint32_t>(size), 1));
            assert(!ram->contains(UINT32_MAX, SIZE_MAX));
        }
    }
    assert(Ram::from_register(0xf5)->read_byte(0xff8001) == 5);
    const auto one_mib = Ram::one_mebibyte();
    assert(one_mib.capacity() == 0x100000 && one_mib.read_byte(0xff8001) == 5);
    const auto initial = eon::AtariReloadMenuMachine::from_initial_loader(
        *d1, 0xb000, 0x71100, 0, one_mib);
    assert(initial && initial->selection_25d8 == 0 && initial->workspace_25dc == 0);
    assert(!eon::AtariReloadMenuMachine::from_initial_loader(*d2, 0xb000, 0x71100, 0, one_mib));
    const auto machine = *initial;
    auto invalid_machine = machine;
    invalid_machine.selection_25d8 = 2;
    assert(!Continuation::begin(*d1, *wait, invalid_machine));
    invalid_machine = machine;
    invalid_machine.ram = *Ram::from_register(4);
    assert(!Continuation::begin(*d1, *wait, invalid_machine));
    auto invalid_wait = *wait;
    invalid_wait.intro[0] ^= 1;
    assert(!Continuation::begin(*d1, invalid_wait, machine));
    const auto data = eon::read_deuteros_atari_physical_raw_range(*d2, 0x13200, 0x1200);
    assert(data);
    for (unsigned lang = 1; lang <= 3; ++lang) {
            auto c = Continuation::begin(*d1, *wait, machine);
            assert(c && c->guard_27240() == 0);
            assert(!c->begin_choice());
            c->menu().poll(); // Source release before a fresh number key.
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.scancode = lang == 1 ? SDL_SCANCODE_1 : lang == 2 ? SDL_SCANCODE_2 : SDL_SCANCODE_3;
            assert(eon::handle_atari_start_menu_sdl_event(c->menu(), event));
            assert(c->menu().selection() == lang && c->begin_choice());
            assert(c->prompt_call() == (lang != 1 ? 0x27bc0 : 0x27aec));
            assert(!c->poll_disk_key(true));
            assert(!c->poll_disk_key(false));
            assert(!c->poll_disk_key(true)); // Disk 1 is still inserted.
            assert(!c->select_disk2(*d1));
            assert(c->select_disk2(*d2));
            assert(!c->poll_disk_key(true)); // The previous press is held.
            assert(!c->poll_disk_key(false));
            const auto loaded = c->poll_disk_key(true);
            assert(loaded && loaded->selection == lang);
            assert(loaded->graphics_c8000.size() == 0x21c00 && loaded->graphics_e9c00.size() == 0xf400);
            assert(loaded->image_144cc.size() == (lang == 1 ? 0 : 0x2880));
            if (lang != 1) {
                assert(loaded->language_65cc8.size() == 0x700);
                assert(std::equal(loaded->language_65cc8.begin(), loaded->language_65cc8.end(),
                    data->begin() + (lang == 3 ? 0x700 : 0)));
            } else assert(loaded->language_65cc8.empty());
            assert(c->phase() == eon::AtariReloadMenuPhase::loaded && !c->select_disk2(*d2));
    }
}
