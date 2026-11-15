#pragma once

#include <string>
#include <vector>

#include "ftxui/component/app.hpp"

#include <universalcan/RoverCanMaster.h>
#include "ConfigParser.h"

namespace unicanmon::input {
struct DispatchContext {
  ftxui::App& app;
  const RoverCanMaster& master;
  const AppConfig& config;
  std::vector<std::string>& output_lines;
};
/// @brief Dispatches input from TUI to be handled case by case
/// @param DispatchContext
/// @param command
void dispatch(
  DispatchContext context,
  std::string command
);

}  // namespace unicanmon::input
