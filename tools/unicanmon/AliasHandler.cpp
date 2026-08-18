#include "AliasHandler.h"

AliasHandler::AliasHandler() {
  try {
    alias_config_ = load_alias_config(
      std::filesystem::path(UNICANMON_CONFIG_DIR) / "excavator.toml"
    );
  } catch (const std::exception& exception) {
    std::cerr << "Failed to load alias config: " << exception.what() << '\n';
  }
}

AliasHandler::~AliasHandler() {

}
std::optional<std::string> AliasHandler::parse_alias(const std::string command) const {
  for (const auto& alias : alias_config_.aliases) {
    if (command == alias.command) {
      return alias.expands_to;
    }
  }

  return std::nullopt;
}

