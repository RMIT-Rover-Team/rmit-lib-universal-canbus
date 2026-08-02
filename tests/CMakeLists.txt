add_executable(can_master_tests
    test_master.cpp
)

target_link_libraries(can_master_tests PRIVATE
    UniversalCAN::universalcan
    GTest::gmock_main
)

add_executable(socketcan_wrapper_tests
    test_socketcan_wrapper.cpp
)

target_link_libraries(socketcan_wrapper_tests PRIVATE
    UniversalCAN::universalcan
    GTest::gmock_main
)

include(GoogleTest)
gtest_discover_tests(can_master_tests)
gtest_discover_tests(socketcan_wrapper_tests)
