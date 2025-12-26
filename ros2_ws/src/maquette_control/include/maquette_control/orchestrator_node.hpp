#ifndef MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP
#define MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP

#include "rclcpp/rclcpp.hpp"

#include "lifecycle_msgs/msg/state.hpp"
#include "lifecycle_msgs/msg/transition.hpp"
#include "lifecycle_msgs/srv/change_state.hpp"
#include "lifecycle_msgs/srv/get_state.hpp"

class OrchestratorNode : public rclcpp::Node
{
public:
  OrchestratorNode();

private:
  std::shared_ptr<rclcpp::Client<lifecycle_msgs::srv::GetState>> compass_get_state_;
  std::shared_ptr<rclcpp::Client<lifecycle_msgs::srv::ChangeState>> compass_change_state_;

  std::shared_ptr<rclcpp::Client<lifecycle_msgs::srv::GetState>> ariane_get_state_;
  std::shared_ptr<rclcpp::Client<lifecycle_msgs::srv::ChangeState>> ariane_change_state_;
};

#endif  // MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP