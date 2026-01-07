#pragma once

#include <string>

#include "rclcpp/rclcpp.hpp"
#include "hardware_interface/system_interface.hpp"
#include "hardware_interface/handle.hpp"
#include "hardware_interface/hardware_info.hpp"
#include "hardware_interface/types/hardware_interface_type_values.hpp"

#include "maquette_hardware/imu_driver.hpp"
#include "maquette_hardware/motor_driver.hpp"
#include "maquette_hardware/encoder_driver.hpp"

namespace maquette_hardware
{
class MaquetteSystem : public hardware_interface::SystemInterface
{
public:
  // LifecycleNode Interface (ros2_control gère le cycle de vie automatiquement)

  hardware_interface::CallbackReturn on_init(
    const hardware_interface::HardwareComponentInterfaceParams & params) override;

  hardware_interface::CallbackReturn on_configure(
    const rclcpp_lifecycle::State & previous_state) override;

  hardware_interface::CallbackReturn on_activate(
    const rclcpp_lifecycle::State & previous_state) override;

  hardware_interface::CallbackReturn on_deactivate(
    const rclcpp_lifecycle::State & previous_state) override;


  // La boucle temps-réel
  hardware_interface::return_type read(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

  hardware_interface::return_type write(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

  // Déclaration des interfaces pour le Controller Manager
  std::vector<hardware_interface::StateInterface> export_state_interfaces() override;
  std::vector<hardware_interface::CommandInterface> export_command_interfaces() override;

private:
  std::shared_ptr<I2CHelper> i2c_helper_;
  std::unique_ptr<ImuDriver> imu_driver_;
  std::unique_ptr<MotorDriver> motor_driver_;
  std::unique_ptr<EncoderDriver> encoder_driver_;

  // Variables "Tampon" échangées avec ros2_control
  // Moteur (Joint)
  double hw_joint_position_ = 0.0;
  double hw_joint_velocity_ = 0.0;
  double hw_joint_command_ = 0.0; // PWM ou Vitesse cible selon ta logique

  // IMU Sensor
  double hw_imu_orientation_[4]; // x, y, z, w
  // double hw_imu_angular_vel_[3]; // Si tu utilises le gyro
  // double hw_imu_linear_acc_[3];  // Si tu utilises l'accel

  // Parameters
  std::string gpio_bus_name_;
  int i2c_bus_;
  int motor_addr_;
  int line_offset_a_, line_offset_b_;
};

} // namespace maquette_hardware