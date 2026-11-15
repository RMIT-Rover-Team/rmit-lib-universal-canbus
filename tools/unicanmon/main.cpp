#include <algorithm>
#include <iostream>
#include <string>

#include "ftxui/component/app.hpp"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/box.hpp"

#include <universalcan/RoverCanMaster.h>
#include <universalcan/SocketCAN.h>
#include "ConfigParser.h"
#include "Input.h"
#include "Output.h"
#include "AppState.h"

using namespace ftxui;

int main(int argc, char** argv) {
  if (argc != 3) {
    std::cerr << "Usage: " << argv[0] << " <can interface> <config>\n";
    return 1;
  }

  AppState state;
  AppConfig config(argv[2]);
  SocketCAN can(argv[1]);
  RoverCanMaster master(can);


  append_help(config.help, state.output_lines);
  auto app = App::Fullscreen();
  auto command_input = Input(&state.command, "Type a command and press Enter");
  auto interactive_input = CatchEvent(command_input, [&](Event event) {
    if (event == Event::Custom) {
      if (state.follow_can_traffic) {
        state.can_traffic_scroll = 1.0F;
      }
      return true;
    }

    if (event.is_mouse() &&
        state.output_box.Contain(event.mouse().x, event.mouse().y)) {
      if (event.mouse().button == Mouse::WheelUp) {
        state.output_scroll = std::max(0.0F, state.output_scroll - 0.08F);
        return true;
      }
      if (event.mouse().button == Mouse::WheelDown) {
        state.output_scroll = std::min(1.0F, state.output_scroll + 0.08F);
        return true;
      }
    }
    if (event.is_mouse() &&
        state.can_traffic_box.Contain(event.mouse().x, event.mouse().y)) {
      if (event.mouse().button == Mouse::WheelUp) {
        state.can_traffic_scroll = std::max(0.0F, state.can_traffic_scroll - 0.08F);
        state.follow_can_traffic = false;
        return true;
      }
      if (event.mouse().button == Mouse::WheelDown) {
        state.can_traffic_scroll = std::min(1.0F, state.can_traffic_scroll + 0.08F);
        state.follow_can_traffic = state.can_traffic_scroll == 1.0F;
        return true;
      }
    }

    if (event != Event::Return || state.command.empty()) {
      return false;
    }

    state.output_lines.push_back("> " + state.command);
    unicanmon::input::dispatch(unicanmon::input::DispatchContext{
      .app = app,
      .master = master,
      .config = config,
      .output_lines = state.output_lines
    }, state.command);
    state.output_scroll = 1.0F;

    state.command.clear();
    return true;
  });

  auto renderer = Renderer(interactive_input, [&] {
    Elements output_elements = {
      hbox({
        text(config.help.device_name + " " + config.help.version) |
          color(Color::BlueLight),
      }),
      hbox({
        text("SocketCAN initialized on "),
        text(argv[1]) | color(Color::Green1),
      }),
    };
    output_elements.reserve(state.output_lines.size() + 1);
    for (const auto& line : state.output_lines) {
      if (line == config.help.device_name + " commands:") {
        output_elements.push_back(text(line) | bold | color(Color::LightCoral));
      } else if (line == "General commands:") {
        output_elements.push_back(text(line) | bold | color(Color::LightCoral));
      } else {
        output_elements.push_back(text(line));
      }
    }

    auto output = vbox(std::move(output_elements)) |
                  focusPositionRelative(0.0F, state.output_scroll) |
                  vscroll_indicator |
                  frame | flex |
                  reflect(state.output_box);

    const auto can_traffic_frames = master.frame_history();

    Elements can_elements;
    can_elements.reserve(can_traffic_frames.size());
    if (can_traffic_frames.empty()) {
      can_elements.push_back(text("No received CAN frames"));
    } else {
      for (const auto& frame : can_traffic_frames) {
        can_elements.push_back(text(unicanmon::output::format_can_line(frame, false)));
      }
    }

    auto can_output = vbox(std::move(can_elements)) |
                      focusPositionRelative(0.0F, state.can_traffic_scroll) |
                      vscroll_indicator |
                      frame | flex |
                      reflect(state.can_traffic_box);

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
