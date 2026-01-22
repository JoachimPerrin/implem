#include "maquette_control/orchestrator_node.hpp"

using namespace std::chrono_literals;

static constexpr char const * lifecycle_compass = "compass_node";
static constexpr char const * compass_get_state_topic = "compass_node/get_state";
static constexpr char const * compass_change_state_topic = "compass_node/change_state";

static constexpr char const * lifecycle_ariane = "ariane_node";
static constexpr char const * ariane_get_state_topic = "ariane_node/get_state";
static constexpr char const * ariane_change_state_topic = "ariane_node/change_state";

OrchestratorNode::OrchestratorNode()
  : Node("orchestrator_node")
{
  req_state_sub_ = this->create_subscription<Int8>(
    "/switch_state", 10, std::bind(&OrchestratorNode::req_state_cb, this, std::placeholders::_1));

  compass_get_state_ = this->create_client<lifecycle_msgs::srv::GetState>(
    compass_get_state_topic);

  compass_change_state_ = this->create_client<lifecycle_msgs::srv::ChangeState>(
    compass_change_state_topic);

  ariane_get_state_ = this->create_client<lifecycle_msgs::srv::GetState>(
    ariane_get_state_topic);

  ariane_change_state_ = this->create_client<lifecycle_msgs::srv::ChangeState>(
    ariane_change_state_topic);

  trigger_transition(compass_change_state_, LT_CONFIGURE);
  trigger_transition(ariane_change_state_, LT_CONFIGURE);

  state_ = IDLE;
}

void OrchestratorNode::trigger_transition(
  rclcpp::Client<lifecycle_msgs::srv::ChangeState>::SharedPtr client, 
  uint8_t transition_id)
{
  auto request = std::make_shared<lifecycle_msgs::srv::ChangeState::Request>();
  request->transition.id = transition_id;

  // On utilise async_send_request pour ne pas bloquer le thread principale
  client->async_send_request(request, 
    [](rclcpp::Client<lifecycle_msgs::srv::ChangeState>::SharedFuture future) {
      // Callback optionnel pour vérifier si la transition a réussi
      if(future.get()->success) {
        // Log success
      }
    });
}

void OrchestratorNode::req_state_cb(Int8::UniquePtr msg)
{
  int req_state_id = msg->data;
  if(req_state_id < 0 || req_state_id >= State::N_STATE)
      RCLCPP_WARN(this->get_logger(),"Unexpected State requested");

  static const std::function<void()> transitions[N_STATE][N_STATE] = {
    // From IDLE
    {
      [](){},
      [this](){trigger_transition(compass_change_state_, LT_ACTIVATE);},
      [this](){trigger_transition(ariane_change_state_, LT_ACTIVATE);}
    },
    // From COMPASS
    {
      [this](){trigger_transition(compass_change_state_, LT_DEACTIVATE);},
      [](){},
      [this](){trigger_transition(compass_change_state_, LT_DEACTIVATE); 
               trigger_transition(ariane_change_state_, LT_ACTIVATE);}
    },
    // From ARIANE
    {
      [this](){trigger_transition(ariane_change_state_, LT_DEACTIVATE);},
      [this](){trigger_transition(ariane_change_state_, LT_DEACTIVATE); 
               trigger_transition(compass_change_state_, LT_ACTIVATE);},
      [](){}
    },
  };

  transitions[state_][req_state_id]();
  state_ = static_cast<State>(req_state_id);
  RCLCPP_INFO(this->get_logger(), "State changed for %d", state_);
}

int main(int argc, char* argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<OrchestratorNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}