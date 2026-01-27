#ifndef MAQUETTE_HARDWARE__ENCODER_DRIVER_HPP
#define MAQUETTE_HARDWARE__ENCODER_DRIVER_HPP

#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>
#include <string>
#include <gpiod.h>

// FIXME: À voir si il y a des skips. Pour y remédier, soit tenter de passer en module noyau, soit passer par PREEMPT_RT

/**
 * @brief Define the Encoder communication. Handle interruptions in a separate thread.
 */
class EncoderDriver
{
public:
  /**
   * @brief Construct a new Encoder Driver object
   * @details Assumes position and velocity are zero at instanciation
   *
   * @param chip_name 
   * @param line_offset_a 
   * @param line_offset_b 
   */
  EncoderDriver(const std::string &chip_name, int line_offset_a, int line_offset_b);

  /**
   * @brief Destroy the Encoder Driver object
   */
  ~EncoderDriver();

  /**
   * @brief Get the position in rad
   * @return double 
   */
  double get_position();

private:
  /**
   * @brief threaded loop listening to the encoder interruptions.
   */
  void listen_loop();

  struct gpiod_chip *chip_;
  struct gpiod_line *line_a_;
  struct gpiod_line *line_b_;

  std::thread listener_thread_;
  std::atomic<bool> running_;
  std::atomic<int> tick_count_;

  static constexpr uint TICKS_PER_REV = 420;
};

#endif // MAQUETTE_HARDWARE__ENCODER_DRIVER_HPP