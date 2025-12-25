#include "maquette_control/orchestrator_node.hpp"

using namespace std::chrono_literals;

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