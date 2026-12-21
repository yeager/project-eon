#pragma once

#include "engine/deuteros_atari_state2_initial.hpp"

namespace eon {

// $1bf96 is the operand of the JSR $26a00 at $1bf94. The callback rejects a nonzero $12036,
// waits for a fresh key, then branches to $271d6. $279aa checks the
// inserted disk before $271f8 writes selector 2 to $25fc.
class AtariIntroSelector2Exchange;
class AtariIntroSelector2Receipt {
public:
    [[nodiscard]] std::uint64_t generation() const { return generation_; }
    [[nodiscard]] unsigned selector() const { return 2; }
    [[nodiscard]] std::uint32_t source_address() const { return 0x271f8; }
    [[nodiscard]] std::span<const std::uint8_t> saved_b006() const { return saved_; }
    [[nodiscard]] std::uint32_t copy_destination() const { return 0x57a00; }
private:
    friend class AtariIntroSelector2Exchange;
    AtariIntroSelector2Receipt(std::uint64_t generation, std::vector<std::uint8_t> saved)
        : generation_(generation), saved_(std::move(saved)) {}
    std::uint64_t generation_;
    std::vector<std::uint8_t> saved_;
};

enum class AtariIntroSelector2Phase { menu_key, disk_prompt, admitted, finished };

class AtariIntroSelector2Exchange {
public:
    [[nodiscard]] static std::optional<AtariIntroSelector2Exchange> begin(
        std::span<const std::uint8_t> disk1, std::uint64_t generation,
        std::uint32_t callback, std::uint8_t guard_12036) {
        if (!generation || callback != 0x26a00 || guard_12036
            || disk1.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk1)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
            return std::nullopt;
        const auto boot = read_deuteros_atari_physical_raw_range(disk1, 0, 0x600);
        if (!boot || (*boot)[0x3fc] != 0x44 || (*boot)[0x3fd] != 0x52
            || (*boot)[0x3fe] != 0xf0 || (*boot)[0x3ff] != 0x18)
            return std::nullopt;
        // The second intro read starts at $16400, from logical $60c00.
        const auto intro = read_deuteros_atari_physical_raw_range(disk1, 0x60c00, 0x12000);
        if (!intro) return std::nullopt;
        const auto bytes = std::span(*intro);
        const auto anchor = [&](std::uint32_t address, std::size_t count, const char* hash) {
            const auto offset = static_cast<std::size_t>(address - 0x16400U);
            return offset <= bytes.size() && count <= bytes.size() - offset
                && to_hex(sha256(bytes.subspan(offset, count))) == hash;
        };
        if (!anchor(0x1bf96, 4, "f27dc784817d215d43f83bd7770c0db3fb19dcf17e48d4278eb37e58e46173ca")
            || !anchor(0x26a00, 0x46, "03fcc623799c0566faf6657220ab9c3909abfe157f0ca5c7caf9942551cb2528")
            || !anchor(0x271d6, 0x2e, "f13334275ca7d96ca30cb8569587cdd1e27b4bf1b4116e4e280e93610813ad49")
            || !anchor(0x279aa, 0x3a, "be10a6d8b6960f2abf0016993e0f57a95c0db23adc7b26393c3991c6c9aebba3")
            || !anchor(0x27d84, 0x30, "662dfa66bcc84c0a48b473b2d7a0269b37ee7c8de5ee87a6e9ab57c7034439b6"))
            return std::nullopt;
        const auto p = 0x1bf96U - 0x16400U;
        if (bytes[p] != 0 || bytes[p+1] != 2 || bytes[p+2] != 0x6a || bytes[p+3] != 0)
            return std::nullopt;
        return AtariIntroSelector2Exchange(generation);
    }

    [[nodiscard]] AtariIntroSelector2Phase phase() const { return phase_; }
    // Explicit host media selection. A failed selection leaves Disk 1 active.
    [[nodiscard]] bool select_disk2(std::span<const std::uint8_t> disk) {
        if (phase_ == AtariIntroSelector2Phase::admitted || phase_ == AtariIntroSelector2Phase::finished)
            return false;
        disk2_ = false;
        if (disk.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk)) != "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193")
            return false;
        const auto boot = read_deuteros_atari_physical_raw_range(disk, 0, 0x600);
        disk2_ = boot && (*boot)[0x3fc] == 0x8b && (*boot)[0x3fd] == 0x63
            && (*boot)[0x3fe] == 0x28 && (*boot)[0x3ff] == 0x04;
        return disk2_;
    }
    // Both $26a2e/$26a38 and $279ca/$279d4 require release then press.
    void poll_key(bool available) {
        if (phase_ == AtariIntroSelector2Phase::admitted || phase_ == AtariIntroSelector2Phase::finished)
            return;
        if (!available) { released_ = true; return; }
        if (!released_) return;
        released_ = false;
        if (disk2_) phase_ = AtariIntroSelector2Phase::admitted;
        else phase_ = AtariIntroSelector2Phase::disk_prompt;
    }
    // $271e0..$271f6 copies $9392 bytes from the owned $b006 workspace
    // to $57a00. The caller must supply that live workspace, not disk bytes.
    [[nodiscard]] std::optional<AtariIntroSelector2Receipt> finish(
        std::span<const std::uint8_t> disk1, std::span<const std::uint8_t> disk2,
        std::span<const std::uint8_t> workspace_b006) {
        if (phase_ != AtariIntroSelector2Phase::admitted || workspace_b006.size() != 0x9392
            || disk2.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk2)) != "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193")
            return std::nullopt;
        if (disk1.size() != DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk1)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
            return std::nullopt;
        std::vector<std::uint8_t> saved(workspace_b006.begin(), workspace_b006.end());
        phase_ = AtariIntroSelector2Phase::finished;
        return AtariIntroSelector2Receipt(generation_, std::move(saved));
    }
private:
    explicit AtariIntroSelector2Exchange(std::uint64_t generation) : generation_(generation) {}
    std::uint64_t generation_;
    AtariIntroSelector2Phase phase_ = AtariIntroSelector2Phase::menu_key;
    bool disk2_ = false, released_ = false;
};

} // namespace eon
