#ifndef MAQUETTE_HARDWARE__IMU_DRIVER_HPP
#define MAQUETTE_HARDWARE__IMU_DRIVER_HPP

#include <cmath>
#include <memory>

#include "geometry_msgs/msg/vector3.hpp"
#include "maquette_hardware/i2c_helper.hpp"
#include "sensor_msgs/msg/imu.hpp"

/**
 * @brief Define IMU communication. Only provides planar estimation (& lack
 * robustness).
 * @todo Can be improved by reading all sensors to allow for sensor fusion later
 * on.
 */
class ImuDriver {
 public:
  struct MagnetometerData {
    double x, y, z;
  };

  explicit ImuDriver(std::shared_ptr<I2CHelper> i2c);
  ~ImuDriver() = default;

  MagnetometerData read_magnetometer();

 private:
  void init_ak09918();
  void init_lcm20600();

  std::shared_ptr<I2CHelper> i2c_;

  /// @brief Magnetometer i2c address
  static constexpr uint8_t AK09918_I2C_ADDR = 0x0c;
  /// @brief Magnometer control settings
  static constexpr uint8_t AK09918_CNTL2 = 0x31;
  /// @brief Magnometer control settings
  static constexpr uint8_t AK09918_CNTL3 = 0x32;
  /// @brief Bit reset
  static constexpr uint8_t AK09918_SRST_BIT = 0x01;
  /// @brief Mode continuous 100Hz
  static constexpr uint8_t AK09918_CONTINUOUS_100HZ =
      0x08;  // 0x02 = 10Hz / 0x04 = 20Hz / 0x06 = 50Hz
  /// @brief Data ready
  static constexpr uint8_t AK09918_DRDY_BIT = 0x01;
  /// @brief Sensor overflow
  static constexpr uint8_t AK09918_HOFL_BIT = 0x08;

  /// @brief Accelero-Gyrometer i2c address
  static constexpr uint8_t ICM20600_I2C_ADDR = 0x69;
  /// @brief Power management
  static constexpr uint8_t ICM20600_PWR_MGMT_1 = 0x6b;

  /// @brief 0.15 according to documentation @details "3-Axis Electronic Compass
  /// with 0.15 μT/LSB (typ.) sensitivity"
  static constexpr double SENSITIVITY = 0.15;

  /// @brief offsets caused by the motor

  static constexpr double HARD_IRON_X = -25;
  static constexpr double HARD_IRON_Y = -10;
};

#endif  // MAQUETTE_HARDWARE__IMU_DRIVER_HPP