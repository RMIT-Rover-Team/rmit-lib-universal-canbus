#include <universalcan/RoverCanMaster.h>
#include <universalcan/CommandUtils.h>
#include <universalcan/CanTypes.h>
#include <universalcan/CanID.h>

#include <cstring>
#include <iostream>
#include <span>
#include <chrono>
#include <stdexcept>

namespace {

uint16_t heartbeat_id(uint8_t group, uint8_t device) {
  if (group > 3 || device > 31) {
    throw std::invalid_argument("CAN heartbeat requires group 0..3 and device 0..31");
  }
  return HeaderUtils::encode(Header{group, device, CommandID::Ping});
}

} // namespace

RoverCanMaster::RoverCanMaster(GenericCan& my_can) : can_(my_can) {}

RoverCanMaster::~RoverCanMaster() {
  {
    std::lock_guard lock(heartbeat_mtx_);
    heartbeat_worker_.request_stop();
  }
  heartbeat_cv_.notify_all();
  if (heartbeat_worker_.joinable()) {
    heartbeat_worker_.join();
  }
  stop_listen();
}

void RoverCanMaster::ping(uint8_t group, uint8_t device) const {
  // printf("Ping\n");
  Command command;

  // WRITE MSG
  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::Ping,
  });
  can_.writeMSG(canbus_header, 0, 0);
}

void RoverCanMaster::estop(uint8_t group, uint8_t device) const {
  // printf("Estop\n");
  Command command;

  // WRITE MSG
  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::EStop,
  });
  can_.writeMSG(canbus_header, 0, 0);
}

void RoverCanMaster::tx_int8(uint8_t group, uint8_t device, std::span<const int8_t, 8> numbers) const{
  // printf("Tx_int8");
  Command command;

  // generate header
  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::TxInt8,
  });

  // generate payload
  for (size_t i = 0; i < 8; i++) {
    command.addInt8(numbers[i]);
  }

  can_.writeMSG(
    canbus_header,
    reinterpret_cast<const char*>(command.getBuffer()),
    command.getBufferLength()
  );
}

void RoverCanMaster::tx_int16(uint8_t group, uint8_t device, std::span<const int16_t, 4> numbers) const {
  // printf("Tx_int16");
  Command command;

  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::TxInt16,
  });

  for (size_t i = 0; i < 4; i++) {
    command.addInt16(numbers[i]);
  }

  can_.writeMSG(
    canbus_header,
    reinterpret_cast<const char*>(command.getBuffer()),
    command.getBufferLength()
  );
}

void RoverCanMaster::tx_float(uint8_t group, uint8_t device, std::span<const float, 2> numbers) const {
  // printf("Tx_float");
  Command command;

  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::TxFloat,
  });

  for (size_t i = 0; i < 2; i++) {
    command.addFloat(numbers[i]);
  }

  can_.writeMSG(
    canbus_header,
    reinterpret_cast<const char*>(command.getBuffer()),
    command.getBufferLength()
  );
}

void RoverCanMaster::tx_data(uint8_t group, uint8_t device, std::span<const uint8_t, 8> data) const {
  // printf("Tx_data");
  Command command;

  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::TxData,
  });

  for (size_t i = 0; i < 8; i++) {
    command.addUInt8(data[i]);
  }

  can_.writeMSG(
    canbus_header,
    reinterpret_cast<const char*>(command.getBuffer()),
    command.getBufferLength()
  );
}

void RoverCanMaster::tx_data2(uint8_t group, uint8_t device, std::span<const uint8_t, 8> data) const {
  // printf("Tx_data");
  Command command;

  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::TxData2,
  });

  for (size_t i = 0; i < 8; i++) {
    command.addUInt8(data[i]);
  }

  can_.writeMSG(
    canbus_header,
    reinterpret_cast<const char*>(command.getBuffer()),
    command.getBufferLength()
  );
}

std::vector<CANFrame> RoverCanMaster::frame_history() const {
  std::lock_guard<std::mutex> lock(frame_history_mtx_);
  return {frame_history_.begin(), frame_history_.end()};
}

