#include "maquette_hardware/motor_driver.hpp"

MotorDriver::MotorDriver(std::shared_ptr<I2CHelper> i2c, uint8_t address) 
    : i2c_(i2c), address_(address) {
    
    // Initialize: Set PWM frequency (Optional, depends on board firmware)
    // Often pre-configured, but good to reset if erratic.
    // 0x00-0x05 usually maps to specific prescalers.
}

MotorDriver::~MotorDriver() {
    stop();
}

void MotorDriver::stop() {
    // Send 0 speed
    // uint8_t buffer[3] = {MOTOR_SET_SPEED_REG, 0x00, 0x00}; // Command, Speed, Dummy
    // Note: Grove logic varies. Safest is usually just sending speed 0.
    set_speed(0.0);
}
void MotorDriver::set_speed(double command) {
    // 1. Clamp command
    command = std::max(-1.0, std::min(1.0, command));

    // 2. Determine Register based on Direction
    // Si command > 0 -> Registre 0x02 (CW)
    // Si command < 0 -> Registre 0x03 (CCW)
    uint8_t reg_addr = (command >= 0) ? 0x02 : 0x03;

    // 3. Convert float to generic integer scale (ex: 0-255 ou 0-1000 selon votre driver?)
    // D'après votre CLI (0x55 = 85), supposons une échelle 0-255 pour l'instant.
    // Si le moteur ne va pas vite, on pourra augmenter cette échelle.
    int speed_val = static_cast<int>(std::abs(command) * 255.0);
    
    // 4. Prepare Data Block (2 bytes: High, Low)
    // Votre CLI envoie 0x00 puis 0x55. C'est du Big Endian ou juste du padding.
    uint8_t data[2];
    data[0] = (speed_val >> 8) & 0xFF; // High byte (sera 0 si < 255)
    data[1] = speed_val & 0xFF;        // Low byte

    // 5. Write using I2C Helper (Block write)
    // Attention: Il faut une méthode write_bytes qui prend (addr, reg, buffer, len)
    i2c_->write_bytes(address_, reg_addr, data, 2);
}