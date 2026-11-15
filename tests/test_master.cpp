#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <universalcan/RoverCanMaster.h>
#include <universalcan/SocketCAN.h>
#include <universalcan/CanTypes.h>
#include <universalcan/CanId.h>

#include <cstring>
#include <span>

using ::testing::_;

class MockCanWrapper : public SocketCAN {
public:
  MockCanWrapper() : SocketCAN("vcan0") {}
  MOCK_METHOD(int, writeMSG, (uint32_t IdAndFlags, const char *data, uint8_t length), (override));
  MOCK_METHOD(bool, available, (), (override));
  MOCK_METHOD(CANFrame, readMSG, (), (override));
  MOCK_METHOD(bool, availableFrom, (uint32_t Id, uint32_t Mask), (override));
  MOCK_METHOD(CANFrame, readMSGFrom, (uint32_t id, uint32_t mask), (override));
  MOCK_METHOD(bool, set_socket_filter,
              (const uint32_t* can_ids, const uint32_t* can_masks, std::size_t count),
              (override));
};

// 2. Test Fixture for common setup
class RoverCanMasterTest : public ::testing::Test {
protected:
  MockCanWrapper mock_can;
  uint8_t group_id = 3;
  uint8_t device_id = 31;
  uint32_t master_id = (group_id << 5) | (device_id);
  // Instantiate the class under test
  RoverCanMaster *master;

  static void SetUpTestSuite() {
    if (!system("sudo modprobe vcan")) throw "Could not setup test suite";
    if (!system("sudo ip link add dev vcan0 type vcan")) throw "Could not set up test suite";
    if (!system("sudo ip link set up vcan0")) throw "Could not set up test suite";
  }

  static void TearDownTestSuite() {
    int ret = system("sudo ip link delete vcan0 2>/dev/null");
    (void)ret;
  }

  void SetUp() override {
    master = new RoverCanMaster(mock_can);
  }

  void TearDown() override {
    delete master;
  }
};

// --- Test Cases ---
// test ping
TEST_F(RoverCanMasterTest, PingSendsCorrectHeaderAndEmptyPayload) {
  uint8_t group = 2;
  uint8_t device = 2;
  uint16_t expected_header = ((group & 0b11) << 9) |
                             ((device & 0b11111) << 4) |
                             (CommandID::Ping & 0b1111);

  // Expect writeMSG to be called with the right header, no data, and length 0
  EXPECT_CALL(mock_can, writeMSG(expected_header, 0, 0))
      .Times(1);

  master->ping(group, device);
}

// test e-stop
TEST_F(RoverCanMasterTest, EstopSendsCorrectHeaderAndEmptyPayload) {
  uint8_t group = 3;
  uint8_t device = 10;
  uint16_t expected_header = ((group & 0b11) << 9) |
                             ((device & 0b11111) << 4) |
                             (CommandID::EStop & 0b1111);

  EXPECT_CALL(mock_can, writeMSG(expected_header, nullptr, 0))
      .Times(1);

  master->estop(group, device);
}

// test tx_int8
TEST_F(RoverCanMasterTest, TxInt8SendsCorrectPayloadData) {
  uint8_t group = 0;
  uint8_t device = 4;
  uint16_t expected_header = ((group & 0b11) << 9) |
                             ((device & 0b11111) << 4) |
                             (CommandID::TxInt8 & 0b1111);

  int8_t test_numbers[8] = {1, -2, 3, -4, 5, -6, 7, -8};

  // We verify writeMSG is called with the expected header and 8 bytes of data
  EXPECT_CALL(mock_can, writeMSG(expected_header, _, 8))
      .WillOnce([&](uint32_t header, const char *data, uint8_t length)
                {
            // Verify data integrity inside the buffer payload
            for(int i = 0; i < 8; ++i) {
                EXPECT_EQ((int8_t)data[i], test_numbers[i]);
            }
            return 0; });

  master->tx_int8(group, device, test_numbers);
}

