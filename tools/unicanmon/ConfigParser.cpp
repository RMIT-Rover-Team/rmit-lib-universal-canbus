#include "ConfigParser.h"

#include <stdexcept>
#include <string_view>
#include <utility>

#include "toml++/toml.hpp"  // IWYU pragma: keep

namespace {

std::filesystem::path resolve_config_path(std::string_view config_name) {
  std::filesystem::path filename{config_name};
  filename.replace_extension(".toml");
  return std::filesystem::path{UNICANMON_CONFIG_DIR} / filename;
}

}  // namespace

AppConfig::AppConfig(std::string_view config_name) :
  help(load_help_config(resolve_config_path(config_name))),
  aliases(load_alias_config(resolve_config_path(config_name)))
{}

template<typename T>
T required_param(
  const toml::table& table,
  std::string_view field,
  const std::filesystem::path& path
) {
  const auto value = table[field].value<T>();
  if (!value) {
    throw std::runtime_error(
      path.string() + ": field '" + std::string(field) + "' must be correct type"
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

  HelpConfig help_config;
  help_config.device_name = config["name"].value_or(path.stem().string());
  help_config.version = config["version"].value_or(path.stem().string());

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

    help_config.commands.push_back({
      std::move(invocation),
      required_param<std::string>(*command, "name", path),
      (*command)["aliases"].value_or(std::string{}),
      required_param<std::string>(*command, "description", path)
    });
  }

  return help_config;
}

AliasConfig load_alias_config(const std::filesystem::path& path) {
  const toml::table config = toml::parse_file(path.string());
  const toml::array* alias_tables = config["aliases"].as_array();
  if (!alias_tables) {
    throw std::runtime_error(path.string() + ": missing [[aliases]] entries");
  }
  AliasConfig alias_config;

  for (const auto& node : *alias_tables) {
    const toml::table* alias = node.as_table();
    if (!alias) {
      throw std::runtime_error(path.string() + " aliases must be TOML tables");
    }

    std::string invocation;
    if (const auto value = (*alias)["command"].value<std::string>()) {
      invocation = *value;
    } else {
      throw std::runtime_error(
        path.string() + ": each command needs 'alias'"
      );
    }

    alias_config.aliases.push_back({
      std::move(invocation),
      required_param<std::string>(*alias, "expands_to", path),
    });
  }

  return alias_config;
}

void append_help(
  const HelpConfig& help,
  std::vector<std::string>& output_lines
) {
  output_lines.push_back(help.device_name + " commands:");
  for (const auto& command : help.commands) {
    output_lines.push_back(
      command.name + " - " + command.description
    );
    output_lines.push_back("    " + command.invocation);
    if (!command.aliases.empty()) {
      output_lines.push_back("    " + command.aliases);
    }
  }
  output_lines.push_back("General commands:");
  output_lines.push_back("  h  help - Print all commands");
  output_lines.push_back("  q  quit - Exit UniCanMon");
}
