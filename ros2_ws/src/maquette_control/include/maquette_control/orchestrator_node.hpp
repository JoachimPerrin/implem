#ifndef MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP
#define MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP

#include "rclcpp/rclcpp.hpp"
#include "rcl_interfaces/msg/parameter.hpp" 
#include "rcl_interfaces/srv/set_parameters.hpp"

#include "lifecycle_msgs/msg/state.hpp"
#include "lifecycle_msgs/msg/transition.hpp"
#include "lifecycle_msgs/srv/change_state.hpp"
#include "lifecycle_msgs/srv/get_state.hpp"
#include "controller_manager_msgs/srv/switch_controller.hpp"
#include "std_msgs/msg/int8.hpp"

class OrchestratorNode : public rclcpp::Node
{
public:

  static constexpr uint8_t LT_CONFIGURE = lifecycle_msgs::msg::Transition::TRANSITION_CONFIGURE;
  static constexpr uint8_t LT_ACTIVATE = lifecycle_msgs::msg::Transition::TRANSITION_ACTIVATE;
  static constexpr uint8_t LT_DEACTIVATE = lifecycle_msgs::msg::Transition::TRANSITION_DEACTIVATE;

  /**
   * @brief TODO: extensive documentation needed (core FSM)
   */
  enum State { IDLE, COMPASS, ARIANE, TUNING, N_STATE };

  OrchestratorNode();

private:
  using Int8 = std_msgs::msg::Int8;
  using GetState = lifecycle_msgs::srv::GetState;
  using ChangeState = lifecycle_msgs::srv::ChangeState;

  void trigger_transition(
    rclcpp::Client<lifecycle_msgs::srv::ChangeState>::SharedPtr client, 
    uint8_t transition_id);

  void switch_ros2_controllers(
    const std::vector<std::string>& start, 
    const std::vector<std::string>& stop);

  void req_state_cb(Int8::UniquePtr msg);

  void set_tuning_mode(const std::string& mode);

  State state_ = IDLE;

  rclcpp::Subscription<Int8>::SharedPtr req_state_sub_;

  std::shared_ptr<rclcpp::Client<GetState>> compass_get_state_;
  std::shared_ptr<rclcpp::Client<ChangeState>> compass_change_state_;

  std::shared_ptr<rclcpp::Client<GetState>> ariane_get_state_;
  std::shared_ptr<rclcpp::Client<ChangeState>> ariane_change_state_;

  std::shared_ptr<rclcpp::Client<GetState>> tuning_get_state_;
  std::shared_ptr<rclcpp::Client<ChangeState>> tuning_change_state_;

  /// @brief async client for tuning_node params (controller, signal type, amplitude and period)
  rclcpp::AsyncParametersClient::SharedPtr tuning_params_client_;
  /// @brief controller manager service for controller switches
  rclcpp::Client<controller_manager_msgs::srv::SwitchController>::SharedPtr controller_manager_client_;
};

#endif  // MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP