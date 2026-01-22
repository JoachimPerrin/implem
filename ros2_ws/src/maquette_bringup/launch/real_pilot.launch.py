from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare

def generate_launch_description():
    pkg_control = FindPackageShare('maquette_control')
    pkg_bringup = FindPackageShare('maquette_bringup')

    logic = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([pkg_control, '/launch/control_logic.launch.py'])
    )

    rviz_config = PathJoinSubstitution([pkg_bringup, 'rviz', 'pilot_view.rviz'])
    rviz = Node(
        package='rviz2', executable='rviz2',
        # arguments=['-d', rviz_config] TODO: configure the rviz window
    )

    return LaunchDescription([
        logic,
        rviz
    ])