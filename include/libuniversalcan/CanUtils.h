#pragma once

#include <stdint.h>

namespace CanUtils {

// can_id
[[nodiscard]] constexpr uint16_t generate_can_id(
    const uint8_t group_id,
    const uint8_t device_id,
    const uint8_t command_id
) noexcept {
    return static_cast<uint16_t>(
        ((group_id & 0x03) << 9u) |
        ((device_id & 0x1F) << 4u) |
        (command_id & 0x0F)
    );
}

inline void parse_can_id(
    uint16_t can_id,
    uint8_t* group_id,
    uint8_t* device_id,
    uint8_t* command_id
) noexcept {
    if (group_id != nullptr) { *group_id = (can_id >> 9u) & 0x03; }
    if (device_id != nullptr) { *device_id = (can_id >> 4u) & 0x1F; }
    if (command_id != nullptr) { *command_id = can_id & 0x0F; }
}

} // namespace CanUtils
