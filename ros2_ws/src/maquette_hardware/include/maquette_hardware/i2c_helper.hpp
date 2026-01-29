#ifndef MAQUETTE_HARDWARE__I2C_HELPER_HPP
#define MAQUETTE_HARDWARE__I2C_HELPER_HPP

#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <mutex>
#include <stdexcept>

/**
 * @brief Facilitate I2C read/write. Especially using multiple devices since
 * this relies on mutexes to unsure thread-safety.
 */
class I2CHelper {
 public:
  /**
   * @brief Construct a new I2CHelper object
   * @details open the /dev/i2c-<bus_id> file
   * @param bus_id
   */
  I2CHelper(int bus_id) {
    char filename[20];
    snprintf(filename, 19, "/dev/i2c-%d", bus_id);
    fd_ = open(filename, O_RDWR);
    if (fd_ < 0) throw std::runtime_error("Failed to open I2C bus");
  }

  /**
   * @brief Destroy the I2CHelper object
   * @details Make sure the file is closed
   */
  ~I2CHelper() {
    if (fd_ >= 0) close(fd_);
  }

  /**
   * @brief I2C reading of a byte in a thread-safe manner
   * @details reconfigure the slave & reg_addr each time to avoid potential
   * conflicts
   *
   * @param dev_addr
   * @param reg_addr
   * @param value
   */
  bool read_bytes(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buffer,
                  uint8_t len) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (ioctl(fd_, I2C_SLAVE, dev_addr) < 0) return false;
    if (write(fd_, &reg_addr, 1) != 1) return false;
    if (read(fd_, buffer, len) != (ssize_t)len) return false;

    return true;
  }

  /**
   * @brief I2C writting of a byte in a thread-safe manner
   * @details reconfigure the slave each time to prevent conflicts
   *
   * @param dev_addr
   * @param reg_addr
   * @param value
   */
  bool write_byte(uint8_t dev_addr, uint8_t reg_addr, uint8_t value) {
    std::lock_guard<std::mutex> lock(mutex_);

    uint8_t buf[2] = {reg_addr, value};
    if (ioctl(fd_, I2C_SLAVE, dev_addr) < 0) return false;
    if (write(fd_, buf, 2) != 2) return false;

    return true;
  }

  /**
   * @brief Write multiple consecutive bytes
   *
   * @param dev_addr
   * @param reg_addr
   * @param data
   * @param len
   * @return true
   * @return false
   */
  bool write_bytes(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data,
                   uint8_t len) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (len > 30) return false;

    uint8_t buf[32];
    buf[0] = reg_addr;
    for (int i = 0; i < len; i++) {
      buf[i + 1] = data[i];
    }

    if (ioctl(fd_, I2C_SLAVE, dev_addr) < 0) return false;
    if (write(fd_, buf, len + 1) != (ssize_t)(len + 1)) return false;

    return true;
  }

 private:
  int fd_;
  std::mutex mutex_;
};

#endif  // MAQUETTE_HARDWARE__I2C_HELPER_HPP