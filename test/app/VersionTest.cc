#include "app/Version.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("versionText splits the version like the original banner", "[app]") {
    CHECK(doom::app::versionText() == "1.10");
}
