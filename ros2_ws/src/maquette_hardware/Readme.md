# Maquette Hardware

This package implements the hardware abstraction layer for the custom 1-DoF robot.
It provides the **SystemInterface** for `ros2_control` to communicate with the physical components via I2C and GPIO.

## Package Overview

This package handles:
1.  **Direct Hardware Communication:** Drivers for Motor (I2C), IMU (I2C), and Encoders (GPIO).
2.  **ROS 2 Control Integration:** Exposes the hardware as standard ROS interfaces.
3.  **Launch Files:** Entry points for both real hardware execution and simulation.

## Launch Files

### 1. Real Hardware
Used when running on the Raspberry Pi.

```bash
ros2 launch maquette_hardware hardware_real.launch.py
```

**What it does:**
* Loads the `maquette.urdf.xacro` with `simulated:=false`.
* Starts the `ros2_control_node` with the `MaquetteSystem` plugin.
* Spawns the controllers:
    * `js_broadcaster` (Joint States)
    * `imu_broadcaster` (IMU Data)
    * `vel_ctrl` (Velocity Control - *Inactive by default*)
    * `effort_ctrl` (Effort Control - *Inactive by default*)

### 2. Simulation (Gazebo)
Used for development on a PC.

```bash
ros2 launch maquette_hardware hardware_sim.launch.py
```

**What it does:**
* [cite_start]Launches Gazebo (`gz_sim`) with `empty.world.sdf`.
* Spawns the robot model using `ros_gz_sim`.
* Starts the `ros_gz_bridge` to bridge Gazebo topics to ROS 2 (Clock, IMU).
* Spawns simulated controllers (compatible with the real ones).

---

## Hardware Configuration

### Pinout & Wiring

| Component | Interface | Bus / Pins | Address / Offset |
| :--- | :--- | :--- | :--- |
| **Motor Driver** | I2C | Bus 1 | `0x14` |
| **Magnetometer** | I2C | Bus 1 | `0x0c` |
| **Accel/Gyro** | I2C | Bus 1 | `0x69` |
| **Encoder A** | GPIO | Chip 0 | Line `5` |
| **Encoder B** | GPIO | Chip 0 | Line `6` |

*Note: GPIO lines are defined in `encoder_driver.hpp` and I2C addresses in `motor_driver.hpp` / `imu_driver.hpp`.*

---

## Interfaces Exposed

The `MaquetteSystem` plugin exports the following interfaces to the controller manager:

| Type | Interface Name | Description |
| :--- | :--- | :--- |
| **Command** | `needle_joint/velocity` | Target velocity (rad/s). |
| **Command** | `needle_joint/effort` | Raw voltage control (arbitrary units). |
| **State** | `needle_joint/position` | Encoder position (rad). |
| **State** | `needle_joint/velocity` | Encoder velocity (rad/s). |
| **Sensor** | `imu_sensor/orientation.x`... | Fused orientation (Quaternion). |
| **Sensor** | `imu_sensor/angular_velocity.x`... | Gyroscope data. |
| **Sensor** | `imu_sensor/linear_acceleration.x`... | Accelerometer data. |

---

## Troubleshooting / CLI Tools

If you need to debug the hardware without running the full ROS stack, use these commands inside the docker container.

### 1. Motor Test (I2C)
Spin the motor manually to verify the driver.

```bash
# Set motor to rotate (Speed 0x55)
i2cset -y 1 0x14 0x02 0x00 0x55 i
```
* `0x14`: Motor Address
* `0x02`: CW Register (Use `0x03` for CCW)
* `0x55`: Speed value

### 2. Encoder Test (GPIO)
Read the raw pin values while moving the joint by hand.

```bash
# Watch GPIO 5 and 6 (Chip 0)
watch -n 0.1 gpioget 0 5 6
```

### 3. Check I2C Connectivity
```bash
i2cdetect -y 1
```
*Should show `0c`, `14`, and `69`.*