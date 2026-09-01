#pragma once

#include <stdint.h>

struct Header {
  uint8_t group_id = 0;
  uint8_t device_id = 0;
  uint8_t command_id = 0;
};

namespace HeaderLayout
{
  constexpr uint32_t GroupIdSize = 2;
  constexpr uint32_t DeviceIdSize = 5;
  constexpr uint32_t CmdIdSize = 4;
}  // namespace HeaderLayout

namespace HeaderMask
{
  constexpr uint32_t NoMask = 0x7FF;
  constexpr uint32_t GroupMask = 0b11000000000;
  constexpr uint32_t DeviceMask = 0b00111110000;
  constexpr uint32_t CmdMask = 0b00000001111;
  constexpr uint32_t CmdBrMask = 0b00000001000;
} //  namespace HeaderMask

namespace HeaderUtils {

// can_id
[[nodiscard]] constexpr uint16_t encode(Header header) noexcept {
  return static_cast<uint16_t>(
    ((header.group_id & 0x03) << 9u) |
    ((header.device_id & 0x1F) << 4u) |
    (header.command_id & 0x0F)
  );
}

[[nodiscard]] constexpr Header decode(uint16_t can_id) noexcept {
  Header header;
  header.group_id = (can_id >> 9u) & 0x03;
  header.device_id = (can_id >> 4u) & 0x1F;
  header.command_id = can_id & 0x0F;

  return header;
}

}  // namespace HeaderUtils
