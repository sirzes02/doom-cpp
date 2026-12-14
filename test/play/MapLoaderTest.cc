#include "play/MapLoader.h"

#include <stdexcept>
#include <string_view>
#include <utility>

#include <catch2/catch_test_macros.hpp>

#include "math/Angle.h"
#include "math/Fixed.h"
#include "support/MakeMap.h"
#include "wad/WadFile.h"

using doom::math::Fixed;
using doom::play::loadMap;
using doom::testsupport::makeTwoRooms;
using doom::wad::WadFile;

TEST_CASE("loadMap reads sectors and sides", "[play]") {
    const auto map = loadMap(WadFile(makeTwoRooms()), "E1M1");
    REQUIRE(map.sectors.size() == 2);
    CHECK(map.sectors[1].floorHeight == Fixed::fromInt(8));
    CHECK(map.sectors[1].ceilingHeight == Fixed::fromInt(72));
    CHECK(map.sectors[1].floorPicture == "NUKAGE1");
    CHECK(map.sectors[1].ceilingPicture == "F_SKY1");
    CHECK(map.sectors[1].lightLevel == 255);
    CHECK(map.sectors[1].special == 7);
    CHECK(map.sectors[1].tag == 5);

    REQUIRE(map.sides.size() == 4);
    CHECK(map.sides[1].topTexture == "-");
    CHECK(map.sides[1].bottomTexture == "STEP1");
    CHECK(map.sides[3].middleTexture == "BROWN1");
    CHECK(map.sides[3].textureOffset == Fixed::fromInt(16));
    CHECK(map.sides[3].rowOffset == Fixed::fromInt(-8));
    CHECK(map.sides[3].sector == &map.sectors[1]);
}

TEST_CASE("loadMap joins lines and segs with their sides and sectors", "[play]") {
    const auto map = loadMap(WadFile(makeTwoRooms()), "E1M1");
    const auto& wall = map.lines[0];
    CHECK(wall.end == &map.vertexes[1]);
    CHECK(wall.front->middleTexture == "STARTAN3");
    CHECK(wall.back == nullptr);
    CHECK(map.lines[1].back == &map.sides[2]);
    CHECK(map.lines[2].special == 11);

    CHECK(map.segs[0].frontSector->floorPicture == "FLOOR4_8");
    CHECK(map.segs[0].backSector == nullptr);
    CHECK(map.segs[0].angle == doom::math::kAngle90);
    CHECK(map.segs[1].angle == doom::math::kAngle270);
    // The step, from the second room
    CHECK(map.segs[2].side == &map.sides[2]);
    CHECK(map.segs[2].line == &map.lines[1]);
    CHECK(map.segs[2].frontSector == &map.sectors[1]);
    CHECK(map.segs[2].backSector->floorPicture == "FLOOR4_8");
}

TEST_CASE("loadMap tells each sector its lines", "[play]") {
    const auto map = loadMap(WadFile(makeTwoRooms()), "E1M1");
    REQUIRE(map.sectors[0].lines.size() == 2);
    CHECK(map.sectors[0].lines[0] == &map.lines.front());
    CHECK(map.sectors[0].lines[1] == &map.lines[1]); // the step is in both
    REQUIRE(map.sectors[1].lines.size() == 2);
    CHECK(map.sectors[1].lines[0] == &map.lines[1]);
    CHECK(map.sectors[1].lines[1] == &map.lines[2]);
}

TEST_CASE("Map finds the sector of a point, also after moving the map", "[play]") {
    auto loaded = loadMap(WadFile(makeTwoRooms()), "E1M1");
    const auto map = std::move(loaded);
    CHECK(map.sectorAt(Fixed::fromInt(32), Fixed::fromInt(32)).floorPicture == "FLOOR4_8");
    CHECK(map.sectorAt(Fixed::fromInt(96), Fixed::fromInt(32)).floorPicture == "NUKAGE1");
    REQUIRE(map.subSectors[1].segs.size() == 2);
    CHECK(map.subSectors[1].segs.data() == &map.segs[2]);
}

TEST_CASE("loadMap rejects a map that uses pieces it does not have", "[play]") {
    for (const std::string_view emptied : {"VERTEXES", "SECTORS", "SIDEDEFS", "LINEDEFS", "SEGS"}) {
        CAPTURE(emptied);
        CHECK_THROWS_AS(loadMap(WadFile(makeTwoRooms(emptied)), "E1M1"), std::runtime_error);
    }
}
