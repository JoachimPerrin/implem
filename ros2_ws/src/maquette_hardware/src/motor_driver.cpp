#include "maquette_hardware/motor_driver.hpp"
#include <rclcpp/rclcpp.hpp>

/**
 * @brief Construct a new Motor Driver:: Motor Driver object
 * 
 * @param i2c 
 */
MotorDriver::MotorDriver(std::shared_ptr<I2CHelper> i2c) 
  : i2c_(i2c) 
{
  uint8_t standby_data[2] = {0, 0};
  i2c_->write_bytes(MOTOR_I2C_ADDR, CMD_STANDBY, standby_data, 2);
  stop();
}

/**
 * @brief Destroy the Motor Driver:: Motor Driver object
 * 
 */
MotorDriver::~MotorDriver()
{
  stop();
  uint8_t standby_data[2] = {0, 1};
  i2c_->write_bytes(MOTOR_I2C_ADDR, CMD_STANDBY, standby_data, 2);
}

/**
 * @brief sets the speed to 0
 * 
 */
void MotorDriver::stop()
{
  set_speed(0);
}

/**
 * @brief set the given speed
 * 
 * @param command 
 */
void MotorDriver::set_speed(int16_t command) 
{
  uint8_t direction;
  uint8_t pwm = static_cast<uint8_t>(std::abs(
    std::max(MIN_SPEED, std::min(MAX_SPEED, command))));
  
  if (command == 0) {
    direction = CMD_STOP;
  } else if (command > 0) {
    direction = CMD_CCW;
  } else {
    direction = CMD_CW;
  }

  uint8_t data[2] = {0x00, pwm}; 
  i2c_->write_bytes(MOTOR_I2C_ADDR, direction, data, 2);
}