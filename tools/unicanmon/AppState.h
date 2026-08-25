#pragma once
#include <string>
#include <vector>

#include "ftxui/screen/box.hpp"


struct AppState {
  std::vector<std::string> output_lines = {
    "CAN master initialized",
  };

  std::string command;

  float output_scroll = 1.0F;
  float can_traffic_scroll = 1.0F;
  bool follow_can_traffic = true;

  ftxui::Box output_box;
  ftxui::Box can_traffic_box;
};
