#include "data/atari_st_stx.hpp"
#include "data/zip_archive.hpp"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>
#include <zlib.h>

namespace {
using Bytes = std::vector<std::uint8_t>;

void put16(Bytes& b, std::size_t p, std::uint16_t v) {
    b.at(p) = static_cast<std::uint8_t>(v);
    b.at(p + 1) = static_cast<std::uint8_t>(v >> 8U);
}
void put32(Bytes& b, std::size_t p, std::uint32_t v) {
    put16(b, p, static_cast<std::uint16_t>(v));
    put16(b, p + 2, static_cast<std::uint16_t>(v >> 16U));
}
void require(bool condition, const char* message) {
    if (!condition) throw std::logic_error(message);
}

// One stored entry containing synthetic bytes.
Bytes zip_fixture() {
    constexpr std::uint8_t payload[] = {1, 2, 3, 4};
    Bytes b(31 + sizeof(payload) + 47 + 22);
    const auto crc = static_cast<std::uint32_t>(::crc32(0, payload, sizeof(payload)));
    put32(b, 0, 0x04034b50); put16(b, 4, 20);
    put32(b, 14, crc); put32(b, 18, 4); put32(b, 22, 4);
    put16(b, 26, 1); b[30] = 'a';
    std::copy(std::begin(payload), std::end(payload), b.begin() + 31);
    constexpr std::size_t central = 35, end = central + 47;
    put32(b, central, 0x02014b50); put16(b, central + 4, 20);
    put16(b, central + 6, 20); put32(b, central + 16, crc);
    put32(b, central + 20, 4); put32(b, central + 24, 4);
    put16(b, central + 28, 1); b[central + 46] = 'a';
    put32(b, end, 0x06054b50); put16(b, end + 8, 1);
    put16(b, end + 10, 1); put32(b, end + 12, 47); put32(b, end + 16, central);
    return b;
}

// Raw DEFLATE with one final uncompressed block, followed by a signed
// classic data descriptor. The block is independent of zlib encoder versions.
Bytes deflate_zip_fixture() {
    auto b = zip_fixture();
    constexpr std::uint8_t deflate[] = {0x01, 0x04, 0x00, 0xfb, 0xff, 1, 2, 3, 4};
    constexpr std::size_t old_central = 35;
    b.erase(b.begin() + 31, b.begin() + old_central);
    b.insert(b.begin() + 31, std::begin(deflate), std::end(deflate));
    const auto crc = static_cast<std::uint32_t>(::crc32(0, deflate + 5, 4));
    Bytes descriptor(16);
    put32(descriptor, 0, 0x08074b50); put32(descriptor, 4, crc);
    put32(descriptor, 8, sizeof(deflate)); put32(descriptor, 12, 4);
    b.insert(b.begin() + 40, descriptor.begin(), descriptor.end());
    constexpr std::size_t central = 56, end = central + 47;
    put16(b, 6, 8); put16(b, 8, 8);
    put32(b, 14, 0); put32(b, 18, 0); put32(b, 22, 0);
    put16(b, central + 8, 8); put16(b, central + 10, 8);
    put32(b, central + 20, sizeof(deflate));
    put32(b, end + 16, central);
    return b;
}

Bytes deflate_payload_fixture(const Bytes& payload) {
    z_stream stream{};
    require(deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED, -MAX_WBITS,
        8, Z_DEFAULT_STRATEGY) == Z_OK, "Cannot initialise fixture compressor");
    Bytes compressed(deflateBound(&stream, static_cast<uLong>(payload.size())));
    stream.next_in = const_cast<Bytef*>(payload.data());
    stream.avail_in = static_cast<uInt>(payload.size());
    stream.next_out = compressed.data();
    stream.avail_out = static_cast<uInt>(compressed.size());
    const auto result = deflate(&stream, Z_FINISH);
    const auto compressed_size = stream.total_out;
    deflateEnd(&stream);
    require(result == Z_STREAM_END, "Cannot compress fixture");
    compressed.resize(compressed_size);
    const auto crc = static_cast<std::uint32_t>(::crc32(0, payload.data(),
        static_cast<uInt>(payload.size())));
    auto b = deflate_zip_fixture();
    b.erase(b.begin() + 31, b.begin() + 56);
    b.insert(b.begin() + 31, compressed.begin(), compressed.end());
    Bytes descriptor(16);
    put32(descriptor, 0, 0x08074b50); put32(descriptor, 4, crc);
    put32(descriptor, 8, static_cast<std::uint32_t>(compressed.size()));
    put32(descriptor, 12, static_cast<std::uint32_t>(payload.size()));
    b.insert(b.begin() + static_cast<std::ptrdiff_t>(31 + compressed.size()),
        descriptor.begin(), descriptor.end());
    const auto central = 31 + compressed.size() + 16;
    put32(b, central + 16, crc);
    put32(b, central + 20, static_cast<std::uint32_t>(compressed.size()));
    put32(b, central + 24, static_cast<std::uint32_t>(payload.size()));
    put32(b, central + 47 + 16, static_cast<std::uint32_t>(central));
    return b;
}

