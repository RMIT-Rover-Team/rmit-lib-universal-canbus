#pragma once

typedef enum {
  ARM_END_EFFECTOR,
  SCIENCE,
  EXCAVATOR,
  GIMBAL,
  PDB,
} Payload;

typedef enum {
  ONBOARD = 0x0,
  PAYLOAD = 0x2,
} GroupID;

typedef enum {
  PING    = 0x0,
  ESTOP   = 0x1,
  TXINT8  = 0x2,
  TXINT16 = 0x3,
  TXFLOAT = 0x4,
  TXDATA  = 0x5,
  TXDATA2 = 0x6, 
  BRINT8  = 0xA,
  BRINT16 = 0xB,
  BRFLOAT = 0xC,
  BRDATA  = 0xD,
  BRDATA2 = 0XE,
} CommandID;
