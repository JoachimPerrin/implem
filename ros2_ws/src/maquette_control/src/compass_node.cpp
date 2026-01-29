#include "maquette_control/compass_node.hpp"

static constexpr std::chrono::milliseconds COMPASS_PERIOD_MS = 10ms;

/**
 * @brief sets up the publisher for the compass node
 *
 * @param state
 * @return CompassNode::CallbackReturn
 */
CompassNode::CallbackReturn CompassNode::on_configure(
    const rclcpp_lifecycle::State& state) {
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Configuring compass node");

  // Initialize message
  cmd_msg_.dof_names = {"needle_joint"};
  cmd_msg_.values = {0.0};

  // Initialize publisher (inactive by default until on_activate() called)
  cmd_pose_pub_ =
      this->create_publisher<MultiDOFCommand>("/vel_ctrl/reference", 10);

  return CallbackReturn::SUCCESS;
}

/**
 * @brief Turns on the the compass, waits for the IMU to send data and then
 * filteres the data to publish it
 *
 * @param state
 * @return CompassNode::CallbackReturn
 */
CompassNode::CallbackReturn CompassNode::on_activate(
    const rclcpp_lifecycle::State& state) {
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Activating compass node");

  imu_data_received_ = false;

  cmd_pose_pub_->on_activate();
  cmd_msg_.dof_names = {"needle_joint"};

  // cmd_vel Publisher
  auto cmd_cb = [this]() -> void {
    if (!imu_data_received_) {
      RCLCPP_WARN_THROTTLE(this->get_logger(), *this->get_clock(), 2000,
                           "En attente des données IMU...");
      return;
    }
    double z = imu_msg_.orientation.z;
    double w = imu_msg_.orientation.w;
    double imu_yaw = 2.0 * std::atan2(z, w);
    cmd_msg_.values = {-imu_yaw};
    this->cmd_pose_pub_->publish(cmd_msg_);
  };

  cmd_timer_ = this->create_wall_timer(COMPASS_PERIOD_MS, cmd_cb);

  // IMU Subscription
  auto imu_cb = [this](Imu::UniquePtr msg) -> void {
    imu_msg_ = *msg;
    imu_data_received_ = true;
  };
  imu_sub_ = this->create_subscription<Imu>("imu_broadcaster/imu",
                                            rclcpp::SensorDataQoS(), imu_cb);

  return CallbackReturn::SUCCESS;
}

/**
 * @brief resets both the imu and the timer and deactivates the publisher
 *
 * @param state
 * @return CompassNode::CallbackReturn
 */
CompassNode::CallbackReturn CompassNode::on_deactivate(
    const rclcpp_lifecycle::State& state) {
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Deactivating compass node");

  // Disable subscription and publish timer
  imu_sub_.reset();
  cmd_timer_.reset();
  cmd_pose_pub_->on_deactivate();

  return CallbackReturn::SUCCESS;
}

/**
 * @brief clears the compass node and resets the publisher
 *
 * @param state
 * @return CompassNode::CallbackReturn
 */
CompassNode::CallbackReturn CompassNode::on_cleanup(
    const rclcpp_lifecycle::State& state) {
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Cleaning up compass node");
  cmd_pose_pub_.reset();
  return CallbackReturn::SUCCESS;
}

/**
 * @brief fully resets the node's param
 *
 * @param state
 * @return CompassNode::CallbackReturn
 */
CompassNode::CallbackReturn CompassNode::on_shutdown(
    const rclcpp_lifecycle::State& state) {
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Shutting down compass node");
  cmd_timer_.reset();
  cmd_pose_pub_.reset();
  imu_sub_.reset();
  return CallbackReturn::SUCCESS;
}

int main(int argc, char* argv[]) {
  rclcpp::init(argc, argv);
  auto node = std::make_shared<CompassNode>("compass_node");
  rclcpp::spin(node->get_node_base_interface());
  rclcpp::shutdown();
  return 0;
}