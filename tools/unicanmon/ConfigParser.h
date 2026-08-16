#pragma once

#include <filesystem>
#include <string>
#include <vector>

struct HelpCommand {
  std::string invocation;
  std::string name;
  std::string description;
};

struct HelpConfig {
  std::string group_name;
  std::string device_name;
  std::string version;
  std::vector<HelpCommand> commands;
};

HelpConfig load_help_config(const std::filesystem::path& path);

void append_help(
  const HelpConfig& help,
  std::vector<std::string>& output_lines
);
