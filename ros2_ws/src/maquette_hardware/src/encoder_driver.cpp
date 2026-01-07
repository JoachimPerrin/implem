#include "maquette_hardware/encoder_driver.hpp"
#include <stdexcept>
#include <math.h>

constexpr double LOOP_RATE_HZ = 50;
constexpr uint TICKS_PER_REV = 100;

EncoderDriver::EncoderDriver(const std::string &chip_name, int line_offset_a, int line_offset_b) // Changé char*& en std::string
  : running_(true), tick_count_(0), last_tick_count_(0)
{
  chip_ = gpiod_chip_open_by_name(chip_name.c_str());
  if (!chip_) 
    throw std::runtime_error("Unable to open GPIO chip");

  line_a_ = gpiod_chip_get_line(chip_, line_offset_a);
  if (!line_a_) throw std::runtime_error("Request line A failed");

  // CORRECTION ICI : Assignation de line_b_
  line_b_ = gpiod_chip_get_line(chip_, line_offset_b);
  if (!line_b_) throw std::runtime_error("Request line B failed");

  // Setup (manquait dans votre snippet mais nécessaire)
  gpiod_line_request_rising_edge_events(line_a_, "encoder_irq");
  gpiod_line_request_input(line_b_, "encoder_dir");

  listener_thread_ = std::thread(&EncoderDriver::listen_loop, this);
  last_time_ = std::chrono::steady_clock::now(); 
}

EncoderDriver::~EncoderDriver()
{
  running_ = false;
  if (listener_thread_.joinable())
    listener_thread_.join();
  gpiod_line_release(line_a_);
  gpiod_line_release(line_b_);
  gpiod_chip_close(chip_);
}

double EncoderDriver::get_position()
{
  // FIXME: degree or rad? (rad 4 now)
  return tick_count_.load() * 2*M_PI / TICKS_PER_REV;
}

double EncoderDriver::get_velocity()
{
  std::lock_guard<std::mutex> lock(vel_mutex_);

  auto now = std::chrono::steady_clock::now();
  int64_t current_ticks = tick_count_.load();

  std::chrono::duration<double> elapsed = now - last_time_;
  double dt = elapsed.count();

  if (dt <= 1e-6) return 0.0;

  double dticks = static_cast<double>(current_ticks - last_tick_count_);
  
  // Update state
  last_time_ = now;
  last_tick_count_ = current_ticks;

  return (dticks / dt) * (2.0 * M_PI / TICKS_PER_REV);
}

void EncoderDriver::listen_loop()
{
  while(running_)
  {
    struct timespec ts = { 0, 100000000 }; // FIXME: tune this thoughtfully
    int ret = gpiod_line_event_wait(line_a_, &ts);
    
    if (ret > 0) {
      // Flush event
      struct gpiod_line_event event;
      gpiod_line_event_read(line_a_, &event); 

      // Assess direction from line b
      if (gpiod_line_get_value(line_b_) == 0) {
        tick_count_++;
      } else {
        tick_count_--;
      }
    }
  }
}