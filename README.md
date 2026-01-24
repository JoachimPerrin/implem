# Implementation Project
![OS](https://img.shields.io/ubuntu/v/ubuntu-wallpapers/noble)
![Ros_2](https://img.shields.io/ros/v/jazzy/rclcpp)

### Summary

- [project overview](#project-overview)
- [Installation]()

### Project Overview

This project is an advanced coursework aiming to control a 1DoF robot with IMU sensor.
FIXME: further explaination + video

In this project, we aim to implement two mutually exclusive modes:
- Compass mode (imu driven): velocity control to steadily point the north.
- Ariane mode (camera driven): force control to follow a visible line on the ground

These should be working both in simulation and on hardware.

**HARDWARE**

The platform, we are working on is a simple 1Dof robotic system, relying on a [raspberry pi 3b+][1] microcontroller, [Grove base][2], [I2C motor driver][3],  [IMU][4] and our laptops' cameras.

**SOFTWARE**

This project relies on:
- Linux Noble
- ROS2 Jazzy
- ros2-control
- ...

### Installation

```shell
git clone git@gitlabsu.sorbonne-universite.fr:Joachim.Perrin/implem.git
```

### Compilation

A docker image is provided. It is either usefull to run the app on any machine or to cross-compile.

```shell
docker build -t rpi-builder .
```
*On amd64, the flag --platform=arm64/v8 should be needed (?) + change the sha*

#### Natively

Make sure you have ROS2 jazzy installed, and rosdep initialized

```shell
cd ros2_ws
rosdep update
rosdep install --from-path src --ignore-src -r -y
```

## Technical details can be found under ros2_ws/README.md


[1]: https://datasheets.raspberrypi.com/rpi3/raspberry-pi-3-b-plus-product-brief.pdf
[2]: https://wiki.seeedstudio.com/Grove_Base_Hat_for_Raspberry_Pi/
[3]: https://wiki.seeedstudio.com/Grove-I2C_Motor_Driver-TB6612FNG/
[4]: https://wiki.seeedstudio.com/Grove-IMU_9DOF-lcm20600+AK09918/