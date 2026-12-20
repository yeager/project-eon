#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace eon {

struct DeuterosAmigaBootstrapDispatch {
    std::uint32_t d0;
    std::uint32_t call_address;
    std::uint32_t target;
    std::uint32_t return_address;
};

struct DeuterosAmigaBootstrapReset {
    std::uint32_t stack_top = 0x12dca;
    std::uint32_t next_call = 0x1280a;
    std::uint32_t return_address = 0x1280e;
};

// Verify the resident entry before exposing its first Exec call. The
// caller owns the ExecBase read and must supply each actual service return.
[[nodiscard]] inline std::optional<DeuterosAmigaBootstrapReset>
evaluate_deuteros_amiga_bootstrap_reset(std::span<const std::uint8_t> code,
    std::uint32_t entry, std::optional<std::uint32_t> exec_base) {
    if (entry != 0x12800 || !exec_base || !*exec_base || code.size() != 34
        || to_hex(sha256(code)) !=
            "738a37158f9c902fe59296a26e7b10c37f6c1a5d32fc31fb4993b0dac83945a4")
        return std::nullopt;
    return DeuterosAmigaBootstrapReset{};
}

struct DeuterosAmigaBootstrapResetReturn {
    std::uint32_t call, return_address, exec_base;
    std::int16_t vector;
};

[[nodiscard]] inline bool deuteros_amiga_bootstrap_reset_returns_match(
    const DeuterosAmigaBootstrapReset& reset, std::uint32_t exec_base,
    const DeuterosAmigaBootstrapResetReturn& first,
    const DeuterosAmigaBootstrapResetReturn& second) {
    return reset.stack_top == 0x12dca && reset.next_call == 0x1280a
        && reset.return_address == 0x1280e && exec_base != 0
        && first.call == 0x1280a && first.return_address == 0x1280e
        && first.exec_base == exec_base && first.vector == -0x96
        && second.call == 0x12818 && second.return_address == 0x1281c
        && second.exec_base == exec_base && second.vector == -0x9c;
}

// The caller must provide the resident bootstrap image and the owned
// $12ff4 longword after the preceding Exec services. No library result or
// display-buffer value is inferred here.
[[nodiscard]] inline std::optional<DeuterosAmigaBootstrapDispatch>
evaluate_deuteros_amiga_bootstrap_dispatch(std::span<const std::uint8_t> code,
    std::optional<std::uint32_t> owned_buffer) {
    if (!owned_buffer || code.size() != 20 || to_hex(sha256(code)) !=
            "bedb8bc8fe1f8e906c074b54fa78bcf9fb5ecfba6a8708099258ea392f30e2b5")
        return std::nullopt;
    const bool configured = static_cast<std::uint16_t>(*owned_buffer) == 0xab00;
    return DeuterosAmigaBootstrapDispatch{*owned_buffer,
        configured ? 0x12a7eU : 0x12a76U, configured ? 0x12932U : 0x13000U,
        configured ? 0x12a82U : 0x12a7aU};
}

} // namespace eon
