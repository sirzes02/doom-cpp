find_package(Catch2 3 CONFIG REQUIRED)
include(Catch)

file(GLOB_RECURSE TEST_SRC CONFIGURE_DEPENDS *.cc)

add_executable(doom_test ${TEST_SRC})
target_link_libraries(doom_test PRIVATE doom_core Catch2::Catch2WithMain)
target_compile_options(doom_test PRIVATE ${DOOM_WARNING_FLAGS})

# Every TEST_CASE is a CTest test of its own
catch_discover_tests(doom_test)
