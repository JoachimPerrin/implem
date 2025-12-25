import os
from launch import LaunchDescription
from launch.actions import (
    DeclareLaunchArgument,
    ExecuteProcess,
    IncludeLaunchDescription,
    RegisterEventHandler,
    SetEnvironmentVariable,
    AppendEnvironmentVariable
)
from launch.event_handlers import OnProcessExit
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.substitutions import FindPackageShare
from launch_ros.actions import Node

def generate_launch_description():

    # Arguments
    declared_arguments = [
        DeclareLaunchArgument('use_rviz', default_value='true'),
        DeclareLaunchArgument('use_sim_time', default_value='true'),
    ]
    use_rviz = LaunchConfiguration('use_rviz')
    use_sim_time = LaunchConfiguration('use_sim_time')

    # Launch Gazebo Sim
    world_config_file = PathJoinSubstitution([FindPackageShare('maquette_bringup'), 'worlds','empty.world.sdf'])
    gz_sim = ExecuteProcess(
        cmd=['gz', 'sim', '-r', world_config_file],
        output='screen'
    )

    # Robot Description (State Publisher)
    display_launch_file = PathJoinSubstitution([FindPackageShare('maquette_description'), 'launch', 'display.launch.py'])
    display_launch = IncludeLaunchDescription(
        display_launch_file,
        launch_arguments={
            'standalone': 'false', 
            'use_rviz': use_rviz,
            'use_sim_time': use_sim_time
        }.items()
    )

    # Spawn Robot
    spawn_robot = Node(
        package='ros_gz_sim',
        executable='create',
        arguments=[
            '-topic', '/robot_description',
            '-name', 'maquette',
            '-x', '0', '-y', '0', '-z', '0.05' # Raised slightly to prevent floor clipping
        ],
        output='screen'
    )

    # Sensor plugin Bridges
    # Sensor plugin Bridges
    imu_bridge = Node(
        package='ros_gz_bridge',
        executable='parameter_bridge',
        arguments=[
            '/imu@sensor_msgs/msg/Imu@gz.msgs.IMU',
            '/world/empty/clock@rosgraph_msgs/msg/Clock@gz.msgs.Clock'
        ],
        remappings=[
            ('/imu', '/imu'),
            ('/world/empty/clock', '/clock')
        ],
        output='screen'
    )


    # Spawn Controllers (only after the controller manager is available)
    js_broadcaster_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["js_broadcaster"],
        output="screen",
        parameters=[{"use_sim_time": True}]
    )

    vel_ctrl_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["vel_ctrl"],
        output="screen",
        parameters=[{"use_sim_time": True}]
    )

    effort_ctrl_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["effort_ctrl", "--inactive"],
        output="screen",
        parameters=[{"use_sim_time": True}]
    )

    delay_controllers_after_spawn = RegisterEventHandler(
        event_handler=OnProcessExit(
            target_action=spawn_robot,
            on_exit=[js_broadcaster_spawner, vel_ctrl_spawner, effort_ctrl_spawner],
        )
    )

    orchestrator_node = Node(
        package="maquette_control",
        executable="orchestrator_node"
    )

    return LaunchDescription(
        declared_arguments + [
            gz_sim,
            display_launch,
            spawn_robot,
            imu_bridge,
            delay_controllers_after_spawn,
            # orchestrator_node
        ]
    )