// One track with one 128-byte physical sector.
Bytes stx_fixture() {
    Bytes b(16 + 16 + 16 + 128);
    b[0] = 'R'; b[1] = 'S'; b[2] = 'Y';
    put16(b, 4, 3); b[10] = 1;
    put32(b, 16, 16 + 16 + 128); put16(b, 24, 1);
    b[42] = 1;
    for (std::size_t i = 48; i < b.size(); ++i) b[i] = static_cast<std::uint8_t>(i);
    return b;
}

// Fixed xorshift32 sequence, independent of standard library implementations.
struct Random {
    std::uint32_t state = 0x6d2b79f5U;
    std::uint32_t next() {
        state ^= state << 13U; state ^= state >> 17U; state ^= state << 5U;
        return state;
    }
};

Bytes mutate(Bytes b, Random& rng) {
    switch (rng.next() % 5U) {
    case 0:
        b.resize(rng.next() % (b.size() + 1U));
        break;
    case 1: {
        const auto offset = rng.next() % (b.size() + 1U);
        const auto count = 1U + rng.next() % 8U;
        const auto value = static_cast<std::uint8_t>(rng.next());
        b.insert(b.begin() + static_cast<std::ptrdiff_t>(offset), count, value);
        break;
    }
    default: {
        const auto count = 1U + rng.next() % 5U;
        for (std::uint32_t i = 0; i < count; ++i) {
            const auto offset = rng.next() % b.size();
            b[offset] ^= static_cast<std::uint8_t>(1U + rng.next() % 255U);
        }
        break;
    }
    }
    return b;
}

bool check_zip(const Bytes& b) {
    try {
        const eon::ZipArchive archive(b);
        for (const auto& entry : archive.entries()) {
            // Mutation may advertise a large deflated output. Never allocate
            // it in this structural stress test.
            if (entry.uncompressed_size > 4096 || entry.compressed_size > 4096) continue;
            try { static_cast<void>(archive.extract(entry)); }
            catch (const std::runtime_error&) {} // CRC or unsupported method
        }
        return true;
    } catch (const std::runtime_error&) { return false; }
}

bool check_stx(const Bytes& b) {
    try {
        const eon::AtariStStxPhysicalDisk disk(b);
        for (const auto& s : disk.sectors()) {
            const auto payload = disk.sector(s.track, s.side, s.id);
            require(payload.size() == s.payload_size, "STX sector size mismatch");
            require(s.payload_offset <= b.size() && payload.size() <= b.size() - s.payload_offset,
                "STX sector outside input");
            require(std::equal(payload.begin(), payload.end(), b.begin() +
                static_cast<std::ptrdiff_t>(s.payload_offset)), "STX payload mismatch");
        }
        return true;
    } catch (const std::runtime_error&) { return false; }
}
} // namespace

int main(int argc, char** argv) {
    std::uint32_t iterations = 2000;
    std::uint32_t seed = 0x6d2b79f5U;
    if (argc > 3) return 2;
    if (argc >= 2) {
        const std::string_view arg(argv[1]);
        const auto [end, error] = std::from_chars(arg.data(), arg.data() + arg.size(), iterations);
        if (error != std::errc{} || end != arg.data() + arg.size()
            || iterations == 0 || iterations > 100000000U) {
            std::cerr << "Iterations must be between 1 and 100000000\n";
            return 2;
        }
    }
    if (argc == 3) {
        const std::string_view arg(argv[2]);
        const auto [end, error] = std::from_chars(arg.data(), arg.data() + arg.size(), seed);
        if (error != std::errc{} || end != arg.data() + arg.size() || seed == 0) {
            std::cerr << "Seed must be a nonzero uint32 decimal value\n";
            return 2;
        }
    }
    try {
        const auto zip = zip_fixture(), deflated = deflate_zip_fixture(), stx = stx_fixture();
        const eon::ZipArchive archive(zip);
        require(archive.entries().size() == 1
            && archive.extract(archive.entries().front()) == Bytes({1, 2, 3, 4}), "Invalid ZIP fixture");
        const eon::ZipArchive deflate_archive(deflated);
        require(deflate_archive.entries().size() == 1
            && deflate_archive.entries().front().method == 8
            && deflate_archive.extract(deflate_archive.entries().front()) == Bytes({1, 2, 3, 4}),
            "Invalid DEFLATE ZIP fixture");
        Bytes large_payload(40000);
        for (std::size_t i = 0; i < large_payload.size(); ++i)
            large_payload[i] = static_cast<std::uint8_t>(i * 17U + i / 251U);
        const auto large_zip = deflate_payload_fixture(large_payload);
        const eon::ZipArchive large_archive(large_zip);
        require(large_archive.extract(large_archive.entries().front()) == large_payload,
            "Multi-chunk DEFLATE output differs");
        const auto empty_zip = deflate_payload_fixture({});
        const eon::ZipArchive empty_archive(empty_zip);
        require(empty_archive.extract(empty_archive.entries().front()).empty(),
            "Empty DEFLATE output differs");
        auto undersized = deflated;
        put32(undersized, 52, 2);
        put32(undersized, 56 + 24, 2);
        const eon::ZipArchive undersized_archive(undersized);
        bool truncated = false;
        try { static_cast<void>(undersized_archive.extract(undersized_archive.entries().front())); }
        catch (const std::runtime_error&) { truncated = true; }
        require(truncated, "Undersized DEFLATE output was accepted");
        // A tiny stream claiming the maximum output must fail without
        // allocating that advertised size up front.
        auto oversized = deflated;
        put32(oversized, 52, 256U * 1024U * 1024U);
        put32(oversized, 56 + 24, 256U * 1024U * 1024U);
        const eon::ZipArchive oversized_archive(oversized);
        bool rejected = false;
        try { static_cast<void>(oversized_archive.extract(oversized_archive.entries().front())); }
        catch (const std::runtime_error&) { rejected = true; }
        require(rejected, "Oversized DEFLATE output was accepted");
        const eon::AtariStStxPhysicalDisk disk(stx);
        require(disk.track_count() == 1 && disk.sectors().size() == 1
            && disk.sector(0, 0, 1).size() == 128, "Invalid STX fixture");
        auto bad_zip = zip, bad_stx = stx;
        bad_zip.back() = 1; bad_stx[0] = 0;
        require(!check_zip(bad_zip) && !check_stx(bad_stx), "Malformed fixture accepted");
        Random rng{seed};
        std::size_t zip_accepted = 0, deflate_accepted = 0, stx_accepted = 0;
        for (std::uint32_t i = 0; i < iterations; ++i) {
            zip_accepted += check_zip(mutate(zip, rng));
            deflate_accepted += check_zip(mutate(deflated, rng));
            stx_accepted += check_stx(mutate(stx, rng));
        }
        std::cout << "iterations=" << iterations << " seed=" << seed << " zip_accepted=" << zip_accepted
                  << " deflate_accepted=" << deflate_accepted
                  << " stx_accepted=" << stx_accepted << '\n';
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
