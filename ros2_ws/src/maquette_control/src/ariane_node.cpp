#include "maquette_control/ariane_node.hpp"

ArianeNode::ArianeNode() : Node("ariane_node")
{
  cmd_msg_.dof_names = ["needle_joint"];

  auto image_cb = 
    [this](Imu::UniquePtr msg) -> void 
    {
      image_msg_ = *msg;
    };
  image_sub_ = this->create_subscription<Imu>("/imu", 10, image_cb);

  cmd_pose_pub_ = this->create_publisher<MultiDOFCommand>("/effort_ctrl/reference", 10); // FIXME: change for a bridge /cmd_vel -> /effort_ctrl/reference
  auto image_cb = 
    [this](/*TODO: what I need from the image*/) -> void 
    {
      cmd_msg_.values = [0];  // TODO: find pose from image data
      this->cmd_pose_pub_->publish(cmd_msg_);
    };
  // FIXME: might be better on a timer ?
}

int main(int argc, char* argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<ArianeNode>());
  rclcpp::shutdown();
  return 0;
}