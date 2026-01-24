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

  controller_manager_client_ = this->create_client<controller_manager_msgs::srv::SwitchController>(
    "/controller_manager/switch_controller");
  
  RCLCPP_INFO(this->get_logger(), "En attente des noeuds de controle...");
  while (!compass_change_state_->wait_for_service(std::chrono::seconds(1))) {
    if (!rclcpp::ok()) return;
    RCLCPP_WARN(this->get_logger(), "En attente du service compass_node/change_state...");
  }
  while (!ariane_change_state_->wait_for_service(std::chrono::seconds(1))) {
    if (!rclcpp::ok()) return;
  }
  RCLCPP_INFO(this->get_logger(), "Noeuds prets. Lancement de la configuration.");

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

void OrchestratorNode::switch_ros2_controllers(const std::vector<std::string>& start, const std::vector<std::string>& stop)
{
  auto request = std::make_shared<controller_manager_msgs::srv::SwitchController::Request>();
  request->activate_controllers = start;
  request->deactivate_controllers = stop;
  
  request->strictness = controller_manager_msgs::srv::SwitchController::Request::BEST_EFFORT;
  request->activate_asap = true;

  controller_manager_client_->async_send_request(request, 
      [this](rclcpp::Client<controller_manager_msgs::srv::SwitchController>::SharedFuture future){
          if (!future.get()->ok) {
              RCLCPP_ERROR(this->get_logger(), "Failed to switch controllers!");
          }
      });
}

void OrchestratorNode::req_state_cb(Int8::UniquePtr msg)
{
  int req_state_id = msg->data;
  if(req_state_id < 0 || req_state_id >= State::N_STATE)
      RCLCPP_WARN(this->get_logger(),"Unexpected State requested");

  const std::vector<std::string> VEL_CTRL = {"vel_ctrl"};
  const std::vector<std::string> EFF_CTRL = {"effort_ctrl"};
  const std::vector<std::string> NO_CTRL = {};

  static const std::function<void()> transitions[N_STATE][N_STATE] = {
    // From IDLE
    {
      [](){},
      // To COMPASS -> activate compass_node & switch ros2_control to vel controller
      [this, VEL_CTRL, NO_CTRL](){
        switch_ros2_controllers(VEL_CTRL, NO_CTRL);
        trigger_transition(compass_change_state_, LT_ACTIVATE);
      },
      // To ARIANE -> activate ariane_node & switch ros2_control to effort controller
      [this, /*EFF_CTRL*/ VEL_CTRL, NO_CTRL](){
        switch_ros2_controllers(/*FIXME: EFF_CTRL*/ VEL_CTRL, NO_CTRL);
        trigger_transition(ariane_change_state_, LT_ACTIVATE);
      }
    },
    // From COMPASS
    {
      [this, NO_CTRL, VEL_CTRL](){
        trigger_transition(compass_change_state_, LT_DEACTIVATE);
        switch_ros2_controllers(NO_CTRL, VEL_CTRL);
      },
      [](){},
      [this, EFF_CTRL, VEL_CTRL](){
        trigger_transition(compass_change_state_, LT_DEACTIVATE); 
        switch_ros2_controllers(EFF_CTRL, VEL_CTRL);
        trigger_transition(ariane_change_state_, LT_ACTIVATE);
      }
    },
    // From ARIANE
    {
      [this, NO_CTRL, EFF_CTRL](){
        trigger_transition(ariane_change_state_, LT_DEACTIVATE);
        switch_ros2_controllers(NO_CTRL, EFF_CTRL);
      },
      [this, VEL_CTRL, EFF_CTRL](){
        trigger_transition(ariane_change_state_, LT_DEACTIVATE); 
        switch_ros2_controllers(VEL_CTRL, EFF_CTRL);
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