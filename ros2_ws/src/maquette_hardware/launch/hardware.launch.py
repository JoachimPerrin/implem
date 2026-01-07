from launch import LaunchDescription
from launch.actions import RegisterEventHandler, DeclareLaunchArgument
from launch.event_handlers import OnProcessExit
from launch.substitutions import Command, FindExecutable, PathJoinSubstitution, LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare

def generate_launch_description():
    # Déclaration des arguments
    # On peut surcharger ces valeurs lors du lancement
    use_sim_time_arg = DeclareLaunchArgument(
        "use_sim_time",
        default_value="false",
        description="Use simulation (Gazebo) clock if true",
    )

    # 1. Trouver les chemins des packages
    # Attention: maquette_description doit être installé/sourcé
    description_pkg = FindPackageShare("maquette_description")
    hardware_pkg = FindPackageShare("maquette_hardware")

    # 2. Générer la description du robot (URDF/Xacro)
    # On passe simulated:=false pour charger hardware.ros2_control.xacro
    robot_description_content = Command(
        [
            PathJoinSubstitution([FindExecutable(name="xacro")]),
            " ",
            PathJoinSubstitution([description_pkg, "urdf", "maquette.urdf.xacro"]),
            " ",
            "simulated:=false",
        ]
    )
    robot_description = {"robot_description": robot_description_content}

    # 3. Chemin vers le fichier de config des contrôleurs
    # Assurez-vous que ce fichier est bien dans maquette_hardware/config/
    robot_controllers = PathJoinSubstitution(
        [hardware_pkg, "config", "maquette_controllers.yaml"]
    )

    # 4. Le Node Principal : Controller Manager
    # C'est lui qui charge votre plugin C++ MaquetteSystem
    control_node = Node(
        package="controller_manager",
        executable="ros2_control_node",
        parameters=[robot_description, robot_controllers],
        output="both",
        remappings=[
            ("~/robot_description", "/robot_description"),
        ],
    )

    # 5. Robot State Publisher
    # Publie les TFs statiques du robot (base_link -> imu_link, etc.)
    robot_state_pub_node = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        output="both",
        parameters=[robot_description, {"use_sim_time": LaunchConfiguration("use_sim_time")}],
    )

    # 6. Spawners (Broadcasters toujours actifs)
    
    # Joint State Broadcaster (publie /joint_states)
    joint_state_broadcaster_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["js_broadcaster", "--controller-manager", "/controller_manager"],
    )

    # IMU Sensor Broadcaster (publie /imu_sensor/imu)
    imu_broadcaster_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["imu_broadcaster", "--controller-manager", "/controller_manager"],
    )

    # Note: On charge aussi les controlleurs PID mais en état "configure" (stopped)
    # pour qu'ils soient prêts à être activés par l'orchestrateur.
    # L'option --inactive permet de les charger sans les démarrer.
    
    vel_ctrl_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["vel_ctrl", "--controller-manager", "/controller_manager", "--inactive"],
    )

    effort_ctrl_spawner = Node(
        package="controller_manager",
        executable="spawner",
        arguments=["effort_ctrl", "--controller-manager", "/controller_manager", "--inactive"],
    )

    # Temporisation : On lance les spawners APRES que le controller_manager soit prêt
    # (Géré automatiquement par ROS 2 généralement, mais on peut séquencer si besoin)

    return LaunchDescription([
        use_sim_time_arg,
        control_node,
        robot_state_pub_node,
        joint_state_broadcaster_spawner,
        imu_broadcaster_spawner,
        vel_ctrl_spawner,
        effort_ctrl_spawner,
    ])