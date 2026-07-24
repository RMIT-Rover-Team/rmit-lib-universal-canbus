#pragma once
#include "RoverCanMaster.h"

class VelocityDelegate;
class SpeedDelegate;
class PositionDelegate;

class GenericMotor {
protected:
  uint8_t group_id;
  uint8_t device_id;
  RoverCanMaster &can_master;
  
public:
  // note that device id and motor id have been merged in the docs, discuss changing to 1 id param as well
  GenericMotor(
    uint8_t group_id,
    uint8_t device_id, 
    RoverCanMaster& master, 
    std::unique_ptr<VelocityDelegate> v,
    std::unique_ptr<SpeedDelegate> s,
    std::unique_ptr<PositionDelegate> p
  ):
  group_id{group_id},
  device_id{device_id},
  can_master{master},
  velocity_delegate{std::make_unique<VelocityDelegate>(v)},
  speed_delegate{std::make_unique<SpeedDelegate>(s)},
  position_delegate{std::make_unique<PositionDelegate>(p)} {}

  void set_velocity(int16_t velocity) {velocity_delegate->set_velocity(velocity);}
  void set_speed(int16_t speed) {speed_delegate->set_speed(speed);}
  void set_position(int16_t position) {position_delegate->set_position(position);}

  int16_t get_velocity() {return velocity_delegate->get_velocity();}
  int16_t get_speed() {return speed_delegate->get_speed();}
  int16_t get_position() {return position_delegate->get_position();}

  ~GenericMotor();

  void estop();
  void ping();

  
private:
  std::unique_ptr<VelocityDelegate> velocity_delegate;
  std::unique_ptr<SpeedDelegate> speed_delegate;
  std::unique_ptr<PositionDelegate> position_delegate;
};

class VelocityDelegate {
public:
  int16_t velocity;
  virtual void set_velocity(int16_t) = 0;
  virtual int16_t get_velocity() const = 0;
};

class VelocityControl {
public:
    virtual ~VelocityControl() = default;

    virtual void set_velocity(int16_t velocity[4]) = 0;
    virtual int16_t*   get_velocity() const = 0;
};


class VelocitySettable : public VelocityControl {
public:
    VelocitySettable(uint8_t group_id, uint8_t device_id, RoverCanMaster& can_master)
      : group_id{group_id},
        device_id{device_id},
        can_master{can_master}
    {}

    void set_velocity(int16_t target_velocities [4]) override {
        int16_t msg[4];
        for (int i = 0; i < sizeof(target_velocities); i++) {
          velocities[i] = target_velocities[i];
          msg[i] = target_velocities[i];
        }

        can_master.tx_int16(group_id, device_id, msg);
    }

    int16_t get_velocity() const override {
        return velocities;
    }

private:
  uint8_t group_id;
  uint8_t device_id;
  RoverCanMaster& can_master;

  int16_t velocities[4]{0};
};

class SpeedControl {
public:
    virtual ~SpeedControl() = default;

    virtual void set_speed(int16_t velocity) = 0;
    virtual int16_t get_speed() const = 0;
};


class SpeedSettable : public SpeedControl {
public:
    SpeedSettable(uint8_t group_id, uint8_t device_id, RoverCanMaster& can_master)
      : group_id{group_id},
        device_id{device_id},
        can_master{can_master}
    {}
    
    void set_speed(int16_t target_speed) override {
        speed = target_speed;

        int16_t msg[4] = { target_speed, 0, 0, 0 };
        can_master.tx_int16(group_id, device_id, msg);
    }

    int16_t get_speed() const override {
        return speed;
    }

private:
  uint8_t group_id;
  uint8_t device_id;
  RoverCanMaster& can_master;

  int16_t speed{0};
};

class PositionDelegate {
public:
  int16_t position;
  virtual void set_position(int16_t) = 0;
  virtual int16_t get_position() const = 0;
};

class PositionSettable : PositionDelegate {
public:
  virtual void set_position(int16_t) override {
    // code to set velocity
  };
  virtual int16_t get_position() const override {
    // code to set velocity
  };
};

class NotPositionSettable : PositionDelegate {
public:
  virtual void set_position(int16_t) override {
    // no-opt
  };
  virtual int16_t get_position() const override {
    // no-opt
  };
};