#pragma once

#include <string>

#include "hardware_interface/handle.hpp"
#include "hardware_interface/hardware_info.hpp"
#include "hardware_interface/system_interface.hpp"
#include "hardware_interface/types/hardware_interface_type_values.hpp"
#include "maquette_hardware/encoder_driver.hpp"
#include "maquette_hardware/imu_driver.hpp"
#include "maquette_hardware/motor_driver.hpp"
#include "rclcpp/rclcpp.hpp"

namespace maquette_hardware {
/**
 * @brief Custom System definition for ros2 control hardware interface.
 */
class MaquetteSystem : public hardware_interface::SystemInterface {
 public:
  // STATE TRANSITIONS

  hardware_interface::CallbackReturn on_init(
      const hardware_interface::HardwareComponentInterfaceParams& params)
      override;

  hardware_interface::CallbackReturn on_configure(
      const rclcpp_lifecycle::State& previous_state) override;

  hardware_interface::CallbackReturn on_activate(
      const rclcpp_lifecycle::State& previous_state) override;

  hardware_interface::CallbackReturn on_deactivate(
      const rclcpp_lifecycle::State& previous_state) override;

  // READ/WRITE FUNCTIONS (in closed loop)

  hardware_interface::return_type read(const rclcpp::Time& time,
                                       const rclcpp::Duration& period) override;

  hardware_interface::return_type write(
      const rclcpp::Time& time, const rclcpp::Duration& period) override;

  // FURTHER CONFIGURATION

  hardware_interface::return_type perform_command_mode_switch(
      const std::vector<std::string>& start_interfaces,
      const std::vector<std::string>& stop_interfaces) override;

  std::vector<hardware_interface::StateInterface> export_state_interfaces()
      override;
  std::vector<hardware_interface::CommandInterface> export_command_interfaces()
      override;

 private:
  std::shared_ptr<I2CHelper> i2c_helper_;
  std::unique_ptr<ImuDriver> imu_driver_;
  std::unique_ptr<MotorDriver> motor_driver_;
  std::unique_ptr<EncoderDriver> encoder_driver_;

  // Motor
  double hw_joint_position_ = 0.0;
  double hw_joint_velocity_ = 0.0;
  double hw_command_velocity_ = 0.0;  // rad/s
  double hw_command_effort_ = 0.0;    // Volts

  // IMU Sensor
  double hw_imu_orientation_[4];
  double hw_imu_angular_velocity_[3];
  double hw_imu_linear_acceleration_[3];

  // Parameters
  std::string gpio_bus_name_;
  int i2c_bus_;
  int line_offset_a_, line_offset_b_;

  // Miscaleneous
  double filtered_mag_x_ = 0.0;
  double filtered_mag_y_ = 0.0;
  bool first_run_filter_ = true;
  double last_pos_cumul_ = 0.0;
  bool first_run_pos_ = true;
};

}  // namespace maquette_hardware