#include <iostream>
#include <string>
#include <vector>

#include "ftxui/component/app.hpp"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"

#include "RoverCanMaster.h"
#include "SocketCanWrapper.h"
#include "config_parser.h"

namespace {
void input_dispatch(
  ftxui::App& app,
  const std::string& command,
  const HelpConfig& help,
  std::vector<std::string>& output_lines
) {
  if (command == "q" || command == "quit") {
    app.Exit();
  } else if (command == "h" || command == "help") {
    append_help(help, output_lines);
  } else if (command == "tx") {
  } else {
    output_lines.push_back("Command handling is not implemented yet");
  }
}
}

int main(int argc, char** argv) {
  using namespace ftxui;

  if (argc != 2) {
    std::cerr << "Usage: " << argv[0] << " <can interface>\n";
    return 1;
  }

  HelpConfig help;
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

  append_help(help, output_lines);
  auto app = App::Fullscreen();
  auto command_input = Input(&command, "Type a command and press Enter");
  auto interactive_input = CatchEvent(command_input, [&](Event event) {
    if (event != Event::Return || command.empty()) {
      return false;
    }

    output_lines.push_back("> " + command);
    input_dispatch(app, command, help, output_lines);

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

    auto output = vbox(
                  std::move(output_elements)) |
                  focusPositionRelative(0.0F, 1.0F) |
                  vscroll_indicator |
                  frame | flex;

    auto can_output = vbox({
      text("No received CAN frames"),
    }) | frame | flex;

    return vbox({
      hbox({
        window(text(" Output ") | bold, output) | flex,
        window(text(" CAN traffic ") | bold, can_output) | flex,
      }) | flex,
      window(text(" Input ") | bold, interactive_input->Render()),
    }) | flex;
  });

  app.Loop(renderer);
  return 0;
}
