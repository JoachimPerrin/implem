#include "maquette_hardware/maquette_system.hpp"

namespace maquette_hardware {
/**
 * @brief Reads controllers.yaml file to get parameters and make sure everything
 * is properly in place.
 */
hardware_interface::CallbackReturn MaquetteSystem::on_init(
    const hardware_interface::HardwareComponentInterfaceParams& params) {
  if (hardware_interface::SystemInterface::on_init(params) !=
      hardware_interface::CallbackReturn::SUCCESS)
    return hardware_interface::CallbackReturn::ERROR;

  // Read URDF variables
  gpio_bus_name_ = info_.hardware_parameters["gpio_bus_name"];
  i2c_bus_ = stod(info_.hardware_parameters["i2c_bus"]);
  line_offset_a_ = stoi(info_.hardware_parameters["encoder_line_a"]);
  line_offset_b_ = stoi(info_.hardware_parameters["encoder_line_b"]);

  // Check viability of the description
  for (const hardware_interface::ComponentInfo& joint : info_.joints) {
    if (joint.command_interfaces.size() != 2) {
      RCLCPP_FATAL(get_logger(),
                   "Joint '%s' has %zu command interfaces found. 2 expected.",
                   joint.name.c_str(), joint.command_interfaces.size());
      return hardware_interface::CallbackReturn::ERROR;
    }

    if (joint.command_interfaces[0].name !=
        hardware_interface::HW_IF_VELOCITY) {
      RCLCPP_FATAL(
          get_logger(),
          "Joint '%s' have %s command interfaces found. '%s' expected.",
          joint.name.c_str(), joint.command_interfaces[0].name.c_str(),
          hardware_interface::HW_IF_VELOCITY);
      return hardware_interface::CallbackReturn::ERROR;
    }

    if (joint.command_interfaces[1].name != hardware_interface::HW_IF_EFFORT) {
      RCLCPP_FATAL(
          get_logger(),
          "Joint '%s' have %s command interfaces found. '%s' expected.",
          joint.name.c_str(), joint.command_interfaces[1].name.c_str(),
          hardware_interface::HW_IF_EFFORT);
      return hardware_interface::CallbackReturn::ERROR;
    }

    if (joint.state_interfaces.size() != 2) {
      RCLCPP_FATAL(get_logger(),
                   "Joint '%s' has %zu state interface. 1 expected.",
                   joint.name.c_str(), joint.state_interfaces.size());
      return hardware_interface::CallbackReturn::ERROR;
    }

    if (joint.state_interfaces[0].name != hardware_interface::HW_IF_POSITION) {
      RCLCPP_FATAL(get_logger(),
                   "Joint '%s' have %s state interface. '%s' expected.",
                   joint.name.c_str(), joint.state_interfaces[0].name.c_str(),
                   hardware_interface::HW_IF_POSITION);
      return hardware_interface::CallbackReturn::ERROR;
    }

    if (joint.state_interfaces[1].name != hardware_interface::HW_IF_VELOCITY) {
      RCLCPP_FATAL(get_logger(),
                   "Joint '%s' have %s state interface. '%s' expected.",
                   joint.name.c_str(), joint.state_interfaces[1].name.c_str(),
                   hardware_interface::HW_IF_VELOCITY);
      return hardware_interface::CallbackReturn::ERROR;
    }
  }

  return hardware_interface::CallbackReturn::SUCCESS;
}

/**
 * @brief Instanciate drivers according to provided parameters
 */
hardware_interface::CallbackReturn MaquetteSystem::on_configure(
    const rclcpp_lifecycle::State& /*previous_state*/) {
  try {
    i2c_helper_ = std::make_shared<I2CHelper>(i2c_bus_);

    imu_driver_ = std::make_unique<ImuDriver>(i2c_helper_);
    motor_driver_ = std::make_unique<MotorDriver>(i2c_helper_);
    encoder_driver_ = std::make_unique<EncoderDriver>(
        gpio_bus_name_, line_offset_a_, line_offset_b_);

    RCLCPP_INFO(rclcpp::get_logger("MaquetteSystem"), "Hardware Configured!");
  } catch (const std::exception& e) {
    RCLCPP_ERROR(rclcpp::get_logger("MaquetteSystem"),
                 "Failed to configure: %s", e.what());
    return hardware_interface::CallbackReturn::ERROR;
  }

  return hardware_interface::CallbackReturn::SUCCESS;
}

/**
 * @brief Reset variables' buffers.
 */
hardware_interface::CallbackReturn MaquetteSystem::on_activate(
    const rclcpp_lifecycle::State& /*previous_state*/) {
  hw_joint_position_ = 0.0;
  hw_joint_velocity_ = 0.0;
  hw_command_velocity_ = 0.0;
  hw_command_effort_ = 0.0;

  first_run_filter_ = true;
  first_run_pos_ = true;

  return hardware_interface::CallbackReturn::SUCCESS;
}

/**
 * @brief Stops the motor
 */
hardware_interface::CallbackReturn MaquetteSystem::on_deactivate(
    const rclcpp_lifecycle::State& /*previous_state*/) {
  motor_driver_->stop();
  return hardware_interface::CallbackReturn::SUCCESS;
}
/**
 * @brief Processes data in a usable version
 * @details checks for first_run to initialise and then proceeds to execution on
 * loop exucutions
 */
hardware_interface::return_type MaquetteSystem::read(
    const rclcpp::Time& /*time*/, const rclcpp::Duration& period) {
  double current_pos_cumul = encoder_driver_->get_position();
  double dt = period.seconds();

  if (first_run_pos_) {
    last_pos_cumul_ = current_pos_cumul;
    first_run_pos_ = false;
  }

  if (dt > 0.0) {
    double raw_vel = (current_pos_cumul - last_pos_cumul_) / dt;
    hw_joint_velocity_ = (0.2 * raw_vel) + (0.8 * hw_joint_velocity_);
    last_pos_cumul_ = current_pos_cumul;
  }
  hw_joint_position_ = current_pos_cumul;

  auto mag_data = imu_driver_->read_magnetometer();
  if (first_run_filter_) {
    filtered_mag_x_ = mag_data.x;
    filtered_mag_y_ = mag_data.y;
    first_run_filter_ = false;
  } else {
    constexpr double alpha = 0.1;
    filtered_mag_x_ = (alpha * mag_data.x) + ((1.0 - alpha) * filtered_mag_x_);
    filtered_mag_y_ = (alpha * mag_data.y) + ((1.0 - alpha) * filtered_mag_y_);
  }
  double yaw = atan2(filtered_mag_y_, -filtered_mag_x_);

  hw_imu_orientation_[0] = 0.0;
  hw_imu_orientation_[1] = 0.0;
  hw_imu_orientation_[2] = sin(yaw / 2.0);
  hw_imu_orientation_[3] = cos(yaw / 2.0);

  for (int i = 0; i < 3; i++) {
    hw_imu_angular_velocity_[i] = 0.0;
    hw_imu_linear_acceleration_[i] = 0.0;
  }

  // FIXME: illogical, but allow visualization for imu callibration.
  hw_imu_linear_acceleration_[0] = mag_data.x;
  hw_imu_linear_acceleration_[1] = mag_data.y;

  return hardware_interface::return_type::OK;
}

/**
 * @brief We determinate if it is velocity or effort cmd and add the offset
 * before setting the speed
 */
hardware_interface::return_type MaquetteSystem::write(
    const rclcpp::Time& /*time*/, const rclcpp::Duration& /*period*/) {
  constexpr double MAX_PWM = 255.0;

  /// @brief documentation mention 6Vcc & 300 tr/min @see
  /// https://moodle-sciences-25.sorbonne-universite.fr/pluginfile.php/185805/mod_resource/content/1/Maquette%20pour%20les%20modules%20de%20temps-re%CC%81el%20et%20imple%CC%81mentation%20%28ROB5%29_compressed.pdf

  constexpr double MAX_VOLTAGE = 6.0;
  constexpr double MAX_SPEED_RAD_S = 31.4159;  // 300 tr/min

  int16_t pwm_out = 0;

  // Chose buffer to read according to mode
  // (check the active cmd since mutually exclusive)
  if (std::abs(hw_command_velocity_) > 0.001) {
    pwm_out = static_cast<int16_t>((hw_command_velocity_ / MAX_SPEED_RAD_S) *
                                   MAX_PWM);
  } else if (std::abs(hw_command_effort_) > 0.001) {
    pwm_out =
        static_cast<int16_t>((hw_command_effort_ / MAX_VOLTAGE) * MAX_PWM);
  }

  // Add an offset to compensate for friction
  constexpr int16_t FRICTION_OFFSET = 30;
  if (pwm_out > 0) {
    pwm_out = std::min(static_cast<int16_t>(MAX_PWM),
                       static_cast<int16_t>(pwm_out + FRICTION_OFFSET));
  } else if (pwm_out < 0) {
    pwm_out = std::max(static_cast<int16_t>(-MAX_PWM),
                       static_cast<int16_t>(pwm_out - FRICTION_OFFSET));
  }

  motor_driver_->set_speed(pwm_out);

  return hardware_interface::return_type::OK;
}

/**
 * @brief When disabling a controller, reset its command buffer
 */
hardware_interface::return_type MaquetteSystem::perform_command_mode_switch(
    const std::vector<std::string>& /*start_interfaces*/,
    const std::vector<std::string>& stop_interfaces) {
  for (const auto& interface : stop_interfaces) {
    if (interface == "needle_joint/velocity") {
      hw_command_velocity_ = 0.0;
      RCLCPP_INFO(get_logger(), "Velocity interface released and reset to 0.0");
    }
    if (interface == "needle_joint/effort") {
      hw_command_effort_ = 0.0;
      RCLCPP_INFO(get_logger(), "Effort interface released and reset to 0.0");
    }
  }
  return hardware_interface::return_type::OK;
}

/**
 * @brief Sets the state interfaces for the controller manager
 * @return std::vector<hardware_interface::StateInterface>
 */
std::vector<hardware_interface::StateInterface>
MaquetteSystem::export_state_interfaces() {
  std::vector<hardware_interface::StateInterface> state_interfaces;

  // Motor interface
  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "needle_joint", hardware_interface::HW_IF_POSITION, &hw_joint_position_));
  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "needle_joint", hardware_interface::HW_IF_VELOCITY, &hw_joint_velocity_));

  // IMU interface
  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "imu_sensor", "orientation.x", &hw_imu_orientation_[0]));
  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "imu_sensor", "orientation.y", &hw_imu_orientation_[1]));
  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "imu_sensor", "orientation.z", &hw_imu_orientation_[2]));
  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "imu_sensor", "orientation.w", &hw_imu_orientation_[3]));

  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "imu_sensor", "angular_velocity.x", &hw_imu_angular_velocity_[0]));
  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "imu_sensor", "angular_velocity.y", &hw_imu_angular_velocity_[1]));
  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "imu_sensor", "angular_velocity.z", &hw_imu_angular_velocity_[2]));

  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "imu_sensor", "linear_acceleration.x", &hw_imu_linear_acceleration_[0]));
  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "imu_sensor", "linear_acceleration.y", &hw_imu_linear_acceleration_[1]));
  state_interfaces.emplace_back(hardware_interface::StateInterface(
      "imu_sensor", "linear_acceleration.z", &hw_imu_linear_acceleration_[2]));

  return state_interfaces;
}

/**
 * @brief Sets the command interfaces for the controller manager
 * @return std::vector<hardware_interface::CommandInterface>
 */
std::vector<hardware_interface::CommandInterface>
MaquetteSystem::export_command_interfaces() {
  std::vector<hardware_interface::CommandInterface> command_interfaces;

  command_interfaces.emplace_back(hardware_interface::CommandInterface(
      "needle_joint", hardware_interface::HW_IF_VELOCITY,
      &hw_command_velocity_));
  command_interfaces.emplace_back(hardware_interface::CommandInterface(
      "needle_joint", hardware_interface::HW_IF_EFFORT, &hw_command_effort_));

  return command_interfaces;
}

}  // namespace maquette_hardware

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(maquette_hardware::MaquetteSystem,
                       hardware_interface::SystemInterface)