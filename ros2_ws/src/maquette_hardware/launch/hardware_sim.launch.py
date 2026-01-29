from launch import LaunchDescription
from launch.actions import (
    DeclareLaunchArgument,
    IncludeLaunchDescription,
    ExecuteProcess,
    RegisterEventHandler,
)
from launch.event_handlers import OnProcessExit
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    pkg_bringup = FindPackageShare("maquette_bringup")
    pkg_description = FindPackageShare("maquette_description")

    world_file = PathJoinSubstitution([pkg_bringup, "worlds", "empty.world.sdf"])
    gz_sim = ExecuteProcess(cmd=["gz", "sim", "-r", world_file], output="screen")

    robot_state_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            [pkg_description, "/launch/robot_state.launch.py"]
        ),
        launch_arguments={"use_sim_time": "true", "simulated": "true"}.items(),
    )

    spawn_robot = Node(
        package="ros_gz_sim",
        executable="create",
        arguments=["-topic", "/robot_description", "-name", "maquette", "-z", "0.05"],
        output="screen",
    )

    bridge = Node(
        package="ros_gz_bridge",
        executable="parameter_bridge",
        arguments=[
            "imu_broadcaster/imu@sensor_msgs/msg/Imu@gz.msgs.IMU",
            "/world/empty/clock@rosgraph_msgs/msg/Clock@gz.msgs.Clock",
        ],
        remappings=[("/world/empty/clock", "/clock")],
        output="screen",
    )

    spawners = [
        Node(
            package="controller_manager",
            executable="spawner",
            arguments=["js_broadcaster"],
            parameters=[{"use_sim_time": True}],
        ),
        Node(
            package="controller_manager",
            executable="spawner",
            arguments=["vel_ctrl", "--inactive"],
            parameters=[{"use_sim_time": True}],
        ),
        Node(
            package="controller_manager",
            executable="spawner",
            arguments=["effort_ctrl", "--inactive"],
            parameters=[{"use_sim_time": True}],
        ),
    ]

    return LaunchDescription(
        [
            gz_sim,
            robot_state_launch,
            spawn_robot,
            bridge,
            RegisterEventHandler(
                event_handler=OnProcessExit(target_action=spawn_robot, on_exit=spawners)
            ),
        ]
    )
