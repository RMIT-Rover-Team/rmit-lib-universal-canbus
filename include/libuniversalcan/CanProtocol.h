#pragma once

#include <stdint.h>

namespace HeaderLayout
{
  constexpr uint32_t GroupIdSize = 2;
  constexpr uint32_t DeviceIdSize = 5;
  constexpr uint32_t CmdIdSize = 4;
}

namespace HeaderMask
{
  constexpr uint32_t NoMask = 0x7FF;
  constexpr uint32_t GroupMask = 0b11000000000;
  constexpr uint32_t DeviceMask = 0b00111110000;
  constexpr uint32_t CmdMask = 0b00000001111;
  constexpr uint32_t CmdBrMask = 0b00000001000;
}
