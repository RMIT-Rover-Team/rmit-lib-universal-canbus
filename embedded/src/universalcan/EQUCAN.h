#pragma once

#include <CANBus-SOLDERED.h>
#include <stdint.h>
#include <universalcan/GenericCan.h>

struct EquCanConfig {
    MCP_BITTIME_SETUP speed = CAN_125KBPS;
    uint8_t cs_pin = 10;
    uint8_t interrupt_pin = 7;
};

constexpr EquCanConfig Config{};

constexpr uint8_t DataLen = CanDataLength;  //canbus message size
constexpr uint32_t CAN_RTR = 0x40000000;

//#define RATCAN_USEISR
//#define RATCAN_DEBUG

class EQUCAN: public GenericCan {
    private:
      const EquCanConfig config_;
      CANBus CAN_;
      CANFrame buffered_frame_{};
      bool frame_queued_ = false;

    public:
        explicit EQUCAN(EquCanConfig config = Config);

        CANFrame readMSG() override;
        CANFrame readMSGFrom(uint32_t Id, uint32_t Mask) override;
        CANFrame readMSGFrom(uint32_t Id, uint32_t Mask, uint32_t timeout_ms) override;

        int writeMSG_RTR(uint32_t IdAndFlags, const char* data, uint8_t length);
        int writeMSG(uint32_t IdAndFlags, const char* data, uint8_t length) override;

        void clearBuffer() override;

        bool available() override;
        bool availableFrom(uint32_t Id, uint32_t Mask) override;

        bool set_socket_filter(
            const uint32_t can_ids[],
            const uint32_t can_masks[],
            size_t count
        ) override;

        ~EQUCAN();
};
