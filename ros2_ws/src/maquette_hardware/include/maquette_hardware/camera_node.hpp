#ifndef MAQUETTE_HARDWARE__CAMERA_NODE_HPP
#define MAQUETTE_HARDWARE__CAMERA_NODE_HPP

#include "rclcpp/rclcpp.hpp"

class CameraNode : public rclcpp_lifecycle::LifecycleNode
{
public:
    CameraNode();

    CallbackReturn on_configure(...) override;
    CallbackReturn on_activate(...) override;

private:
};

#endif // MAQUETTE_HARDWARE__CAMERA_NODE_HPP