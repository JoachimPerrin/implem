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
}

int main(int argc, char* argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<OrchestratorNode>());
  rclcpp::shutdown();
  return 0;
}