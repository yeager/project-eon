#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"
#include <algorithm>
#include <array>
#include <string_view>

namespace eon {

// Optional cache for the small, repeatedly checked VBL code ranges.
// Every lookup reads and compares the current bytes. A memory revision or
// address alone never establishes that code is unchanged.
class DeuterosClockCodeVerificationCacheEon {
public:
    [[nodiscard]] bool matches(const NativeRuntimeMemory& memory, std::uint32_t address,
        std::size_t size, std::string_view expected) {
        if (!size || size > 256 || expected.size() != 64) return false;
        const auto bytes = memory.read_linear_range(address, size);
        if (!bytes) return false;
        for (const auto& entry : entries_) {
            if (entry.size == size && entry.address == address && entry.expected == expected
                && std::equal(bytes->begin(), bytes->end(), entry.bytes.begin()))
                return true;
        }
        if (to_hex(sha256(*bytes)) != expected) return false;
        auto& entry = entries_[next_];
        entry.address = address;
        entry.expected = expected;
        std::copy(bytes->begin(), bytes->end(), entry.bytes.begin());
        entry.size = size;
        next_ = (next_ + 1U) % entries_.size();
        return true;
    }

private:
    struct Entry {
        std::uint32_t address = 0;
        std::size_t size = 0;
        std::string expected;
        std::array<std::uint8_t, 256> bytes{};
    };
    std::array<Entry, 16> entries_{};
    std::size_t next_ = 0;
};

} // namespace eon
