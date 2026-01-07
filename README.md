# Implementation Project
![OS](https://img.shields.io/ubuntu/v/ubuntu-wallpapers/noble)
![Ros_2](https://img.shields.io/ros/v/jazzy/rclcpp)

This project is an advanced coursework aiming to control a 1DoF robot with IMU sensor.

### Summary

- [project overview](#project-overview)
- [appendix](#appendix)

### Project Overview

### Material

The platform I am working on is a simple 1Dof robotic system, relying on a [raspberry pi 3b+][1] microcontroller, [Grove base][2], [I2C motor driver][3],  [IMU][4] and a [Camera][5].

#### Scope

In this project, I aim to implement two mutually exclusive modes:
- Compass mode (imu driven): velocity control to steadily point the north.
- Ariane mode (camera driven): force control to follow a visible line on the ground

These should be working both in simulation and on hardware.

### Using I2C/GPIO through cli

```bash
i2cset -y 1 0x14 0x02 0x00 0x55 i
```
<details>
  <summary>command details</summary>

this command relies on i2ctools. You should `sudo apt install i2ctools` if don't already have it.  
Now to further explain the command above:

| keyword | function |
| :--: | --- |
| `i2cset` | tool command to set a value in an I2C pin |
| `-y` | convinience flag, prevent the command to ask for permission each time (default behavior) |
| `1` | I2C bus |
| `0x14` | I2C port, can be spotted thanks to `i2cdetect 1` |
| `0x02` or `0x03` | Clockwise or counter-clockwise. Can be found directly in the source code |
| `0x00 0x55 i` or `0x5500 w` | Either i to send data block by block or w to send a word (beware the inversion in order from one to another) |

</details>

```bash
watch -n 0.1 gpioget 0 5 6
```

<details>
    <summary>command details</summary>

| keyword | function |
| :--: | -- |
| `watch -n 0.1` | in order to be echoing every 0.1s and effectively assess the state evolution |
| `gpioget` | cli command to read gpio port |
| `0` | GPIO bus |
| `5 6` | the two port to monitor, each corresponding to one of the encoder's increments (depend on the wiring) |

</details>
### Accessing rasberry through ssh

First, you need both your rasberry and host machine connected to the same network. Then, you can use `hostname -I` in the rasberry to get its ip adress so that you can access it remotely.

```bash
ssh jopi@<pi_address>
```
And enter your password

#### create an alias

```bash
echo "alias connect_pi="ssh jopi@$PI_ADRR" >> ~/.bashrc"
```

Then all you need is to `export PI_ADRR=172.20.10.2` for example and its all set !

### Crosscompilation through docker 

```bash
docker build -t ros2pi-dev --target base .
docker build -t ros2pi-builder .
```

```bash
docker run -it --rm -v ~/implem/ros2_ws:/home/ros2_ws ros2pi-dev
```

```bash
. build_and_forward.sh
```

[1]: https://datasheets.raspberrypi.com/rpi3/raspberry-pi-3-b-plus-product-brief.pdf
[2]: https://wiki.seeedstudio.com/Grove_Base_Hat_for_Raspberry_Pi/
[3]: https://wiki.seeedstudio.com/Grove-I2C_Motor_Driver-TB6612FNG/
[4]: https://wiki.seeedstudio.com/Grove-IMU_9DOF-lcm20600+AK09918/
[5]: TODO: add camera documentation link



### Appendix
<!-- TODO: to be documented -->

#### ROS2 architecture

```plantuml
@startuml
```

- **compass/arian nodes:**

Designed as lifecycle nodes -> switch possible, free bandwidth when on the other mode. 
Using SensorDataQoS (best effort). 

- **orchestrator node:**

Fsm, switch controllers and above nodes. 

- **ros2 control:**

pid control.
compass = position as goal but velocity control make it smoother.
ariane = spring-damper for natural/comfortable guidance interface. 

#### Simuation

- **gazebo sensor plugins:**

- **URDFs:**

#### Hardware

- **imu driver**

- **motor driver**

- **camera driver**

# TODO

refaire le build_and_forward avec `colcon build --packages-select maquette_hardware`.

---
![plan](/ros2_ws/doc/img/implem_plan.drawio.png "diagram")

---

ros2 topic pub /vel_ctrl/reference control_msgs/msg/MultiDOFCommand "{dof_names: ['needle_joint'], values: [-2.0]}" --once
ros2 topic echo /imu --field orientation
gz topic -t "/model/maquette/cmd_vel_base" -m gz.msgs.Double -p "data: 2.0"

---
on simulation, gazebo provides sensor plugins.

- [ ] read ros2 plugin doc
- [ ] find doc libgpiod
- [x] parse ros2 control to select controllers



