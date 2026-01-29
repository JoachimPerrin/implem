#ifndef MAQUETTE_HARDWARE__ENCODER_DRIVER_HPP
#define MAQUETTE_HARDWARE__ENCODER_DRIVER_HPP

#include <gpiod.h>

#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <thread>

/**
 * @brief Define the Encoder communication. Handle interruptions in a separate
 * thread.
 */
class EncoderDriver {
 public:
  EncoderDriver(const std::string &chip_name, int line_offset_a,
                int line_offset_b);

  ~EncoderDriver();

  double get_position();

 private:
  void listen_loop();

  struct gpiod_chip *chip_;
  struct gpiod_line *line_a_;
  struct gpiod_line *line_b_;

  std::thread listener_thread_;
  std::atomic<bool> running_;
  std::atomic<int> tick_count_;

  /// @brief Number of expected ticks per motor revolutions @details 2 times 210
  /// since listening to both line A edges
  static constexpr uint TICKS_PER_REV = 420;
};

#endif  // MAQUETTE_HARDWARE__ENCODER_DRIVER_HPP