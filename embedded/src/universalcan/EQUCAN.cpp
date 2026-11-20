#include <stdint.h>
#include <string.h>

#include <CANBus-SOLDERED.h>
#include <SPI.h>

#include <universalcan/EQUCAN.h>


volatile bool RECV_FLAG = false;
void CAN_RECV_ISR(){
  RECV_FLAG = true;
}

void CAN_CLR_RECV(){
  RECV_FLAG = false;
}

EQUCAN::EQUCAN(EquCanConfig config)
  : config_(config),
    CAN_(config_.cs_pin)
  {
    while (0 != CAN_.begin(config_.speed)){
      //Serial.println("CAN init fail, retry...");
      delay(100);
    }

    memset(this->buffered_frame_.data, 0, DataLen);


    #ifdef RATCAN_USEISR
    attachInterrupt(digitalPinToInterrupt(config_.interrupt_pin),CAN_RECV_ISR, FALLING);
    #endif

    #ifdef RATCAN_DEBUG
    //Serial.println("CANBus Queue Size: " + String(sizeof(msgQueue)));
    #endif

}

CANFrame EQUCAN::readMSG(){
    if (frame_queued_){
        frame_queued_ = 0;
        return this->buffered_frame_;
    }

    //Otherwise we wait for a message
    #ifdef RATCAN_USEISR
    while (!RECV_FLAG){
      #ifdef RATCAN_DEBUG
      //Serial.println("Await msg int");
      #endif
      //delay(100);
    }
    CAN_CLR_RECV();
    #else
    while (CAN_MSGAVAIL != CAN_.checkReceive()){
      #ifdef RATCAN_DEBUG
      //Serial.println("Await msg poll");
      #endif
      //delay(100);
    }
    #endif

    //Always call readMsgBuf before getCanId
    CAN_.readMsgBuf(&(this->buffered_frame_.can_dlc), (byte*)this->buffered_frame_.data);
    this->buffered_frame_.can_id = CAN_.getCanId();

    return this->buffered_frame_;
}

CANFrame EQUCAN::readMSGFrom(uint32_t Id, uint32_t Mask){
  return this->readMSGFrom(Id,Mask,0);
}

CANFrame EQUCAN::readMSGFrom(uint32_t Id, uint32_t Mask, uint32_t timeout_ms){
  if (frame_queued_){
    if ((this->buffered_frame_.can_id & Mask) == (Id & Mask)){
      frame_queued_ = 0;
      return this->buffered_frame_;
    }
  }

  CANFrame newFrame;
  uint32_t start = millis();
  uint32_t now;
  bool done = false;
  while (true){
    Serial.println("I am stuck here");
    #ifdef RATCAN_USEISR
    while (!RECV_FLAG){
      #ifdef RATCAN_DEBUG
      //Serial.println("Await msg int");
      #endif
      //delay(100);
    }
    CAN_CLR_RECV();
    #else
    while (CAN_MSGAVAIL != CAN_.checkReceive()){
      #ifdef RATCAN_DEBUG
      Serial.println("Await msg Poll");
      #endif
      // This is if no messages are being sent on the bus and we are stuck in this loop
      now = millis();
      if (((now - start) > timeout_ms) && (timeout_ms != 0)){
        Serial.println("Timed out");
        newFrame.can_id = 0;
        memset(newFrame.data,0,8);
        done = true;
        break;
      }
    }
    #endif

    if(done){
      break;
    }

    //Always call readMsgBuf before getCanId
    CAN_.readMsgBuf(&(newFrame.can_dlc), (byte*)newFrame.data);
    newFrame.can_id = CAN_.getCanId();

    #ifdef RATCAN_DEBUG
      Serial.print("Got Response from "); //Serial.print(newFrame.can_id);
      Serial.print("Awaiting ID: "); //Serial.println(Id);
    #endif
    //delay(100);

    //If it is what we want, we break
    if ((newFrame.can_id & Mask) == (Id & Mask)){
      break;
    }

    // There also needs to be a time out here. It reaches this when messages are being received on the bus but it is not from whow e want
    now = millis();
    if (((now - start) > timeout_ms) && (timeout_ms != 0)){
        Serial.println("Timed out");
        newFrame.can_id = 0;
        memset(newFrame.data,0,8);
        done = true;
        break;
    }

  }
  return newFrame;
}

int EQUCAN::writeMSG(uint32_t IdAndFlags, const char* data, uint8_t length){
    //Serial.println("Write to " + String(IdAndFlags));
    CAN_.sendMsgBuf(IdAndFlags, 0, 0, CANFD::len2dlc(length), (const uint8_t*)data, true);
    //CAN_CLR_RECV();
    return 1;
}

int EQUCAN::writeMSG_RTR(uint32_t IdAndFlags, const char* data, uint8_t length){
    //Serial.println("Write to " + String(IdAndFlags));
    CAN_.sendMsgBuf(IdAndFlags, 0, 1, CANFD::len2dlc(length), (const uint8_t*)data, true);
    //CAN_CLR_RECV();
    return 1;
}

bool EQUCAN::available(){
  //Check if a message exists

  if (frame_queued_){
    return true;
  }

  #ifdef RATCAN_USEISR
  return RECV_FLAG;
  #else
  return (CAN_MSGAVAIL == CAN_.checkReceive()) ? 1: 0;
  #endif
}

bool EQUCAN::availableFrom(uint32_t Id, uint32_t Mask){
  //Otherwise read one into the buffer
  //CANFrame myFFrame;

  #ifdef RATCAN_USEISR
  if (RECV_FLAG){
    CAN_.readMsgBuf(&(buffered_frame_.can_dlc), buffered_frame_.data);
    buffered_frame_.can_id = CAN_.getCanId();
    RECV_FLAG = false;

    if ((buffered_frame_.can_id & Mask) == (Id & Mask)){
      frame_queued_ = 1;
      return true;
    }
  }

  #else

  if (CAN_MSGAVAIL == CAN_.checkReceive()){
    CAN_.readMsgBuf(&(buffered_frame_.can_dlc), (byte*)buffered_frame_.data);
    buffered_frame_.can_id = CAN_.getCanId();



    if ((buffered_frame_.can_id & Mask) == (Id & Mask)){
      //Serial.println("Avail check");
      frame_queued_ = 1;
      return true;
    }

  }

  #endif


  return false;
}

void EQUCAN::clearBuffer(){
  frame_queued_ = 0;
}

EQUCAN::~EQUCAN(){
    // This is never called in an embedded environment
}

bool EQUCAN::set_socket_filter(
    const uint32_t can_ids[],
    const uint32_t can_masks[],
    size_t count
) {
  if (can_ids == nullptr || can_masks == nullptr || count > 32) {
    return false;
  }

  const byte previousMode = CAN_.getMode();

  if (CAN_.__setMode(CAN_CONFIGURATION_MODE) != 0) {
    return false;
  }

  bool successful = true;

  for (size_t i = 0; i < count; ++i) {
    if (can_ids[i] > 0x7FF || can_masks[i] > 0x7FF) {
      successful = false;
      break;
    }

    if (CAN_.init_Filt_Mask(
            static_cast<uint8_t>(i),
            0,
            can_ids[i],
            can_masks[i]) != 0) {
      successful = false;
      break;
    }
}

  CAN_.__setMode(previousMode);
  return successful;
}
