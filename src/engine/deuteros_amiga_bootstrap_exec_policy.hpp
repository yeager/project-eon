#pragma once

#include "engine/deuteros_amiga_bootstrap_dispatch.hpp"
#include "engine/native_runtime_memory.hpp"

#include <string_view>

namespace eon {

// Eon-owned virtual OS resources. These addresses do not identify an
// original Exec allocation or a captured processor context.
struct DeuterosAmigaBootstrapExecResources {
    std::uint64_t generation;
    std::uint32_t exec_base, user_stack, supervisor_stack, task_token;
    std::uint32_t trackdisk_device_token, trackdisk_unit0_token;
    std::uint32_t graphics_library_token;
    std::uint32_t free_fast_bytes, free_chip_bytes;
};

struct DeuterosAmigaBootstrapExecState {
    DeuterosAmigaBootstrapExecResources resources;
    std::uint32_t a7, usp, ssp;
    std::optional<std::uint32_t> d0;
    bool supervisor = false;
    std::uint8_t phase = 0;
};

class DeuterosAmigaBootstrapExecPolicy {
public:
    [[nodiscard]] static std::optional<DeuterosAmigaBootstrapExecPolicy> begin(
        DeuterosAmigaBootstrapExecResources resources, std::span<const std::uint8_t> code,
        const NativeRuntimeMemory& memory) {
        const auto valid = [](std::uint32_t p) { return p && p < 0x1000000 && !(p & 1U); };
        const auto base = memory.read_linear_range(4, 4);
        if (!resources.generation || !valid(resources.exec_base)
            || resources.user_stack != 0x12dca || !valid(resources.supervisor_stack)
            || !valid(resources.task_token) || !valid(resources.trackdisk_device_token)
            || !valid(resources.trackdisk_unit0_token)
            || !valid(resources.graphics_library_token)
            || resources.trackdisk_device_token == resources.trackdisk_unit0_token
            || resources.user_stack == resources.supervisor_stack || !base)
            return std::nullopt;
        const auto value = (std::uint32_t{(*base)[0]} << 24U)
            | (std::uint32_t{(*base)[1]} << 16U) | (std::uint32_t{(*base)[2]} << 8U) | (*base)[3];
        if (value != resources.exec_base
            || !evaluate_deuteros_amiga_bootstrap_reset(code, 0x12800, value))
            return std::nullopt;
        return DeuterosAmigaBootstrapExecPolicy(resources);
    }

    [[nodiscard]] bool super_state(std::uint32_t call, std::int16_t vector,
        std::uint32_t base) {
        if (state_.phase != 0 || call != 0x1280a || vector != -0x96
            || base != state_.resources.exec_base) return false;
        const auto saved_ssp = state_.ssp;
        state_.ssp = state_.usp;
        state_.a7 = state_.ssp;
        state_.supervisor = true;
        state_.d0 = saved_ssp;
        state_.phase = 1;
        return true;
    }

    [[nodiscard]] bool user_state(std::uint32_t call, std::int16_t vector,
        std::uint32_t base, std::uint32_t d0) {
        if (state_.phase != 1 || call != 0x12818 || vector != -0x9c
            || base != state_.resources.exec_base || !state_.d0 || d0 != 0x7ff00)
            return false;
        state_.usp = state_.a7;
        state_.ssp = d0;
        state_.a7 = state_.usp;
        state_.supervisor = false;
        state_.d0.reset();
        state_.phase = 2;
        return true;
    }

    [[nodiscard]] const DeuterosAmigaBootstrapExecState& state() const { return state_; }

    [[nodiscard]] std::optional<std::uint32_t> find_current_task(
        std::uint32_t call, std::int16_t vector, std::uint32_t base, std::uint32_t name) {
        if (state_.phase != 2 || call != 0x128be || vector != -0x126
            || base != state_.resources.exec_base || name != 0) return std::nullopt;
        state_.d0 = state_.resources.task_token;
        state_.phase = 3;
        return state_.d0;
    }

    [[nodiscard]] bool add_port(std::uint32_t call, std::int16_t vector,
        std::uint32_t base, std::uint32_t port, const NativeRuntimeMemory& memory) {
        if (state_.phase != 3 || call != 0x128ea || vector != -0x162
            || base != state_.resources.exec_base || port != 0x1285e) return false;
        const auto fields = memory.read_linear_range(port + 8, 6);
        const auto flags = memory.read_linear_range(port + 15, 1);
        const auto task_bytes = memory.read_linear_range(port + 16, 4);
        if (!fields || !flags || !task_bytes || (*fields)[0] != 4 || (*fields)[1] != 0x7f
            || (*fields)[2] != 0 || (*fields)[3] != 1
            || (*fields)[4] != 0x28 || (*fields)[5] != 0xa2 || (*flags)[0] != 1) return false;
        const auto task = (std::uint32_t{(*task_bytes)[0]} << 24U)
            | (std::uint32_t{(*task_bytes)[1]} << 16U)
            | (std::uint32_t{(*task_bytes)[2]} << 8U) | (*task_bytes)[3];
        if (task != state_.resources.task_token) return false;
        // The Eon registry owns this one port for the lifetime of the policy.
        state_.phase = 4;
        return true;
    }

