#include "maquette_hardware/imu_node.hpp"
#include "maquette_hardware/imu_utils.hpp"

ImuNode::ImuNode()
    : Node("imu_node"), north_ang_(0) // Assume the initial position to be aligned with north
{
    north_ang_pub_ = this->create_publisher<std_msgs::msg::Int64>("/north", 10)
    auto imu_cb =
      [this](/*TODO: what I need from the Imu*/) -> void {
        auto message = std_msgs::msg::Int64();
        message.data = 0; // TODO: find pose from imu data
        this->north_ang_pub_->publish(message);
      };

    imu::initialize();
}

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<ImuNode>());
  rclcpp::shutdown();
  return 0;
}