from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import Command, LaunchConfiguration
from launch_ros.actions import Node
from launch.conditions import IfCondition, UnlessCondition
from ament_index_python.packages import get_package_share_directory
import os

def generate_launch_description():

    pkg_share_dir = get_package_share_directory('maquette_description')

    # get path to .rviz config file
    rviz_config_path = os.path.join(
        pkg_share_dir,
        'config',
        'maquette.rviz'
    )
    # Get path to .urdf.xacro description file
    xacro_file = os.path.join(
        pkg_share_dir,
        'urdf',
        'maquette.urdf.xacro'
    )

    # Launch arguments
    standalone_arg = DeclareLaunchArgument(
        'standalone',
        default_value='true',
        description="Whether this is launched by itself, use a mock component and provide a joint state publisher",
    )
    use_rviz_arg = DeclareLaunchArgument(
        'use_rviz',
        default_value='true',
    )
    use_sim_time_arg = DeclareLaunchArgument(
        name='use_sim_time',
        default_value='false',
        description='Use simulation (Gazebo) clock if true')
    
    use_sim_time = LaunchConfiguration('use_sim_time')
    use_rviz = LaunchConfiguration('use_rviz')
    standalone = LaunchConfiguration('standalone')
    
    xacro_args = [
        ' is_mock:=', standalone,
        ' is_simulation:=', 'false',
        ' is_hardware:=', 'false', # TODO: implement these two with additionnal args
    ]
    maquette_description = Command(['xacro ', xacro_file] + xacro_args)

    robot_state_publisher_node = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        parameters=[
            {'robot_description': maquette_description,
             'use_sim_time': use_sim_time}
        ]
    )
    joint_state_publisher_node = Node(
        package='joint_state_publisher_gui',
        executable='joint_state_publisher_gui',
        name='joint_state_publisher_gui',
        parameters=[{'use_sim_time': use_sim_time}],
        condition=IfCondition(standalone)
    )
    rviz_node = Node(
        package='rviz2',
        executable='rviz2',
        name='rviz_node',
        arguments=['-d', rviz_config_path],
        output='screen',
        condition=IfCondition(use_rviz)
    )

    return LaunchDescription([
        standalone_arg, use_rviz_arg, use_sim_time_arg,
        robot_state_publisher_node, joint_state_publisher_node, rviz_node
    ])