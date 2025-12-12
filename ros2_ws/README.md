# Implementation Project
![OS](https://img.shields.io/ubuntu/v/ubuntu-wallpapers/noble)
![Ros_2](https://img.shields.io/ros/v/jazzy/rclcpp)

This project is an advanced coursework aiming to control a 1DoF robot with IMU sensor.

### TODO:
- test demos and understand LLM code.
- try to implement it in ros2 ecosystem.

### Hardware

Documentation:
- [Grove base][1]
- [I2C driver][2]
- [IMU][3]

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

### Accelerated build with docker 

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

[1]: https://wiki.seeedstudio.com/Grove_Base_Hat_for_Raspberry_Pi/
[2]: https://wiki.seeedstudio.com/Grove-I2C_Motor_Driver-TB6612FNG/
[3]: https://wiki.seeedstudio.com/Grove-IMU_9DOF-lcm20600+AK09918/