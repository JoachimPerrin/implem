#ifndef MAQUETTE_CONTROL__ARIANE_NODE_HPP
#define MAQUETTE_CONTROL__ARIANE_NODE_HPP

#include <cv_bridge/cv_bridge.hpp>
#include <memory>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

#include "control_msgs/msg/multi_dof_command.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/lifecycle_node.hpp"
#include "rclcpp_lifecycle/lifecycle_publisher.hpp"
#include "sensor_msgs/msg/compressed_image.hpp"

using namespace std::chrono_literals;

/**
 * @brief classic lifecycle node which is used here to capture and analyse the
 * input image
 * @details Thus it has a deactivate / activate, configure and shutdown as well
 * as a cleanup function
 */
class ArianeNode : public rclcpp_lifecycle::LifecycleNode {
 public:
  explicit ArianeNode(const std::string& node_name,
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
  using CompressedImage = sensor_msgs::msg::CompressedImage;
  using MultiDOFCommand = control_msgs::msg::MultiDOFCommand;
  using CallbackReturn =
      rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;

  void process_image(const cv::Mat& img);

  CompressedImage compressed_image_msg_;
  MultiDOFCommand cmd_msg_;
  rclcpp::Subscription<CompressedImage>::SharedPtr compressed_image_sub_;

  double current_line_angle_ = 0.0;

  rclcpp::TimerBase::SharedPtr cmd_timer_;

  rclcpp_lifecycle::LifecyclePublisher<MultiDOFCommand>::SharedPtr
      cmd_pose_pub_;
  rclcpp_lifecycle::LifecyclePublisher<sensor_msgs::msg::Image>::SharedPtr
      debug_img_pub_;
};

#endif  // MAQUETTE_CONTROL__ARIANE_NODE_HPP