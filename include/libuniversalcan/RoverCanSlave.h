#pragma once
#include <stdint.h>

#include "CanTypes.h"
#include "CanUtils.h"
#include "CanProtocol.h"
#include "GenericCan.h"

class RoverCanSlave {
public:
  RoverCanSlave(GenericCan* can_bus);

  void listen();
  void noBlockListenTick();

  // Function pointers for command handlers   
  void (*handle_ping)() = &RoverCanSlave::handle_simple_call;
  void (*handle_estop)() = &RoverCanSlave::handle_simple_call;
  void (*handle_tx_int8)(uint8_t device_id, int8_t nums[8]) = &RoverCanSlave::handle_tx_int8_call;
  void (*handle_tx_int16)(uint8_t device_id, int16_t nums[4]) = &RoverCanSlave::handle_tx_int16_call;
  void (*handle_tx_float)(uint8_t device_id, float nums[2]) = &RoverCanSlave::handle_tx_float_call;
  void (*handle_tx_data)(uint8_t device_id, uint8_t nums[8]) = &RoverCanSlave::handle_tx_data_call;
  void (*handle_tx_data2)(uint8_t device_id, uint8_t nums[8]) = &RoverCanSlave::handle_tx_data_call;

  int br_int8(uint8_t group, uint8_t device, const int8_t values[8]);
  int br_int16(uint8_t group, uint8_t device, const int16_t values[4]);
  int br_float(uint8_t group, uint8_t device, const float values[2]);
  int br_data(uint8_t group_id, uint8_t device_id, const uint8_t data[8]);
  int br_data2(uint8_t group_id, uint8_t device_id, const uint8_t data[8]);

private:
  GenericCan* can;

  void dispatch(const CANFrame& frame);

  static uint16_t generate_can_id(uint8_t group_id, uint8_t device_id, uint8_t command_id);

  //Dummy handlers for uninitialised commands
  static void handle_simple_call();
  static void handle_tx_int8_call(uint8_t device_id, int8_t numbers[8]);
  static void handle_tx_int16_call(uint8_t device_id, int16_t numbers[4]);
  static void handle_tx_float_call(uint8_t device_id, float numbers[2]);
  static void handle_tx_data_call(uint8_t device_id, uint8_t numbers[8]);
};
