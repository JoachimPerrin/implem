#pragma once
#include <memory>
#include <cmath>
#include <algorithm>
#include "maquette_hardware/i2c_helper.hpp"

class MotorDriver {
public:
    // grove_type: Some older Grove boards use address 0x0f, newer V1.3 use 0x14
    explicit MotorDriver(std::shared_ptr<I2CHelper> i2c, uint8_t address = 0x14);
    ~MotorDriver();

    // command: -1.0 (Full Reverse) to 1.0 (Full Forward)
    void set_speed(double command);
    
    // Stop the motor completely
    void stop();

private:
    std::shared_ptr<I2CHelper> i2c_;
    uint8_t address_;

    // Grove I2C Motor Driver V1.3 Registers
    static constexpr uint8_t MOTOR_SET_SPEED_REG = 0x82; // Motor 1 Speed Set
    static constexpr uint8_t MOTOR_SET_FREQ_REG  = 0x84; // PWM Frequency Set
    static constexpr uint8_t MOTOR_SET_DIR_REG   = 0xaa; // Motor 1 Direction Set
    
    // Direction constants
    static constexpr uint8_t DIR_CW  = 0x02; // Clockwise
    static constexpr uint8_t DIR_CCW = 0x03; // Counter-Clockwise
    static constexpr uint8_t DIR_BRAKE = 0x00;
};