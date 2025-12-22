#ifndef MAQUETTE_HARDWARE__MOTOR_NODE_HPP
#define MAQUETTE_HARDWARE__MOTOR_NODE_HPP

#include "rclcpp/rclcpp.hpp"

class MotorNode : public rclcpp::ImuNode
{
public:
    MotorNode();
private:
};

#endif // MAQUETTE_HARDWARE__MOTOR_NODE_HPP