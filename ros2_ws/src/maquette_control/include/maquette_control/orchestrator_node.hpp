#ifndef MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP
#define MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/imu.hpp"
#include "geometry_msgs/msg/twist_stamped.hpp"

using namespace sensor_msgs::msg;
using namespace geometry_msgs::msg;

class OrchestratorNode : public rclcpp::Node
{
public:
    OrchestratorNode();

private:
    Imu imu_msg_;
    TwistStamped cmd_vel_msg_;
    rclcpp::Subscription<Imu>::SharedPtr imu_sub_;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Publisher<TwistStamped>::SharedPtr cmd_vel_pub_;
};

#endif // MAQUETTE_CONTROL__ORCHESTRATOR_NODE_HPP