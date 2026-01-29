import os
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import Command, LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    # Arguments
    use_sim_time = LaunchConfiguration("use_sim_time")
    simulated = LaunchConfiguration("simulated")

    # Paths
    pkg_description = FindPackageShare("maquette_description")
    xacro_file = PathJoinSubstitution([pkg_description, "urdf", "maquette.urdf.xacro"])

    # Parsing Xacro
    robot_description_content = Command(
        ["xacro ", xacro_file, " simulated:=", simulated]
    )
    robot_description = {"robot_description": robot_description_content}

    # Robot State Publisher
    robot_state_publisher = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        output="both",
        parameters=[robot_description, {"use_sim_time": use_sim_time}],
    )
    # Joint State Publisher
    joint_state_publisher = Node(
        package="joint_state_publisher",
        executable="joint_state_publisher",
        parameters=[{"use_sim_time": use_sim_time}],
    )

    return LaunchDescription(
        [
            DeclareLaunchArgument("use_sim_time", default_value="false"),
            DeclareLaunchArgument("simulated", default_value="false"),
            robot_state_publisher,
            joint_state_publisher,
        ]
    )
