#pragma once

#include "engine/deuteros_atari_post_wait_menu.hpp"
#include "data/sha256.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <vector>

namespace eon {

// Owned, partially initialized ST RAM at the $b000 reload boundary.
// Unwritten addresses are unreadable. The OS queue is an explicit Eon
// hardware policy, independent of the original media and historical RAM.
class AtariReloadRam {
public:
    [[nodiscard]] static std::optional<AtariReloadRam> from_cold_reload(
        std::span<const std::uint8_t> disk1, const AtariPostWaitReload& reload,
        std::uint32_t queue_address, std::uint32_t os_clock_200hz) {
        if (!reload.generation || reload.stop_before_address != 0xb000
            || reload.source_offset != 0x55800 || reload.requested_bytes != 0x5e400
            || reload.floppy_reads != 84 || reload.loader_magic != 0x850382ea
            || reload.intro.size() != 0x5e600
            || to_hex(sha256(reload.intro)) !=
                "9e46e07edcfd2c2058fc44bfc949a1e98f584919ebad29942f3f28d1bd1f542b"
            || disk1.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk1)) !=
                "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
            || (queue_address & 3U) || queue_address < 0x500 || queue_address > 0x1de0)
            return std::nullopt;
        const auto loader = read_deuteros_atari_physical_raw_range(disk1, 0x2400, 0x1200);
        if (!loader || to_hex(sha256(*loader)) !=
                "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7")
            return std::nullopt;
        AtariReloadRam result(reload.generation, queue_address);
        result.store(0xb000, reload.intro);
        result.store(0x1e00, *loader);
        result.longword(0x456, queue_address);
        result.longword(0x4ba, os_clock_200hz);
        const std::array<std::uint8_t, 32> empty_queue{};
        result.store(queue_address, empty_queue);
        return result;
    }

    [[nodiscard]] std::optional<std::span<const std::uint8_t>> read(
        std::uint32_t address, std::size_t count) const {
        if (address > bytes_.size() || count > bytes_.size() - address
            || !std::all_of(owned_.begin() + address, owned_.begin() + address + count,
                [](std::uint8_t byte) { return byte != 0; })) return std::nullopt;
        return std::span<const std::uint8_t>(bytes_).subspan(address, count);
    }
    [[nodiscard]] std::uint64_t generation() const { return generation_; }

private:
    friend class AtariReloadVblPrefix;
    friend class AtariReloadMediaProjection;
    friend class AtariStartupEntryProjection;
    friend class AtariStartupFirstResourceProjection;
    friend class AtariStartupSecondResourceProjection;
    friend class AtariStartupSpriteDrawProjection;
    friend class AtariStartupPaletteProjection;
    friend class AtariStartupSetpaletteService;
    friend class AtariStartupSoundPrefixProjection;
    friend class AtariStartupSoundDispatchProjection;
    friend class AtariStartupTailProjection;
    friend class AtariStartupResource1eProjection;
    friend class AtariStartupProductionGraphicsProjection;
    friend class AtariStartupCursorProjection;
    friend class AtariStartupMapPrefixProjection;
    friend class AtariStartupRandomProjection;
    friend class AtariStartupFirstMapBlockProjection;
    friend class AtariStartupPostResourcePrefixProjection;
    friend class AtariStartupMapContinuationProjection;
    friend class AtariStartupFirstTextProjection;
    friend class AtariStartupScoreProjection;
    friend class AtariStartupNumericProjection;
    friend class AtariStartupClockSeedProjection;
    friend class AtariStartupMapToCursorProjection;
    friend class AtariStartupSidebarModalProjection;
    friend class AtariStartupCursorEnableProjection;
    friend class AtariReloadVblInitialServices;
    friend class AtariReloadVblNextServices;
    friend class AtariStartupTimerInitialization;
    friend class AtariStartupPreludeSoundProjection;
    friend class AtariStartupVblSoundProjection;
    friend class AtariStartupVblReturnProjection;
#ifdef EON_ATARI_RAM_TEST_CLOCK
    friend class AtariStartupTestClock;
