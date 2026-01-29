# Implementation Project

![OS](https://img.shields.io/badge/Ubuntu-24.04-orange?logo=ubuntu)
![ROS 2](https://img.shields.io/badge/ROS_2-Jazzy-blue?logo=ros&logoColor=white)
![Build](https://img.shields.io/badge/build-passing-brightgreen)

## Summary

- [Project Overview](#project-overview)
- [Prerequisites](#prerequisites)
- [Installation](#installation)
- [Usage](#usage)
- [Development & Formatting](#development--formatting)

## Project Overview

This project is an advanced coursework aiming to control a 1-DoF robot equipped with an IMU sensor. The goal is to implement two mutually exclusive control modes on embedded hardware:

1.  **Compass Mode** (IMU driven): Velocity control to steadily point towards magnetic North.
2.  **Ariane Mode** (Camera driven): Force control to follow a visible line on the ground.

These modes are designed to work both in simulation (Gazebo) and on the physical hardware.

This project relies mainly on two packages: `maquette_hardware` targetting the embedded micro-controller, and `maquette_control` setting the upper logic on the remote machine.
![architecture_class](doc/uml/out/architecture_classes/Architecture.png)

Once launched, this architecture provides a solid FSM style to switch between modes.
![sequence_switch](doc/uml/out/sequence_switch/Switch.png)

_Another mode was implemented for PID tuning_
![](doc/vid/pid_dyn_tuning.gif)

_And we made sure to allow quick imu calibration_
![](doc/vid/imu_calibration.gif)

### Hardware
The platform is a custom 1-DoF robotic system relying on:
- [Raspberry Pi 3B+][1]
- [Grove Base Hat][2]
- [TB6612FNG I2C Motor Driver][3]
- [ICM20600 + AK09918 IMU (9-DoF)][4]
- Standard USB Webcam

### Software Stack
- **OS:** Ubuntu 24.04 (Noble Numbat)
- **Middleware:** ROS 2 Jazzy Jalisco
- **Control:** `ros2_control` framework
- **Languages:** C++17, Python 3.12

---

## Prerequisites

Before installing the project, ensure you have the necessary tools.

### System Dependencies
- **ROS 2 Jazzy**: Follow the [official installation guide](https://docs.ros.org/en/jazzy/Installation/Ubuntu-Install-Debians.html).
- **Docker Engine**: Required for cross-compilation for the Raspberry Pi. See [Docker documentation](https://docs.docker.com/engine/install/ubuntu/).

### Optional Development Tools
To maintain code quality (formatting), we use `clang-format` and `black`. You can install them via apt:

```bash
sudo apt install clang-format python3-black
```

*Note: These are optional but recommended if you plan to modify the code.*

---

## Installation

1. **Clone the repository:**
   ```bash
   git clone git@gitlabsu.sorbonne-universite.fr:Joachim.Perrin/implem.git
   cd implem
   ```

2. **Install ROS dependencies:**
   ```bash
   cd ros2_ws
   rosdep update
   rosdep install --from-path src --ignore-src -r -y
   ```

---

## Usage

This project uses a `Makefile` to simplify common tasks.

### 1. Build Locally (Simulation/Dev)
To build the project for your current machine (x86/64):

```bash
make build-local
```

### 2. Build for Raspberry Pi (Cross-compilation)
To cross-compile the project inside Docker and deploy it to the Raspberry Pi:

1.  **Build the builder image** (only needed once):
    ```bash
    docker build -t rpi-builder docker
    ```
    <details>
    <summary>Advanced: Fix permission issues</summary>
    
    If you encounter permission issues with the generated artifacts, build the image with your user ID:
    ```bash
    docker build --build-arg USER_UID=$(id -u) --build-arg USER_GID=$(id -g) -t rpi-builder docker
    ```
    </details>

2.  **Compile and Deploy:**
    Replace `<RASPBERRY_IP>` with the actual IP of your robot.
    ```bash
    make build-rpi IP=<RASPBERRY_IP>
    ```

---

## Development & Formatting

To ensure code consistency, please format the code before pushing changes.
This will apply **Google Style** to C++ files and **Black** formatting to Python files.

```bash
make format
```

To clean all build artifacts (local and cross-compiled):

```bash
make clean
```

---

## Package Documentation

Each package contains its own detailed documentation:
* `maquette_bringup`: Launch files and configurations.
* `maquette_control`: Control logic nodes.
* `maquette_description`: URDF and simulation descriptions.
* `maquette_hardware`: Hardware interface plugins.

[1]: https://datasheets.raspberrypi.com/rpi3/raspberry-pi-3-b-plus-product-brief.pdf
[2]: https://wiki.seeedstudio.com/Grove_Base_Hat_for_Raspberry_Pi/
[3]: https://wiki.seeedstudio.com/Grove-I2C_Motor_Driver-TB6612FNG/
[4]: https://wiki.seeedstudio.com/Grove-IMU_9DOF-lcm20600+AK09918/