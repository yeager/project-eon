#pragma once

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

} // namespace eon
