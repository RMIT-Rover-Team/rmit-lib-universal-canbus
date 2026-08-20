#pragma once

#include <string>
#include <vector>

#include "ftxui/component/app.hpp"

#include "RoverCanMaster.h"
#include "ConfigParser.h"

namespace unicanmon::input {

/// @brief Dispatches input from TUI to be handled case by case
/// @param app
/// @param master
/// @param command
/// @param help
/// @param alias_config
/// @param output_lines
void dispatch(
  ftxui::App& app,
  RoverCanMaster& master,
  const std::string& command,
  const HelpConfig& help,
  const AliasConfig& alias_config,
  std::vector<std::string>& output_lines
);

}  // namespace unicanmon::input
