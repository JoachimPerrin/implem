#ifndef MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP
#define MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP

#include "rclcpp/rclcpp.hpp"

#include "lifecycle_msgs/msg/state.hpp"
#include "lifecycle_msgs/msg/transition.hpp"
#include "lifecycle_msgs/srv/change_state.hpp"
#include "lifecycle_msgs/srv/get_state.hpp"
#include "controller_manager_msgs/srv/switch_controller.hpp"
#include "std_msgs/msg/int8.hpp"


class OrchestratorNode : public rclcpp::Node
{
public:
  using Int8 = std_msgs::msg::Int8;
  
  static constexpr uint8_t LT_CONFIGURE = lifecycle_msgs::msg::Transition::TRANSITION_CONFIGURE;
  static constexpr uint8_t LT_ACTIVATE = lifecycle_msgs::msg::Transition::TRANSITION_ACTIVATE;
  static constexpr uint8_t LT_DEACTIVATE = lifecycle_msgs::msg::Transition::TRANSITION_DEACTIVATE;

  enum State { IDLE, COMPASS, ARIANE, N_STATE };
  
  OrchestratorNode();

private:
  void trigger_transition(
    rclcpp::Client<lifecycle_msgs::srv::ChangeState>::SharedPtr client, 
    uint8_t transition_id);

  void switch_ros2_controllers(
    const std::vector<std::string>& start, 
    const std::vector<std::string>& stop);

  void req_state_cb(Int8::UniquePtr msg);

  State state_ = IDLE;

  rclcpp::Subscription<Int8>::SharedPtr req_state_sub_;

  std::shared_ptr<rclcpp::Client<lifecycle_msgs::srv::GetState>> compass_get_state_;
  std::shared_ptr<rclcpp::Client<lifecycle_msgs::srv::ChangeState>> compass_change_state_;

  std::shared_ptr<rclcpp::Client<lifecycle_msgs::srv::GetState>> ariane_get_state_;
  std::shared_ptr<rclcpp::Client<lifecycle_msgs::srv::ChangeState>> ariane_change_state_;

  rclcpp::Client<controller_manager_msgs::srv::SwitchController>::SharedPtr controller_manager_client_;
};

#endif  // MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP