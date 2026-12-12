#include "wad/ByteOrder.h"

#include <array>
#include <cstddef>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>

using doom::wad::readInt16;
using doom::wad::readInt32;

namespace {

constexpr std::array kData = {std::byte{0x34}, std::byte{0x12}, std::byte{0xfe},
                              std::byte{0xff}, std::byte{0xff}, std::byte{0xff}};

} // namespace

TEST_CASE("readInt16 and readInt32 read the lowest byte first", "[wad]") {
    CHECK(readInt16(kData, 0) == 0x1234);
    CHECK(readInt32(kData, 0) == static_cast<int>(0xfffe1234));
}

TEST_CASE("readInt16 and readInt32 keep the sign", "[wad]") {
    CHECK(readInt16(kData, 2) == -2);
    CHECK(readInt32(kData, 2) == -2);
}

TEST_CASE("readInt16 and readInt32 reject numbers outside the data", "[wad]") {
    CHECK_THROWS_AS(readInt16(kData, 5), std::out_of_range);
    CHECK_THROWS_AS(readInt32(kData, 3), std::out_of_range);
    CHECK_THROWS_AS(readInt32(kData, 100), std::out_of_range);
}
