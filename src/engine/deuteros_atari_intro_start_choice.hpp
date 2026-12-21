#pragma once

#include "engine/deuteros_atari_physical_raw_reader.hpp"
#include "data/sha256.hpp"

namespace eon {

// The cold-start menu at $27b28 is distinct from the $26a00 callback.
// The caller supplies results from the source keyboard service $1879a.
// Nothing here establishes a rendered menu or a complete cold-start runtime.
class AtariIntroStartChoice {
public:
    [[nodiscard]] static std::optional<AtariIntroStartChoice> begin(
        std::span<const std::uint8_t> disk1, std::uint64_t generation,
        std::uint32_t pc, std::uint16_t selection_25d8) {
        if (!generation || pc != 0x27b7a || selection_25d8
            || disk1.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk1)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
            return std::nullopt;
        const auto intro = read_deuteros_atari_physical_raw_range(disk1, 0x60c00, 0x12000);
        const auto anchor = [&](std::uint32_t address, std::size_t size, const char* hash) {
            const auto offset = static_cast<std::size_t>(address - 0x16400U);
            return intro && offset <= intro->size() && size <= intro->size() - offset
                && to_hex(sha256(std::span(*intro).subspan(offset, size))) == hash;
        };
        if (!anchor(0x27b28, 0x3a, "8e02e7684624d4a5e8083c975b21c25aadce7b246d3367a341f48ba29024d35b")
            || !anchor(0x27b62, 0x9a, "263207fd45f18ced1d8249b9200800ac617218c1401a8de6746d4ebb1b3b3942")
            || !anchor(0x1879a, 0x78, "5340b6f1709302c3c21e85c09b6ea9247c385280ef6d567bce664f97d01d2c93"))
            return std::nullopt;
        auto graphics = read_deuteros_atari_physical_raw_range(disk1, 0x10e00, 0x5200);
        if (!graphics) return std::nullopt;
        return AtariIntroStartChoice(generation, std::move(*graphics));
    }

    // $27b32 requires a zero result before $27b3c accepts '1'..'3'.
    void poll_key(std::uint8_t key) {
        if (selection_) return;
        if (!key) { released_ = true; return; }
        if (released_ && key >= '1' && key <= '3') {
            selection_ = static_cast<std::uint16_t>(key - '0');
            released_ = false;
        }
    }
    [[nodiscard]] std::uint16_t selection() const { return selection_; }

    // $27b84..$27bb2 copies the selected image before checking $27240.
    // The returned bytes are owned by the caller and correspond to $144cc.
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> project_image() const {
        if (selection_ != 2 && selection_ != 3) return std::nullopt;
        const auto offset = selection_ == 2 ? 0U : 0x2880U;
        return std::vector<std::uint8_t>(graphics_.begin() + offset,
                                        graphics_.begin() + offset + 0x2880);
    }
    // $27bb6 checks the selection and $279aa checks the *inserted* disk.
    // The copy to $65cc8 follows a successful Disk 2 read at $27bd6.
    [[nodiscard]] std::optional<std::vector<std::uint8_t>> project_two_after_disk_check(
        std::span<const std::uint8_t> disk2, std::uint8_t guard_27240) const {
        if (selection_ != 2 || guard_27240 || disk2.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk2)) != "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193")
            return std::nullopt;
        const auto boot = read_deuteros_atari_physical_raw_range(disk2, 0, 0x600);
        if (!boot || (*boot)[0x3fc] != 0x8b || (*boot)[0x3fd] != 0x63
            || (*boot)[0x3fe] != 0x28 || (*boot)[0x3ff] != 0x04) return std::nullopt;
        auto data = read_deuteros_atari_physical_raw_range(disk2, 0x13200, 0x1200);
        if (!data) return std::nullopt;
        // $27bdc..$27bfc copies $700 words from $69400 to $65cc8.
        data->resize(0xe00);
        return data;
    }
    [[nodiscard]] std::uint64_t generation() const { return generation_; }
private:
    AtariIntroStartChoice(std::uint64_t generation, std::vector<std::uint8_t> graphics)
        : generation_(generation), graphics_(std::move(graphics)) {}
    std::uint64_t generation_;
    std::vector<std::uint8_t> graphics_;
    std::uint16_t selection_ = 0;
    bool released_ = false;
};

} // namespace eon
