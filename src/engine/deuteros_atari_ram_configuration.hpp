#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

namespace eon {

// Eon's virtual Atari hardware policy. Only the documented low four bits
// of the ST memory configuration register are represented. The two bank
// fields encode 128 KiB, 512 KiB and 2 MiB. Encoding 3 is reserved.
// Atari ST Engineering Hardware Specification, 1986, section 9, p. 27.
// https://www.bitsavers.org/pdf/atari/ST/Atari_ST_GEM_Programming_1986/GEM_0904.pdf#page=31
// This policy describes Eon's machine. It makes no claim about the machine
// on which the original media was used, and does not initialize game RAM.
class AtariRamConfiguration {
public:
    [[nodiscard]] static std::optional<AtariRamConfiguration> from_register(std::uint8_t value) {
        const auto bits = static_cast<std::uint8_t>(value & 0x0fU);
        if ((bits & 3U) == 3U || ((bits >> 2U) & 3U) == 3U) return std::nullopt;
        return AtariRamConfiguration(bits);
    }

    [[nodiscard]] static AtariRamConfiguration one_mebibyte() {
        return AtariRamConfiguration(0x05); // Two 512 KiB banks.
    }

    [[nodiscard]] std::optional<std::uint8_t> read_byte(std::uint32_t address) const {
        if (address != 0xff8001) return std::nullopt;
        return bits_;
    }

    [[nodiscard]] std::size_t capacity() const {
        constexpr std::size_t bank_sizes[] = {0x20000, 0x80000, 0x200000};
        return bank_sizes[(bits_ >> 2U) & 3U] + bank_sizes[bits_ & 3U];
    }

    // Admission of an address range does not imply that it has been written.
    // A caller must still own the bytes before reading them.
    [[nodiscard]] bool contains(std::uint32_t address, std::size_t bytes) const {
        const auto size = capacity();
        return address <= size && bytes <= size - address;
    }

private:
    explicit AtariRamConfiguration(std::uint8_t bits) : bits_(bits) {}
    std::uint8_t bits_;
};

} // namespace eon
