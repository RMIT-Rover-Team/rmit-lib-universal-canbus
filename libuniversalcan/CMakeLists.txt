cmake_minimum_required(VERSION 3.20)
project(RoverCanMasterTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_TAG v1.16.0
    GIT_REPOSITORY https://github.com/google/googletest.git
    FIND_PACKAGE_ARGS 1.16.0 NAMES GTest COMPONENTS gmain_main
    EXCLUDE_FROM_ALL
    SYSTEM
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(run_rover_tests
    RoverCanMaster.cpp
    tests/test_master.cpp
)

target_include_directories(run_rover_tests PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(run_rover_tests PRIVATE 
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(run_rover_tests)