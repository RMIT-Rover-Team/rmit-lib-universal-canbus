cmake_minimum_required(VERSION 3.28)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
project(UniversalCAN LANGUAGES CXX)

include(CTest)
include(FetchContent)

find_package(Threads REQUIRED)

add_library(universalcan_core
    embedded/src/universalcan/CommandUtils.cpp
)

add_library(UniversalCAN::core ALIAS universalcan_core)

target_compile_features(universalcan_core PUBLIC cxx_std_17)
target_compile_options(universalcan_core PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(universalcan_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/embedded/src
)

add_library(universalcan
    linux/src/universalcan/RoverCanMaster.cpp
    linux/src/universalcan/SocketCAN.cpp
)

add_library(UniversalCAN::linux ALIAS universalcan)
add_library(UniversalCAN::universalcan ALIAS universalcan)

target_compile_features(universalcan PUBLIC cxx_std_23)
target_compile_options(universalcan PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(universalcan
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/linux/include
)
target_link_libraries(universalcan
    PUBLIC
        UniversalCAN::core
        Threads::Threads
)

set_target_properties(universalcan_core universalcan PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

# Tools and tests only build by default when this is the top-level project, so
# projects that pull UniversalCAN in via add_subdirectory/FetchContent get just
# the libraries (no googletest or FTXUI downloads).
option(UNIVERSALCAN_BUILD_UNICANMON
    "Build the UniCanMon terminal application" ${PROJECT_IS_TOP_LEVEL})
option(UNIVERSALCAN_BUILD_TESTS
    "Build the UniversalCAN unit tests" ${PROJECT_IS_TOP_LEVEL})
option(UNIVERSALCAN_BUILD_PYROVER
    "Build the pyRover Python extension module" OFF)

if(UNIVERSALCAN_BUILD_UNICANMON)
    add_subdirectory(tools/unicanmon)
endif()

if(UNIVERSALCAN_BUILD_PYROVER)
    add_subdirectory(tools/pyrover)
endif()

if(UNIVERSALCAN_BUILD_TESTS AND BUILD_TESTING)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.18.0
    )

    # Don't add googletest's install rules to ours.
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_subdirectory(tests)
endif()
