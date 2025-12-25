#include "maquette_control/compass_node.hpp"

CompassNode::CompassNode() : Node("imu_node")
{
  cmd_msg_.dof_names = ["needle_joint"];

  auto imu_cb = 
    [this](Imu::UniquePtr msg) -> void 
    {
      imu_msg_ = *msg;
    };
  imu_sub_ = this->create_subscription<Imu>("/imu", 10, imu_cb);

  cmd_pose_pub_ = this->create_publisher<MultiDOFCommand>("/vel_ctrl/reference", 10); // FIXME: change for a bridge /cmd_vel -> /vel_ctrl/reference
  auto imu_cb = 
    [this](/*TODO: what I need from the Imu*/) -> void 
    {
      cmd_msg_.values = [0];  // TODO: find pose from imu data
      this->cmd_pose_pub_->publish(cmd_msg_);
    };
  // FIXME: might be better on a timer ?
}

int main(int argc, char* argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<CompassNode>());
  rclcpp::shutdown();
  return 0;
}