#endif
    AtariReloadRam(std::uint64_t generation, std::uint32_t queue)
        : generation_(generation), queue_(queue), bytes_(0x100000), owned_(0x100000) {}
    void store(std::uint32_t address, std::span<const std::uint8_t> value) {
        std::copy(value.begin(), value.end(), bytes_.begin() + address);
        std::fill_n(owned_.begin() + address, value.size(), 1);
    }
    // The preamble modifies much of the cold image. Keep only the ranges
    // independently observed unchanged before $171a2 in all three selections.
    void begin_partial_preamble() {
        std::fill(owned_.begin()+0x1e00, owned_.begin()+0x3000, 0);
        std::fill(owned_.begin()+0xb000, owned_.begin()+0x69600, 0);
        const auto retain = [this](std::uint32_t a, std::size_t n) {
            std::fill_n(owned_.begin()+a, n, 1);
        };
        retain(0x17184,6); retain(0x18a96,0x10); retain(0x18a5c,0x24);
        retain(0x171a2,0x1c); retain(0x27ae4,8);
        retain(0x16e4e,0x20); retain(0x2c656,0xe); retain(0x2d27a,4);
        retain(0x2cb88,0x36c); retain(0x63a74,0x1c9);
        retain(0x2c664,0xe); retain(0x2d27e,4); retain(0x63c3e,0xe9);
        retain(0x1716e,10); retain(0xb008,2); retain(0x18888,2); retain(0x11646,2);
        retain(0x18b6a,0x20); retain(0x18cfe,0x4a); retain(0x18f6e,0x58);
        retain(0x2ca14,0x110); retain(0x2d052,4); retain(0x4fa72,0x3e90);
        retain(0x18850,4); retain(0x18860,0x25); retain(0x18896,1);
        retain(0x18898,0x5c);
        retain(0x1447a,32); retain(0x2c05a,6); retain(0x2c0d8,1);
        retain(0x2c0ee,0x3a); retain(0x18e54,0x1a);
        retain(0x2c3c4,0xe); retain(0x2cfd6,4); retain(0x422bc,0x4395);
        retain(0x18502,0x3e); retain(0x1858e,0xe); retain(0x185a6,0x34);
        retain(0x18608,0x122);
        retain(0x13f38,84); retain(0x2648a,0x1c);
        retain(0x196b4,0x8000); retain(0x17066,0x26); retain(0x171e4,0xc);
        retain(0x171d6,0xe);
        retain(0x18e6e,0x14);
        // The first sound call's entry and dispatch code match the cold
        // image at the observed $2a484/$29fe2 boundaries.
        retain(0x2a484,0x14); retain(0x29fe2,0x10);
        retain(0x18eaa,0x82);
        retain(0x26434,0x176);
        // The text prelude reads these cold-image fields before writing
        // them. Source traces for all three selections retain these bytes
        // from the $b000 image through the first text call.
        retain(0x178f6,1); retain(0x17904,8);
        std::fill_n(owned_.begin()+0x1e89a,4,0); // Written by $171b4.
    }
    [[nodiscard]] std::uint16_t word(std::uint32_t a) const {
        return static_cast<std::uint16_t>((bytes_[a] << 8U) | bytes_[a+1]);
    }
    [[nodiscard]] std::uint32_t long_at(std::uint32_t a) const {
        return (static_cast<std::uint32_t>(word(a)) << 16U) | word(a+2);
    }
    void word_at(std::uint32_t a, std::uint16_t value) {
        const std::array<std::uint8_t,2> b{static_cast<std::uint8_t>(value >> 8U),
            static_cast<std::uint8_t>(value)};
        store(a, b);
    }
    void longword(std::uint32_t a, std::uint32_t value) {
        word_at(a, static_cast<std::uint16_t>(value >> 16U));
        word_at(a+2, static_cast<std::uint16_t>(value));
    }
    std::uint64_t generation_;
    std::uint32_t queue_;
    unsigned selection_ = 0;
    std::vector<std::uint8_t> bytes_, owned_;
    bool menu_projected_ = false, graphics_projected_ = false;
    bool installed_ = false, callback_pending_ = false;
    bool startup_entry_projected_ = false;
    bool first_resource_projected_ = false;
    bool second_resource_projected_ = false;
    bool sprite_draw_projected_ = false;
    bool startup_sprite_repeat_projected_ = false;
    bool startup_palette_projected_ = false;
    bool startup_setpalette_serviced_ = false;
    bool startup_resource_1e_projected_ = false;
    bool startup_sound_prefix_projected_ = false;
    unsigned startup_sound_dispatches_ = 0;
    bool startup_sound_counter_projected_ = false;
    bool startup_tail_projected_ = false, startup_score_repeat_projected_ = false;
    bool startup_numeric_projected_ = false;
    bool startup_foreground_idle_poll_projected_ = false;
    bool startup_foreground_services_projected_ = false;
    bool startup_foreground_text_projected_ = false;
    bool startup_cursor_projected_ = false;
    bool startup_map_prefix_projected_ = false;
    bool startup_random_seeded_ = false, startup_random_table_prepared_ = false;
    bool startup_post_resource_prefix_projected_ = false;
    bool startup_first_text_projected_ = false;
    bool startup_string_pass_projected_ = false;
    bool startup_score_dispatch_projected_ = false, startup_score_projected_ = false;
    bool startup_text_prelude_projected_ = false;
    bool startup_cursor_enabled_ = false;
    bool startup_timer_initialized_ = false;
    bool startup_prelude_sound_projected_ = false, startup_vbl_sound_projected_ = false;
    bool startup_vbl_initial_services_ = false, startup_vbl_next_services_ = false;
    unsigned startup_map_blocks_completed_ = 0;
    // Zero until the first Production personnel allocation. Values 1..24
    // count its pending source ticks, and 25 denotes the completed team.
    unsigned startup_production_training_steps_ = 0;
    // Available personnel when the current allocation began.
    unsigned startup_production_training_base_ = 6000;
    unsigned startup_research_training_steps_ = 0;
};

