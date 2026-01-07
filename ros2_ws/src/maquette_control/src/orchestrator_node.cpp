#include "maquette_control/orchestrator_node.hpp"

using namespace std::chrono_literals;

static constexpr char const * lifecycle_compass = "compass_node";
static constexpr char const * compass_get_state_topic = "compass_node/get_state";
static constexpr char const * compass_change_sate_topic = "compass_node/change_state";

static constexpr char const * lifecycle_ariane = "ariane_node";
static constexpr char const * ariane_get_state_topic = "ariane_node/get_state";
static constexpr char const * ariane_change_sate_topic = "ariane_node/change_state";

OrchestratorNode::OrchestratorNode() 
  : Node("orchestrator_node")
{
  auto switch_cb = [this](Int8::UniquePtr msg)
  {
    switch (msg->data)
    {
      case IDLE:
        change_state(IDLE);
        break;
      case COMPASS:
        change_state(COMPASS);
        break;
      case ARIANE:
        change_state(ARIANE);
        break;
      default;
        RCLCPP_WARN(this->get_logger("Unexpected State requested"));
        break;
    }
  }
  switch_sub_ = this->create_subscription<Int8>("/switch_state", 10, switch_cb);
}

// Separate init methode because server nodes needs to be available.
void OrchestratorNode::init()
{
  compass_get_state_ = this->create_client<lifecycle_msgs::srv::GetState>(
    compass_get_state_topic);
  compass_change_state_ = this->create_client<lifecycle_msgs::srv::ChangeState>(
    compass_change_state_topic);
  
  ariane_get_state_ = this->create_client<lifecycle_msgs::srv::GetState>(
    ariane_get_state_topic);
  ariane_change_state_ = this->create_client<lifecycle_msgs::srv::ChangeState>(
    ariane_change_state_topic);
  
  system_state_ = IDLE;
}

void OrchestratorNode::change_state(SystemState new_state)
{
  system_state_ = new_state;
}

int main(int argc, char* argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<OrchestratorNode>());
  rclcpp::shutdown();
  return 0;
}