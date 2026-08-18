#pragma once

#include "ConfigParser.h"
#include <iostream>
#include <optional>

class AliasHandler {
private:
  AliasConfig alias_config_;

public:
  AliasHandler();
  ~AliasHandler();

  std::optional<std::string> parse_alias(const std::string) const;
};
  