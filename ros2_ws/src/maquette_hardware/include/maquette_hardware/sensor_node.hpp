#ifndef MAQUETTE_HARDWARE__SENSOR_NODE_HPP
#define MAQUETTE_HARDWARE__SENSOR_NODE_HPP

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/imu.hpp"
#include "sensor_msgs/msg/image.hpp"

using namespace sensor_msgs::msg;

class SensorNode : public rclcpp::Node
{
public:
  SensorNode();

private:
  rclcpp::TimerBase::SharedPtr imu_timer_;
  Imu imu_msg_;
  Image image_msg_;

  rclcpp::Publisher<Imu>::SharedPtr imu_pub_;
  rclcpp::Publisher<Image>::SharedPtr image_pub_;
  // TODO: add camera publisher
};

#endif  // MAQUETTE_HARDWARE__SENSOR_NODE_HPP