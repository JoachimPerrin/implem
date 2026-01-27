#include "maquette_hardware/encoder_driver.hpp"
#include <stdexcept>
#include <math.h>

/**
 * @brief Construct a new Encoder Driver:: Encoder Driver object
 * @details using the gpiod and open the chip by it's name, then get line a and b (using an offset) and  use line a to resquest all event type followed by lineb in input of events
 * @param chip_name 
 * @param line_offset_a 
 * @param line_offset_b 
 */
EncoderDriver::EncoderDriver(const std::string &chip_name, int line_offset_a, int line_offset_b)
  : running_(true), tick_count_(0)
{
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
  return tick_count_.load() * 2*M_PI / TICKS_PER_REV;
}

/**
 * @brief loops while the driver is running and counts the encoder rythms according to its roatation
 * 
 */
void EncoderDriver::listen_loop()
{
  while(running_)
  {
    struct timespec ts = { 0, 100000000 };
    int ret = gpiod_line_event_wait(line_a_, &ts);
    
    if (ret > 0) {
      // Flush event
      struct gpiod_line_event event;
      gpiod_line_event_read(line_a_, &event); 

      // gpiod_line_event_read(line_a_, &event); 

      // Lecture de l'état actuel de la ligne B
      int val_b = gpiod_line_get_value(line_b_);

      // Logique Quadrature (X2 encoding) sur le signal A
      // Si on reçoit un événement, c'est que A a changé.
      
      if (event.event_type == GPIOD_LINE_EVENT_RISING_EDGE) {
        // Front Montant de A (0 -> 1)
        if (val_b == 0) {
          tick_count_++; // Sens Horaire (ex: A monte avant B)
        } else {
          tick_count_--; // Sens Anti-Horaire
        }
      } 
      else if (event.event_type == GPIOD_LINE_EVENT_FALLING_EDGE) {
        // Front Descendant de A (1 -> 0)
        if (val_b == 0) {
          tick_count_--; // Sens Anti-Horaire (logique inverse du montant)
        } else {
          tick_count_++; // Sens Horaire
        }
      }
    }
  }
}