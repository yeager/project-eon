#pragma once

#include "engine/deuteros_amiga_training_adjustment_eon.hpp"

#include <cassert>

// The real checkpoint supplies the source bytes. Missing or stale dispatch
// evidence must never change the resource or the display values.
inline void test_deuteros_amiga_training_adjustment_rejection(const eon::NativeRuntimeMemory& memory) {
    using namespace eon;
    auto private_memory = memory;
    const auto before = private_memory.diagnostics();
    const auto result = advance_deuteros_amiga_training_adjustment({}, {}, {}, private_memory);
    const auto after = private_memory.diagnostics();
    assert(!result.accepted && !result.eon_applied);
    assert(before.checksum == after.checksum && before.applied_batch_count == after.applied_batch_count);
}
