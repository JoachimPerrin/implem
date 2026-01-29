from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import Command, PathJoinSubstitution, FindExecutable
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    pkg_hardware = FindPackageShare("maquette_hardware")
    pkg_description = FindPackageShare("maquette_description")

    robot_state_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            [pkg_description, "/launch/robot_state.launch.py"]
        ),
        launch_arguments={"use_sim_time": "false", "simulated": "false"}.items(),
    )

    ctrl_config = PathJoinSubstitution(
        [pkg_hardware, "config", "maquette_controllers.yaml"]
    )

    robot_description_content = Command(
        [
            "xacro ",
            PathJoinSubstitution([pkg_description, "urdf", "maquette.urdf.xacro"]),
            " simulated:=false",
        ]
    )
    robot_description = {"robot_description": robot_description_content}

    control_node = Node(
        package="controller_manager",
        executable="ros2_control_node",
        parameters=[robot_description, ctrl_config],
        output="both",
        remappings=[("~/robot_description", "/robot_description")],
    )

    spawners = [
        Node(
            package="controller_manager",
            executable="spawner",
            arguments=["js_broadcaster"],
        ),
        Node(
            package="controller_manager",
            executable="spawner",
            arguments=["imu_broadcaster"],
        ),
        Node(
            package="controller_manager",
            executable="spawner",
            arguments=["vel_ctrl", "--inactive"],
        ),
        Node(
            package="controller_manager",
            executable="spawner",
            arguments=["effort_ctrl", "--inactive"],
        ),
    ]

    return LaunchDescription([robot_state_launch, control_node, *spawners])