// Only the source-proven media writes at $27b62/$27ba6/$27bd6/$27bfa
// and $27ac0 are projected here. Other startup mutations remain separate
// source services. This is not a complete $171a2 execution receipt.
class AtariReloadMediaProjection {
public:
    [[nodiscard]] static bool apply_menu(AtariReloadRam& ram,
        std::span<const std::uint8_t> disk1, std::span<const std::uint8_t> disk2,
        const AtariReloadMenuLoad& load) {
        if (ram.menu_projected_ || ram.installed_ || load.selection < 1 || load.selection > 3
            || load.first_prompt_call != (load.selection == 1 ? 0x27aecU : 0x27bc0U)
            || disk1.size() != DeuterosAtariDisk::standard_size
            || disk2.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk1)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee"
            || to_hex(sha256(disk2)) != "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193")
            return false;
        const auto menu = read_deuteros_atari_physical_raw_range(disk1,0x10e00,0x5200);
        const auto graphics = read_deuteros_atari_physical_raw_range(disk2,0x92400,0x21c00);
        const auto extra = read_deuteros_atari_physical_raw_range(disk2,0x18c00,0xf400);
        if (!menu || !graphics || !extra || *graphics != load.graphics_c8000
            || *extra != load.graphics_e9c00) return false;
        std::optional<std::vector<std::uint8_t>> language;
        if (load.selection == 1) {
            if (!load.image_144cc.empty() || !load.language_65cc8.empty()) return false;
        } else {
            const auto offset = load.selection == 2 ? 0U : 0x2880U;
            if (load.image_144cc.size() != 0x2880
                || !std::equal(load.image_144cc.begin(),load.image_144cc.end(),menu->begin()+offset))
                return false;
            language = read_deuteros_atari_physical_raw_range(disk2,0x13200,0x1200);
            if (!language || load.language_65cc8.size() != 0x700
                || !std::equal(load.language_65cc8.begin(),load.language_65cc8.end(),
                    language->begin()+(load.selection == 3 ? 0x700 : 0))) return false;
        }
        ram.begin_partial_preamble();
        ram.store(0x6b800,*menu);
        if (language) {
            ram.store(0x144cc,load.image_144cc);
            ram.store(0x69400,*language);
            ram.store(0x65cc8,load.language_65cc8);
        }
        ram.selection_ = load.selection;
        ram.menu_projected_ = true;
        return true;
    }

    // $1719c calls $27ac0 after the $17184 VBL installation.
    [[nodiscard]] static bool apply_graphics(AtariReloadRam& ram,
        std::span<const std::uint8_t> disk2, const AtariReloadMenuLoad& load) {
        if (!ram.installed_ || ram.callback_pending_ || ram.graphics_projected_
            || load.selection != ram.selection_
            || load.first_prompt_call != (ram.selection_ == 1 ? 0x27aecU : 0x27bc0U)
            || disk2.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk2)) != "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193")
            return false;
        const auto graphics = read_deuteros_atari_physical_raw_range(disk2,0x92400,0x21c00);
        const auto extra = read_deuteros_atari_physical_raw_range(disk2,0x18c00,0xf400);
        if (!graphics || !extra || *graphics != load.graphics_c8000 || *extra != load.graphics_e9c00)
            return false;
        ram.store(0xc8000,*graphics);
        ram.store(0xe9c00,*extra);
        ram.graphics_projected_ = true;
        return true;
    }
};

struct AtariVblPrefixReceipt {
    std::uint32_t next_pc = 0x188f4; // JSR $185da is still pending.
    std::uint32_t a1 = 0x18860;
    std::uint16_t d1_low;
    std::uint8_t x_flag, nzvc;
    std::optional<std::uint16_t> palette_ffff825c;
};

struct AtariVblCountdownProjection {
    std::uint16_t d1_low;
    bool expiry, x_flag;
};

