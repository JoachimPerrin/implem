#ifndef MAQUETTE_HARDWARE__IMU_UTILS_HPP
#define MAQUETTE_HARDWARE__IMU_UTILS_HPP

// I2C Constants
#define I2C_BUS "/dev/i2c-1"

// LCM20600 (Accel + Gyro) Constants
#define LCM_ADDR 0x69
#define LCM_PWR_MGMT_1 0x6B
#define LCM_ACCEL_XOUT_H 0x3B
#define LCM_GYRO_XOUT_H 0x43

// AK09918 (Magnetometer) Constants
#define MAG_ADDR 0x0C
#define MAG_CNTL2 0x31 // Control register 2
#define MAG_HXL 0x11   // Data start register
#define MAG_ST2 0x18   // Status 2 (required to finish read)
#define MAG_MODE_CONT_100HZ 0x08

namespace imu
{
    int initialize(){}
}

#endif // MAQUETTE_HARDWARE__IMU_UTILS_HPP