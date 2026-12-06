#pragma once

#include <stdint.h>

namespace PayloadID {
enum Value : uint8_t {
  ArmEndEffector,
  Science,
  Excavator,
  Gimbal,
  PDB,
};
}  // namespace PayloadID

namespace GroupID {
enum Value : uint8_t {
  Onboard = 0x0,
  Payload = 0x2,
};
}  // namespace GroupID

namespace CommandID {
enum Value : uint8_t {
  Ping    = 0x0,
  EStop   = 0x1,
  TxInt8  = 0x2,
  TxInt16 = 0x3,
  TxFloat = 0x4,
  TxData  = 0x5,
  TxData2 = 0x6,
  BrInt8  = 0xA,
  BrInt16 = 0xB,
  BrFloat = 0xC,
  BrData  = 0xD,
  BrData2 = 0xE,
};
}  // namespace CommandID
