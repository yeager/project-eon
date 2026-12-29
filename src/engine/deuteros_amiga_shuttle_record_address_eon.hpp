#pragma once

#include "engine/deuteros_amiga_callback_action_wait_eon.hpp"

namespace eon {

struct DeuterosShuttleRecordAddressEon {
    std::uint32_t address=0;
    std::uint8_t index=0;
};

// After the $30060 service returns, $3011e reads the index from the
// selected map entry and computes the address of a 24-byte shuttle record.
// The caller must separately establish the $30060 service return.
[[nodiscard]] inline std::optional<DeuterosShuttleRecordAddressEon>
deuteros_shuttle_record_address_eon(const NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto map=read(memory,0x19d34,4);
    if (!map || *map<0x19e04U || *map>0x19e42U || (*map&1U)
        || !matches(memory,0x30118,6,"fa5929c4f7f09a76ffee05abdd9584b442ae9860335552ffab197a20312ec79d")
        || !matches(memory,0x3011e,0x1e,"33104996eb9fbe88d4d94385081d6eeecd067c43ab7810350ebff5cab038e89b"))
        return std::nullopt;
    const auto index=read(memory,*map+5U,1);
    if (!index || *index>=16U) return std::nullopt;
    const auto address=0x1a376U+*index*0x18U;
    if (!memory.read_linear_range(address,0x18)) return std::nullopt;
    return DeuterosShuttleRecordAddressEon{address,static_cast<std::uint8_t>(*index)};
}

} // namespace eon
