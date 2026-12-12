find_package(Catch2 3 CONFIG REQUIRED)
include(Catch)

file(GLOB_RECURSE TEST_SRC CONFIGURE_DEPENDS *.cc)

add_executable(doom_test ${TEST_SRC})
target_include_directories(doom_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(doom_test PRIVATE doom_core Catch2::Catch2WithMain)
target_compile_options(doom_test PRIVATE ${DOOM_WARNING_FLAGS})

# Every TEST_CASE is a CTest test of its own. PRE_TEST lists them when ctest runs, with the environment of its preset:
# Homebrew's Catch2 is not built with ASan, so vectors shared with it give false container-overflow reports, which the
# sanitize preset turns off (ASAN_OPTIONS in CMakePresets.json).
catch_discover_tests(doom_test DISCOVERY_MODE PRE_TEST)
