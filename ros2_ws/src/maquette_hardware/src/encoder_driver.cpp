#include "maquette_hardware/encoder_driver.hpp"

#include <math.h>

#include <stdexcept>

/**
 * @brief Construct a new Encoder Driver:: Encoder Driver object
 * @details Relying on libgpiod, open the chip by its name, and get a and b
 * lines. A to monitor its interruptions as events, and B as an input. Assume
 * position and velocity are zero at instanciation.
 * @param chip_name
 * @param line_offset_a
 * @param line_offset_b
 */
EncoderDriver::EncoderDriver(const std::string &chip_name, int line_offset_a,
                             int line_offset_b)
    : running_(true), tick_count_(0) {
  chip_ = gpiod_chip_open_by_name(chip_name.c_str());
  if (!chip_) throw std::runtime_error("Unable to open GPIO chip");

  line_a_ = gpiod_chip_get_line(chip_, line_offset_a);
  if (!line_a_) throw std::runtime_error("Request line A failed");

  line_b_ = gpiod_chip_get_line(chip_, line_offset_b);
  if (!line_b_) throw std::runtime_error("Request line B failed");

  gpiod_line_request_both_edges_events(line_a_, "encoder_irq");
  gpiod_line_request_input(line_b_, "encoder_dir");

  listener_thread_ = std::thread(&EncoderDriver::listen_loop, this);
}

/**
 * @brief Destroy the Encoder Driver:: Encoder Driver object
 * @details releases line a and b and closes the chip access
 */
EncoderDriver::~EncoderDriver() {
  running_ = false;
  if (listener_thread_.joinable()) listener_thread_.join();
  gpiod_line_release(line_a_);
  gpiod_line_release(line_b_);
  gpiod_chip_close(chip_);
}

/**
 * @brief Position getter
 * @return double [rad]
 */
double EncoderDriver::get_position() {
  return tick_count_.load() * 2 * M_PI / TICKS_PER_REV;
}

/**
 * @brief loops while the driver is running. Monitor A for both rise or fall
 * event and counts the encoder rythms according to its rotatation
 */
void EncoderDriver::listen_loop() {
  while (running_) {
    struct timespec ts = {0, 100000000};
    int ret = gpiod_line_event_wait(line_a_, &ts);

    if (ret > 0) {
      // Flush event
      struct gpiod_line_event event;
      gpiod_line_event_read(line_a_, &event);

      // Read current state on line B
      int val_b = gpiod_line_get_value(line_b_);

      if (event.event_type == GPIOD_LINE_EVENT_RISING_EDGE) {
        if (val_b == 0) {
          tick_count_++;  // Clockwise
        } else {
          tick_count_--;  // Counter Clockwise
        }
      } else if (event.event_type == GPIOD_LINE_EVENT_FALLING_EDGE) {
        if (val_b == 0) {
          tick_count_--;  // Counter Clockwise
        } else {
          tick_count_++;  // Clockwise
        }
      }
    }
  }
}