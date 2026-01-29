#ifndef MAQUETTE_HARDWARE__MOTOR_DRIVER_HPP
#define MAQUETTE_HARDWARE__MOTOR_DRIVER_HPP

#include <algorithm>
#include <cmath>
#include <memory>

#include "maquette_hardware/i2c_helper.hpp"

/**
 * @brief Define Motor communication.
 */
class MotorDriver {
 public:
  explicit MotorDriver(std::shared_ptr<I2CHelper> i2c);
  ~MotorDriver();

  void set_speed(int16_t command);
  void stop();

 private:
  uint8_t buffer_[16];
  std::shared_ptr<I2CHelper> i2c_;

  /// @brief Minimal PWM
  static constexpr int16_t MIN_SPEED = -255;
  /// @brief Maximal PWM
  static constexpr int16_t MAX_SPEED = 255;

  // Addresses
  /// @brief Motor address in the I2C bus
  static constexpr uint8_t MOTOR_I2C_ADDR = 0x14;
  /// @brief Motor 1 Speed Set
  static constexpr uint8_t MOTOR_SET_SPEED_REG = 0x82;
  /// @brief PWM Frequency Set
  static constexpr uint8_t MOTOR_SET_FREQ_REG = 0x84;
  /// @brief Motor 1 Direction Set
  static constexpr uint8_t MOTOR_SET_DIR_REG = 0xaa;

  // Command constants
  static constexpr uint8_t CMD_BRAKE = 0x00;
  static constexpr uint8_t CMD_STOP = 0x01;
  static constexpr uint8_t CMD_CW = 0x02;   // Clockwise
  static constexpr uint8_t CMD_CCW = 0x03;  // Counter-Clockwise
  static constexpr uint8_t CMD_STANDBY = 0x04;
};

#endif  // MAQUETTE_HARDWARE__MOTOR_DRIVER_HPP