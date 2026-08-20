#pragma once

#include <stdint.h>

namespace HeaderLayout
{
  constexpr int GroupIdSize = 2;
  constexpr int DeviceIdSize = 5;
  constexpr int CmdIdSize = 4;
}

namespace HeaderMask
{
  constexpr int NoMask = 0x7FF;
  constexpr int GroupMask = 0b11000000000;
  constexpr int DeviceMask = 0b00111110000;
  constexpr int CmdMask = 0b00000001111;
  constexpr int CmdBrMask = 0b00000001000;
}
