#pragma once

#include "engine/deuteros_amiga_turn_post_status_eon.hpp"

namespace eon {

struct DeuterosTurnPostFinalStatusEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t stop_before_address = 0;
};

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
    if (*first >= 15) return finish(0x36858);
    if (!matches(next, 0x38a56, 0xc, "fbea4c26ff7d8e6a3ca3c4c8b1fa9db0f990d082b223a933c6b420bffc68f564")
        || !matches(next, 0x38cbc, 0xc, "bcf6d17cabdc86a1ab772c15a37b6d7adff6d56e13e561ab84276c5239c80430"))
        return reject("Deuteros post-status counter source differs");
    const auto counter = read(next, 0x1bf32, 2);
    if (!counter) return reject("Deuteros post-status counter is unowned");
    if ((*counter >> 8U) >= 2) return finish(0x38a64);
    if (*counter >= 2) return finish(0x38cc8);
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
            if (*mode == *prior) return finish(0x37848);
            if (*mode >= 8) return finish(0x37830);
            if (!matches(next, 0x37800, 8, "ba4355ee3157626758c57f5bf1a5579801e81624568b18781e40d31cead753e5"))
                return reject("Deuteros post-status mode table source differs");
            const auto period = read(next, 0x37800U + *mode, 1);
            if (!period || !put(0x1c394, Width::byte, *mode) || !put(0x1c392, Width::byte, *period))
                return reject("Deuteros post-status mode update failed");
        }
    }
    return finish(0x35e02);
}

} // namespace eon
