#include "Output.h"

#include <cstdint>
#include <cstring>
#include <iomanip>
#include <optional>
#include <sstream>
#include <type_traits>

#include "CanTypes.h"
#include "CanUtils.h"

namespace unicanmon::output {
namespace {

template <typename T>
std::optional<std::string> parse_can_data(
  const char* data,
  uint8_t data_length
) {
  static_assert(std::is_arithmetic_v<T>);
  static_assert(CanDataLength % sizeof(T) == 0);

  if (data == nullptr || data_length != CanDataLength) {
    return std::nullopt;
  }

  std::ostringstream output;
  output << '[';

  for (std::size_t i = 0; i < CanDataLength / sizeof(T); ++i) {
    T value{};
    std::memcpy(&value, data + (i * sizeof(T)), sizeof(T));

    if (i != 0) {
      output << ", ";
    }

    // int8_t and uint8_t are character types on most implementations, so
    // stream them as integers rather than as glyphs.
    if constexpr (std::is_same_v<T, int8_t>) {
      output << static_cast<int>(value);
    } else if constexpr (std::is_same_v<T, uint8_t>) {
      output << static_cast<unsigned>(value);
    } else {
      output << value;
    }
  }

  output << ']';
  return output.str();
}


std::optional<std::string> parse_br_output(const CANFrame& frame) {
  uint8_t group_id = 0;
  uint8_t device_id = 0;
  uint8_t command_id = 0;
  CanUtils::parse_can_id(
    static_cast<uint16_t>(frame.can_id & 0x7FF),
    &group_id,
    &device_id,
    &command_id
  );

  const char* command_name = nullptr;
  std::optional<std::string> parsed_data;

  switch (static_cast<CommandID>(command_id)) {
    case CommandID::TxInt8:
      command_name = "TXINT8";
      parsed_data = parse_can_data<int8_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::TxInt16:
      command_name = "TXINT16";
      parsed_data = parse_can_data<int16_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::TxFloat:
      command_name = "TXFLOAT";
      parsed_data = parse_can_data<float>(frame.data, frame.can_dlc);
      break;
    case CommandID::TxData:
      command_name = "TXDATA";
      parsed_data = parse_can_data<uint8_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::TxData2:
      command_name = "TXDATA2";
      parsed_data = parse_can_data<uint8_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::BrInt8:
      command_name = "BRINT8";
      parsed_data = parse_can_data<int8_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::BrInt16:
      command_name = "BRINT16";
      parsed_data = parse_can_data<int16_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::BrFloat:
      command_name = "BRFLOAT";
      parsed_data = parse_can_data<float>(frame.data, frame.can_dlc);
      break;
    case CommandID::BrData:
      command_name = "BRDATA";
      parsed_data = parse_can_data<uint8_t>(frame.data, frame.can_dlc);
      break;
    case CommandID::BrData2:
      command_name = "BRDATA2";
      parsed_data = parse_can_data<uint8_t>(frame.data, frame.can_dlc);
      break;
    default:
      return std::nullopt;
  }

  if (!parsed_data) {
    return std::nullopt;
  }

  std::ostringstream output;
  output << "Group " << static_cast<unsigned>(group_id)
         << ", Device " << static_cast<unsigned>(device_id)
         << ", " << command_name << ", " << *parsed_data;
  return output.str();
}

}  // namespace

std::string format_can_line(const CANFrame& frame, bool raw) {
  if (!raw) {
    if (const auto decoded = parse_br_output(frame)) {
      return *decoded;
    }
  }

  std::ostringstream output;
  output << std::hex << std::uppercase
         << frame.can_id
         << " [" << std::dec
         << static_cast<unsigned>(frame.can_dlc) << "]";

  for (std::size_t i = 0; i < frame.can_dlc; ++i) {
    output << ' ' << std::hex << std::setw(2) << std::setfill('0')
           << static_cast<unsigned>(static_cast<uint8_t>(frame.data[i]));
  }

  return output.str();
}

}  // namespace unicanmon::output
