#ifndef MAQUETTE_CONTROL__ARIANE_NODE_HPP
#define MAQUETTE_CONTROL__ARIANE_NODE_HPP

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/lifecycle_node.hpp"
#include "control_msgs/msg/multi_dof_command.hpp"
#include "sensor_msgs/msg/image.hpp"

using namespace sensor_msgs::msg;
using namespace control_msgs::msg;

class ArianeNode : public rclcpp_lifecycle::LifecycleNode
{
public:
  ArianeNode();

  CallbackReturn on_configure(...) override;
  CallbackReturn on_activate(...) override;

private:
  Image image_msg_;
  MultiDOFCommand cmd_msg_;

  rclcpp::Subscription<Image>::SharedPtr image_sub_;
  rclcpp::Publisher<MultiDOFCommand>::SharedPtr cmd_pose_pub_;
};

#endif  // MAQUETTE_CONTROL__ARIANE_NODE_HPP