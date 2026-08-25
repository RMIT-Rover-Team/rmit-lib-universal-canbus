cmake_minimum_required(VERSION 3.20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
project(UniversalCAN LANGUAGES CXX)

include(CTest)
include(FetchContent)

find_package(Threads REQUIRED)

add_library(universalcan
    include/libuniversalcan/CanUtils.h
    src/libuniversalcan/CommandUtils.cpp
    src/libuniversalcan/RoverCanMaster.cpp
    src/libuniversalcan/SocketCanWrapper.cpp
)

add_library(UniversalCAN::universalcan ALIAS universalcan)

target_compile_features(universalcan PUBLIC cxx_std_23)
target_compile_options(universalcan PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(universalcan
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include/libuniversalcan>
        $<INSTALL_INTERFACE:include/libuniversalcan>
)
target_link_libraries(universalcan PRIVATE
    Threads::Threads
)

option(UNIVERSALCAN_BUILD_UNICANMON
    "Build the UniCanMon terminal application" ON)
option(UNIVERSALCAN_BUILD_PYROVER
    "Build the pyRover Python extension module" OFF)

if(UNIVERSALCAN_BUILD_UNICANMON)
    add_subdirectory(tools/unicanmon)
endif()

# if(UNIVERSALCAN_BUILD_PYROVER)
#     add_subdirectory(tools/pyrover)
# endif()

if(BUILD_TESTING)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.18.0
        FIND_PACKAGE_ARGS 1.18.0 NAMES GTest
        EXCLUDE_FROM_ALL
        SYSTEM
    )

    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_subdirectory(tests)
endif()
