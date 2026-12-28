#pragma once

#include "engine/deuteros_amiga_research_descriptor_detail_eon.hpp"

namespace eon {
struct DeuterosResearchShuttleNameEon {
    std::uint32_t address, size;
    std::string_view hash, key;
};

[[nodiscard]] inline DeuterosResearchShuttleNameEon deuteros_research_shuttle_name(
    unsigned item, bool german, bool completed) {
    if (completed) {
        if (german) return item == 3
            ? DeuterosResearchShuttleNameEon{0x1d8fc, 9, "4c464146131c5943af323878998186d0f9ac4074e37bc936ab30729535ad5c36", "deuteros.amiga.research.completed-shuttle-chassis-german"}
            : DeuterosResearchShuttleNameEon{0x1d906, 11, "159699f5772e597ee0e157ff8a4101c6ed6d1a4b227176c6c6adbb9e68145362", "deuteros.amiga.research.completed-shuttle-drive-unit-german"};
        return item == 3
            ? DeuterosResearchShuttleNameEon{0x1d7a0, 9, "b0301c91a5599a18a4710b2daf695a1b62b96e1884cb16fa08cdf62babf2009f", "deuteros.amiga.research.completed-shuttle-chassis"}
            : DeuterosResearchShuttleNameEon{0x1d7aa, 7, "62514c31616bf2df30b8d5ededdda1543dfb73d91d682f80024bb68a8dce50cc", "deuteros.amiga.research.completed-shuttle-drive-unit"};
    }
    if (german) return item == 3
        ? DeuterosResearchShuttleNameEon{0x1cb7a, 15, "01b36ef1d65431445b423fff9e1733040f853edb58ea23f6ae48b85704bb20ef", "deuteros.amiga.research.shuttle-chassis-german"}
        : DeuterosResearchShuttleNameEon{0x1cb8a, 25, "96e957f8567be942e4b92ee2784b6825395d376056d7abcdafb267780424440e", "deuteros.amiga.research.shuttle-drive-unit-german"};
    return item == 3
        ? DeuterosResearchShuttleNameEon{0x1cb2f, 6, "cb9f70cba8eacdb99deccb3c9e60df4e1df6869724538d8d883edd75f65284f6", "deuteros.amiga.research.shuttle-chassis"}
        : DeuterosResearchShuttleNameEon{0x1cb36, 13, "6c3678151b630e12240edbba2890cd732dd8cacb9a0eed27acfbda5993bf57e0", "deuteros.amiga.research.shuttle-drive-unit"};
}
// $1fa40 expands $1a through $1fde6 and the indexed $1c482 table.
[[nodiscard]] inline std::optional<std::string> deuteros_research_shuttle_glyphs(
    const DeuterosResearchShuttleNameEon& spec, bool expand, unsigned item, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!matches(memory, spec.address, spec.size + 1U, spec.hash)) return std::nullopt;
    const auto bytes = memory.read_linear_range(spec.address, spec.size);
    if (!bytes) return std::nullopt;
    if (!expand) return std::string(bytes->begin(), bytes->end());
    if (!matches(memory, 0x1fa40, 12, "3da7626fc16e423fc24102737a8636fc6a8c57d2dae2b3e17c6cc8170cd426e0")
        || !matches(memory, 0x1fde6, 0x26, "129a4724ae1e16b0030f44f18878a406a36583f1c08c1f53a0e9bbab4cc93720")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || read(memory, 0x1c482U + 0x13U * 2U, 2) != 0x1c888U - 0x1c482U
        || !matches(memory, 0x1c888, 9, "083e46626cbb558c770912def5157700f23267737243254bd64999444bf68bcf"))
        return std::nullopt;
    const auto prefix = memory.read_linear_range(0x1c888, 8);
    if (!prefix) return std::nullopt;
    std::string glyphs;
    for (std::size_t i = 0; i < bytes->size();) {
        const auto c = (*bytes)[i++];
        if (c != 0x1a) {
            if (c < 0x20 || c > 0x7e) return std::nullopt;
            glyphs.push_back(static_cast<char>(c)); continue;
        }
        if (i + 2U > bytes->size()) return std::nullopt;
        const auto index = static_cast<unsigned>((*bytes)[i]) * 256U + (*bytes)[i + 1U];
        i += 2U;
        if (index == 0x13U) glyphs.append(prefix->begin(), prefix->end());
        else if (index == 0x71U && item == 3
            && read(memory, 0x1c482U + 0x71U * 2U, 2) == 0x1cd69U - 0x1c482U
            && matches(memory, 0x1cd69, 8, "628509d7d502add04ba93db5672a0cb4fee9927a6e0835c343d32e7e58f1bf73")) {
            const auto suffix = memory.read_linear_range(0x1cd69, 7);
            if (!suffix) return std::nullopt;
            glyphs.append(suffix->begin(), suffix->end());
        } else return std::nullopt;
    }
    return glyphs;
}
} // namespace eon
