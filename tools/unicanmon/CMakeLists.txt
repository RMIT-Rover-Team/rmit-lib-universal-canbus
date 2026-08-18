include(FetchContent)

FetchContent_Declare(ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI
  GIT_TAG v7.0.1
)

FetchContent_Declare(tomlplusplus
  GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
  GIT_TAG v3.4.0
)

FetchContent_MakeAvailable(ftxui tomlplusplus)

add_executable(unicanmon
  main.cpp
  ConfigParser.cpp
  AliasHandler.cpp
  Input.cpp
  Output.cpp
)

target_compile_features(unicanmon PRIVATE cxx_std_17)

target_compile_definitions(unicanmon PRIVATE
  UNICANMON_CONFIG_DIR="${CMAKE_CURRENT_SOURCE_DIR}/config"
)

target_link_libraries(unicanmon PRIVATE
  UniversalCAN::universalcan
  ftxui::ftxui
  tomlplusplus::tomlplusplus
)
