#pragma once
#include <stdint.h>
#include <thread>
#include <atomic>
#include <deque>
#include <mutex>
#include <span>
#include <vector>
#include <functional>
#include <condition_variable>
#include <set>
#include <universalcan/GenericCan.h>

/**
 * @brief Sends commands to Rover CAN slave devices and receives broadcasts
 *
 * Uses GenericCan as the transport to communicate with devices, identified by Group ID and Device ID.
 * Primarily use the CAN Master on Linux.
 * Examples are provided in the examples folder.
 */
class RoverCanMaster
{
public:
  /**
   * @brief Constructs the CAN Master.
   * @param can Appropriate CAN Interface. If on Linux, use SocketCanWrapper. If on embedded, use EQUCAN.
   */
  RoverCanMaster(GenericCan &can);
  ~RoverCanMaster();

  /**
   * @brief Sends an ping command to the selected CAN Bus group and device.
   * @param group The group's master ID.
   * @param device The device ID.
   */
  void ping(uint8_t group, uint8_t device) const;
  /**
   * @brief Sends an e-stop command to the selected CAN Bus group and device.
   * @param group The group's master ID.
   * @param device The device ID.
   */
  void estop(uint8_t group, uint8_t device) const;
  /**
   * @brief Sends an tx_int8 command to the selected CAN Bus group and device. Can send up to 8 int8s.
   * @param group The group's master ID.
   * @param device The device ID.
   * @param nums A 8 length array of int8s.
   */
  void tx_int8(uint8_t group, uint8_t device, std::span<const int8_t, 8> nums) const;
  /**
   * @brief Sends an tx_int16 command to the selected CAN Bus group and device.
   * @param group The group's master ID.
   * @param device The device ID.
   * @param nums A 4 length array of int16s.
   */
  void tx_int16(uint8_t group, uint8_t device, std::span<const int16_t, 4> nums) const;
  /**
   * @brief Sends an tx_int8 command to the selected CAN Bus group and device.
   * @param group The group's master ID.
   * @param device The device ID.
   * @param A 2 length array of floats.
   */
  void tx_float(uint8_t group, uint8_t device, std::span<const float, 2> nums) const;
  /**
   * @brief Send an arbitrary byte buffer.
   * @param group Group of intended device.
   * @param device Identifier of intended device.
   * @param data Arbitrary byte buffer.
   */
  void tx_data(uint8_t group, uint8_t device, std::span<const uint8_t, 8> data) const;
  /**
   * @brief Send an arbitrary byte buffer. Offered as a second function hook to use for added utility.
   * @param group Group of intended device.
   * @param device Identifier of intended device.
   * @param data Arbitrary byte buffer.
   */
  void tx_data2(uint8_t group, uint8_t device, std::span<const uint8_t, 8> data) const;

  void (*handle_ping)(uint8_t, uint8_t) =
      [](uint8_t, uint8_t) {};
  void (*handle_br_int8)(uint8_t, uint8_t, std::span<const int8_t, 8>) =
      [](uint8_t, uint8_t, std::span<const int8_t, 8>) {};
  void (*handle_br_int16)(uint8_t, uint8_t, std::span<const int16_t, 4>) =
      [](uint8_t, uint8_t, std::span<const int16_t, 4>) {};
  void (*handle_br_float)(uint8_t, uint8_t, std::span<const float, 2>) =
      [](uint8_t, uint8_t, std::span<const float, 2>) {};
  void (*handle_br_data)(uint8_t, uint8_t, std::span<const uint8_t, 8>) =
      [](uint8_t, uint8_t, std::span<const uint8_t, 8>) {};
  void (*handle_br_data2)(uint8_t, uint8_t, std::span<const uint8_t, 8>) =
      [](uint8_t, uint8_t, std::span<const uint8_t, 8>) {};

  void start_listen();
  void stop_listen();
  /**
   * @brief Adds a device to the single heartbeat worker's 500 ms ping cycle.
   *        Duplicate additions have no effect. The worker starts on the first addition.
   * @param group Group ID, from 0 to 3.
   * @param device Device ID, from 0 to 31.
   * @throws std::invalid_argument If either ID is out of range.
   * @note  Start/stop calls may run concurrently. The transport must outlive
   *        this master and support heartbeat writes alongside other CAN operations.
   */
  void start_heartbeat(uint8_t group, uint8_t device);
  /**
   * @brief Removes a device from the heartbeat cycle; unknown devices are ignored.
   *        Waits for any in-flight heartbeat write before returning. The worker sleeps
   *        when no targets remain and is stopped and joined when the master is destroyed.
   * @param group Group ID, from 0 to 3.
   * @param device Device ID, from 0 to 31.
   * @throws std::invalid_argument If either ID is out of range.
   * @note  Do not call from the transport's writeMSG implementation.
   */
  void stop_heartbeat(uint8_t group, uint8_t device);

  std::vector<CANFrame> frame_history() const;
  std::function<void()> on_frame_received;
private:
  GenericCan &can_;
  std::atomic<bool> listening_{false};
  std::jthread listen_worker_;
  std::deque<CANFrame> frame_history_;
  mutable std::mutex frame_history_mtx_;
  std::mutex heartbeat_mtx_;
  std::condition_variable heartbeat_cv_;
  std::set<uint16_t> heartbeat_ids_;
  std::jthread heartbeat_worker_;

  void heartbeat_thread(std::stop_token stop);
  void listen_thread();
};