    // Narrow Eon virtual device binding. No physical device or original ROM
    // return is implied. I/O execution remains a separate boundary.
    [[nodiscard]] bool open_trackdisk(std::uint32_t call, std::int16_t vector,
        std::uint32_t base, std::uint32_t name, std::uint32_t unit,
        std::uint32_t request, std::uint32_t flags, NativeRuntimeMemory& memory) {
        if (state_.phase != 4 || call != 0x12910 || vector != -0x1bc
            || base != state_.resources.exec_base || name != 0x128a2
            || unit != 0 || request != 0x12826 || flags != 0) return false;
        const auto device_name = memory.read_linear_range(name, 17);
        const auto reply_port = memory.read_linear_range(request + 14, 4);
        if (!device_name || !reply_port) return false;
        constexpr std::string_view expected{"trackdisk.device"};
        for (std::size_t i = 0; i < expected.size(); ++i)
            if ((*device_name)[i] != static_cast<std::uint8_t>(expected[i])) return false;
        if ((*device_name)[expected.size()] != 0 || (*reply_port)[0] != 0
            || (*reply_port)[1] != 1 || (*reply_port)[2] != 0x28 || (*reply_port)[3] != 0x5e)
            return false;
        if (!memory.apply({"eon-bootstrap-trackdisk-open", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, request + 20},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                state_.resources.trackdisk_device_token},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, request + 24},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                state_.resources.trackdisk_unit0_token},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, request + 31},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        }}).accepted) return false;
        state_.d0 = 0;
        state_.phase = 5;
        return true;
    }

    void finish_open_helper() {
        if (state_.phase == 5) state_.phase = 6;
    }

    void enter_display_library_call() {
        if (state_.phase == 6) state_.phase = 7;
    }

    [[nodiscard]] std::optional<std::uint32_t> open_graphics_library(
        std::uint32_t call, std::int16_t vector, std::uint32_t base,
        std::uint32_t name, std::uint32_t version, const NativeRuntimeMemory& memory) {
        if (state_.phase != 7 || call != 0x1300c || vector != -0x228
            || base != state_.resources.exec_base || name != 0x12c28 || version != 0)
            return std::nullopt;
        constexpr std::string_view expected{"graphics.library"};
        // The name is 16 bytes including the terminator.
        const auto full_name = memory.read_linear_range(name, expected.size() + 1);
        if (!full_name || (*full_name)[expected.size()] != 0) return std::nullopt;
        for (std::size_t i = 0; i < expected.size(); ++i)
            if ((*full_name)[i] != static_cast<std::uint8_t>(expected[i])) return std::nullopt;
        state_.d0 = state_.resources.graphics_library_token;
        state_.phase = 8;
        return state_.d0;
    }

    // Eon owns both free-memory budgets and the returned condition codes.
    // AvailMem documents D0, while the first caller also branches on Z.
    struct MemoryQueryResult { std::uint32_t d0; bool zero_flag; };
    [[nodiscard]] std::optional<MemoryQueryResult> avail_memory(
        std::uint32_t call, std::int16_t vector, std::uint32_t base, std::uint32_t mask) {
        if (vector != -0xd8 || base != state_.resources.exec_base) return std::nullopt;
        const bool fast = state_.phase == 8 && call == 0x13028 && mask == 4;
        const bool chip = state_.phase == 9 && call == 0x13034 && mask == 2;
        if (!fast && !chip) return std::nullopt;
        const auto bytes = fast ? state_.resources.free_fast_bytes : state_.resources.free_chip_bytes;
        state_.d0 = bytes;
        state_.phase = fast ? 9 : 10;
        return MemoryQueryResult{bytes, bytes == 0};
    }

    void finish_memory_query() {
        if (state_.phase == 9 || state_.phase == 10) state_.phase = 11;
    }

    [[nodiscard]] bool finish_boot_bitmap() {
        if (state_.phase != 11) return false;
        state_.phase = 12;
        return true;
    }

    [[nodiscard]] bool finish_boot_view_links() {
        if (state_.phase != 12) return false;
        state_.phase = 13;
        return true;
    }

    [[nodiscard]] bool finish_boot_second_view() {
        if (state_.phase != 13) return false;
        state_.phase = 14;
        return true;
    }

private:
    explicit DeuterosAmigaBootstrapExecPolicy(DeuterosAmigaBootstrapExecResources resources)
        : state_{resources, resources.user_stack, resources.user_stack,
            resources.supervisor_stack, std::nullopt, false, 0} {}
    DeuterosAmigaBootstrapExecState state_;
};

} // namespace eon
