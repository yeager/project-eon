#include "engine/deuteros_amiga_add_port_eon_compatibility_service.hpp"

#include "data/sha256.hpp"

#include <array>
#include <stdexcept>
#include <string>

namespace eon {
namespace {

constexpr std::uint32_t call_address = 0x2070c;
constexpr std::uint32_t return_address = 0x20710;
constexpr std::uint32_t second_call_address = 0x2077a;
constexpr std::uint32_t second_return_address = 0x2077e;

bool matches_hash(const NativeRuntimeMemory& memory, const std::uint32_t address,
    const std::size_t length, const std::string_view expected) {
    const auto bytes = memory.read_linear_range(address, length);
    return bytes && to_hex(sha256(*bytes)) == expected;
}

bool zero_range(const NativeRuntimeMemory& memory, const std::uint32_t address,
    const std::size_t length) {
    const auto bytes = memory.read_linear_range(address, length);
    if (!bytes) return false;
    for (const auto value : *bytes) if (value != 0) return false;
    return true;
}

void add_long(NativeRuntimeEffectBatch& batch, const std::uint32_t address,
    const std::uint32_t value) {
    batch.effects.push_back({batch.effects.size() + 1U,
        {NativeRuntimeAddressSpace::linear, std::nullopt, address},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, value});
}

} // namespace

DeuterosAmigaAddPortEonCompatibilityService::
DeuterosAmigaAddPortEonCompatibilityService(
    const std::uint64_t generation, const std::string_view stage_sha256,
    const DeuterosAmigaFindTaskEonCheckpoint& find_task,
    const NativeRuntimeMemory& memory) {
    if (generation == 0 || stage_sha256 != title_stage_sha256
        || find_task.generation != generation
        || find_task.stop_before_address != 0x20708
        || find_task.find_task_result == 0
        || find_task.find_task_result != find_task.task_address
        || !matches_hash(memory, 0x206d4, 14, setup_prefix_sha256)
        || !matches_hash(memory, 0x206e2, 38, setup_local_sha256)
        || !matches_hash(memory, 0x20708, 8, add_port_call_sha256)
        || !matches_hash(memory, 0x20710, 30, caller_tail_sha256)) {
        throw std::invalid_argument("Unsupported Deuteros Eon AddPort caller identity");
    }
    const auto port = memory.read_linear_range(0x2061c, 34);
    if (!port || (*port)[8] != 4 || (*port)[9] != 0x7f
        || (*port)[10] != 0 || (*port)[11] != 0x02
        || (*port)[12] != 0x06 || (*port)[13] != 0xac
        || (*port)[14] != 0 || (*port)[15] != 1
        || (*port)[16] != static_cast<std::uint8_t>(find_task.task_address >> 24U)
        || (*port)[17] != static_cast<std::uint8_t>(find_task.task_address >> 16U)
        || (*port)[18] != static_cast<std::uint8_t>(find_task.task_address >> 8U)
        || (*port)[19] != static_cast<std::uint8_t>(find_task.task_address)
        || !zero_range(memory, 0x20630, 12)
        || !memory.read_linear_range(0x20698, 4)
        || !memory.read_linear_range(0x205f2, 4)) {
        throw std::invalid_argument("Deuteros Eon AddPort MsgPort state is unsupported");
    }
    checkpoint_.generation = generation;
    checkpoint_.task_address = find_task.task_address;
}

DeuterosAmigaAddPortEonResult
DeuterosAmigaAddPortEonCompatibilityService::execute_add_port(
    const DeuterosAmigaAddPortEonCall& call, NativeRuntimeMemory& memory) {
    DeuterosAmigaAddPortEonResult result{false, {}, checkpoint_};
    if (executed_ || call.call_address != call_address
        || call.exec_base_source_address != 4 || call.vector != -0x162
        || call.return_address != return_address || call.a1 != checkpoint_.port_address) {
        result.error = "Detached Deuteros Eon AddPort call";
        return result;
    }
    if (!matches_hash(memory, 0x20708, 8, add_port_call_sha256)
        || !matches_hash(memory, 0x20710, 30, caller_tail_sha256)
        || !zero_range(memory, checkpoint_.message_list_address, 12)) {
        result.error = "Deuteros Eon AddPort source or initial message list changed";
        return result;
    }
    auto next_memory = memory;
    NativeRuntimeEffectBatch batch{
        "deuteros-amiga-add-port-eon-private-registration-"
            + std::to_string(checkpoint_.generation), true, {}};
    batch.effects.reserve(5);
    // Exec AddPort initializes mp_MsgList with the equivalent of NewList.
    // Eon records registration in its private registry; it does not touch
    // ExecBase->PortList or claim an AmigaOS public-list implementation.
    add_long(batch, checkpoint_.message_list_address,
        checkpoint_.message_list_address + 4U);
    add_long(batch, checkpoint_.message_list_address + 4U, 0);
    add_long(batch, checkpoint_.message_list_address + 8U,
        checkpoint_.message_list_address);
    add_long(batch, checkpoint_.caller_pointer_address, checkpoint_.caller_pointer_value);
    add_long(batch, checkpoint_.caller_link_address, checkpoint_.caller_link_value);
    const auto applied = next_memory.apply(batch);
    if (!applied.accepted) {
        result.error = applied.error;
        return result;
    }
    memory = std::move(next_memory);
    checkpoint_.eon_private_registry_contains_port = true;
    checkpoint_.eon_message_list_initialized = true;
    executed_ = true;
    result.accepted = true;
    result.checkpoint = checkpoint_;
    return result;
}

DeuterosAmigaAddPortEonResult
DeuterosAmigaAddPortEonCompatibilityService::execute_second_add_port(
    const DeuterosAmigaAddPortEonCall& call, NativeRuntimeMemory& memory) {
    DeuterosAmigaAddPortEonResult result{false, {}, checkpoint_};
    if (!executed_ || second_executed_ || call.call_address != second_call_address
        || call.exec_base_source_address != 4 || call.vector != -0x162
        || call.return_address != second_return_address
        || call.a1 != checkpoint_.second_port_address) {
        result.error = "Detached Deuteros Eon second AddPort call";
        return result;
    }
    if (!matches_hash(memory, 0x20776, 8, add_port_call_sha256)
        || !matches_hash(memory, 0x2077e, 30, second_caller_tail_sha256)
        || !zero_range(memory, checkpoint_.second_message_list_address, 12)
        || !memory.read_linear_range(checkpoint_.second_port_address, 34)
        || !memory.read_linear_range(checkpoint_.second_caller_pointer_address, 4)
        || !memory.read_linear_range(checkpoint_.second_caller_link_address, 4)) {
        result.error = "Deuteros Eon second AddPort source or initial state changed";
        return result;
    }
    auto next_memory = memory;
    NativeRuntimeEffectBatch batch{
        "deuteros-amiga-add-port-eon-private-registration-second-"
            + std::to_string(checkpoint_.generation), true, {}};
    batch.effects.reserve(5);
    add_long(batch, checkpoint_.second_message_list_address,
        checkpoint_.second_message_list_address + 4U);
    add_long(batch, checkpoint_.second_message_list_address + 4U, 0);
    add_long(batch, checkpoint_.second_message_list_address + 8U,
        checkpoint_.second_message_list_address);
    add_long(batch, checkpoint_.second_caller_pointer_address,
        checkpoint_.second_caller_pointer_value);
    add_long(batch, checkpoint_.second_caller_link_address,
        checkpoint_.second_caller_link_value);
    const auto applied = next_memory.apply(batch);
    if (!applied.accepted) {
        result.error = applied.error;
        return result;
    }
    memory = std::move(next_memory);
    checkpoint_.eon_private_registry_contains_second_port = true;
    checkpoint_.second_message_list_initialized = true;
    checkpoint_.second_continuation_address = 0x2079c;
    checkpoint_.second_caller_d0_value = 1;
    checkpoint_.second_caller_d1_value = 0;
    second_executed_ = true;
    result.accepted = true;
    result.checkpoint = checkpoint_;
    return result;
}

} // namespace eon
