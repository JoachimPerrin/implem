#include "maquette_hardware/imu_driver.hpp"

/**
 * @brief Construct a new Imu Driver:: Imu Driver object
 * @param i2c
 */
ImuDriver::ImuDriver(std::shared_ptr<I2CHelper> i2c) : i2c_(i2c) {
  init_lcm20600();
  init_ak09918();
}

/**
 * @brief Initialize LCM20600 component
 */
void ImuDriver::init_lcm20600() {
  i2c_->write_byte(ICM20600_I2C_ADDR, ICM20600_PWR_MGMT_1, 0x00);
}

/**
 * @brief Initialize AK09918 component
 */
void ImuDriver::init_ak09918() {
  i2c_->write_byte(AK09918_I2C_ADDR, AK09918_CNTL3, AK09918_SRST_BIT);
  i2c_->write_byte(AK09918_I2C_ADDR, AK09918_CNTL2, AK09918_CONTINUOUS_100HZ);
}

/**
 * @brief Read the magnometer data
 * @details
 *
 * We read the 9 following bytes at once:
 *
 * | byte | name | description |
 * | ---- | ---- | ----------- |
 * | 0x10 | ST1  | status      |
 * | 0x11 | HXL  | x low       |
 * | 0x12 | HXH  | x high      |
 * | 0x13 | HYL  | y low       |
 * | 0x14 | HYH  | y high      |
 * | 0x15 | HZL  | z low       |
 * | 0x16 | HZH  | z high      |
 * | 0x17 | TMPS | dummy       |
 * | 0x18 | ST2  | status 2    |
 *
 * ST1 is used to check if the data is ready, ST2 is used to check if data
 * overflew. On top of this, reading ST1 locks the data and reading ST2 unlocks
 * it (this way data is reliable between the two) The data object is static
 * (persistant) so that we can send the last valid data in case reading fails
 *
 * @return ImuDriver::MagnetometerData
 */
ImuDriver::MagnetometerData ImuDriver::read_magnetometer() {
  static MagnetometerData data = {0.0, 0.0, 0.0};

  uint8_t buf[9];
  if (i2c_->read_bytes(AK09918_I2C_ADDR, 0x10, buf, 9)) {
    if (!(buf[0] & AK09918_DRDY_BIT)) return data;

    if (buf[8] & AK09918_HOFL_BIT) return data;

    int16_t mx = (int16_t)(buf[2] << 8 | buf[1]);
    int16_t my = (int16_t)(buf[4] << 8 | buf[3]);
    int16_t mz = (int16_t)(buf[6] << 8 | buf[5]);

    data.x = mx * SENSITIVITY - HARD_IRON_X;
    data.y = my * SENSITIVITY - HARD_IRON_Y;
    data.z = mz * SENSITIVITY;
  }
  return data;
}