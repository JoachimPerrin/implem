#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <cstdint>
#include <cstring>
#include <thread>
#include <chrono>

// --- I2C Constants ---
#define I2C_BUS "/dev/i2c-1"

// --- LCM20600 (Accel + Gyro) Constants ---
#define LCM_ADDR 0x69
#define LCM_PWR_MGMT_1 0x6B
#define LCM_ACCEL_XOUT_H 0x3B
#define LCM_GYRO_XOUT_H 0x43

// --- AK09918 (Magnetometer) Constants ---
#define MAG_ADDR 0x0C
#define MAG_CNTL2 0x31 // Control register 2
#define MAG_HXL 0x11   // Data start register
#define MAG_ST2 0x18   // Status 2 (required to finish read)
#define MAG_MODE_CONT_100HZ 0x08

int file;

// Helper: Switch the active I2C slave
bool select_device(int addr) {
    if (ioctl(file, I2C_SLAVE, addr) < 0) {
        std::cerr << "Failed to select device: 0x" << std::hex << addr << std::endl;
        return false;
    }
    return true;
}

// Helper: Write a single byte to a register
void write_reg(int addr, uint8_t reg, uint8_t value) {
    if (!select_device(addr)) return;
    uint8_t buffer[2] = {reg, value};
    write(file, buffer, 2);
}

// Helper: Read multiple bytes from a register
void read_block(int addr, uint8_t reg, uint8_t *buf, int length) {
    if (!select_device(addr)) return;
    
    // 1. Send the register address we want to read from
    write(file, &reg, 1);
    
    // 2. Read the data coming back
    if (read(file, buf, length) != length) {
        std::cerr << "Read error on device 0x" << std::hex << addr << std::endl;
    }
}

int main() {
    // 1. Open I2C Bus
    file = open(I2C_BUS, O_RDWR);
    if (file < 0) {
        std::cerr << "Error opening " << I2C_BUS << std::endl;
        return 1;
    }

    // --- SETUP LCM20600 (Accel/Gyro) ---
    // Wake up the sensor (it sleeps by default)
    write_reg(LCM_ADDR, LCM_PWR_MGMT_1, 0x00);

    // --- SETUP AK09918 (Mag) ---
    // Set to continuous measurement mode (100Hz)
    write_reg(MAG_ADDR, MAG_CNTL2, MAG_MODE_CONT_100HZ);

    std::cout << "Sensors initialized. Starting loop..." << std::endl;

    uint8_t buf[6];
    uint8_t mag_buf[8]; // Reading 8 bytes (6 data + 1 dummy + 1 ST2)
    
    while (true) {
        // --- READ ACCEL (LCM20600) ---
        // High byte first (Big Endian)
        read_block(LCM_ADDR, LCM_ACCEL_XOUT_H, buf, 6);
        int16_t ax = (buf[0] << 8) | buf[1];
        int16_t ay = (buf[2] << 8) | buf[3];
        int16_t az = (buf[4] << 8) | buf[5];

        // --- READ GYRO (LCM20600) ---
        // High byte first (Big Endian)
        read_block(LCM_ADDR, LCM_GYRO_XOUT_H, buf, 6);
        int16_t gx = (buf[0] << 8) | buf[1];
        int16_t gy = (buf[2] << 8) | buf[3];
        int16_t gz = (buf[4] << 8) | buf[5];

        // --- READ MAG (AK09918) ---
        // The AK09918 is tricky:
        // 1. You usually read starting from HXL (0x11).
        // 2. You MUST read 7 or 8 bytes to cover the ST2 register (0x18), 
        //    otherwise the sensor won't update values for the next read.
        // 3. It is Little Endian (Low byte first).
        read_block(MAG_ADDR, MAG_HXL, mag_buf, 8);
        int16_t mx = (mag_buf[1] << 8) | mag_buf[0];
        int16_t my = (mag_buf[3] << 8) | mag_buf[2];
        int16_t mz = (mag_buf[5] << 8) | mag_buf[4];

        // --- PRINT ---
        // Using \r to overwrite the line for a clean "dashboard" look
        printf("A: %6d %6d %6d | G: %6d %6d %6d | M: %6d %6d %6d\r", 
                ax, ay, az, gx, gy, gz, mx, my, mz);
        
        fflush(stdout); // Force print
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    close(file);
    return 0;
}