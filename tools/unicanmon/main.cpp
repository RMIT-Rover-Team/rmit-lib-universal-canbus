#include <algorithm>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "ftxui/component/app.hpp"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/box.hpp"

#include "RoverCanMaster.h"
#include "SocketCanWrapper.h"
#include "ConfigParser.h"

namespace {
void input_dispatch(
  ftxui::App& app,
  const RoverCanMaster& master,
  const std::string& command,
  const HelpConfig& help,
  std::vector<std::string>& output_lines
) {
  std::istringstream iss(command);
  std::vector<std::string> commands;
  std::string token;
  while (std::getline(iss, token, ' ')) {
    commands.push_back(token);
  }

  if (commands[0] == "q" || commands[0] == "quit") {
    app.Exit();
  } else if (commands[0] == "h" || command == "help") {
    append_help(help, output_lines);
  } else if (commands[0] == "txint8") {
    master.tx_int8(commands[1], commands[2]);
  } else if (commands[0] == "txint16") {
    master.tx_int16(commands[1], commands[2])
  } else if (commands[0] == "txfloat") {
    master.tx_float(commands[1], commands[2])
  } else if (commands[0] == "txdata") {
    master.tx_data(commands[1], commands[2])
  } else if (commands[0] == "txdata2"){
    master.tx_data2(commands[1], commands[2])
  } else {
    output_lines.push_back("Command handling is not implemented yet");
  }
}

std::string format_can_line(const CANFrame& frame) {
  std::ostringstream output;

  output << "RX "
         << std::hex << std::uppercase
         << frame.can_id
         << " [" << std::dec
         << static_cast<unsigned>(frame.can_dlc) << "]";

  for (std::size_t i = 0; i < frame.can_dlc; ++i) {
    output << ' ' << std::hex << std::setw(2) << std::setfill('0')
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
    input_dispatch(app, master, command, help, output_lines);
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

    auto output = vbox(
                  std::move(output_elements)) |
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
        can_elements.push_back(text(format_can_line(frame)));
      }
    }

    auto can_output = vbox(
                      std::move(can_elements)) |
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
