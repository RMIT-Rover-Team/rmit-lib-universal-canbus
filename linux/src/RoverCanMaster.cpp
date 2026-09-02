#include "RoverCanMaster.h"
#include <universalcan/CommandUtils.h>
#include <universalcan/CanTypes.h>
#include <universalcan/CanId.h>

#include <cstring>
#include <iostream>
#include <span>

RoverCanMaster::RoverCanMaster(GenericCan& my_can) : can(my_can) {}

void RoverCanMaster::ping(uint8_t group, uint8_t device) const {
  // printf("Ping\n");
  Command myCommand;

  // WRITE MSG
  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::Ping,
  });
  can.writeMSG(canbus_header, 0, 0);
}

void RoverCanMaster::estop(uint8_t group, uint8_t device) const {
  // printf("Estop\n");
  Command myCommand;

  // WRITE MSG
  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::EStop,
  });
  can.writeMSG(canbus_header, 0, 0);
}

void RoverCanMaster::tx_int8(uint8_t group, uint8_t device, std::span<const int8_t, 8> numbers) const{
  // printf("Tx_int8");
  Command myCommand;

  // generate header
  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::TxInt8,
  });

  // generate payload
  for (size_t i = 0; i < 8; i++) {
    myCommand.addInt8(numbers[i]);
  }

  can.writeMSG(
    canbus_header,
    reinterpret_cast<const char*>(myCommand.getBuffer()),
    myCommand.getBufferLength()
  );
}

void RoverCanMaster::tx_int16(uint8_t group, uint8_t device, std::span<const int16_t, 4> numbers) const {
  // printf("Tx_int16");
  Command myCommand;

  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::TxInt16,
  });

  for (size_t i = 0; i < 4; i++) {
    myCommand.addInt16(numbers[i]);
  }

  can.writeMSG(
    canbus_header,
    reinterpret_cast<const char*>(myCommand.getBuffer()),
    myCommand.getBufferLength()
  );
}

void RoverCanMaster::tx_float(uint8_t group, uint8_t device, std::span<const float, 2> numbers) const {
  // printf("Tx_float");
  Command myCommand;

  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::TxFloat,
  });

  for (size_t i = 0; i < 2; i++) {
    myCommand.addFloat(numbers[i]);
  }

  can.writeMSG(
    canbus_header,
    reinterpret_cast<const char*>(myCommand.getBuffer()),
    myCommand.getBufferLength()
  );
}

void RoverCanMaster::tx_data(uint8_t group, uint8_t device, std::span<const uint8_t, 8> data) const {
  // printf("Tx_data");
  Command myCommand;

  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::TxData,
  });

  for (size_t i = 0; i < 8; i++) {
    myCommand.addUInt8(data[i]);
  }

  can.writeMSG(
    canbus_header,
    reinterpret_cast<const char*>(myCommand.getBuffer()),
    myCommand.getBufferLength()
  );
}

void RoverCanMaster::tx_data2(uint8_t group, uint8_t device, std::span<const uint8_t, 8> data) const {
  // printf("Tx_data");
  Command myCommand;

  uint16_t canbus_header = HeaderUtils::encode(Header {
    .group_id = group,
    .device_id = device,
    .command_id = CommandID::TxData2,
  });

  for (size_t i = 0; i < 8; i++) {
    myCommand.addUInt8(data[i]);
  }

  can.writeMSG(
    canbus_header,
    reinterpret_cast<const char*>(myCommand.getBuffer()),
    myCommand.getBufferLength()
  );
}

std::vector<CANFrame> RoverCanMaster::frame_history() const {
  std::lock_guard<std::mutex> lock(frame_history_mtx_);
  return {frame_history_.begin(), frame_history_.end()};
}

void RoverCanMaster::listen_thread() {
  std::cout << "Listen thread started!" << std::endl;
  while (listening) {
    if (can.available()){
      CANFrame message = can.readMSG();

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
          break;
        }
      }
    }
  }
}

void RoverCanMaster::start_listen_thread() {
  if (listening) return;
  listening = true;
  listen_worker = std::thread(&RoverCanMaster::listen_thread, this);
}

void RoverCanMaster::stop_listen_thread() {
  if (listening) {
    listening = false;
    if (listen_worker.joinable()) {
      listen_worker.join();
    }
  }
}
