#include <iostream>
#include <fcntl.h>      // For open()
#include <unistd.h>     // For close(), write()
#include <sys/ioctl.h>  // For ioctl()
#include <linux/i2c-dev.h> // For I2C_SLAVE
#include <cstdint>
#include <string>       // Required for std::stof, std::stoi

#define I2C_MOTOR_ADDR 0x14
#define CW_ROTATION 0x02  // Clockwise
#define CCW_ROTATION 0x03 // Counter-Clockwise

int main(int argc, char* argv[]) {
    // 1. Parse Arguments
    // We must check if arguments exist (argc) BEFORE trying to parse them.
    if (argc < 2) {
        std::cerr << "Usage: ./motor_test <velocity> [rotation]\n"
                  << "\tvelocity: a float between 0.0 and 1.0\n"
                  << "\trotation: 0 = clockwise (default), 1 = counter-clockwise\n"
                  << std::endl;
        return 1;
    }

    // Convert string arguments to numbers
    float velocity = std::stof(argv[1]);
    
    // Default to 0 (Clockwise) if the second argument isn't provided
    int rotation_input = 0; 
    if (argc >= 3) {
        rotation_input = std::stoi(argv[2]);
    }

    // 2. Validate Values
    if (velocity < 0.0f || velocity > 1.0f) {
        std::cerr << "Error: Velocity must be between 0.0 and 1.0" << std::endl;
        return 1;
    }
    if (rotation_input != 0 && rotation_input != 1) {
        std::cerr << "Error: Rotation must be 0 (CW) or 1 (CCW)" << std::endl;
        return 1;
    }

    // 3. I2C Setup
    const char *device = "/dev/i2c-1";
    int file = open(device, O_RDWR);
    if (file < 0) {
        std::cerr << "Error: Failed to open I2C bus" << std::endl;
        return 1;
    }

    if (ioctl(file, I2C_SLAVE, I2C_MOTOR_ADDR) < 0) {
        std::cerr << "Error: Failed to acquire bus access" << std::endl;
        close(file);
        return 1;
    }

    // 4. Prepare Data
    uint8_t buffer[3];

    // LOGIC: If input is 1, use CCW. Otherwise (0), use CW.
    buffer[0] = (rotation_input == 1) ? CCW_ROTATION : CW_ROTATION;
    
    buffer[1] = 0x00;
    
    // LOGIC: Convert float (0.0-1.0) to byte (0-255)
    buffer[2] = static_cast<uint8_t>(0xff * velocity);

    // 5. Send Command
    if (write(file, buffer, 3) != 3) {
        std::cerr << "Error: Failed to write to I2C bus" << std::endl;
        close(file);
        return 1;
    }

    std::cout << "Success: Vel " << velocity * 100 << "%, Dir " 
              << (rotation_input ? "CCW" : "CW") << std::endl;

    close(file);
    return 0;
}