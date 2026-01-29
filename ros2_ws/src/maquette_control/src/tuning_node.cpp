#include "maquette_control/tuning_node.hpp"

#include <cmath>

static constexpr std::chrono::milliseconds TUNING_PERIOD_MS = 10ms;

TuningNode::CallbackReturn TuningNode::on_configure(
    const rclcpp_lifecycle::State& state) {
  (void)state;
  // Déclaration des paramètres (modifiable via RQT ou l'Orchestrateur)
  this->declare_parameter("mode", "effort");       // "velocity" ou "effort"
  this->declare_parameter("signal_type", "sine");  // "sine", "square"
  this->declare_parameter("amplitude", M_PI);
  this->declare_parameter("period", 4.0);  // secondes

  vel_pub_ = this->create_publisher<MultiDOFCommand>("/vel_ctrl/reference", 10);
  effort_pub_ =
      this->create_publisher<MultiDOFCommand>("/effort_ctrl/reference", 10);

  cmd_msg_.dof_names = {"needle_joint"};
  cmd_msg_.values = {0.0};

  return CallbackReturn::SUCCESS;
}

TuningNode::CallbackReturn TuningNode::on_activate(
    const rclcpp_lifecycle::State& state) {
  (void)state;

  current_mode_ = this->get_parameter("mode").as_string();
  signal_type_ = this->get_parameter("signal_type").as_string();
  amplitude_ = this->get_parameter("amplitude").as_double();
  period_ = this->get_parameter("period").as_double();

  RCLCPP_INFO(get_logger(),
              "Activation Tuning: Mode=%s, Signal=%s, Amp=%.2f, T=%.2f",
              current_mode_.c_str(), signal_type_.c_str(), amplitude_, period_);

  if (current_mode_ == "velocity")
    vel_pub_->on_activate();
  else
    effort_pub_->on_activate();

  start_time_ = this->get_clock()->now();

  auto timer_cb = [this]() {
    auto now = this->get_clock()->now();
    double t = (now - start_time_).seconds();
    double val = 0.0;

    // Reload params dynamically
    this->get_parameter("signal_type", signal_type_);
    this->get_parameter("amplitude", amplitude_);
    this->get_parameter("period", period_);

    // Génération du signal
    double omega = 2.0 * M_PI / period_;
    if (signal_type_ == "sine") {
      val = amplitude_ * std::sin(omega * t);
    } else if (signal_type_ == "square") {
      val = (std::sin(omega * t) >= 0) ? amplitude_ : -amplitude_;
    }

    cmd_msg_.values = {val};

    // Publication conditionnelle
    if (current_mode_ == "velocity")
      vel_pub_->publish(cmd_msg_);
    else
      effort_pub_->publish(cmd_msg_);
  };

  cmd_timer_ = this->create_wall_timer(TUNING_PERIOD_MS, timer_cb);

  return CallbackReturn::SUCCESS;
}

TuningNode::CallbackReturn TuningNode::on_deactivate(
    const rclcpp_lifecycle::State& state) {
  (void)state;
  cmd_timer_.reset();
  vel_pub_->on_deactivate();
  effort_pub_->on_deactivate();
  return CallbackReturn::SUCCESS;
}

TuningNode::CallbackReturn TuningNode::on_cleanup(
    const rclcpp_lifecycle::State& state) {
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Cleaning up tuning node");
  effort_pub_.reset();
  vel_pub_.reset();
  return CallbackReturn::SUCCESS;
}

TuningNode::CallbackReturn TuningNode::on_shutdown(
    const rclcpp_lifecycle::State& state) {
  (void)state;
  RCLCPP_INFO(this->get_logger(), "Shutting down tuning node");
  cmd_timer_.reset();
  effort_pub_.reset();
  vel_pub_.reset();
  return CallbackReturn::SUCCESS;
}

int main(int argc, char* argv[]) {
  rclcpp::init(argc, argv);
  auto node = std::make_shared<TuningNode>("tuning_node");
  rclcpp::spin(node->get_node_base_interface());
  rclcpp::shutdown();
  return 0;
}