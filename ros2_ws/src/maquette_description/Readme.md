# Maquette Description

This package contains the **URDF** description, 3D geometry, and physical properties of the 1-DoF robot.
It includes configurations for both **Gazebo Simulation** and **Real Hardware** execution via `xacro` arguments.

## Physical Model

The robot is modeled as a simple 1-DoF revolute joint system.

### Coordinate Frames (TF Tree)
* **`world`**: Simulation root (fixed).
* **`base_link`**: The static base of the robot.
* **`needle`**: The moving part (controlled joint).
* **`imu_link`**: Fixed frame for the IMU sensor (offset from base).
* **`camera_link`**: Fixed frame for the USB Camera.

### Joint Limits
* **Joint:** `needle_joint` (Continuous)
* **Max Velocity:** 5.0 rad/s
* **Max Effort:** 1.0 N.m (Simulated)

---

## Usage

### Visualize in RViz
To check the model structure without launching the full simulation:

~~~bash
ros2 launch maquette_description robot_state.launch.py
# Then open RViz2 and set Fixed Frame to 'base_link'
~~~

### Xacro Arguments
The main entry point is `urdf/maquette.urdf.xacro`. It accepts the following arguments:

* `simulated` (bool, default: `true`):
    * **True**: Loads `gazebo.ros2_control.xacro` (Gazebo System Plugin).
    * **False**: Loads `hardware.ros2_control.xacro` (Real Hardware Plugin `maquette_hardware`).

---

## File Structure

* **`urdf/`**:
    * `geometry.xacro`: Dimensions, visuals, and inertias.
    * `materials.xacro`: Color definitions.
    * `gazebo.sensors.xacro`: IMU noise model for simulation.
    * `maquette.urdf.xacro`: Main file assembling the robot.
* **`ros2_control/`**:
    * `hardware.ros2_control.xacro`: Real hardware interface config (GPIO/I2C params).
    * `gazebo.ros2_control.xacro`: Simulation interface config.