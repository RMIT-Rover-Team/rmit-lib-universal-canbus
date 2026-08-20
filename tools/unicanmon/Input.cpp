#include "Input.h"

#include <array>
#include <cctype>
#include <cstdint>
#include <limits>
#include <optional>
#include <sstream>
#include <type_traits>

namespace unicanmon::input {
namespace {

enum class InputCommand {
  Quit,
  Help,
  Clear,
  Ping,
  TxInt8,
  TxInt16,
  TxFloat,
  TxData,
  TxData2,
  Unknown,
};

template <typename T>
struct CANPacket {
  uint8_t group{};
  uint8_t device{};
  std::array<T, 8 / sizeof(T)> numbers{};
};

std::optional<std::string> parse_alias(
  const AliasConfig& alias_config,
  const std::string& command
) {
  for (const auto& alias : alias_config.aliases) {
    if (command == alias.command) {
      return alias.expands_to;
    }
  }

  return std::nullopt;
}


InputCommand parse_input_command(std::string command) {
  for (char &c : command) {
    c = std::tolower(static_cast<unsigned char>(c));
  }

  if (command == "p" || command == "ping") return InputCommand::Ping;
  if (command == "q" || command == "quit") return InputCommand::Quit;
  if (command == "h" || command == "help") return InputCommand::Help;
  if (command == "c" || command == "clear") return InputCommand::Clear;
  if (command == "txint8")  return InputCommand::TxInt8;
  if (command == "txint16") return InputCommand::TxInt16;
  if (command == "txfloat") return InputCommand::TxFloat;
  if (command == "txdata")  return InputCommand::TxData;
  if (command == "txdata2") return InputCommand::TxData2;

  return InputCommand::Unknown;
}


template <typename T> std::optional<T> parse_input(const std::string& text) {
  static_assert(std::is_arithmetic_v<T>);

  try {
    std::size_t parsed = 0;
    
    if constexpr (std::is_floating_point_v<T>) {
      long double value = std::stold(text, &parsed);
    
      if (parsed != text.size() ||
          value < std::numeric_limits<T>::lowest() ||
          value > std::numeric_limits<T>::max()) {
        return std::nullopt;
      }
      return static_cast<T>(value);
    }
    else {
      const long long value = std::stoll(text, &parsed);

      if (parsed != text.size() ||
          value < std::numeric_limits<T>::lowest() ||
          value > std::numeric_limits<T>::max()) {
        return std::nullopt;
      }
      return static_cast<T>(value);

    }
  } catch (const std::exception&) {
    return std::nullopt;
  }
}


template <typename T> std::optional<CANPacket<T>> parse_tx_input(const std::vector<std::string>& tokens, std::vector<std::string>& output_lines) {
  static_assert(std::is_arithmetic_v<T>);
  static_assert(8 % sizeof(T) == 0);

  CANPacket<T> result;

  if (tokens.size() < 4 ||
      tokens.size() > (result.numbers.size() + 3)) {  // array size for can
      switch (parse_input_command(tokens[0])) {
        case InputCommand::TxInt8: {
          output_lines.push_back(
            "Usage: txint8 <group> <device> <" + std::to_string(result.numbers.size()) + " values>"
          );
          break;
        }
        case InputCommand::TxInt16: {
          output_lines.push_back(
            "Usage: txint16 <group> <device> <" + std::to_string(result.numbers.size()) + " values>"
          );
          break;
        }
        case InputCommand::TxFloat: {
          output_lines.push_back(
            "Usage: txfloat <group> <device> <" + std::to_string(result.numbers.size()) + " values>"
          );
          break;
        }
        case InputCommand::TxData: {
          output_lines.push_back(
            "Usage: txdata <group> <device> <" + std::to_string(result.numbers.size()) + " values>"
          );
          break;
        }
        case InputCommand::TxData2: {
          output_lines.push_back(
            "Usage: txdata2 <group> <device> <" + std::to_string(result.numbers.size()) + " values>"
          );
          break;
        }
        default: {
          output_lines.push_back(
            "I need to refactor this..."
          );
        }
      }
    
    
    return std::nullopt;;
  }

  const auto group = parse_input<uint8_t>(tokens[1]);
  const auto device = parse_input<uint8_t>(tokens[2]);

  if (!group || !device || *group > 3 || *device > 31) {
    output_lines.push_back("Invalid group or device");
    return std::nullopt;
  }

  result.group = *group;
  result.device = *device;
  for (std::size_t i = 3; i <tokens.size(); ++i) {
    const auto number = parse_input<T>(tokens[i]);

    if (!number) {
      output_lines.push_back("Invalid value");
      return std::nullopt;
    }

    result.numbers[i - 3] = *number;
  }
  return result;
}

}  // namespace

void dispatch(
  ftxui::App& app,
  RoverCanMaster& master,
  const std::string& command,
  const HelpConfig& help_config,
  const AliasConfig& alias_config,
  std::vector<std::string>& output_lines
) {
  std::istringstream iss(command);
  std::vector<std::string> tokens;
  std::string token;
  while (iss >> token) {
    tokens.push_back(token);
  }

  if (tokens.empty()) {
    output_lines.push_back("No command entered");
    return;
  }

  if (const auto expansion = parse_alias(alias_config, tokens.front())) {
    std::istringstream alias_stream(*expansion);
    std::vector<std::string> alias_tokens;

    while (alias_stream >> token) {
      alias_tokens.push_back(token);
    }
    
    tokens.erase(tokens.begin());
    tokens.insert(
      tokens.begin(),
      alias_tokens.begin(),
      alias_tokens.end()
    );
  }


  switch (parse_input_command(tokens[0])) {
    case InputCommand::Quit: {
      app.Exit();
      break;
    }
    case InputCommand::Help: {
      append_help(help_config, output_lines);
      break;
    }
    case InputCommand::Clear: {
      output_lines.clear();
      break;
    }
    case InputCommand::Ping: {
      output_lines.push_back("Ping not implemented yet");
      break;
    }
    case InputCommand::TxInt8: {
      auto input = parse_tx_input<int8_t>(tokens, output_lines);

      if (!input) {
        output_lines.push_back("Invalid txint8 arguments");
        return;
      }

      master.tx_int8(
        input->group,
        input->device,
        input->numbers.data()
      );
      break;
    }
    case InputCommand::TxInt16: {
      auto input = parse_tx_input<int16_t>(tokens, output_lines);

      if (!input) {
        output_lines.push_back("Invalid txint16 arguments");
        return;
      }

      master.tx_int16(
        input->group,
        input->device,
        input->numbers.data()
      );
      break;
    }    
    case InputCommand::TxFloat: {
      auto input = parse_tx_input<float>(tokens, output_lines);

      if (!input) {
        output_lines.push_back("Invalid txfloat arguments");
        return;
      }

      master.tx_float(
        input->group,
        input->device,
        input->numbers.data()
      );
      break;
    }
    case InputCommand::TxData: {
      auto input = parse_tx_input<uint8_t>(tokens, output_lines);

      if (!input) {
        output_lines.push_back("Invalid txdata arguments");
        return;
      }

      master.tx_data(
        input->group,
        input->device,
        input->numbers.data()
      );
      break;
    }
    case InputCommand::TxData2: {
      auto input = parse_tx_input<uint8_t>(tokens, output_lines);

      if (!input) {
        output_lines.push_back("Invalid txdata2 arguments");
        return;
      }
      master.tx_data2(
        input->group,
        input->device,
        input->numbers.data()
      );
      break;
    }
    default: {
      output_lines.push_back("Invalid Command! (hint: h for available commands)");
      break;
    }
  }
}

}  // namespace unicanmon::input
