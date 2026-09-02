#pragma once
#include <stdint.h>
#include <thread>
#include <atomic>
#include <deque>
#include <mutex>
#include <span>
#include <vector>
#include <functional>
#include <stdint.h>
#include <universalcan/GenericCan.h>
#include <span>

#pragma once


class RoverCanMaster
{
public:
  /// @brief Constructs the CAN Master
  /// @param myCan Appropriate CAN Interface. If on Linux, use SocketCanWrapper. If on embedded, use EQUCAN.
  /// @param master_id The Master's CAN id
  RoverCanMaster(GenericCan &myCan);
  void ping(uint8_t group, uint8_t device) const;
  void estop(uint8_t group, uint8_t device) const;
  void tx_int8(uint8_t group, uint8_t device, std::span<const int8_t, 8> nums) const;
  void tx_int16(uint8_t group, uint8_t device, std::span<const int16_t, 4> nums) const;
  void tx_float(uint8_t group, uint8_t device, std::span<const float, 2> nums) const;
  /// @brief Send an arbitrary byte buffer
  /// @param group Group of intended device
  /// @param device Identifier of intended device
  /// @param data Arbitrary byte buffer
  void tx_data(uint8_t group, uint8_t device, std::span<const uint8_t, 8> data) const;
  void tx_data2(uint8_t group, uint8_t device, std::span<const uint8_t, 8> data) const;

  void (*handle_ping)(uint8_t, uint8_t);
  void (*handle_br_int8)(uint8_t, uint8_t, std::span<const int8_t, 8>);
  void (*handle_br_int16)(uint8_t, uint8_t, std::span<const int16_t, 4>);
  void (*handle_br_float)(uint8_t, uint8_t, std::span<const float, 2>);
  void (*handle_br_data)(uint8_t, uint8_t, std::span<const uint8_t, 8>);
  void (*handle_br_data2)(uint8_t, uint8_t, std::span<const uint8_t, 8>);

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

  void listen_thread();
};
