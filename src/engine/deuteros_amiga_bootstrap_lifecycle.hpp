#pragma once

#include "engine/deuteros_amiga_bootstrap_exec_policy.hpp"
#include "engine/deuteros_amiga_boot_init_bitmap_eon.hpp"
#include "engine/deuteros_amiga_boot_view_links_eon.hpp"
#include "engine/deuteros_amiga_boot_graphics_policy_eon.hpp"

namespace eon {

// A separate Eon boot environment. Its memory is never merged into an
// already-running title. The supplied bytes must be the exact boot load.
class DeuterosAmigaBootstrapLifecycle {
public:
    [[nodiscard]] static std::optional<DeuterosAmigaBootstrapLifecycle> begin(
        std::span<const std::uint8_t> image, DeuterosAmigaBootstrapExecResources resources) {
        if (image.size() != 0x1600 || to_hex(sha256(image)) !=
            "c3f7061b5bd1a9a762b8fff509b8406d51133775d6685c9fe1d66415c4507364")
            return std::nullopt;
        DeuterosAmigaBootstrapLifecycle session;
        NativeRuntimeEffectBatch batch{"eon-bootstrap-image", true, {}};
        batch.effects.reserve(image.size() + 1);
        for (std::size_t i = 0; i < image.size(); ++i)
            batch.effects.push_back({i + 1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12800 + i},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, image[i]});
        batch.effects.push_back({batch.effects.size() + 1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 4},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, resources.exec_base});
        if (!session.memory_.apply(batch).accepted) return std::nullopt;
        const auto reset = session.memory_.read_linear_range(0x12800, 34);
        if (!reset) return std::nullopt;
        session.exec_ = DeuterosAmigaBootstrapExecPolicy::begin(resources, *reset, session.memory_);
        if (!session.exec_) return std::nullopt;
        return session;
    }

    // Execute the local dispatcher and helper prefix, including FindTask(NULL)
    // against the Eon-owned task, then register the port and prepare OpenDevice.
    [[nodiscard]] std::optional<std::uint32_t> advance() {
        if (advanced_ || !exec_) return std::nullopt;
        auto policy = *exec_;
        const auto base = policy.state().resources.exec_base;
        if (!policy.super_state(0x1280a, -0x96, base)
            || !policy.user_state(0x12818, -0x9c, base, 0x7ff00)) return std::nullopt;
        const auto code = memory_.read_linear_range(0x12a4e, 28);
        const auto helper = memory_.read_linear_range(0x128b4, 14);
        const auto helper_body = memory_.read_linear_range(0x128b4, 54);
        const auto port_return = memory_.read_linear_range(0x128ee, 38);
        const auto profile = memory_.read_linear_range(0x12ffc, 4);
        const auto controller = memory_.read_linear_range(0x12ff8, 4);
        if (!code || to_hex(sha256(*code)) !=
            "0d987c03f02053576c609c61d047314734a51df9177ca4839d63d358197afeef"
            || !helper || to_hex(sha256(*helper)) !=
            "a5c916b3959fe074f18e12a12d0488a38b2c8b638079fb05d1ad3a0739848001"
            || !helper_body || to_hex(sha256(*helper_body)) !=
            "d43a29fe6eb075f7d808d7c95c1f9a1991f93dde24a11961fda18248c5953615"
            || !port_return || to_hex(sha256(*port_return)) !=
            "821a318fadbd7147e0ab8badca7b040877654f9ff64d8cfecde9e0f188615954"
            || !profile || !controller)
            return std::nullopt;
        const auto profile_word = (std::uint32_t{(*profile)[2]} << 8U) | (*profile)[3];
        const auto pointer = (std::uint32_t{(*controller)[0]} << 24U)
            | (std::uint32_t{(*controller)[1]} << 16U)
            | (std::uint32_t{(*controller)[2]} << 8U) | (*controller)[3];
        auto memory = memory_;
        if (!memory.apply({"eon-bootstrap-dispatch-prefix", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12a34},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, profile_word},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12822},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, pointer},
        }}).accepted) return std::nullopt;
        const auto task = policy.find_current_task(0x128be, -0x126, base, 0);
        if (!task || !memory.apply({"eon-bootstrap-find-task", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12868},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x128a2},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12867},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0x7f},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12866},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 4},
            {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1286d},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1},
            {5, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1286e},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, *task},
        }}).accepted) return std::nullopt;
        if (!policy.add_port(0x128ea, -0x162, base, 0x1285e, memory))
            return std::nullopt;
        if (!memory.apply({"eon-bootstrap-port-return", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12822},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x12826},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12834},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1285e},
        }}).accepted) return std::nullopt;
        memory_ = std::move(memory);
        exec_ = std::move(policy);
        advanced_ = true;
        return 0x12910;
    }

    [[nodiscard]] const NativeRuntimeMemory& memory() const { return memory_; }
    [[nodiscard]] const auto& exec() const { return exec_; }

    // The Eon virtual trackdisk binding returns zero. TST.L / BEQ then
    // continues at $1291c. Failure enters the original $1291a self-branch.
    [[nodiscard]] std::optional<std::uint32_t> open_boot_trackdisk() {
        if (!advanced_ || !exec_ || exec_->state().phase != 4) return std::nullopt;
        const auto code = memory_.read_linear_range(0x12910, 12);
        if (!code || to_hex(sha256(*code)) !=
            "09a16227e493b94819a140a9024a08380eb2fbc62a505b9bea2f90550b26ea21") return std::nullopt;
        auto policy = *exec_;
        auto memory = memory_;
        if (!policy.open_trackdisk(0x12910, -0x1bc, policy.state().resources.exec_base,
            0x128a2, 0, 0x12826, 0, memory)) return std::nullopt;
        memory_ = std::move(memory);
        exec_ = std::move(policy);
        return 0x1291c;
    }

    // The helper was entered by BSR $12a66. Return only to that
    // caller after the two request-field stores and the local RTS.
    [[nodiscard]] std::optional<std::uint32_t> finish_boot_open() {
        if (!exec_ || exec_->state().phase != 5) return std::nullopt;
        const auto code = memory_.read_linear_range(0x1291c, 22);
        const auto pointer = memory_.read_linear_range(0x12822, 4);
        if (!code || to_hex(sha256(*code)) !=
            "69d3f719ef4c2c12d228d02c0e3a35ef013d6aa594276b1baba94721b694615f"
            || !pointer || *pointer != std::vector<std::uint8_t>{0, 1, 0x28, 0x26})
            return std::nullopt;
        auto memory = memory_;
        if (!memory.apply({"eon-bootstrap-open-return", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12856},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0xffffffffU},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12844},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
        }}).accepted) return std::nullopt;
        memory_ = std::move(memory);
        exec_->finish_open_helper();
        return 0x12a6a;
    }

    // Follow the dispatcher using the owned cell. The unconfigured branch
    // enters $13000 and stops before OpenLibrary, with no fabricated result.
    [[nodiscard]] std::optional<std::uint32_t> begin_display_dispatch() {
        if (!exec_ || exec_->state().phase != 6) return std::nullopt;
        const auto dispatch = memory_.read_linear_range(0x12a6a, 20);
        const auto entry = memory_.read_linear_range(0x13000, 16);
        const auto cell = memory_.read_linear_range(0x12ff4, 4);
        const auto name = memory_.read_linear_range(0x12c28, 17);
        if (!dispatch || !entry || !cell || !name
            || to_hex(sha256(*entry)) !=
                "1f363287cba42c546b361f959550500b0fc6f766e8242eeef007d7da3ebe92d9"
            || to_hex(sha256(*name)) !=
                "e980a2d4bcd9acfeb0695100efcf98a3c1f945e7e7617576209908e46a7ff553")
            return std::nullopt;
        const auto value = (std::uint32_t{(*cell)[0]} << 24U)
            | (std::uint32_t{(*cell)[1]} << 16U)
            | (std::uint32_t{(*cell)[2]} << 8U) | (*cell)[3];
        const auto branch = evaluate_deuteros_amiga_bootstrap_dispatch(*dispatch, value);
        // This lifecycle has no initialized display state and owns only the
        // initial unconfigured path. A configured re-entry is a separate path.
        if (!branch || branch->target != 0x13000) return std::nullopt;
        exec_->enter_display_library_call();
        return 0x1300c;
    }

    [[nodiscard]] std::optional<std::uint32_t> open_boot_graphics() {
        if (!exec_ || exec_->state().phase != 7) return std::nullopt;
        const auto code = memory_.read_linear_range(0x13010, 18);
        if (!code || to_hex(sha256(*code)) !=
            "ddb09b6da4c16178cfdef3463c8c9ff32e4a9a5dceb3db1762bf97d647fe0cf1")
            return std::nullopt;
        auto policy = *exec_;
        const auto library = policy.open_graphics_library(0x1300c, -0x228,
            policy.state().resources.exec_base, 0x12c28, 0, memory_);
        if (!library) return std::nullopt;
        auto memory = memory_;
        if (!memory.apply({"eon-bootstrap-graphics-open-return", true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12fec},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, *library},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12ff4},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0xab00},
        }}).accepted) return std::nullopt;
        memory_ = std::move(memory);
        exec_ = std::move(policy);
        return 0x13028;
    }

    [[nodiscard]] std::optional<std::uint32_t> query_boot_memory() {
        if (!exec_ || exec_->state().phase != 8) return std::nullopt;
        const auto code = memory_.read_linear_range(0x13022, 38);
        if (!code || to_hex(sha256(*code)) !=
            "b7bccd8899f89e7ea0c7be1520e61c8dbbac2d55212d05774007a9682f69a810")
            return std::nullopt;
        auto policy = *exec_;
        auto memory = memory_;
        const auto fast = policy.avail_memory(0x13028, -0xd8,
            policy.state().resources.exec_base, 4);
        if (!fast) return std::nullopt;
        if (!fast->zero_flag) {
            const auto chip = policy.avail_memory(0x13034, -0xd8,
                policy.state().resources.exec_base, 2);
            if (!chip) return std::nullopt;
            // CMP.L / BLT is signed.
            if (!(chip->d0 & 0x80000000U) && chip->d0 >= 0x80000U
                && !memory.apply({"eon-bootstrap-display-budget", true, {{1,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, 0x12ff4},
                    MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
                    0x8ab00}}}).accepted) return std::nullopt;
        }
        policy.finish_memory_query();
        memory_ = std::move(memory);
        exec_ = std::move(policy);
        return 0x13058;
    }

    // Execute the local caller's InitBitMap and plane stores while the boot
    // image is resident. The graphics token comes from the same Exec policy.
    [[nodiscard]] std::optional<DeuterosAmigaBootInitBitMapEonResult> initialize_boot_bitmap() {
        if (!exec_ || exec_->state().phase != 11) return std::nullopt;
        auto policy = *exec_;
        auto memory = memory_;
        const auto& resources = policy.state().resources;
        const auto result = initialize_deuteros_amiga_boot_bitmap_eon(
            resources.generation, resources.graphics_library_token, memory);
        if (!result.accepted || !policy.finish_boot_bitmap()) return std::nullopt;
        memory_ = std::move(memory);
        exec_ = std::move(policy);
        boot_bitmap_ = result;
        return result;
    }

    [[nodiscard]] std::optional<DeuterosAmigaBootViewLinksEonResult> initialize_boot_view_links() {
        if (!exec_ || exec_->state().phase != 12 || !boot_bitmap_) return std::nullopt;
        auto policy = *exec_;
        auto memory = memory_;
        auto result = initialize_deuteros_amiga_boot_view_links_eon(*boot_bitmap_, memory);
        if (!result.accepted || !policy.finish_boot_view_links()) return std::nullopt;
        memory_ = std::move(memory);
        exec_ = std::move(policy);
        boot_view_ = result;
        return result;
    }

    [[nodiscard]] std::optional<DeuterosAmigaBootSecondViewEonResult> initialize_boot_second_view(
        std::string* error = nullptr) {
        const auto fail = [error](const std::string& message) -> std::optional<DeuterosAmigaBootSecondViewEonResult> {
            if (error) *error = message;
            return std::nullopt;
        };
        if (!exec_ || exec_->state().phase != 13 || !boot_view_) return fail("Second View boot phase is unavailable");
        auto policy = *exec_;
        auto memory = memory_;
        const auto services = prepare_deuteros_amiga_boot_graphics_policy_eon(
            *boot_view_, policy.state().resources, memory);
        if (!services.accepted) return fail(services.error);
        auto result = prepare_deuteros_amiga_boot_second_view_eon(*boot_view_,
            policy.state().resources.graphics_library_token, services.returns, memory);
        if (!result.accepted) return fail(result.error);
        const auto applied = memory.apply(result.effects);
        if (!applied.accepted) return fail(applied.error);
        if (!policy.finish_boot_second_view()) return fail("Second View boot phase did not advance");
        memory_ = std::move(memory);
        exec_ = std::move(policy);
        return result;
    }

private:
    NativeRuntimeMemory memory_;
    std::optional<DeuterosAmigaBootstrapExecPolicy> exec_;
    bool advanced_ = false;
    std::optional<DeuterosAmigaBootInitBitMapEonResult> boot_bitmap_;
    std::optional<DeuterosAmigaBootViewLinksEonResult> boot_view_;
};

} // namespace eon
