#pragma once
#include <memory>
#include <cmath>
#include "maquette_hardware/i2c_helper.hpp"
#include "sensor_msgs/msg/imu.hpp"
#include "geometry_msgs/msg/vector3.hpp"

class ImuDriver {
public:
    struct MagnetometerData {
        double x, y, z;
    };

    explicit ImuDriver(std::shared_ptr<I2CHelper> i2c);
    ~ImuDriver() = default;

    // Reads the AK09918 (Magnetometer)
    MagnetometerData read_magnetometer();

    // Placeholder if you need Accel/Gyro later
    // void read_accel_gyro(); 

private:
    void init_ak09918();
    void init_lcm20600();

    std::shared_ptr<I2CHelper> i2c_;
    
    // Default Addresses for Grove - IMU 9DOF
    static constexpr uint8_t ADDR_AK09918 = 0x0C;
    static constexpr uint8_t ADDR_LCM20600 = 0x69;
};