#pragma once

#include <cstdint>
#include <stdexcept>

namespace eon::test {

// $323fc consumes the chassis byte. $2fb2a consumes one fuel
// unit when present. The adjacent drive stock is independent.
struct DeuterosNewShuttleStocks {
    std::uint16_t chassis_drive=0, fuel_word=0;
};

inline void check_deuteros_new_shuttle_stocks(
    DeuterosNewShuttleStocks before, DeuterosNewShuttleStocks after) {
    const unsigned chassis=before.chassis_drive>>8U;
    const unsigned drive=before.chassis_drive&0xffU;
    const unsigned fuel=before.fuel_word&0xffU;
    const unsigned expected_fuel=fuel ? fuel-1U : 0U;
    if (!chassis || (after.chassis_drive>>8U)!=chassis-1U
        || (after.chassis_drive&0xffU)!=drive
        || (after.fuel_word>>8U)!=(before.fuel_word>>8U)
        || (after.fuel_word&0xffU)!=expected_fuel)
        throw std::runtime_error("Deuteros New Shuttle stock consumption differs");
}

} // namespace eon::test
