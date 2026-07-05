#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "RoverCanMaster.h"
#include "SocketCanWrapper.h"
#include "CanTypes.h"

using ::testing::_;
using ::testing::ElementsAre;

class MockCanWrapper : public WrappedCANBus {
public:
  MockCanWrapper() : WrappedCANBus("vcan0") {}
  MOCK_METHOD(int, writeMSG, (uint32_t IdAndFlags, const char *data, uint8_t length), (override));
};

// 2. Test Fixture for common setup
class RoverCanMasterTest : public ::testing::Test {
protected:
  MockCanWrapper mock_can;
  uint8_t master_id = 1;
  // Instantiate the class under test
  RoverCanMaster *master;

  static void SetUpTestSuite() {
    system("sudo modprobe vcan");
    system("sudo ip link add dev vcan0 type vcan");
    system("sudo ip link set up vcan0");
  }
  
  static void TearDownTestSuite() {
    int ret = system("sudo ip link delete vcan0 2>/dev/null");
    (void)ret;
  }
  
  void SetUp() override {
    master = new RoverCanMaster(mock_can, master_id);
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
                             (CommandID::PING & 0b1111);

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
                             (CommandID::ESTOP & 0b1111);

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
                             (CommandID::TXINT8 & 0b1111);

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
                             (CommandID::TXINT16 & 0b1111);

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
                             (CommandID::TXFLOAT & 0b1111);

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
                             (CommandID::TXDATA & 0b1111);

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