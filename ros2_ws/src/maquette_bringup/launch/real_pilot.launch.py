from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, DeclareLaunchArgument
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import PathJoinSubstitution, LaunchConfiguration
from launch.conditions import IfCondition
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    verbose_arg = DeclareLaunchArgument(
        "verbose",
        default_value="False",
        description="Launch debug tools (PlotJuggler, RQT)",
    )
    verbose = LaunchConfiguration("verbose")

    pkg_control = FindPackageShare("maquette_control")
    pkg_bringup = FindPackageShare("maquette_bringup")
    plot_juggler_layout = PathJoinSubstitution(
        [pkg_bringup, "config", "plotjuggler_layout.xml"]
    )
    rqt_perspective = PathJoinSubstitution(
        [pkg_bringup, "config", "pid_dynamic_tuning.perspective"]
    )
    rqt_perspective2 = PathJoinSubstitution(
        [pkg_bringup, "config", "ariane.perspective"]
    )

    logic = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([pkg_control, "/launch/control_logic.launch.py"])
    )

    # RViz Node
    rviz_config_file = PathJoinSubstitution([pkg_bringup, "rviz", "robot_view.rviz"])
    rviz_node = Node(
        package="rviz2",
        executable="rviz2",
        name="rviz2",
        output="screen",
        arguments=["-d", rviz_config_file],
        parameters=[{"use_sim_time": False}],
    )

    plot_juggler = Node(
        package="plotjuggler",
        executable="plotjuggler",
        arguments=["--layout", plot_juggler_layout],
        condition=IfCondition(verbose),
    )
    rqt_tuning = Node(
        package="rqt_gui",
        executable="rqt_gui",
        arguments=["--perspective-file", rqt_perspective],
        condition=IfCondition(verbose),
    )
    rqt_image = Node(
        package="rqt_gui",
        executable="rqt_gui",
        arguments=["--perspective-file", rqt_perspective2],
    )

    return LaunchDescription(
        [verbose_arg, logic, plot_juggler, rqt_tuning, rviz_node, rqt_image]
    )
