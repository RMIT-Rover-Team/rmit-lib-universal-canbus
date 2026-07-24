cmake_minimum_required(VERSION 3.20)
project(RoverCanMasterTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_TAG v1.17.0
    GIT_REPOSITORY https://github.com/google/googletest.git
    FIND_PACKAGE_ARGS 1.17.0 NAMES GTest COMPONENTS gmain_main
    EXCLUDE_FROM_ALL
    SYSTEM
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(can_master_tests
    RoverCanMaster.cpp
    tests/test_master.cpp
    SocketCanWrapper.cpp
    CommandUtils.cpp
)

add_executable(socketcan_wrapper_tests
    SocketCanWrapper.cpp
    tests/test_socketcan_wrapper.cpp
    CommandUtils.cpp
)

target_include_directories(can_master_tests PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_include_directories(socketcan_wrapper_tests PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(can_master_tests PRIVATE 
    GTest::gtest_main
    GTest::gmock_main
)

target_link_libraries(socketcan_wrapper_tests PRIVATE 
    GTest::gtest_main
    GTest::gmock_main
)

include(GoogleTest)
gtest_discover_tests(can_master_tests)
gtest_discover_tests(socketcan_wrapper_tests)