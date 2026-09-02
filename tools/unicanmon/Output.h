#pragma once

#include <string>

#include <universalcan/GenericCan.h>

namespace unicanmon::output {

std::string format_can_line(const CANFrame& frame, bool raw);

}  // namespace unicanmon::output
