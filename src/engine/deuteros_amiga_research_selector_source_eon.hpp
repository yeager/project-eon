#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

namespace eon {

// $224e6 is the saved interrupt vector, written by the owned resource
// service. Validate both immutable sides of the selector and the vector
// relationship when that one longword has changed.
[[nodiscard]] inline bool matches_deuteros_research_selector_source(const NativeRuntimeMemory& memory) {
    const auto selector = memory.read_linear_range(0x223f0, 0x370);
    if (!selector) return false;
    if (to_hex(sha256(*selector)) ==
        "82dadd8a4a30271e9051f57913a6281a9861c0ff5baa44f0b136443932ed922b") return true;
    const auto bytes = std::span<const std::uint8_t>(*selector);
    if (to_hex(sha256(bytes.first(0xf6))) !=
            "0172988248e85bdaa4e069f4775bdb98e6914074088960d61aa1b34d9df5e253"
        || to_hex(sha256(bytes.subspan(0xfa))) !=
            "2fa7a327478cb4f8b03aa1a20605a640f7ede40baff73476ab481da9a628320e") return false;
    const auto saved = memory.read_linear_range(0x224e6, 4);
    const auto vector = memory.read_linear_range(0x6c, 4);
    if (!saved || !vector) return false;
    const auto word = [](const auto& value) {
        std::uint32_t result = 0;
        for (const auto byte : value) result = (result << 8U) | byte;
        return result;
    };
    const auto previous = word(*saved), current = word(*vector);
    return previous <= 0xfffffeU && !(previous & 1U) && (current == previous || current == 0x224ccU);
}

} // namespace eon
