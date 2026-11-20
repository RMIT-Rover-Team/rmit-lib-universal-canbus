/** @file
*/
// Minimal UniversalCAN slave: replies to tx_int8 commands by echoing the
// values back as a broadcast, and logs pings to Serial.
//
// Wiring: MCP2518FD breakout on the default SPI pins, CS on pin 10
// (see EquCanConfig in EQUCAN.h to change pins or bus speed).

#include <Arduino.h>
#include <universalcan/EQUCAN.h>
#include <universalcan/RoverCanSlave.h>

namespace {

// This node's address on the bus.
constexpr uint8_t GroupId = 1;
constexpr uint8_t DeviceId = 1;

// Handlers are plain function pointers, so they reach the slave through here.
RoverCanSlave* can_slave = nullptr;

void on_ping() {
  Serial.println(F("ping"));
}

void on_tx_int8(uint8_t device_id, const int8_t values[8]) {
  Serial.print(F("tx_int8 for device "));
  Serial.println(device_id);

  can_slave->br_int8(GroupId, DeviceId, values);
}

}  // namespace

void setup() {
  Serial.begin(9600);

  static EQUCAN equcan;
  static RoverCanSlave slave(&equcan);
  can_slave = &slave;

  can_slave->handle_ping = &on_ping;
  can_slave->handle_tx_int8 = &on_tx_int8;

  Serial.println(F("Ready"));
}

void loop() {
  can_slave->noBlockListenTick();
}
