#pragma once

#include <cstddef>
#include <string>

namespace eon {

// The same local routines are reached from distinct, verified callers.
// Keep their effects separate in the runtime's replay index.
enum class DeuterosAmigaInvocation { initial, nested_initializer, title_callback, earth_city, earth_city_callback };

[[nodiscard]] constexpr const char* deuteros_amiga_invocation_suffix(
    DeuterosAmigaInvocation invocation) noexcept {
    switch (invocation) {
    case DeuterosAmigaInvocation::earth_city_callback: return "-earth-city-callback-20dfe";
    case DeuterosAmigaInvocation::earth_city: return "-earth-city";
    case DeuterosAmigaInvocation::nested_initializer: return "-nested-20d00";
    case DeuterosAmigaInvocation::title_callback: return "-callback-20dfe";
    case DeuterosAmigaInvocation::initial: return "";
    }
    return "";
}

// A caller can revisit the same routine during a single game generation.
// The memory revision identifies this execution without allowing a batch
// to be applied twice to the same checkpoint.
[[nodiscard]] inline std::string deuteros_amiga_execution_suffix(
    DeuterosAmigaInvocation invocation, std::size_t revision) {
    if (invocation == DeuterosAmigaInvocation::initial) return {};
    return std::string(deuteros_amiga_invocation_suffix(invocation))
        + "-visit-" + std::to_string(revision);
}

} // namespace eon
