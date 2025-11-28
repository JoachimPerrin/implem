from launch import LaunchDescription
from launch.actions import (
    DeclareLaunchArgument,
    ExecuteProcess,
    TimerAction,
    IncludeLaunchDescription
    )
from launch.conditions import IfCondition
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.substitutions import FindPackageShare

def generate_launch_description():

    # arguments
    exhibit_arg = DeclareLaunchArgument(
        'exhibit',
        default_value=True
    )
    use_rviz_arg = DeclareLaunchArgument(
        'use_rviz',
        default_value=True
    )

    # join description launch
    display_launch_dir = PathJoinSubstitution([FindPackageShare('launch_tutorial'), 'launch'])
    display_launch = IncludeLaunchDescription(
            PathJoinSubstitution([display_launch_dir, 'display.launch.py']),
            launch_arguments={'standalone': False, 'use_rviz': LaunchConfiguration('use_rviz')}.items()
        ),

    # demo action
    demo_mvt_action = TimerAction(
            condition=IfCondition(LaunchConfiguration('exhibit')),
            period=2.0,
            actions=[
                ExecuteProcess(
                    cmd=[[
                        'ros2 topic pub ',
                        ... # TODO: publish some goals to demonstrate smth
                    ]],
                    shell=True
                ),
            ],
        )
    
    return LaunchDescription([
        exhibit_arg, use_rviz_arg,
        display_launch,
        demo_mvt_action
    ])