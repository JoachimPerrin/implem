#ifndef MAQUETTE_HARDWARE__MOTOR_DRIVER_HPP
#define MAQUETTE_HARDWARE__MOTOR_DRIVER_HPP

#include <memory>
#include <cmath>
#include <algorithm>
#include "maquette_hardware/i2c_helper.hpp"

// FIXME: seems like there is a lower threshold due to friction (~0x15)

class MotorDriver {
public:
  explicit MotorDriver(std::shared_ptr<I2CHelper> i2c);
  ~MotorDriver();

  void set_speed(int16_t command);
  void stop();

private:
  uint8_t buffer_[16];
  std::shared_ptr<I2CHelper> i2c_;

  static constexpr int16_t MIN_SPEED = -255;
  static constexpr int16_t MAX_SPEED = 255;
  // FIXME: make sure this is the same everywhere

  // Addresses
  static constexpr uint8_t MOTOR_I2C_ADDR = 0x14;
  static constexpr uint8_t MOTOR_SET_SPEED_REG = 0x82; // Motor 1 Speed Set
  static constexpr uint8_t MOTOR_SET_FREQ_REG  = 0x84; // PWM Frequency Set
  static constexpr uint8_t MOTOR_SET_DIR_REG   = 0xaa; // Motor 1 Direction Set
  
  // Command constants
  static constexpr uint8_t CMD_BRAKE = 0x00;
  static constexpr uint8_t CMD_STOP = 0x01;
  static constexpr uint8_t CMD_CW  = 0x02; // Clockwise
  static constexpr uint8_t CMD_CCW = 0x03; // Counter-Clockwise
  static constexpr uint8_t CMD_STANDBY = 0x04;
};

#endif // MAQUETTE_HARDWARE__MOTOR_DRIVER_HPP