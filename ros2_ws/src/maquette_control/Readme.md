# Maquette Control

This package contains the high-level control logic for the robot. It is designed around the **Lifecycle Node** pattern (Managed Nodes) to ensure efficient resource usage and safe transitions between control modes.

## Architecture Overview

The system is supervised by an **Orchestrator** which manages the state of the worker nodes (`Ariane`, `Compass`, `Tuning`) and the ROS 2 Controllers.

## Nodes Description

### 1. Orchestrator Node
**Executable:** `orchestrator_node`

The brain of the system. It listens to a state switch topic and performs the following sequence for each transition:
1.  **Deactivate** the current control node.
2.  **Switch** the `ros2_control` controller (Velocity vs Effort).
3.  **Activate** the new control node.

**Subscribers:**
* `/switch_state` (`std_msgs/Int8`): 
    * `0`: **IDLE** (Everything off)
    * `1`: **COMPASS** (IMU Heading Control)
    * `2`: **ARIANE** (Line Following)
    * `3`: **TUNING** (Signal Generator)

### 2. Ariane Node (Line Follower)
**Executable:** `ariane_node` (Lifecycle)

Processes camera images to find a line and computes a force command to align the robot.
* **Input:** `/image_raw/compressed` (SensorData QoS)
* **Output:** `/effort_ctrl/reference` (`MultiDOFCommand`)
* **Debug:** `~/debug_view` (Image with overlays)

### 3. Compass Node (Heading Lock)
**Executable:** `compass_node` (Lifecycle)

Reads the IMU data to maintain a fixed magnetic heading using a P-Controller.
* **Input:** `/imu_sensor/data`
* **Output:** `/vel_ctrl/reference` (`MultiDOFCommand`)

### 4. Tuning Node (Signal Generator)
**Executable:** `tuning_node` (Lifecycle)

Generates open-loop signals (Sine/Square) to identify system dynamics.
* **Parameters:**
    * `mode`: "velocity" or "effort"
    * `signal_type`: "sine" or "square"
    * `amplitude`: Signal amplitude
    * `period`: Signal period (seconds)

### 5. Camera Node
**Executable:** `camera_node`

A lightweight OpenCV-based camera driver.
* **Parameters:** `device_id`, `width`, `height`, `fps`.
* **Output:** `/image_raw/compressed`

---

## Usage

To launch the entire control stack (drivers + logic):

```bash
ros2 launch maquette_control control_logic.launch.py
```

### Triggering a State Change
You can manually switch modes using the CLI:

**Example: Switch to Ariane Mode (2)**
```bash
ros2 topic pub --once /switch_state std_msgs/msg/Int8 "data: 2"
```