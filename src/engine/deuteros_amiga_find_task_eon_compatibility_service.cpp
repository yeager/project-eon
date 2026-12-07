#include "engine/deuteros_amiga_find_task_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>

namespace eon {
namespace {

constexpr std::uint32_t service_entry = 0x206d4;
constexpr std::uint32_t call_address = 0x206de;
constexpr std::uint32_t return_address = 0x206e2;
constexpr std::uint32_t local_setup_end = 0x20708;
constexpr std::uint32_t eon_address_limit = 0x01000000;
constexpr std::uint32_t allocation_begin = 0x00ff0000;
constexpr std::uint32_t allocation_limit = 0x00800000;
constexpr std::uint32_t allocation_stride = 0x1000;
constexpr std::uint32_t task_size = 0x20;
constexpr std::uint32_t stack_size = 0x100;
constexpr std::uint32_t allocation_size = task_size + stack_size;

bool range_is_free(const NativeRuntimeMemoryCheckpoint& memory,
    const std::uint32_t begin, const std::uint32_t size) {
    const auto end = static_cast<std::uint64_t>(begin) + size;
    const NativeRuntimeLocation first{NativeRuntimeAddressSpace::linear, std::nullopt, begin};
    const auto candidate = std::lower_bound(memory.initialized_bytes.begin(),
        memory.initialized_bytes.end(), first,
        [](const NativeRuntimeMemoryCell& cell, const NativeRuntimeLocation& location) {
            return cell.location < location;
        });
    return candidate == memory.initialized_bytes.end()
        || candidate->location.address_space != NativeRuntimeAddressSpace::linear
        || candidate->location.segment.has_value()
        || candidate->location.offset >= end;
}

std::uint32_t reserve_eon_task_and_stack(const NativeRuntimeMemoryCheckpoint& memory) {
    for (std::uint32_t address = allocation_begin; address >= allocation_limit;
         address -= allocation_stride) {
        if (static_cast<std::uint64_t>(address) + allocation_size <= eon_address_limit
            && range_is_free(memory, address, allocation_size)) {
            return address;
        }
        if (address < allocation_limit + allocation_stride) break;
    }
    throw std::runtime_error("No unoccupied Eon task and stack range in 24-bit runtime space");
}

bool owns_range(const NativeRuntimeMemory& memory, const std::uint32_t address,
    const std::size_t size) {
    return memory.read_linear_range(address, size).has_value();
}

void add_effect(NativeRuntimeEffectBatch& batch, const std::uint32_t address,
    const MemoryTransferElementWidth width, const std::uint32_t value) {
    batch.effects.push_back({batch.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
        NativeRuntimeByteOrder::big_endian, value});
}

} // namespace

DeuterosAmigaFindTaskEonCompatibilityService::
DeuterosAmigaFindTaskEonCompatibilityService(
    const std::uint64_t generation, const std::string_view stage_sha256,
    const NativeRuntimeMemory& memory) {
    if (generation == 0 || stage_sha256 != title_stage_sha256) {
        throw std::invalid_argument("Unsupported Deuteros Eon FindTask stage identity");
    }
    const auto code = memory.read_linear_range(service_entry, 52);
    if (!code
        || to_hex(sha256(std::span<const std::uint8_t>(*code).first(14)))
            != find_task_prefix_sha256
        || to_hex(sha256(std::span<const std::uint8_t>(*code).subspan(14, 38)))
            != caller_setup_sha256) {
        throw std::invalid_argument("Deuteros Eon FindTask caller bytes are missing or changed");
    }
    constexpr std::array<std::pair<std::uint32_t, std::size_t>, 5> destinations{{
        {0x20624, 1}, {0x20625, 1}, {0x20626, 4}, {0x2062b, 1}, {0x2062c, 4}}};
    for (const auto& [address, size] : destinations) {
        if (!owns_range(memory, address, size)) {
            throw std::invalid_argument("Deuteros Eon FindTask descriptor memory is not owned");
        }
    }
    checkpoint_.generation = generation;
}

DeuterosAmigaFindTaskEonResult
DeuterosAmigaFindTaskEonCompatibilityService::execute_find_task_null(
    const DeuterosAmigaFindTaskEonCall& call, NativeRuntimeMemory& memory) {
    DeuterosAmigaFindTaskEonResult result{false, {}, checkpoint_};
    if (executed_ || call.call_address != call_address
        || call.exec_base_source_address != 4 || call.vector != -0x126
        || call.return_address != return_address || call.a1 != 0) {
        result.error = "Detached Deuteros Eon FindTask(NULL) call";
        return result;
    }
    const auto code = memory.read_linear_range(service_entry, 52);
    if (!code
        || to_hex(sha256(std::span<const std::uint8_t>(*code).first(14)))
            != find_task_prefix_sha256
        || to_hex(sha256(std::span<const std::uint8_t>(*code).subspan(14, 38)))
            != caller_setup_sha256) {
        result.error = "Deuteros Eon FindTask source changed before execution";
        return result;
    }
    constexpr std::array<std::pair<std::uint32_t, std::size_t>, 5> destinations{{
        {0x20624, 1}, {0x20625, 1}, {0x20626, 4}, {0x2062b, 1}, {0x2062c, 4}}};
    for (const auto& [address, size] : destinations) {
        if (!owns_range(memory, address, size)) {
            result.error = "Deuteros Eon FindTask descriptor memory is no longer owned";
            return result;
        }
    }

    std::uint32_t allocation = 0;
    try {
        allocation = reserve_eon_task_and_stack(memory.checkpoint());
    } catch (const std::exception& error) {
        result.error = error.what();
        return result;
    }
    const auto task = allocation;
    const auto stack_base = allocation + task_size;
    const auto stack_top = stack_base + stack_size;

    auto next_memory = memory;
    NativeRuntimeEffectBatch reserve{
        "deuteros-amiga-findtask-eon-allocation-" + std::to_string(checkpoint_.generation),
        true, {}};
    reserve.effects.reserve(allocation_size);
    for (std::uint32_t offset = 0; offset < allocation_size; ++offset) {
        add_effect(reserve, allocation + offset, MemoryTransferElementWidth::byte, 0);
    }
    const auto reserved = next_memory.apply(reserve);
    if (!reserved.accepted) {
        result.error = reserved.error;
        return result;
    }

    NativeRuntimeEffectBatch local{
        "deuteros-amiga-findtask-eon-local-setup-" + std::to_string(checkpoint_.generation),
        true, {}};
    local.effects.reserve(6);
    // The local code saves returned D0 to Eon's own stack, then initializes
    // the five hash-bound descriptor fields. The Eon task token is not an
    // observed or AmigaOS pointer.
    add_effect(local, stack_top - 4U, MemoryTransferElementWidth::longword, task);
    add_effect(local, 0x20624, MemoryTransferElementWidth::byte, 4);
    add_effect(local, 0x20625, MemoryTransferElementWidth::byte, 0x7f);
    add_effect(local, 0x20626, MemoryTransferElementWidth::longword, 0x206ac);
    add_effect(local, 0x2062b, MemoryTransferElementWidth::byte, 1);
    add_effect(local, 0x2062c, MemoryTransferElementWidth::longword, task);
    const auto applied = next_memory.apply(local);
    if (!applied.accepted) {
        result.error = applied.error;
        return result;
    }

    memory = std::move(next_memory);
    checkpoint_.task_address = task;
    checkpoint_.eon_stack_base = stack_base;
    checkpoint_.saved_d0_address = stack_top - 4U;
    checkpoint_.find_task_result = task;
    checkpoint_.stop_before_address = local_setup_end;
    executed_ = true;
    result.accepted = true;
    result.checkpoint = checkpoint_;
    return result;
}

} // namespace eon
