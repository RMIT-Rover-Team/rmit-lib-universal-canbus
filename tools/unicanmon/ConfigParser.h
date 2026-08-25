#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

struct HelpCommand {
  std::string invocation;
  std::string name;
  std::string aliases;
  std::string description;
};

struct HelpConfig {
  std::string group_name;
  std::string device_name;
  std::string version;
  std::vector<HelpCommand> commands;
};

struct AliasCommand {
  std::string command;
  std::string expands_to;
};

struct AliasConfig {
  std::vector<AliasCommand> aliases;
};

struct AppConfig {
  const HelpConfig help;
  const AliasConfig aliases;

  AppConfig(std::string_view config_name);
};
HelpConfig load_help_config(const std::filesystem::path& path);
AliasConfig load_alias_config(const std::filesystem::path& path);

void append_help(
  const HelpConfig& help,
  std::vector<std::string>& output_lines
);
