#include "maquette_hardware/maquette_system.hpp"

namespace maquette_hardware
{

hardware_interface::CallbackReturn MaquetteSystem::on_init(const hardware_interface::HardwareComponentInterfaceParams & params)
{
  if (hardware_interface::SystemInterface::on_init(params) != hardware_interface::CallbackReturn::SUCCESS)
    return hardware_interface::CallbackReturn::ERROR;

  // Read URDF variables
  gpio_bus_name_ = info_.hardware_parameters["gpio_bus_name"];
  i2c_bus_ = stod(info_.hardware_parameters["i2c_bus"]);
  motor_addr_ = stod(info_.hardware_parameters["motor_address"]);
  line_offset_a_ = stoi(info_.hardware_parameters["encoder_line_a"]);
  line_offset_b_ = stoi(info_.hardware_parameters["encoder_line_b"]);

  // Check viability of the description
  for (const hardware_interface::ComponentInfo & joint : info_.joints)
  {
    if (joint.command_interfaces.size() != 2)
    {
      RCLCPP_FATAL(
        get_logger(), "Joint '%s' has %zu command interfaces found. 2 expected.",
        joint.name.c_str(), joint.command_interfaces.size());
      return hardware_interface::CallbackReturn::ERROR;
    }

    if (joint.command_interfaces[0].name != hardware_interface::HW_IF_VELOCITY)
    {
      RCLCPP_FATAL(
        get_logger(), "Joint '%s' have %s command interfaces found. '%s' expected.",
        joint.name.c_str(), joint.command_interfaces[0].name.c_str(),
        hardware_interface::HW_IF_VELOCITY);
      return hardware_interface::CallbackReturn::ERROR;
    }

    if (joint.command_interfaces[1].name != hardware_interface::HW_IF_EFFORT)
    {
      RCLCPP_FATAL(
        get_logger(), "Joint '%s' have %s command interfaces found. '%s' expected.",
        joint.name.c_str(), joint.command_interfaces[1].name.c_str(),
        hardware_interface::HW_IF_EFFORT);
      return hardware_interface::CallbackReturn::ERROR;
    }

    if (joint.state_interfaces.size() != 2)
    {
      RCLCPP_FATAL(
        get_logger(), "Joint '%s' has %zu state interface. 1 expected.", joint.name.c_str(),
        joint.state_interfaces.size());
      return hardware_interface::CallbackReturn::ERROR;
    }

    if (joint.state_interfaces[0].name != hardware_interface::HW_IF_POSITION)
    {
      RCLCPP_FATAL(
        get_logger(), "Joint '%s' have %s state interface. '%s' expected.", joint.name.c_str(),
        joint.state_interfaces[0].name.c_str(), hardware_interface::HW_IF_POSITION);
      return hardware_interface::CallbackReturn::ERROR;
    }

    if (joint.state_interfaces[1].name != hardware_interface::HW_IF_VELOCITY)
    {
      RCLCPP_FATAL(
        get_logger(), "Joint '%s' have %s state interface. '%s' expected.", joint.name.c_str(),
        joint.state_interfaces[1].name.c_str(), hardware_interface::HW_IF_VELOCITY);
      return hardware_interface::CallbackReturn::ERROR;
    }
  }

  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn MaquetteSystem::on_configure(const rclcpp_lifecycle::State & /*previous_state*/)
{
  try {
    i2c_helper_ = std::make_shared<I2CHelper>(i2c_bus_);

    imu_driver_ = std::make_unique<ImuDriver>(i2c_helper_);
    motor_driver_ = std::make_unique<MotorDriver>(i2c_helper_, motor_addr_);
    encoder_driver_ = std::make_unique<EncoderDriver>(gpio_bus_name_, line_offset_a_, line_offset_b_);

    // for (const auto & [name, descr] : joint_state_interfaces_)
    // {
    //   set_state(name, 0.0);
    // }
    // for (const auto & [name, descr] : joint_command_interfaces_)
    // {
    //   set_command(name, 0.0);
    // }

    RCLCPP_INFO(rclcpp::get_logger("MaquetteSystem"), "Hardware Configured!");
  } catch (const std::exception & e) {
    RCLCPP_ERROR(rclcpp::get_logger("MaquetteSystem"), "Failed to configure: %s", e.what());
    return hardware_interface::CallbackReturn::ERROR;
  }
  

  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn MaquetteSystem::on_activate(const rclcpp_lifecycle::State & /*previous_state*/)
{
  // Reinitialize buffer variables
  hw_joint_position_ = 0.0;
  hw_joint_velocity_ = 0.0;
  hw_joint_command_ = 0.0;

  // for (const auto & [name, descr] : joint_state_interfaces_)
  // {
  //   set_command(name, get_state(name));
  // }

  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn MaquetteSystem::on_deactivate(const rclcpp_lifecycle::State & /*previous_state*/)
{
  motor_driver_->stop();
  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::return_type MaquetteSystem::read(const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{
  hw_joint_position_ = encoder_driver_->get_position();
  hw_joint_velocity_ = encoder_driver_->get_velocity();

  auto mag_data = imu_driver_->read_magnetometer();

  double yaw = atan2(mag_data.y, mag_data.x);
  hw_imu_orientation_[0] = 0.0; // x
  hw_imu_orientation_[1] = 0.0; // y
  hw_imu_orientation_[2] = sin(yaw / 2.0); // z
  hw_imu_orientation_[3] = cos(yaw / 2.0); // w

  return hardware_interface::return_type::OK;
}

hardware_interface::return_type MaquetteSystem::write(const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{
  motor_driver_->set_speed(hw_joint_command_);
  return hardware_interface::return_type::OK;
}

std::vector<hardware_interface::StateInterface> MaquetteSystem::export_state_interfaces()
{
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

std::vector<hardware_interface::CommandInterface> MaquetteSystem::export_command_interfaces()
{
  std::vector<hardware_interface::CommandInterface> command_interfaces;

  command_interfaces.emplace_back(hardware_interface::CommandInterface(
    "needle_joint", hardware_interface::HW_IF_VELOCITY, &hw_joint_command_));
  command_interfaces.emplace_back(hardware_interface::CommandInterface(
    "needle_joint", hardware_interface::HW_IF_EFFORT, &hw_joint_command_));

  return command_interfaces;
}

}

#include <pluginlib/class_list_macros.hpp>

PLUGINLIB_EXPORT_CLASS(
  maquette_hardware::MaquetteSystem, hardware_interface::SystemInterface)