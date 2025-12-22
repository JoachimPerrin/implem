#ifndef MAQUETTE_HARDWARE_IMU_NODE_HPP
#define MAQUETTE_HARDWARE_IMU_NODE_HPP

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/lifecycle_node.hpp"
#include "std_msgs/msg/int64.hpp"

class ImuNode : public rclcpp_lifecycle::LifecycleNode
{
public:
    ImuNode();

    CallbackReturn on_configure(...) override;
    CallbackReturn on_activate(...) override;

private:
    // std_msgs::msg::Int64 north_ang_;
    rclcpp::Publisher<std_msgs::msg::Int64>::SharedPtr north_ang_pub_;
};

#endif // MAQUETTE_HARDWARE__IMU_NODE_HPP