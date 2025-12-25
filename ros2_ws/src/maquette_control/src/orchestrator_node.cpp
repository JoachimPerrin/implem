#include "maquette_control/orchestrator_node.hpp"
using namespace std::chrono_literals;

OrchestratorNode::OrchestratorNode()
  : Node("orchestrator_node")
{
  // Subscribe to imu
  auto imu_cb = [this](Imu::UniquePtr msg) -> void
  {
    imu_msg_ = *msg;
  };
  imu_sub_ = this->create_subscription<Imu>("/imu", 10, imu_cb);

  // Publish cmd_vel
  cmd_vel_pub_ = this->create_publisher<TwistStamped>("/cmd_vel", 10);
  auto timer_callback =
      [this]() -> void
  {
    this->cmd_vel_pub_->publish(cmd_vel_msg_);
  };
  timer_ = this->create_wall_timer(500ms, timer_callback);
}

int main(int argc, char *argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<OrchestratorNode>());
  rclcpp::shutdown();
  return 0;
}
