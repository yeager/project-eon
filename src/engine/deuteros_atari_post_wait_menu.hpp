#pragma once

#include "engine/deuteros_atari_start_menu_session.hpp"
#include "engine/deuteros_atari_post_wait_reload.hpp"
#include "engine/deuteros_atari_ram_configuration.hpp"

namespace eon {

// Bounded continuation of the owned post-wait intro reload. The caller must own
// the low-memory words and the hardware observation; this does not invent
// them from the disk image. The source distinguishes D0=1 from D0=5.
struct AtariReloadMenuMachine {
    std::uint32_t screen_25f0, screen_25f4, workspace_25dc;
    std::uint16_t selection_25d8, resolution;
    AtariRamConfiguration ram;

    // Call once when the resident track-2 loader is admitted, then retain
    // this state across source transitions. Reinitializing it after a
    // language choice would erase the source's persistent low-memory words.
    [[nodiscard]] static std::optional<AtariReloadMenuMachine> from_initial_loader(
        std::span<const std::uint8_t> disk1, std::uint32_t screen_25f0,
        std::uint32_t screen_25f4, std::uint16_t resolution, AtariRamConfiguration ram) {
        if (disk1.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk1)) !=
                "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
            return std::nullopt;
        const auto loader = read_deuteros_atari_physical_raw_range(disk1, 0x2400, 0x1200);
        if (!loader || to_hex(sha256(*loader)) !=
                "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7")
            return std::nullopt;
        constexpr auto p = 0x25d8 - 0x1e00, q = 0x25dc - 0x1e00;
        const auto selection = static_cast<std::uint16_t>(((*loader)[p] << 8U) | (*loader)[p + 1]);
        const auto workspace = (static_cast<std::uint32_t>((*loader)[q]) << 24U)
            | (static_cast<std::uint32_t>((*loader)[q + 1]) << 16U)
            | (static_cast<std::uint32_t>((*loader)[q + 2]) << 8U) | (*loader)[q + 3];
        return AtariReloadMenuMachine{screen_25f0, screen_25f4, workspace, selection, resolution, ram};
    }
};

enum class AtariReloadMenuPhase { menu, disk_prompt, loaded };

struct AtariReloadMenuLoad {
    unsigned selection;
    std::uint32_t first_prompt_call;
    std::vector<std::uint8_t> image_144cc, language_65cc8, graphics_c8000, graphics_e9c00;
};

class AtariReloadMenuContinuation {
public:
    [[nodiscard]] static std::optional<AtariReloadMenuContinuation> begin(
        std::span<const std::uint8_t> disk1, const AtariPostWaitReload& reload,
        const AtariReloadMenuMachine& machine) {
        if (!reload.generation || reload.source_offset != 0x55800
            || reload.requested_bytes != 0x5e400 || reload.stop_before_address != 0xb000
            || reload.loader_magic != 0x850382ea || reload.floppy_reads != 84
            || reload.intro.size() != 0x5e600
            || to_hex(sha256(reload.intro)) !=
                "9e46e07edcfd2c2058fc44bfc949a1e98f584919ebad29942f3f28d1bd1f542b")
            return std::nullopt;
        return begin_common(disk1, reload.intro, reload.generation, 1, machine);
    }

    [[nodiscard]] AtariStartMenuSession& menu() { return menu_; }
    [[nodiscard]] const AtariStartMenuSession& menu() const { return menu_; }
    [[nodiscard]] AtariReloadMenuPhase phase() const { return phase_; }
    [[nodiscard]] std::uint16_t guard_27240() const { return guard_; }
    [[nodiscard]] std::uint32_t prompt_call() const { return prompt_call_; }

    // Called after the source menu has accepted a fresh key. $27bac
    // skips the early Disk 2 check only for D0=5. $27ac0 later performs
    // its own check when the source RAM configuration admits it.
    [[nodiscard]] bool begin_choice() {
        if (phase_ != AtariReloadMenuPhase::menu || !menu_.selection()) return false;
        auto image = menu_.choice().project_image();
        if (menu_.selection() != 1 && !image) return false;
        if (image) image_ = std::move(*image);
        prompt_call_ = !guard_ && menu_.selection() != 1 ? 0x27bc0 : 0x27aec;
        phase_ = AtariReloadMenuPhase::disk_prompt;
        return true;
    }

