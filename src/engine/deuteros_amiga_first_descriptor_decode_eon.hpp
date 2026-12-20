#pragma once

#include "engine/deuteros_amiga_descriptor_stream_eon.hpp"

namespace eon {

using DeuterosAmigaFirstDescriptorDecodeEonCheckpoint = DeuterosAmigaDescriptorStreamEonCheckpoint;
using DeuterosAmigaFirstDescriptorDecodeEonResult = DeuterosAmigaDescriptorStreamEonResult;

[[nodiscard]] inline DeuterosAmigaFirstDescriptorDecodeEonResult
decode_deuteros_amiga_first_descriptor(
    const DeuterosAmigaFirstDescriptorEonCheckpoint& descriptor,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    if (!descriptor.eon_resolved || descriptor.source != 0x78aa8
        || descriptor.destination != graphics.display_base + 0x1cc6U
        || descriptor.stop_before_address != 0x41c72)
        return {false, "Deuteros first descriptor has no owned caller", {}};
    return decode_deuteros_amiga_descriptor_stream({descriptor.generation, descriptor.source,
        descriptor.destination, descriptor.wrap_address, descriptor.wrap_subtract, descriptor.stride},
        graphics, memory);
}

} // namespace eon