// Projects the source installer and the $18898 prefix through $188ee.
// It deliberately stops before $185da. A pending callback cannot be
// completed or redelivered by this service.
class AtariReloadVblPrefix {
public:
    [[nodiscard]] static constexpr AtariVblCountdownProjection countdown(std::uint16_t value) {
        const auto decremented = static_cast<std::uint16_t>((value & 0xff00U) | ((value-1U) & 0xffU));
        const bool expiry = (decremented & 0xffU) == 0;
        const auto d1 = expiry ? static_cast<std::uint16_t>((value & 0xff00U) | (value >> 8U)) : decremented;
        return {d1,expiry,(value & 0xffU)==0};
    }

    [[nodiscard]] static bool install_from_source(AtariReloadRam& ram) {
        if (!ram.menu_projected_ || ram.installed_ || !anchor(ram, 0x17184, 6,
                "e2ea0fb57d95211f52039c052fed8a573fe97fb8e461ce30b32cb95b4cadab57")
            || !anchor(ram, 0x18a96, 0x10,
                "c34d74d34eb25a11de9fa50ee6be0ffd35c7504a08d3ceca8ef95f1d3c461944")
            || !anchor(ram, 0x18a5c, 0x24,
                "fb65124ff40fefbca48c873ad00c95e1dad52aa42874b43893be7009ea6289a9")
            || !anchor(ram, 0x18898, 0x5c,
                "3893f80e9948c34234529dc36f34cfc3b28e842e03e8747be651713e0fe00924")
            || !ram.read(0x456,4) || !ram.read(0x4ba,4)
            || ram.long_at(0x456) != ram.queue_ || !ram.read(ram.queue_,32)) return false;
        unsigned slot = 0;
        while (slot < 8 && ram.long_at(ram.queue_ + slot*4)) ++slot;
        if (slot == 8) return false;
        const auto clock = ram.long_at(0x4ba);
        const std::array<std::uint8_t,1> disable{0xfa};
        ram.store(0x484, disable);
        ram.longword(0x18844, clock);
        ram.longword(ram.queue_ + slot*4, 0x18898);
        ram.installed_ = true;
        return true;
    }

    [[nodiscard]] static std::optional<AtariVblPrefixReceipt> deliver(AtariReloadRam& ram) {
        if (!ram.installed_ || !ram.graphics_projected_ || ram.callback_pending_
            || !anchor(ram, 0x18898, 0x5c,
                "3893f80e9948c34234529dc36f34cfc3b28e842e03e8747be651713e0fe00924")
            || !ram.read(0x18850,4) || !ram.read(0x18860,4)
            || !ram.read(0x18896,1) || !ram.read(ram.queue_,32)) return std::nullopt;
        unsigned callbacks = 0;
        for (unsigned i=0; i<8; ++i) callbacks += ram.long_at(ram.queue_+4*i) == 0x18898;
        if (callbacks != 1) return std::nullopt;
        const auto count = countdown(ram.word(0x18860));
        const auto d1 = count.d1_low;
        const bool expiry = count.expiry;
        std::optional<std::uint16_t> palette;
        std::uint16_t palette_counter = 0;
        if (expiry) {
            if (!ram.read(0x18884,1)) return std::nullopt;
            const unsigned bank = ram.bytes_[0x18884];
            if (bank >= 4) return std::nullopt;
            palette_counter = static_cast<std::uint16_t>(ram.word(0x18862)+1U);
            const auto address = 0x18864U + bank*8U + (palette_counter & 3U)*2U;
            if (!ram.read(address,2)) return std::nullopt;
            palette = ram.word(address);
        }
        ram.longword(0x18850, ram.long_at(0x18850)+4U);
        const std::array<std::uint8_t,1> counter{static_cast<std::uint8_t>(ram.bytes_[0x18896]+1U)};
        ram.store(0x18896, counter);
        if (expiry) ram.word_at(0x18862, palette_counter);
        ram.word_at(0x18860, d1);
        ram.callback_pending_ = true;
        // SUBQ.B sets X on borrow. MOVE.W sets N/Z and clears V/C.
        const auto nz = static_cast<std::uint8_t>((d1 & 0x8000U ? 8U : 0U) | (d1 == 0 ? 4U : 0U));
        return AtariVblPrefixReceipt{0x188f4,0x18860,d1,
            static_cast<std::uint8_t>(count.x_flag),nz,palette};
    }
private:
    [[nodiscard]] static bool anchor(const AtariReloadRam& ram, std::uint32_t a,
        std::size_t n, const char* hash) {
        const auto bytes = ram.read(a,n);
        return bytes && to_hex(sha256(*bytes)) == hash;
    }
};

} // namespace eon
