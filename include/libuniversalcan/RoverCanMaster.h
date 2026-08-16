#pragma once
#include "GenericCan.h"
#include "CommandUtils.h"
#include <iostream>
#include <utility>
#include <tuple>
#include <cstring>
#include <stdint.h>
#include <thread>
#include <atomic>
#include <deque>
#include <mutex>
#include <vector>
#include <condition_variable>
#include <functional>

namespace HeaderLayout
{
  constexpr int GROUP_ID_SIZE = 2;
  constexpr int DEVICE_ID_SIZE = 5;
  constexpr int CMD_ID_SIZE = 4;
}

namespace HeaderMask
{
  constexpr int GROUP_MASK = 0b11000000000;
  constexpr int DEVICE_MASK = 0b00111110000;
  constexpr int CMD_MASK = 0b00000001111;
  constexpr int CMD_BR_MASK = 0b00000001000;
}

class RoverCanMaster
{
public:
  /// @brief Constructs the CAN Master
  /// @param myCan Appropriate CAN Interface. If on Linux, use SocketCanWrapper. If on embedded, use EQUCAN.
  /// @param master_id The Master's CAN id
  RoverCanMaster(GenericCan &myCan);
  void ping(uint8_t group, uint8_t device);
  void estop(uint8_t group, uint8_t device);
  void tx_int8(uint8_t group, uint8_t device, int8_t nums[8]);
  void tx_int16(uint8_t group, uint8_t device, int16_t nums[4]);
  void tx_float(uint8_t group, uint8_t device, float nums[2]);
  /// @brief Send an arbitrary byte buffer
  /// @param group Group of intended device
  /// @param device Identifier of intended device
  /// @param data Arbitrary byte buffer
  void tx_data(uint8_t group, uint8_t device, uint8_t data[8]);
  void tx_data2(uint8_t group, uint8_t device, uint8_t data[8]);

  void (*handle_ping)(uint8_t, uint8_t);
  void (*handle_br_int8)(uint8_t, uint8_t, int8_t[8]);
  void (*handle_br_int16)(uint8_t, uint8_t, int16_t[4]);
  void (*handle_br_float)(uint8_t, uint8_t, float[2]);
  void (*handle_br_data)(uint8_t, uint8_t, uint8_t[8]);
  void (*handle_br_data2)(uint8_t, uint8_t, uint8_t[8]);
  
  void start_listen_thread();
  void stop_listen_thread();
  std::vector<CANFrame> frame_history() const;
  std::function<void()> on_frame_received;
private:
  GenericCan &can;
  std::atomic<bool> listening{false};
  std::thread listen_worker;
  std::deque<CANFrame> frame_history_;
  mutable std::mutex frame_history_mtx_;

  /// @brief Generates a CAN Bus header.
  /// @param group The group ID of the device
  /// @param device The device ID of the device
  /// @param command The command to be used
  /// @return Returns the header frame
  uint16_t generate_header(uint8_t group, uint8_t device, uint8_t command);

  void listen_thread();
};