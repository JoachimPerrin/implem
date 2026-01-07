#include "maquette_hardware/imu_driver.hpp"
#include <rclcpp/rclcpp.hpp> // For logging if needed

ImuDriver::ImuDriver(std::shared_ptr<I2CHelper> i2c) : i2c_(i2c) {
    init_lcm20600(); // Wake up the Accel/Gyro
    init_ak09918();  // Configure Magnetometer
}

void ImuDriver::init_lcm20600() {
    // LCM20600 Power Management 1 (0x6B) -> Wake up (0x00)
    // If we don't wake it, it might interfere or sleep.
    i2c_->write_byte(ADDR_LCM20600, 0x6B, 0x00);
}

void ImuDriver::init_ak09918() {
    // 1. Reset: CNTL3 (0x32) -> 0x01 (Soft Reset)
    i2c_->write_byte(ADDR_AK09918, 0x32, 0x01);
    
    // 2. Mode: CNTL2 (0x31) -> 0x08 (Continuous measurement mode 4 - 100Hz)
    // This is crucial for the compass to update automatically
    i2c_->write_byte(ADDR_AK09918, 0x31, 0x08);
}

ImuDriver::MagnetometerData ImuDriver::read_magnetometer() {
    MagnetometerData data = {0.0, 0.0, 0.0};
    
    // AK09918 Data Reading Sequence:
    // 1. ST1 (0x10): Status 1 - Check if data is ready
    // 2. HXL to HZH (0x11 - 0x16): 6 Bytes of data
    // 3. ST2 (0x18): Status 2 - MUST be read to finish data reading sequence!
    
    // Optimization: We can just read 8 bytes starting from ST1 (0x10) to ST2 (0x17 is dummy, 0x18 is ST2)
    // Or simpler: Read 8 bytes starting from HXL (0x11) BUT we risk missing the ST2 requirement logic.
    // The datasheet says reading ST2 is required to release the data register.
    
    uint8_t buf[8]; 
    // We read from 0x11 (HXL). The sensor increments address automatically.
    // 0x11(HXL), 0x12(HXH), 0x13(HYL), 0x14(HYH), 0x15(HZL), 0x16(HZH), 0x17(TMPS), 0x18(ST2)
    if (i2c_->read_bytes(ADDR_AK09918, 0x11, buf, 8)) {
        
        // Combine Low and High bytes (Little Endian)
        int16_t mx = (int16_t)(buf[1] << 8 | buf[0]);
        int16_t my = (int16_t)(buf[3] << 8 | buf[2]);
        int16_t mz = (int16_t)(buf[5] << 8 | buf[4]);

        // Check ST2 (buf[7]) for magnetic sensor overflow (Bit 3)
        bool overflow = (buf[7] & 0x08);
        if (!overflow) {
            // Conversion: 1 unit = 0.15 uT (micro Tesla) according to datasheet
            constexpr double SENSITIVITY = 0.15;
            data.x = mx * SENSITIVITY;
            data.y = my * SENSITIVITY;
            data.z = mz * SENSITIVITY;
        }
    }
    return data;
}