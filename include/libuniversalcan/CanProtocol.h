#pragma once

#include <stdint.h>

namespace CanProtocol {

constexpr uint16_t DEVICE_MASK  = 0x7F0;
constexpr uint16_t COMMAND_MASK = 0x00F;

constexpr uint16_t MOTOR_COMMAND_ID = 0x120;
constexpr uint16_t ESTOP_ID         = 0x001;

}