//This is a template for using the library as a slave on arduino with RATCAN

#include "RoverCanSlave.h"
#include "RATCAN.h"
#include <SPI.h>

RATCAN* mycan = nullptr;

void my_estopHandler(){
  Serial.println("ESTOP!\n");
}

double my_pos_getter(int targetChannel){
  Serial.println("Get Pos!\n");
  return 0.12345;
}


void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  Serial.println("Init RATCAN\n");
  SPI.begin();
  mycan = new RATCAN();

  Serial.println("RATCAN Ready!\n");
}

void loop() {
  // put your main code here, to run repeatedly:

}