    // Insertion is explicit. The media session must retain the selected
    // read-only span until the continuation ends. The source additionally
    // requires release then press.
    [[nodiscard]] bool select_disk2(std::span<const std::uint8_t> disk2) {
        if (phase_ != AtariReloadMenuPhase::disk_prompt) return false;
        disk2_ = {};
        if (disk2.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk2)) !=
                "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193")
            return false;
        const auto boot = read_deuteros_atari_physical_raw_range(disk2, 0, 0x400);
        if (!boot || (*boot)[0x3fc] != 0x8b || (*boot)[0x3fd] != 0x63
            || (*boot)[0x3fe] != 0x28 || (*boot)[0x3ff] != 0x04) return false;
        disk2_ = disk2;
        return true;
    }

    [[nodiscard]] std::optional<AtariReloadMenuLoad> poll_disk_key(bool key_available) {
        if (phase_ != AtariReloadMenuPhase::disk_prompt) return std::nullopt;
        if (!key_available) { released_ = true; return std::nullopt; }
        if (!released_) return std::nullopt;
        released_ = false;
        if (disk2_.empty()) return std::nullopt;
        auto a = read_deuteros_atari_physical_raw_range(disk2_, 0x92400, 0x21c00);
        auto b = read_deuteros_atari_physical_raw_range(disk2_, 0x18c00, 0xf400);
        if (!a || !b || to_hex(sha256(*a)) !=
                "f2ac88817dfba2ecdabc68687e3feabca159f19950fdd7159a13dd47bd5dae84"
            || to_hex(sha256(*b)) !=
                "2048800f50f02b1bd505a5572ef9d0e4730bdaaa5a26b2f2b4fe23fc8f08c371")
            return std::nullopt;
        std::vector<std::uint8_t> language;
        if (!guard_ && menu_.selection() != 1) {
            const auto data = read_deuteros_atari_physical_raw_range(disk2_, 0x13200, 0x1200);
            if (!data || to_hex(sha256(*data)) !=
                "5e28fe9a2dfcaf45623ee03cad2126c8192b4bb484fb9ad13645a09b9d466f1c")
                return std::nullopt;
            const auto offset = menu_.selection() == 3 ? 0x700 : 0;
            language.assign(data->begin() + offset, data->begin() + offset + 0x700);
        }
        phase_ = AtariReloadMenuPhase::loaded;
        return AtariReloadMenuLoad{menu_.selection(), prompt_call_, std::move(image_),
            std::move(language), std::move(*a), std::move(*b)};
    }

private:
    static std::optional<AtariReloadMenuContinuation> begin_common(
        std::span<const std::uint8_t> disk1, std::span<const std::uint8_t> memory,
        std::uint64_t generation, unsigned d0, const AtariReloadMenuMachine& machine) {
        const auto ram_register = machine.ram.read_byte(0xff8001);
        if (machine.screen_25f0 != 0xb000 || machine.screen_25f4 != 0x71100
            || machine.workspace_25dc || machine.selection_25d8 || machine.resolution
            // $27ac0 reads the register through $27ab6 and compares its
            // low byte against 5 before selecting the expanded workspace.
            || !ram_register || *ram_register < 5
            || !machine.ram.contains(0xc8000, 0x21c00)
            || !machine.ram.contains(0xe9c00, 0xf400)
            || memory.size() < 0x27242 - 0xb000
            || memory[0] != 0x4e || memory[1] != 0xf9
            || memory[2] != 0 || memory[3] != 1 || memory[4] != 0x70 || memory[5] != 0xfe
            || memory[0x27240 - 0xb000] || memory[0x27241 - 0xb000])
            return std::nullopt;
        auto menu = AtariStartMenuSession::begin(disk1,
            {generation, 0x16e4e, machine.screen_25f4, machine.resolution, machine.selection_25d8}, 0);
        if (!menu) return std::nullopt;
        return AtariReloadMenuContinuation(std::move(*menu), d0 == 5 ? 0x101 : 0);
    }
    AtariReloadMenuContinuation(AtariStartMenuSession menu, std::uint16_t guard)
        : menu_(std::move(menu)), guard_(guard) {}
    AtariStartMenuSession menu_;
    std::uint16_t guard_;
    std::uint32_t prompt_call_ = 0;
    AtariReloadMenuPhase phase_ = AtariReloadMenuPhase::menu;
    bool released_ = false;
    std::span<const std::uint8_t> disk2_;
    std::vector<std::uint8_t> image_;
};

} // namespace eon
