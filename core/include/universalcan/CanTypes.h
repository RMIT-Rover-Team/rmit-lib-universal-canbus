#pragma once

typedef enum {
  ArmEndEffector,
  Science,
  Excavator,
  Gimbal,
  PDB,
} PayloadID;

typedef enum {
  Onboard = 0x0,
  Payload = 0x2,
} GroupID;

typedef enum {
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
  BrData2 = 0XE,
} CommandID;
