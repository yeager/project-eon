#pragma once

#include "engine/deuteros_amiga_turn_post_status_eon.hpp"
#include "engine/deuteros_amiga_turn_post_timer_eon.hpp"

namespace eon {

struct DeuterosTurnPostFinalStatusEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t stop_before_address = 0;
};

// Continue after the timer service without repeating resource production or timers.
[[nodiscard]] inline DeuterosTurnPostFinalStatusEon resume_deuteros_turn_post_timer_suffix(
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosTurnPostFinalStatusEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    auto next = memory;
    const auto finish = [&](std::uint32_t stop) {
        result.accepted = true; result.stop_before_address = stop; memory = std::move(next); return result;
    };
    const auto put = [&](std::uint32_t at, Width width, std::uint32_t value) {
        return next.apply({"deuteros-post-suffix-" + std::to_string(next.revision()) + "-" + std::to_string(at),
            true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted;
    };
    if (!matches(next, 0x21140, 0xe, "3dadcc3f054e7d4c8dfa2628a74c72d7e76207d99d2f3f47b64df75ed1a4be7e")
        || !matches(next, 0x21166, 0xc, "2edf3a10ed536c0ebf0bd1e53783bf7a9c214426e149c886455606e8f80ba9da"))
        return reject("Deuteros post-status pointer source differs");
    const auto pointer = read(next, 0x21130, 4);
    if (!pointer) return reject("Deuteros post-status pointer is unowned");
    if (*pointer) {
        const auto current = read(next, 0x19d1e, 4);
        if (!current) return reject("Deuteros post-status comparison is unowned");
        if (*pointer == *current) return finish(0x21150);
    }
    if (!put(0x21130, Width::longword, 0)) return reject("Deuteros post-status pointer clear failed");
    if (!matches(next, 0x39a0c, 0xa, "e6f241da53f9c3725b7d2d0b57e10db3f8f45bb165d42cb9e70902f1617d553a"))
        return reject("Deuteros post-status flag source differs");
    const auto flag = read(next, 0x1c372, 1);
    if (!flag) return reject("Deuteros post-status flag is unowned");
    if (*flag) return finish(0x39a16);
    if (!matches(next, 0x37808, 0x18, "5702d91590a56e5ff3dfdb40ada39e9f97ce9739bd62c530b55f85c0125a91c5"))
        return reject("Deuteros post-status mode source differs");
    const auto busy = read(next, 0x38cba, 1), delay = read(next, 0x1c392, 1);
    if (!busy || !delay) return reject("Deuteros post-status mode state is unowned");
    if (!*busy) {
        if (*delay) {
            if (!put(0x1c392, Width::byte, *delay - 1U)) return reject("Deuteros post-status delay failed");
        } else {
            if (!matches(next, 0x37820, 0x28, "5c3bbc97173545aa29a46cb3adc70d303e6e5c48c8a8621ab69d05888fb496ff"))
                return reject("Deuteros post-status mode table source differs");
            const auto mode = read(next, 0x1c370, 1), prior = read(next, 0x1c394, 1);
            if (!mode || !prior) return reject("Deuteros post-status mode is unowned");
            if (*mode == *prior) {
                if (*mode != 0) return finish(0x37848);
                if (!matches(next, 0x37848, 0x50, "224f86149bc00343f52d55ef1788aace05bfcedf84c8d478567fd046d7b6f352"))
                    return reject("Deuteros post-status mode return source differs");
            } else {
                if (*mode >= 8) return finish(0x37830);
                if (!matches(next, 0x37800, 8, "ba4355ee3157626758c57f5bf1a5579801e81624568b18781e40d31cead753e5"))
                    return reject("Deuteros post-status mode table source differs");
                const auto period = read(next, 0x37800U + *mode, 1);
                if (!period || !put(0x1c394, Width::byte, *mode) || !put(0x1c392, Width::byte, *period))
                    return reject("Deuteros post-status mode update failed");
                if (*mode == 0) {
                    if (!matches(next, 0x37848, 0x50, "224f86149bc00343f52d55ef1788aace05bfcedf84c8d478567fd046d7b6f352"))
                        return reject("Deuteros post-status mode return source differs");
                } else return finish(0x37848);
            }
        }
    }
    return finish(0x35e02);
}

// After the final empty scan, admit only the local return branches of the
// calls at $23d02. Active services remain explicit call boundaries.
[[nodiscard]] inline DeuterosTurnPostFinalStatusEon advance_deuteros_turn_post_final_status(
    const DeuterosTurnFinalStatusScanEon& scan, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosTurnPostFinalStatusEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!scan.accepted || scan.original_execution_observed || scan.record_found || scan.index != 16
        || scan.record_address != 0x1be86 || scan.stop_before_address != 0x23af6
        || !matches(memory, 0x23af6, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(memory, 0x23cfe, 0x30, "26a8ea207f3d25e8c1d12b6c385402042e4f8ad43a11f9063dd6cbe4c2920584"))
        return reject("Deuteros final status return lacks its owned caller or source");
    for (unsigned i = 0; i < 16; ++i)
        if (read(memory, 0x1bc69U + i * 0x22U, 1) != 0)
            return reject("Deuteros final status return no longer has an empty scan");
    auto next = memory;
    const auto finish = [&](std::uint32_t stop) {
        result.accepted = true; result.stop_before_address = stop; memory = std::move(next); return result;
    };
    const auto put = [&](std::uint32_t at, Width width, std::uint32_t value) {
        return next.apply({"deuteros-post-final-" + std::to_string(next.revision()) + "-" + std::to_string(at),
            true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value}}}).accepted;
    };
    if (!matches(next, 0x3684a, 0xe, "779b6449b9bac70315f56bb41b15e4a01297f4a26162c264acb137be028e121d"))
        return reject("Deuteros first post-status source differs");
    const auto first = read(next, 0x1a354, 2);
    if (!first) return reject("Deuteros first post-status state is unowned");
    if (*first >= 15) {
        if (!matches(next, 0x36858, 0x122, "7cf2b5e7bf70c540fe604eb04d87e80014397bad2243484259099b491272aaf0"))
            return reject("Deuteros resource production source differs");
        const auto phase = read(next, 0x36848, 1);
        if (!phase) return reject("Deuteros resource production phase is unowned");
        const auto tick = (*phase + 1U) & 0xffU;
        const bool extra = ((*first - 15U) & 0xffU) != 0;
        NativeRuntimeEffectBatch batch{"deuteros-resource-production-" + std::to_string(next.revision()), true, {}};
        const auto add = [&batch](std::uint32_t at, Width width, std::uint32_t value) {
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
                NativeRuntimeByteOrder::big_endian, value});
        };
        add(0x36848, Width::byte, tick);
        const auto produce = [&](std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                 std::uint32_t cost, std::uint32_t gain, std::uint32_t limit) {
            const auto x = read(next, a, 2), y = read(next, b, 2), stock = read(next, c, 2);
            if (!x || !y || !stock) return false;
            if (*x >= cost && *y >= cost && *stock < limit) {
                add(a, Width::word, *x - cost);
                add(b, Width::word, *y - cost);
                add(c, Width::word, *stock + gain);
            }
            return true;
        };
        if (!(tick & 1U)) {
            if (!produce(0x19d90, 0x19d94, 0x19da2, 2, 3, 50000)
                || (extra && !produce(0x19d92, 0x19d96, 0x19da4, 2, 2, 50000)))
                return reject("Deuteros Earth resource production is unowned");
        }
        for (unsigned i = 0; i < 49; ++i) {
            const auto base = 0x13810U + ((tick & 1U) ? 0xf6U : 0U) + i * 0x1ecU;
            const auto flag = read(next, base + 0xf1U, 1);
            if (!flag) return reject("Deuteros resource site flag is unowned");
            if (*flag & 0x80U) continue;
            const auto level = read(next, base + 0xeeU, 1);
            if (!level) return reject("Deuteros resource site level is unowned");
            if (*level < 8) continue;
            if (!produce(base + 0x42, base + 0x46, base + 0x54, 6, 8, 49994)
                || (extra && !produce(base + 0x44, base + 0x48, base + 0x56, 5, 5, 50000)))
                return reject("Deuteros resource site stock is unowned");
            const auto third = read(next, base + 0xf0U, 1);
            if (!third) return reject("Deuteros third resource flag is unowned");
            if (*third >= 3 && !produce(base + 0xb8, base + 0xbc, base + 0xca, 2, 3, 49999))
                return reject("Deuteros third resource stock is unowned");
        }
        if (!next.apply(batch).accepted) return reject("Deuteros resource production batch rejected");
    }
    if (!matches(next, 0x38a56, 0xc, "fbea4c26ff7d8e6a3ca3c4c8b1fa9db0f990d082b223a933c6b420bffc68f564")
        || !matches(next, 0x38cbc, 0xc, "bcf6d17cabdc86a1ab772c15a37b6d7adff6d56e13e561ab84276c5239c80430"))
        return reject("Deuteros post-status counter source differs");
    const auto counter = read(next, 0x1bf32, 2);
    if (!counter) return reject("Deuteros post-status counter is unowned");
    if ((*counter >> 8U) >= 2) return finish(0x38a64);
    if (*counter >= 2) {
        struct TimerCaller {
            bool accepted = true, original_execution_observed = false;
            std::uint32_t stop_before_address = 0x38cc8;
        };
        const auto timer = advance_deuteros_post_timer(TimerCaller{}, next);
        if (!timer.accepted) return reject(timer.error);
        if (timer.stop_before_address != 0x38cfe) return finish(timer.stop_before_address);
    }
    auto suffix = resume_deuteros_turn_post_timer_suffix(next);
    if (suffix.accepted) memory = std::move(next);
    return suffix;
}

} // namespace eon
