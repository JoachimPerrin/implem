#ifndef MAQUETTE_CONTROL__COMPASS_NODE_HPP
#define MAQUETTE_CONTROL__COMPASS_NODE_HPP

#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "control_msgs/msg/multi_dof_command.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/lifecycle_node.hpp"
#include "rclcpp_lifecycle/lifecycle_publisher.hpp"
#include "sensor_msgs/msg/imu.hpp"

using namespace std::chrono_literals;

class CompassNode : public rclcpp_lifecycle::LifecycleNode {
 public:
  explicit CompassNode(const std::string& node_name,
                       bool intra_process_comms = false)
      : rclcpp_lifecycle::LifecycleNode(
            node_name, rclcpp::NodeOptions().use_intra_process_comms(
                           intra_process_comms)) {}

  CallbackReturn on_configure(const rclcpp_lifecycle::State& state) override;

  CallbackReturn on_activate(const rclcpp_lifecycle::State& state) override;

  CallbackReturn on_deactivate(const rclcpp_lifecycle::State& state) override;

  CallbackReturn on_cleanup(const rclcpp_lifecycle::State& state) override;

  CallbackReturn on_shutdown(const rclcpp_lifecycle::State& state) override;

 private:
  using Imu = sensor_msgs::msg::Imu;
  using MultiDOFCommand = control_msgs::msg::MultiDOFCommand;
  using CallbackReturn =
      rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;

  bool imu_data_received_ = false;
  Imu imu_msg_;
  MultiDOFCommand cmd_msg_;

  rclcpp::TimerBase::SharedPtr cmd_timer_;
  rclcpp::Subscription<Imu>::SharedPtr imu_sub_;

  rclcpp_lifecycle::LifecyclePublisher<MultiDOFCommand>::SharedPtr
      cmd_pose_pub_;
};

#endif  // MAQUETTE_CONTROL__COMPASS_NODE_HPP