#include "maquette_control/ariane_node.hpp"
#include <cmath>

static constexpr std::chrono::milliseconds ARIANE_PERIOD_MS = 10ms;

/**
 * @brief creates a publisher
 * @details uses the velocity reference to make sure it is within the bands
 * @param state 
 * @return ArianeNode::CallbackReturn 
 */
ArianeNode::CallbackReturn ArianeNode::on_configure(
  const rclcpp_lifecycle::State & state)
{
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Configuring ariane node");

  cmd_msg_.dof_names = {"needle_joint"};
  cmd_msg_.values = {0.0};

  // Publisher de commande (Target Angle pour le PID Effort)
  cmd_pose_pub_ = this->create_publisher<MultiDOFCommand>("/effort_ctrl/reference", 10);
  
  // Publisher de debug pour voir le traitement d'image dans RQT/RViz
  debug_img_pub_ = this->create_publisher<sensor_msgs::msg::Image>("~/debug_view", 10);

  return CallbackReturn::SUCCESS;
}

/**
 * @brief turn the node on and subs the result to the compressed image node
 * @details turns the node on at the right timing and generates a squared signal captures the image, compress it and sub to the right node
 * 
 * @param state 
 * @return ArianeNode::CallbackReturn 
 */
ArianeNode::CallbackReturn ArianeNode::on_activate(
  const rclcpp_lifecycle::State & state)
{
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Activating ariane node");

  cmd_pose_pub_->on_activate();
  debug_img_pub_->on_activate();

  // Boucle de contrôle : On envoie le dernier angle calculé
  auto cmd_cb = [this]() -> void {
    cmd_msg_.values = {current_line_angle_};
    this->cmd_pose_pub_->publish(cmd_msg_);
  };
  cmd_timer_ = this->create_wall_timer(ARIANE_PERIOD_MS, cmd_cb);

  // Callback Caméra
  auto compressed_image_cb = [this](CompressedImage::UniquePtr msg) -> void {
      try {
        // Décodage de l'image compressée (JPEG -> OpenCV BGR)
        cv_bridge::CvImagePtr cv_ptr = cv_bridge::toCvCopy(*msg, "bgr8");
        process_image(cv_ptr->image);
      } catch (cv_bridge::Exception& e) {
        RCLCPP_ERROR(this->get_logger(), "cv_bridge exception: %s", e.what());
      }
    };

  compressed_image_sub_ = this->create_subscription<CompressedImage>(
    "/image_raw/compressed", 
    rclcpp::SensorDataQoS(), 
    compressed_image_cb);

  return CallbackReturn::SUCCESS;
}

void ArianeNode::process_image(const cv::Mat & input_img)
{
  if(input_img.empty()) return;

  cv::Mat gray, binary;
  cv::cvtColor(input_img, gray, cv::COLOR_BGR2GRAY); // Niveau de gris
  // FIXME: Seuil à ajuster selon l'éclairage
  cv::threshold(gray, binary, 80, 255, cv::THRESH_BINARY_INV); // Binarisation

  // 3. Calcul du barycentre
  cv::Rect roi(0, binary.rows / 2, binary.cols, binary.rows / 2);
  cv::Mat bottom_part = binary(roi);
  
  cv::Moments m = cv::moments(bottom_part, true);
  
  double img_center_x = binary.cols / 2.0;
  double line_center_x = img_center_x; // Par défaut au centre si rien détecté

  if (m.m00 > 0) {
    line_center_x = m.m10 / m.m00;
  } else {
    return; 
  }

  // Conversion Pixels -> Rad
  double fov_rad = 1.0; 
  double error_pixels = img_center_x - line_center_x; // Positif si ligne à gauche

  // Calcul proportionnel : Angle = (Erreur / Demi-Largeur) * (Demi-FOV) FIXME: beware inversion signe
  current_line_angle_ = (error_pixels / (binary.cols / 2.0)) * (fov_rad / 2.0);

  // On dessine un point rouge sur le centre détecté pour vérifier
  cv::Mat debug_img = input_img.clone();
  cv::circle(debug_img, cv::Point(line_center_x, binary.rows * 0.75), 10, cv::Scalar(0, 0, 255), -1);
  cv::line(debug_img, cv::Point(img_center_x, 0), cv::Point(img_center_x, binary.rows), cv::Scalar(255, 0, 0), 2);
  
  std_msgs::msg::Header header;
  header.frame_id = "camera_link";
  header.stamp = this->now();
  cv_bridge::CvImage img_bridge = cv_bridge::CvImage(header, "bgr8", debug_img);
  debug_img_pub_->publish(*img_bridge.toImageMsg());
}

