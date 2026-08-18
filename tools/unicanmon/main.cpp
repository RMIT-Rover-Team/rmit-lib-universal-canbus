#include <algorithm>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>
#include <array>

#include "ftxui/component/app.hpp"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/box.hpp"

#include "RoverCanMaster.h"
#include "SocketCanWrapper.h"
#include "ConfigParser.h"
#include "CanTypes.h"
#include "CanUtils.h"
#include "InputTypes.h"
#include "AliasHandler.h"

using namespace CanUtils;
namespace {

InputCommand parse_input_command(std::string command) {
  for (char &c : command) {
    c = std::tolower(static_cast<unsigned char>(c));
  }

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

template <typename T>
struct CANPacket {
  uint8_t group{};
  uint8_t device{};
  std::array<T, 8 / sizeof(T)> numbers{};
};

template <typename T> std::optional<CANPacket<T>> parse_tx_input(const std::vector<std::string>& commands, std::vector<std::string>& output_lines) {
  static_assert(std::is_arithmetic_v<T>);
  static_assert(8 % sizeof(T) == 0);

  CANPacket<T> result;

  if (commands.size() < 4 ||
      commands.size() > (result.numbers.size() + 3)) {  // array size for can
      switch (parse_input_command(commands[0])) {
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

  const auto group = parse_input<uint8_t>(commands[1]);
  const auto device = parse_input<uint8_t>(commands[2]);

  if (!group || !device || *group > 3 || *device > 31) {
    output_lines.push_back("Invalid group or device");
    return std::nullopt;
  }

  result.group = *group;
  result.device = *device;
  for (std::size_t i = 3; i <commands.size(); ++i) {
    const auto number = parse_input<T>(commands[i]);

    if (!number) {
      output_lines.push_back("Invalid value");
      return std::nullopt;
    }

    result.numbers[i - 3] = *number;
  }
  return result;
}

template <typename T>
std::optional<std::string> parse_can_data(
  const char* data,
  uint8_t data_length
) {
  static_assert(std::is_arithmetic_v<T>);
  static_assert(CanDataLength % sizeof(T) == 0);

  if (data == nullptr || data_length != CanDataLength) {
    return std::nullopt;
  }

  std::ostringstream output;
  output << '[';

  for (std::size_t i = 0; i < CanDataLength / sizeof(T); ++i) {
    T value{};
    std::memcpy(&value, data + (i * sizeof(T)), sizeof(T));

    if (i != 0) {
      output << ", ";
    }

    // int8_t and uint8_t are character types on most implementations, so
    // stream them as integers rather than as glyphs.
    if constexpr (std::is_same_v<T, int8_t>) {
      output << static_cast<int>(value);
    } else if constexpr (std::is_same_v<T, uint8_t>) {
      output << static_cast<unsigned>(value);
    } else {
      output << value;
    }
  }

  output << ']';
  return output.str();
}

std::optional<std::string> parse_br_output(const CANFrame& frame) {
  uint8_t group_id = 0;
  uint8_t device_id = 0;
  uint8_t command_id = 0;
  parse_can_id(
    static_cast<uint16_t>(frame.can_id & 0x7FF),
    &group_id,
    &device_id,
    &command_id
  );

  const char* command_name = nullptr;
  std::optional<std::string> parsed_data;

  switch (static_cast<CommandID>(command_id)) {
    case CommandID::TXINT8:
      command_name = "TXINT8";
      parsed_data = parse_can_data<int8_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::TXINT16:
      command_name = "TXINT16";
      parsed_data = parse_can_data<int16_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::TXFLOAT:
      command_name = "TXFLOAT";
      parsed_data = parse_can_data<float>(frame.data, frame.can_dlc);
      break;
    case CommandID::TXDATA:
      command_name = "TXDATA";
      parsed_data = parse_can_data<uint8_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::TXDATA2:
      command_name = "TXDATA2";
      parsed_data = parse_can_data<uint8_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::BRINT8:
      command_name = "BRINT8";
      parsed_data = parse_can_data<int8_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::BRINT16:
      command_name = "BRINT16";
      parsed_data = parse_can_data<int16_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::BRFLOAT:
      command_name = "BRFLOAT";
      parsed_data = parse_can_data<float>(frame.data, frame.can_dlc);
      break;
    case CommandID::BRDATA:
      command_name = "BRDATA";
      parsed_data = parse_can_data<uint8_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::BRDATA2:
      command_name = "BRDATA2";
      parsed_data = parse_can_data<uint8_t>(frame.data, frame.can_dlc);
      break;
    default:
      return std::nullopt;
  }

  if (!parsed_data) {
    return std::nullopt;
  }

  std::ostringstream output;
  output << "Group " << static_cast<unsigned>(group_id)
         << ", Device " << static_cast<unsigned>(device_id)
         << ", " << command_name << ", " << *parsed_data;
  return output.str();
}


void input_dispatch(
  ftxui::App& app,
  RoverCanMaster& master,
  const std::string& command,
  const HelpConfig& help,
  const AliasHandler& alias_handler,
  std::vector<std::string>& output_lines
) {
  std::istringstream iss(command);
  std::vector<std::string> commands;
  std::string token;
  while (iss >> token) {
    commands.push_back(token);
  }

  if (commands.empty()) {
    output_lines.push_back("No command entered");
    return;
  }

  if (const auto expansion = alias_handler.parse_alias(commands.front())) {
    std::istringstream alias_stream(*expansion);
    std::vector<std::string> alias_commands;

    while (alias_stream >> token) {
      alias_commands.push_back(token);
    }
    
    commands.erase(commands.begin());
    commands.insert(
      commands.begin(),
      alias_commands.begin(),
      alias_commands.end()
    );
  }


  switch (parse_input_command(commands[0])) {
    case InputCommand::Quit: {
      app.Exit();
      break;
    }
    case InputCommand::Help: {
      append_help(help, output_lines);
      break;
    }
    case InputCommand::Clear: {
      output_lines.clear();
      break;
    }
    case InputCommand::TxInt8: {
      auto input = parse_tx_input<int8_t>(commands, output_lines);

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
      auto input = parse_tx_input<int16_t>(commands, output_lines);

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
      auto input = parse_tx_input<float>(commands, output_lines);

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
      auto input = parse_tx_input<uint8_t>(commands, output_lines);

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
      auto input = parse_tx_input<uint8_t>(commands, output_lines);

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


std::string format_can_line(const CANFrame& frame, bool raw) {
  if (!raw) {
    if (const auto decoded = parse_br_output(frame)) {
      return *decoded;
    }
  }

  std::ostringstream output;

  output  << std::hex << std::uppercase
          << frame.can_id
          << " [" << std::dec
          << static_cast<unsigned>(frame.can_dlc) << "]";

  for (std::size_t i = 0; i < frame.can_dlc; ++i) {
    output  << ' ' << std::hex << std::setw(2) << std::setfill('0')
            << static_cast<unsigned>(
              static_cast<uint8_t>(frame.data[i]));
  }

  return output.str();
}
}

int main(int argc, char** argv) {
  using namespace ftxui;

  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <can interface>\n";
    return 1;
  }

  HelpConfig help;
  AliasHandler alias_handler;
  try {
    help = load_help_config(
      std::filesystem::path(UNICANMON_CONFIG_DIR) / "excavator.toml"
    );
  } catch (const std::exception& exception) {
    std::cerr << "Failed to load help config: " << exception.what() << '\n';
    return 1;
  }

  WrappedCANBus can(argv[1]);
  RoverCanMaster master(can);

  std::vector<std::string> output_lines = {
    "CAN master initialized",
  };
  std::string command;
  float output_scroll = 1.0F;
  float can_traffic_scroll = 1.0F;
  bool follow_can_traffic = true;
  Box output_box;
  Box can_traffic_box;

  append_help(help, output_lines);
  auto app = App::Fullscreen();
  auto command_input = Input(&command, "Type a command and press Enter");
  auto interactive_input = CatchEvent(command_input, [&](Event event) {
    if (event == Event::Custom) {
      if (follow_can_traffic) {
        can_traffic_scroll = 1.0F;
      }
      return true;
    }

    if (event.is_mouse() &&
        output_box.Contain(event.mouse().x, event.mouse().y)) {
      if (event.mouse().button == Mouse::WheelUp) {
        output_scroll = std::max(0.0F, output_scroll - 0.08F);
        return true;
      }
      if (event.mouse().button == Mouse::WheelDown) {
        output_scroll = std::min(1.0F, output_scroll + 0.08F);
        return true;
      }
    }
    if (event.is_mouse() &&
        can_traffic_box.Contain(event.mouse().x, event.mouse().y)) {
      if (event.mouse().button == Mouse::WheelUp) {
        can_traffic_scroll = std::max(0.0F, can_traffic_scroll - 0.08F);
        follow_can_traffic = false;
        return true;
      }
      if (event.mouse().button == Mouse::WheelDown) {
        can_traffic_scroll = std::min(1.0F, can_traffic_scroll + 0.08F);
        follow_can_traffic = can_traffic_scroll == 1.0F;
        return true;
      }
    }

    if (event != Event::Return || command.empty()) {
      return false;
    }

    output_lines.push_back("> " + command);
    input_dispatch(app, master, command, help, alias_handler, output_lines);
    output_scroll = 1.0F;

    command.clear();
    return true;
  });

  auto renderer = Renderer(interactive_input, [&] {
    Elements output_elements = {
      hbox({
        text(help.device_name + " " + help.version) | color(Color::BlueLight),
      }),
      hbox({
        text("SocketCAN initialized on "),
        text(argv[1]) | color(Color::Green1),
      }),
    };
    output_elements.reserve(output_lines.size() + 1);
    for (const auto& line : output_lines) {
      if (line == help.device_name + " commands:") {
        output_elements.push_back(text(line) | bold | color(Color::LightCoral));
      } else if (line == "General commands:") {
        output_elements.push_back(text(line) | bold | color(Color::LightCoral));
      } else {
        output_elements.push_back(text(line));
      }
    }

    auto output = vbox(std::move(output_elements)) |
                  focusPositionRelative(0.0F, output_scroll) |
                  vscroll_indicator |
                  frame | flex |
                  reflect(output_box);

    const auto can_traffic_frames = master.frame_history();

    Elements can_elements;
    can_elements.reserve(can_traffic_frames.size());
    if (can_traffic_frames.empty()) {
      can_elements.push_back(text("No received CAN frames"));
    } else {
      for (const auto& frame : can_traffic_frames) {
        can_elements.push_back(text(format_can_line(frame, false)));
      }
    }

    auto can_output = vbox(std::move(can_elements)) |
                      focusPositionRelative(0.0F, can_traffic_scroll) |
                      vscroll_indicator |
                      frame | flex |
                      reflect(can_traffic_box);

    return vbox({
      hbox({
        window(text(" Output ") | bold, output) | flex,
        window(text(" CAN traffic ") | bold, can_output) | flex,
      }) | flex,
      window(text(" Input ") | bold, interactive_input->Render()),
    }) | flex;
  });

  master.on_frame_received = [&app] { // update the tui when a message is received
    app.PostEvent(ftxui::Event::Custom);
  };

  master.start_listen_thread();
  app.Loop(renderer);
  master.stop_listen_thread();
  return 0;
}
