#include "engine/millennium_dos_video_function_nineteen_eon_compatibility.hpp"

#include "data/millennium_dos_video_driver.hpp"
#include "data/sha256.hpp"

namespace eon {
namespace {

constexpr std::string_view ega_driver_sha256 =
    "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a";
constexpr std::string_view title_sha256 =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr std::string_view dispatcher_sha256 =
    "a7d507882cf6bfe5b51db64b2dfb3ea8dd66f9d032b52622af2edac0a5ba81aa";
constexpr std::string_view table_entry_sha256 =
    "443b6f5c7c7688b177851fac2b3fca8e27b16bc36a28b3d20c7967c26be2e3bf";
constexpr std::string_view handler_sha256 =
    "ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e";
constexpr std::string_view caller_sha256 =
    "d17cc200504c832c3062e1c6951c753a8819c0fd1255b7273c28b3fcf1f3e363";

bool matches_hash(const std::span<const std::uint8_t> bytes,
    const std::size_t offset, const std::size_t size,
    const std::string_view expected) {
    return offset <= bytes.size() && size <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, size))) == expected;
}

std::uint16_t little16(const std::span<const std::uint8_t> bytes,
    const std::size_t offset) {
    return static_cast<std::uint16_t>(bytes[offset]
        | (static_cast<std::uint16_t>(bytes[offset + 1U]) << 8U));
}

} // namespace

MillenniumDosVideoFunctionNineteenEonResult
MillenniumDosVideoFunctionNineteenEonCompatibilityService::execute(
    const std::span<const std::uint8_t> exact_driver_bytes,
    const std::span<const std::uint8_t> exact_title_bytes,
    const MillenniumDosVideoDriverEonCheckpoint& driver,
    const std::uint64_t expected_generation, const std::uint16_t title_segment,
    const std::uint16_t interrupt_address, const std::uint16_t request_ax,
    const std::uint16_t request_record_segment,
    const std::uint16_t request_record_offset,
    const std::uint16_t title_call_address) const {
    MillenniumDosVideoFunctionNineteenEonResult result;
    auto& out = result.checkpoint;
    out.generation = expected_generation;
    out.driver_kind = driver.driver_kind;
    out.driver_provenance = driver.provenance;
    out.driver_segment = driver.load_segment;
    out.dispatcher_sha256 = std::string(dispatcher_sha256);
    out.table_entry_sha256 = std::string(table_entry_sha256);
    out.handler_sha256 = std::string(handler_sha256);
    out.title_caller_sha256 = std::string(caller_sha256);

    const auto fail = [&](const char* message) {
        result.error = message;
        return result;
    };
    if (expected_generation == 0 || title_segment == 0
        || driver.driver_kind != MillenniumDosVideoDriverKind::ega640
        || (driver.provenance != MillenniumDosVideoDriverEonProvenance::eon_explicit_profile_preference
            && driver.provenance != MillenniumDosVideoDriverEonProvenance::eon_default_ega640)
        || !driver.exact_leaf_hash_admitted || !driver.driver_bytes_loaded
        || !driver.eon_owned_vector_installed || driver.load_segment == 0
        || driver.vector_segment != driver.load_segment
        || driver.admitted_byte_count != exact_driver_bytes.size()
        || to_hex(sha256(exact_driver_bytes)) != ega_driver_sha256
        || exact_title_bytes.size() != 7022
        || to_hex(sha256(exact_title_bytes)) != title_sha256
        || interrupt_address != out.interrupt_address || request_ax != out.request_ax
        || request_record_segment != title_segment
        || request_record_offset != out.request_record_offset
        || title_call_address != out.title_call_address) {
        return fail("Eon function-$0019 continuation is detached from the exact EGA title request");
    }

    if (!matches_hash(exact_driver_bytes, 0, 0x13, dispatcher_sha256)
        || !matches_hash(exact_driver_bytes, out.dispatcher_table_entry_address,
            2, table_entry_sha256)
        || !matches_hash(exact_driver_bytes, out.handler_address, 1, handler_sha256)) {
        return fail("EGA function-$0019 dispatcher, table entry, or RET identity changed");
    }
    try {
        const auto profile = parse_millennium_dos_video_driver(exact_driver_bytes,
            MillenniumDosVideoDriverKind::ega640);
        if (profile.function_nineteen_address != out.handler_address
            || profile.function_nineteen_table_entry_address
                != out.dispatcher_table_entry_address
            || little16(exact_driver_bytes, out.dispatcher_table_entry_address)
                != out.handler_address) {
            return fail("EGA function-$0019 table no longer selects its RET handler");
        }
    } catch (...) {
        return fail("EGA function-$0019 driver profile was not admitted");
    }
    if (!matches_hash(exact_title_bytes, 0x0ef3, 16, caller_sha256))
        return fail("TITLES.EXE function-$0019 caller identity changed");

    out.exact_title_admitted = true;
    out.exact_driver_admitted = true;
    out.handler_is_noop_ret = true;
    out.stack_call_ret_iret_balanced = true;
    out.eon_noop_continuation = true;
    out.original_result_observed = false;
    out.observer_api_advanced = false;
    result.accepted = true;
    return result;
}

} // namespace eon
