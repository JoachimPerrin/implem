#ifndef MAQUETTE_CONTROL__ARIANE_NODE_HPP
#define MAQUETTE_CONTROL__ARIANE_NODE_HPP

#include <memory>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/lifecycle_node.hpp"
#include "rclcpp_lifecycle/lifecycle_publisher.hpp"

#include "control_msgs/msg/multi_dof_command.hpp"
#include "sensor_msgs/msg/compressed_image.hpp"

using namespace std::chrono_literals;

class ArianeNode : public rclcpp_lifecycle::LifecycleNode
{
public:
  explicit ArianeNode(const std::string & node_name, bool intra_process_comms = false)
    : rclcpp_lifecycle::LifecycleNode(
      node_name, rclcpp::NodeOptions().use_intra_process_comms(intra_process_comms))
  {}

  CallbackReturn on_configure(
    const rclcpp_lifecycle::State & state) override;

  CallbackReturn on_activate(
    const rclcpp_lifecycle::State & state) override;

  CallbackReturn on_deactivate(
    const rclcpp_lifecycle::State & state) override;

  CallbackReturn on_cleanup(
    const rclcpp_lifecycle::State & state) override;

  CallbackReturn on_shutdown(
    const rclcpp_lifecycle::State & state) override;

private:
  using CompressedImage = sensor_msgs::msg::CompressedImage;
  using MultiDOFCommand = control_msgs::msg::MultiDOFCommand;  
  using CallbackReturn = rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;

  CompressedImage compressed_image_msg_;
  MultiDOFCommand cmd_msg_;

  rclcpp::TimerBase::SharedPtr cmd_timer_;
  rclcpp::Subscription<CompressedImage>::SharedPtr compressed_image_sub_;

  rclcpp_lifecycle::LifecyclePublisher<MultiDOFCommand>::SharedPtr cmd_pose_pub_;
};

#endif  // MAQUETTE_CONTROL__ARIANE_NODE_HPP