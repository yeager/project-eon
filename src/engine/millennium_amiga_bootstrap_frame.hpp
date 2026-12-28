#pragma once

#include "engine/native_runtime_memory.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace eon {

// A renderer snapshot of the owned four-plane allocation after the final
// Eon LoadRGB4 return. It does not assert subsequent display or input.
struct MillenniumAmigaBootstrapFrame {
    std::vector<std::uint8_t> rgba;
    std::string rgba_sha256;
};

[[nodiscard]] std::optional<MillenniumAmigaBootstrapFrame>
decode_millennium_amiga_bootstrap_frame(const NativeRuntimeMemoryCheckpoint& memory);

} // namespace eon
