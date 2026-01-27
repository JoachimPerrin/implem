#include "maquette_control/ariane_node.hpp"
#include <cmath> // Pour M_PI et std::fmod

static constexpr std::chrono::milliseconds ARIANE_PERIOD_MS = 10ms; // égal aux 100Hz du controller manager

ArianeNode::CallbackReturn ArianeNode::on_configure(
  const rclcpp_lifecycle::State & state)
{
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Configuring ariane node");

  cmd_msg_.dof_names = {"needle_joint"};
  cmd_msg_.values = {0.0};

  cmd_pose_pub_ = this->create_publisher<MultiDOFCommand>("/effort_ctrl/reference", 10);

  return CallbackReturn::SUCCESS;
}

ArianeNode::CallbackReturn ArianeNode::on_activate(
  const rclcpp_lifecycle::State & state)
{
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Activating ariane node");

  cmd_pose_pub_->on_activate();

  auto cmd_cb = [this]() -> void {
    // TODO: actual implementation
    cmd_msg_.values = {0.0};
    this->cmd_pose_pub_->publish(cmd_msg_);
  };

  cmd_timer_ = this->create_wall_timer(ARIANE_PERIOD_MS, cmd_cb);

  auto compressed_image_cb = [this](CompressedImage::UniquePtr msg) -> void {
      compressed_image_msg_ = *msg;
    };

  compressed_image_sub_ = this->create_subscription<CompressedImage>(
    "/image_raw/compressed", 
    rclcpp::SensorDataQoS(), 
    compressed_image_cb);

  return CallbackReturn::SUCCESS;
}

ArianeNode::CallbackReturn ArianeNode::on_deactivate(
  const rclcpp_lifecycle::State & state)
{
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Deactivating ariane node");

  compressed_image_sub_.reset();
  cmd_timer_.reset();
  cmd_pose_pub_->on_deactivate();

  return CallbackReturn::SUCCESS;
}

ArianeNode::CallbackReturn ArianeNode::on_cleanup(
  const rclcpp_lifecycle::State & state)
{
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Cleaning up ariane node");
  cmd_pose_pub_.reset();
  return CallbackReturn::SUCCESS;
}

ArianeNode::CallbackReturn ArianeNode::on_shutdown(
  const rclcpp_lifecycle::State & state)
{
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Shutting down ariane node");
  cmd_timer_.reset();
  cmd_pose_pub_.reset();
  compressed_image_sub_.reset();
  return CallbackReturn::SUCCESS;
}

int main(int argc, char* argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ArianeNode>("ariane_node");
  rclcpp::spin(node->get_node_base_interface());
  rclcpp::shutdown();
  return 0;
}