void RoverCanMaster::listen_thread() {
  std::cout << "Listen thread started!" << std::endl;
  while (listening_) {
    if (can_.available()){
      CANFrame message = can_.readMSG();

      {
        std::lock_guard<std::mutex> lock(frame_history_mtx_);
        frame_history_.push_back(message);

        if (frame_history_.size() > 1000) {
          frame_history_.pop_front();
        }
        if (on_frame_received) {
          on_frame_received();
        }
      }
      int group_id  = (message.can_id &
                        HeaderMask::GroupMask) >>
                       (HeaderLayout::DeviceIdSize + HeaderLayout::CmdIdSize);
      int device_id = (message.can_id &
                        HeaderMask::DeviceMask) >>
                        HeaderLayout::CmdIdSize;
      int cmd_id    = (message.can_id &
                        HeaderMask::CmdMask);

      switch(cmd_id) {
        case CommandID::Ping: {
          (*handle_ping)(group_id, device_id);
          std::cout << "Implement later" << std::endl;
          break;
        }
        case CommandID::BrInt8: {
          if (message.can_dlc < sizeof(int8_t) * 8) break;

          int8_t data[8] = {};
          std::memcpy(data, message.data, sizeof(data));
          (*handle_br_int8)(group_id, device_id, std::span<const int8_t, 8>{data});
          break;
        }
        case CommandID::BrInt16: {
          if (message.can_dlc < sizeof(int16_t) * 4) break;

          int16_t data[4] = {};
          std::memcpy(data, message.data, sizeof(data));
          (*handle_br_int16)(group_id, device_id, std::span<const int16_t, 4>{data});
          break;
        }
        case CommandID::BrFloat: {
          static_assert(sizeof(float) == 4, "CAN protocol requires 32-bit floats");
          if (message.can_dlc < sizeof(float) * 2) break;

          float data[2] = {};
          std::memcpy(data, message.data, sizeof(data));
          (*handle_br_float)(group_id, device_id, std::span<const float, 2>{data});
          break;
        }
        case CommandID::BrData: {
          if (message.can_dlc < sizeof(uint8_t) * 8) break;

          uint8_t data[8] = {};
          std::memcpy(data, message.data, sizeof(data));
          (*handle_br_data)(group_id, device_id, std::span<const uint8_t, 8>{data});
          break;
        }
        case CommandID::BrData2: {
          if (message.can_dlc < sizeof(uint8_t) * 8) break;

          uint8_t data[8] = {};
          std::memcpy(data, message.data, sizeof(data));
          (*handle_br_data2)(group_id, device_id, std::span<const uint8_t, 8>{data});
          break;
        }
      }
    }
  }
}

void RoverCanMaster::heartbeat_thread(std::stop_token stop) {
  std::unique_lock lock(heartbeat_mtx_);
  while (!stop.stop_requested()) {
    heartbeat_cv_.wait(lock, [&] {
      return stop.stop_requested() || !heartbeat_ids_.empty();
    });
    if (stop.stop_requested()) break;

    // Serialize target removal with sends: once stop_heartbeat returns, no
    // subsequent heartbeat can be sent to that target unless it is added again.
    for (const auto id : heartbeat_ids_) {
      can_.writeMSG(id, nullptr, 0);
    }

    heartbeat_cv_.wait_for(lock, std::chrono::milliseconds{500}, [&] {
      return stop.stop_requested() || heartbeat_ids_.empty();
    });
  }
}
void RoverCanMaster::start_listen() {
  if (listening_) return;
  listening_ = true;
  listen_worker_ = std::jthread(&RoverCanMaster::listen_thread, this);
}

void RoverCanMaster::start_heartbeat(uint8_t group, uint8_t device) {
  const uint16_t id = heartbeat_id(group, device);
  {
    std::lock_guard lock(heartbeat_mtx_);
    if (!heartbeat_worker_.joinable()) {
      heartbeat_worker_ = std::jthread([this](std::stop_token stop) {
        heartbeat_thread(stop);
      });
    }
    heartbeat_ids_.insert(id);
  }
  heartbeat_cv_.notify_one();
}

void RoverCanMaster::stop_listen() {
  if (listening_) {
    listening_ = false;
    if (listen_worker_.joinable()) {
      listen_worker_.join();
    }
  }
}

void RoverCanMaster::stop_heartbeat(uint8_t group, uint8_t device) {
  const uint16_t id = heartbeat_id(group, device);
  {
    std::lock_guard lock(heartbeat_mtx_);
    heartbeat_ids_.erase(id);
  }
  heartbeat_cv_.notify_one();
}