// test tx_int16
TEST_F(RoverCanMasterTest, TxInt16SendsCorrectPayloadData) {
  uint8_t group = 1;
  uint8_t device = 1;
  uint16_t expected_header = ((group & 0b11) << 9) |
                             ((device & 0b11111) << 4) |
                             (CommandID::TxInt16 & 0b1111);

  int16_t test_numbers[4] = {1000, -2000, 3000, -4000};

  // 4 elements * 2 bytes each = 8 bytes
  EXPECT_CALL(mock_can, writeMSG(expected_header, _, 8))
    .WillOnce([&](uint32_t header, const char *data, uint8_t length) {
      int16_t received_numbers[4];
      std::memcpy(received_numbers, data, 8);

      for(int i = 0; i < 4; ++i) {
          EXPECT_EQ(received_numbers[i], test_numbers[i]);
      }
      return 0;
    });

  master->tx_int16(group, device, test_numbers);
}

// test tx_float
TEST_F(RoverCanMasterTest, TxFloatSendsCorrectPayloadData) {
  uint8_t group = 2;
  uint8_t device = 8;
  uint16_t expected_header = ((group & 0b11) << 9) |
                             ((device & 0b11111) << 4) |
                             (CommandID::TxFloat & 0b1111);

  float test_numbers[2] = {1.23f, 4.56f};

  EXPECT_CALL(mock_can, writeMSG(expected_header, _, 8))
    .WillOnce([&](uint32_t header, const char *data, uint8_t length) {
      float received_floats[2];
      std::memcpy(received_floats, data, 8);

      EXPECT_FLOAT_EQ(received_floats[0], test_numbers[0]);
      EXPECT_FLOAT_EQ(received_floats[1], test_numbers[1]);
      return 0;
    });

  master->tx_float(group, device, test_numbers);
}

// test tx_data
TEST_F(RoverCanMasterTest, TxDataSendsCorrectPayloadData)
{
  uint8_t group = 0;
  uint8_t device = 12;
  uint16_t expected_header = ((group & 0b11) << 9) |
                             ((device & 0b11111) << 4) |
                             (CommandID::TxData & 0b1111);

  uint8_t test_data[8] = {0xAA, 0xBB, 0xCC, 0xDD, 0x11, 0x22, 0x33, 0x44};

  EXPECT_CALL(mock_can, writeMSG(expected_header, _, 8))
    .WillOnce([&](uint32_t header, const char *data, uint8_t length) {
      for(int i = 0; i < 8; ++i) {
          EXPECT_EQ((uint8_t)data[i], test_data[i]);
      }
      return 0;
    });

  master->tx_data(group, device, test_data);
}

TEST_F(RoverCanMasterTest, ConfigureSocketHardwareFiltersAndRead)
{
  uint32_t expected_ids[8] = {0};
  uint32_t expected_masks[8] = {0};
  expected_ids[0]   = CommandID::BrInt8;
  expected_masks[0] = HeaderMask::CmdMask;

  EXPECT_CALL(mock_can, set_socket_filter(_, _, 8))
    .Times(1);
  mock_can.set_socket_filter(expected_ids, expected_masks, 8);

  CANFrame broadcast_msg;
  broadcast_msg.can_id = (2 << 9) | (2 << 4) | CommandID::BrInt8;
  broadcast_msg.can_dlc = 8;
  std::memset(broadcast_msg.data, 5, 8);

  CANFrame transmit_msg;
  transmit_msg.can_id = (2 << 9) | (2 << 4) | CommandID::TxInt8;
  transmit_msg.can_dlc = 8;
  std::memset(transmit_msg.data, 9, 8);

  EXPECT_CALL(mock_can, available())
    .WillOnce(::testing::Return(true))
    .WillOnce(::testing::Return(true))
    .WillRepeatedly(::testing::Return(false));

  EXPECT_CALL(mock_can, readMSG())
    .WillOnce(::testing::Return(transmit_msg))
    .WillOnce(::testing::Return(broadcast_msg));


  master->handle_br_int8 = +[](uint8_t group, uint8_t device, std::span<const int8_t, 8> data) {
      EXPECT_EQ(group, 2);
      EXPECT_EQ(device, 2);
      EXPECT_EQ(data[0], 5);
  };

  master->start_listen_thread();

  std::this_thread::sleep_for(std::chrono::milliseconds(10));

  master->stop_listen_thread();

}
