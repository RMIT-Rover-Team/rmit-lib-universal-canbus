#include "config_parser.h"

#include <stdexcept>
#include <string_view>
#include <utility>

#include "toml++/toml.hpp"

std::string required_string(
  const toml::table& table,
  std::string_view field,
  const std::filesystem::path& path
) {
  const auto value = table[field].value<std::string>();
  if (!value) {
    throw std::runtime_error(
      path.string() + ": field '" + std::string(field) + "' must be a string"
    );
  }
  return *value;
}

HelpConfig load_help_config(const std::filesystem::path& path) {
  const toml::table config = toml::parse_file(path.string());
  const toml::array* command_tables = config["commands"].as_array();
  if (!command_tables) {
    throw std::runtime_error(path.string() + ": missing [[commands]] entries");
  }

  HelpConfig help;
  help.device_name = config["name"].value_or(path.stem().string());
  help.version = config["version"].value_or(path.stem().string());

  for (const auto& node : *command_tables) {
    const toml::table* command = node.as_table();
    if (!command) {
      throw std::runtime_error(path.string() + ": commands must be TOML tables");
    }

    std::string invocation;
    if (const auto value = (*command)["command"].value<std::string>()) {
      invocation = *value;
    } else if (const auto value = (*command)["key"].value<std::string>()) {
      invocation = *value;
    } else {
      throw std::runtime_error(
        path.string() + ": each command needs either 'key' or 'command'"
      );
    }

    help.commands.push_back({
      std::move(invocation),
      required_string(*command, "name", path),
      required_string(*command, "description", path),
    });
  }

  return help;
}

void append_help(
  const HelpConfig& help,
  std::vector<std::string>& output_lines
) {
  output_lines.push_back(help.device_name + " commands:");
  for (const auto& command : help.commands) {
    output_lines.push_back(
      "  " + command.invocation + "  " + command.name + " - " + command.description
    );
  }
  output_lines.push_back("General commands:");
  output_lines.push_back("  h  help - Print all commands");
  output_lines.push_back("  q  quit - Exit UniCanMon");
}
