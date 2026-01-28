from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    orchestrator = Node(
        package="maquette_control",
        executable="orchestrator_node",
        output="screen"
    )

    compass = Node(
      package="maquette_control",
      executable="compass_node",
      output="screen"
      )
    
    ariane = Node(
      package="maquette_control",
      executable="ariane_node",
      output="screen"
      )

    tuning = Node(
        package='maquette_control',
        executable='tuning_node',
        name='tuning_node',
        output='screen'
    )
    camera = Node(
        package='maquette_control',
        executable='camera_node',
        name='usb_cam',
        output='screen',
        parameters=[{
            'device_id': 0,
            'width': 640,
            'height': 480
        }]
    )

    return LaunchDescription([
        orchestrator,
        compass,
        ariane,
        tuning,
        camera
    ])