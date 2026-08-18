#pragma once

#include <string>
#include <vector>

#include "ftxui/component/app.hpp"

#include "RoverCanMaster.h"
#include "ConfigParser.h"
#include "AliasHandler.h"

namespace unicanmon::input {

void dispatch(
  ftxui::App& app,
  RoverCanMaster& master,
  const std::string& command,
  const HelpConfig& help,
  const AliasHandler& alias_handler,
  std::vector<std::string>& output_lines
);

}  // namespace unicanmon::input
