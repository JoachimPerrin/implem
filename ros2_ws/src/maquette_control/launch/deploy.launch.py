from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
  orchestrator_node = Node(
    package="maquette_control",
    executable="orchestrator_node"
  )
  
  compass_node = Node(
    package="maquette_control",
    executable="compass_node"
  )
  
  ariane_node = Node(
    package="maquette_control",
    executable="ariane_node"
  )

  return LaunchDescription([
      orchestrator_node,
      compass_node,
      ariane_node
    ]
  )