/**
 * @brief deactivates the node while resetting both the timer and the compressed image subscriber
 * 
 * @param state 
 * @return ArianeNode::CallbackReturn 
 */
void ArianeNode::process_image(const cv::Mat & input_img)
{
  if(input_img.empty()) return;

  cv::Mat gray, binary;
  cv::cvtColor(input_img, gray, cv::COLOR_BGR2GRAY); // Niveau de gris
  // FIXME: Seuil à ajuster selon l'éclairage
  cv::threshold(gray, binary, 80, 255, cv::THRESH_BINARY_INV); // Binarisation

  // 3. Calcul du barycentre
  cv::Rect roi(0, binary.rows / 2, binary.cols, binary.rows / 2);
  cv::Mat bottom_part = binary(roi);
  
  cv::Moments m = cv::moments(bottom_part, true);
  
  double img_center_x = binary.cols / 2.0;
  double line_center_x = img_center_x; // Par défaut au centre si rien détecté

  if (m.m00 > 0) {
    line_center_x = m.m10 / m.m00;
  } else {
    return; 
  }

  // Conversion Pixels -> Rad
  double fov_rad = 1.0; 
  double error_pixels = img_center_x - line_center_x; // Positif si ligne à gauche

  // Calcul proportionnel : Angle = (Erreur / Demi-Largeur) * (Demi-FOV) FIXME: beware inversion signe
  current_line_angle_ = (error_pixels / (binary.cols / 2.0)) * (fov_rad / 2.0);

  // On dessine un point rouge sur le centre détecté pour vérifier
  cv::Mat debug_img = input_img.clone();
  cv::circle(debug_img, cv::Point(line_center_x, binary.rows * 0.75), 10, cv::Scalar(0, 0, 255), -1);
  cv::line(debug_img, cv::Point(img_center_x, 0), cv::Point(img_center_x, binary.rows), cv::Scalar(255, 0, 0), 2);
  
  std_msgs::msg::Header header;
  header.frame_id = "camera_link";
  header.stamp = this->now();
  cv_bridge::CvImage img_bridge = cv_bridge::CvImage(header, "bgr8", debug_img);
  debug_img_pub_->publish(*img_bridge.toImageMsg());
}

/**
 * @brief deactivates the node while resetting both the timer and the compressed image subscriber
 * 
 * @param state 
 * @return ArianeNode::CallbackReturn 
 */
ArianeNode::CallbackReturn ArianeNode::on_deactivate(
  const rclcpp_lifecycle::State & state)
{
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Deactivating ariane node");

  compressed_image_sub_.reset();
  cmd_timer_.reset();
  cmd_pose_pub_->on_deactivate();

  return CallbackReturn::SUCCESS;
}

/**
 * @brief resets the cmd_pose publisher
 * 
 * @param state 
 * @return ArianeNode::CallbackReturn 
 */
ArianeNode::CallbackReturn ArianeNode::on_cleanup(
  const rclcpp_lifecycle::State & state)
{
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Cleaning up ariane node");
  cmd_pose_pub_.reset();
  return CallbackReturn::SUCCESS;
}

/**
 * @brief resets the timer, the publisher to pose cmd and the subscriber to compressed image
 * 
 * @param state 
 * @return ArianeNode::CallbackReturn 
 */
ArianeNode::CallbackReturn ArianeNode::on_shutdown(
  const rclcpp_lifecycle::State & state)
{
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Shutting down ariane node");
  cmd_timer_.reset();
  cmd_pose_pub_.reset();
  compressed_image_sub_.reset();
  return CallbackReturn::SUCCESS;
}

int main(int argc, char* argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ArianeNode>("ariane_node");
  rclcpp::spin(node->get_node_base_interface());
  rclcpp::shutdown();
  return 0;
}