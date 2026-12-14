cmake_minimum_required(VERSION 3.25)
project(doom VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(DOOM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors (-Werror)" OFF)
option(DOOM_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(DOOM_COVERAGE "Instrument the build for code coverage (llvm-cov); see scripts/coverage.sh" OFF)

# Warnings for the project's own code. Beyond -Wall -Wextra -Wpedantic:
#   -Wshadow              a variable hides another one with the same name
#   -Wconversion          implicit conversions that can lose data (int64_t -> int, double -> int, ...)
#   -Wsign-conversion     implicit signed <-> unsigned conversions (int -> size_t, ...)
#   -Wnon-virtual-dtor    a class with virtual functions but no virtual destructor
#   -Wold-style-cast      C casts (int)x instead of static_cast<int>(x)
#   -Wimplicit-fallthrough a switch case falls into the next one without [[fallthrough]]
#   -Wnull-dereference    a pointer that can be null is dereferenced
set(DOOM_WARNING_FLAGS
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
    -Wsign-conversion
    -Wnon-virtual-dtor
    -Wold-style-cast
    -Wimplicit-fallthrough
    -Wnull-dereference)
if(DOOM_WARNINGS_AS_ERRORS)
    list(APPEND DOOM_WARNING_FLAGS -Werror)
endif()

# Must come before any target is defined: the sanitizers have to be in every object file and in the link.
if(DOOM_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

if(DOOM_COVERAGE)
    add_compile_options(-fprofile-instr-generate -fcoverage-mapping)
    add_link_options(-fprofile-instr-generate)
endif()

# Everything but main.cc, shared by the game and the tests. CONFIGURE_DEPENDS: a new file is picked up by the next build.
find_package(SDL3 3.4 CONFIG REQUIRED)

# The game without window, input or sound, shared by the program and the tests. CONFIGURE_DEPENDS: a new file is picked
# up by the next build.
file(GLOB_RECURSE DOOM_SRC CONFIGURE_DEPENDS src/*.cc)
list(FILTER DOOM_SRC EXCLUDE REGEX "/src/platform/")
add_library(doom_core STATIC ${DOOM_SRC})
target_include_directories(doom_core PUBLIC src)
target_compile_options(doom_core PRIVATE ${DOOM_WARNING_FLAGS})

# The only part that uses SDL
file(GLOB_RECURSE DOOM_PLATFORM_SRC CONFIGURE_DEPENDS src/platform/*.cc)
add_library(doom_platform STATIC ${DOOM_PLATFORM_SRC})
target_link_libraries(doom_platform PUBLIC doom_core PRIVATE SDL3::SDL3)
target_compile_options(doom_platform PRIVATE ${DOOM_WARNING_FLAGS})

add_executable(${PROJECT_NAME} main.cc)
target_link_libraries(${PROJECT_NAME} PRIVATE doom_platform)
target_compile_options(${PROJECT_NAME} PRIVATE ${DOOM_WARNING_FLAGS})

enable_testing()
add_subdirectory(test)
