#ifndef MAQUETTE_CONTROL__TUNING_NODE_HPP
#define MAQUETTE_CONTROL__TUNING_NODE_HPP

#include <memory>
#include <string>
#include <vector>

#include "control_msgs/msg/multi_dof_command.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/lifecycle_node.hpp"
#include "rclcpp_lifecycle/lifecycle_publisher.hpp"
#include "sensor_msgs/msg/compressed_image.hpp"

using namespace std::chrono_literals;

class TuningNode : public rclcpp_lifecycle::LifecycleNode {
 public:
  explicit TuningNode(const std::string& node_name,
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
  using MultiDOFCommand = control_msgs::msg::MultiDOFCommand;
  using CallbackReturn =
      rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;

  std::string current_mode_;
  std::string signal_type_;
  double amplitude_;
  double period_;
  rclcpp::Time start_time_;

  MultiDOFCommand cmd_msg_;

  rclcpp::TimerBase::SharedPtr cmd_timer_;

  rclcpp_lifecycle::LifecyclePublisher<MultiDOFCommand>::SharedPtr effort_pub_;
  rclcpp_lifecycle::LifecyclePublisher<MultiDOFCommand>::SharedPtr vel_pub_;
};

#endif  // MAQUETTE_CONTROL__TUNING_NODE_HPP