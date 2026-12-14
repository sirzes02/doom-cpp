#pragma once

#include <cstddef>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "support/MakeWad.h"

namespace doom::testsupport {

// Numbers of 2 bytes, lowest byte first
inline std::string numbers(std::initializer_list<int> values) {
    std::string bytes;
    for (const int value : values) {
        bytes.push_back(static_cast<char>(value & 0xff));
        bytes.push_back(static_cast<char>((value >> 8) & 0xff));
    }
    return bytes;
}

// A name of 8 characters, filled with zeros
inline std::string name(std::string_view text) {
    std::string bytes(text);
    bytes.resize(8);
    return bytes;
}

// A WAD with the map E1M1: two rooms of 64x64 side by side, joined by a step of 8. Only with the walls the tests need:
//
//   1---2---4     line 0 goes from 0 to 1, line 1 from 2 to 3 (the step) and line 2 from 4 to 5
//   | 0 | 1 |     the numbers inside are the sectors, and also the subsectors
//   0---3---5
//
// The lump called `emptied` has nothing in it.
inline std::vector<std::byte> makeTwoRooms(std::string_view emptied = "") {
    const std::string none = name("-");
    const std::string things = numbers({32, 16, 90, 1, 7});
    const std::string lines =
        numbers({0, 1, 1, 0, 0, 0, -1}) + numbers({2, 3, 4, 0, 0, 1, 2}) + numbers({4, 5, 1, 11, 5, 3, -1});
    const std::string sides = numbers({0, 0}) + none + none + name("STARTAN3") + numbers({0}) + // the first room
                              numbers({0, 0}) + none + name("STEP1") + none + numbers({0}) +    // the step
                              numbers({0, 0}) + none + none + none + numbers({1}) +             // the step, from behind
                              numbers({16, -8}) + none + none + name("BROWN1") + numbers({1});  // the second room
    const std::string vertexes = numbers({0, 0, 0, 64, 64, 64, 64, 0, 128, 64, 128, 0});
    const std::string segs = numbers({0, 1, 0x4000, 0, 0, 0}) + numbers({2, 3, -0x4000, 1, 0, 0}) +
                             numbers({3, 2, 0x4000, 1, 1, 0}) + numbers({4, 5, -0x4000, 2, 0, 0});
    const std::string subSectors = numbers({2, 0, 2, 2});
    const std::string nodes = numbers({64, 0, 0, 64, 64, 0, 64, 128, 64, 0, 0, 64, 0x8001, 0x8000});
    const std::string sectors = numbers({0, 128}) + name("FLOOR4_8") + name("CEIL3_5") + numbers({160, 0, 0}) +
                                numbers({8, 72}) + name("FLAT14") + name("F_SKY1") + numbers({255, 7, 5});

    // Two blocks from (-8, -8): the lists start at the positions 6 and 10, with a 0 and until a -1
    const std::string blockMap = numbers({-8, -8, 2, 1, 6, 10, 0, 0, 1, -1, 0, 2, -1});

    std::vector<std::pair<std::string_view, std::string_view>> lumps = {
        {"E1M1", ""},           {"THINGS", things}, {"LINEDEFS", lines},      {"SIDEDEFS", sides},
        {"VERTEXES", vertexes}, {"SEGS", segs},     {"SSECTORS", subSectors}, {"NODES", nodes},
        {"SECTORS", sectors},   {"REJECT", ""},     {"BLOCKMAP", blockMap},
    };
    for (auto& [lump, contents] : lumps) {
        if (lump == emptied) {
            contents = "";
        }
    }
    return makeWad(lumps);
}

} // namespace doom::testsupport
