#include <cv_bridge/cv_bridge.hpp>
#include <opencv2/opencv.hpp>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/compressed_image.hpp"
#include "sensor_msgs/msg/image.hpp"

using namespace std::chrono_literals;

class CameraNode : public rclcpp::Node {
 public:
  CameraNode() : Node("camera_node") {
    // Parameters
    this->declare_parameter("device_id", 0);
    this->declare_parameter("width", 640);
    this->declare_parameter("height", 480);
    this->declare_parameter("fps", 30.0);

    int device_id = this->get_parameter("device_id").as_int();
    int width = this->get_parameter("width").as_int();
    int height = this->get_parameter("height").as_int();
    double fps = this->get_parameter("fps").as_double();

    // Open camera via OpenCV
    cap_.open(device_id, cv::CAP_ANY);
    if (!cap_.isOpened()) {
      RCLCPP_ERROR(this->get_logger(), "Unable to open camera %d", device_id);
      return;
    }

    // Config
    cap_.set(cv::CAP_PROP_FRAME_WIDTH, width);
    cap_.set(cv::CAP_PROP_FRAME_HEIGHT, height);
    cap_.set(cv::CAP_PROP_FPS, fps);

    // Publisher
    pub_compressed_ = this->create_publisher<sensor_msgs::msg::CompressedImage>(
        "/image_raw/compressed", 10);

    // Timer
    timer_ =
        this->create_wall_timer(std::chrono::milliseconds((int)(1000.0 / fps)),
                                std::bind(&CameraNode::timer_callback, this));

    RCLCPP_INFO(this->get_logger(), "Started camera node on /dev/video%d",
                device_id);
  }

 private:
  void timer_callback() {
    cv::Mat frame;
    if (cap_.read(frame) && !frame.empty()) {
      // Conversion OpenCV -> ROS Message
      std_msgs::msg::Header header;
      header.stamp = this->now();
      header.frame_id = "camera_link";

      cv_bridge::CvImage cv_img(header, "bgr8", frame);

      pub_compressed_->publish(*cv_img.toCompressedImageMsg());
    }
  }

  rclcpp::TimerBase::SharedPtr timer_;
  rclcpp::Publisher<sensor_msgs::msg::CompressedImage>::SharedPtr
      pub_compressed_;
  cv::VideoCapture cap_;
};

int main(int argc, char **argv) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<CameraNode>());
  rclcpp::shutdown();
  return 0;
}