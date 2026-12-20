#include "engine/millennium_dos_file_access_error_message.hpp"
#include "data/zip_archive.hpp"
#include "millennium_dos_file_error_transition_test.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    test_millennium_dos_file_error_transition();
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto game = eon::extract_verified_asset_by_sha256(argv[1],
        "e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123",
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57");
    assert(game);
    eon::NativeRuntimeMemory memory;
    constexpr std::uint16_t cs = 0x2000;
    eon::NativeRuntimeEffectBatch batch{"file-error-fixture", true, {}};
    for (unsigned at = 0xc652; at < 0xc665; ++at)
        batch.effects.push_back({batch.effects.size() + 1U,
            {eon::NativeRuntimeAddressSpace::dos_segmented, cs, at},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian,
            (*game)[at - 0x100]});
    batch.effects.push_back({batch.effects.size() + 1U,
        {eon::NativeRuntimeAddressSpace::dos_segmented, cs, 0xda00},
        eon::MemoryTransferElementWidth::word, eon::NativeRuntimeByteOrder::little_endian, 0x0102});
    assert(memory.apply(batch).accepted);
    eon::MillenniumDosFileAccessContinuation returned{0xc657, 0x0102, true};
    auto message = eon::select_millennium_dos_file_access_error_message(memory, cs, *game, returned);
    assert(message && message->message == 0x18a && message->instruction == 0xc661);
    returned.instruction = 0xc652;
    message = eon::select_millennium_dos_file_access_error_message(memory, cs, *game, returned);
    assert(message && message->message == 0x187);
    returned.instruction = 0xc657;
    returned.handle_or_error = 3;
    assert(!eon::select_millennium_dos_file_access_error_message(memory, cs, *game, returned));
    assert(memory.apply({"file-error-three", true, {{1,
        {eon::NativeRuntimeAddressSpace::dos_segmented, cs, 0xda00},
        eon::MemoryTransferElementWidth::word, eon::NativeRuntimeByteOrder::little_endian, 3}}}).accepted);
    message = eon::select_millennium_dos_file_access_error_message(memory, cs, *game, returned);
    assert(message && message->message == 0x188);
    returned.carry = false;
    assert(!eon::select_millennium_dos_file_access_error_message(memory, cs, *game, returned));
}
