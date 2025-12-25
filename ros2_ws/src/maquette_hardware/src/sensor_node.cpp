#include "maquette_control/sensor_node.hpp"

SensorNode::SensorNode()
  : Node("sensor_node")
{
  imu_pub_ = this->create_publisher<Imu>("/imu", 10);
  auto timer_callback =
    [this]() -> void
    {
         this->cmd_vel_pub_->publish(imu_msg_);
    };
  imu_timer_ = this->create_wall_timer(500ms, timer_callback);
}

int main(int argc, char* argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<SensorNode>());
  rclcpp::shutdown();
  return 0;
}
