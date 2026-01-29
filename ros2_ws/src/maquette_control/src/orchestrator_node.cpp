#include "maquette_control/orchestrator_node.hpp"

using namespace std::chrono_literals;

static constexpr char const* lifecycle_compass = "compass_node";
static constexpr char const* compass_get_state_topic = "compass_node/get_state";
static constexpr char const* compass_change_state_topic =
    "compass_node/change_state";

static constexpr char const* lifecycle_ariane = "ariane_node";
static constexpr char const* ariane_get_state_topic = "ariane_node/get_state";
static constexpr char const* ariane_change_state_topic =
    "ariane_node/change_state";

static constexpr char const* lifecycle_tuning = "tuning_node";
static constexpr char const* tuning_get_state_topic = "tuning_node/get_state";
static constexpr char const* tuning_change_state_topic =
    "tuning_node/change_state";

/**
 * @brief Construct a new Orchestrator Node:: Orchestrator Node object which is
 * sub to switch_state and prepares ariane and compass nodes to configure
 * them
 */
OrchestratorNode::OrchestratorNode() : Node("orchestrator_node") {
  req_state_sub_ = this->create_subscription<Int8>(
      "/switch_state", 10,
      std::bind(&OrchestratorNode::req_state_cb, this, std::placeholders::_1));

  compass_get_state_ = this->create_client<GetState>(compass_get_state_topic);
  compass_change_state_ =
      this->create_client<ChangeState>(compass_change_state_topic);

  ariane_get_state_ = this->create_client<GetState>(ariane_get_state_topic);
  ariane_change_state_ =
      this->create_client<ChangeState>(ariane_change_state_topic);

  tuning_get_state_ = this->create_client<GetState>(tuning_get_state_topic);
  tuning_change_state_ =
      this->create_client<ChangeState>(tuning_change_state_topic);

  controller_manager_client_ =
      this->create_client<controller_manager_msgs::srv::SwitchController>(
          "/controller_manager/switch_controller");

  tuning_params_client_ =
      std::make_shared<rclcpp::AsyncParametersClient>(this, "tuning_node");

  RCLCPP_INFO(this->get_logger(), "En attente des noeuds de controle...");
  while (!compass_change_state_->wait_for_service(std::chrono::seconds(1))) {
    if (!rclcpp::ok()) return;
    RCLCPP_WARN(this->get_logger(),
                "En attente du service compass_node/change_state...");
  }
  while (!ariane_change_state_->wait_for_service(std::chrono::seconds(1))) {
    if (!rclcpp::ok()) return;
    RCLCPP_WARN(this->get_logger(),
                "En attente du service ariane_node/change_state...");
  }
  while (!tuning_change_state_->wait_for_service(std::chrono::seconds(1))) {
    if (!rclcpp::ok()) return;
    RCLCPP_WARN(this->get_logger(),
                "En attente du service tuning_node/change_state...");
  }
  RCLCPP_INFO(this->get_logger(),
              "Noeuds prets. Lancement de la configuration.");

  trigger_transition(compass_change_state_, LT_CONFIGURE);
  trigger_transition(ariane_change_state_, LT_CONFIGURE);
  trigger_transition(tuning_change_state_, LT_CONFIGURE);

  state_ = IDLE;
}

/**
 * @brief sends an asynchronus resquest to a lifecycle node
 *
 * @param client
 * @param transition_id
 */
void OrchestratorNode::trigger_transition(
    rclcpp::Client<ChangeState>::SharedPtr client, uint8_t transition_id) {
  auto request = std::make_shared<ChangeState::Request>();
  request->transition.id = transition_id;

  // On utilise async_send_request pour ne pas bloquer le thread principale
  client->async_send_request(
      request, [](rclcpp::Client<ChangeState>::SharedFuture future) {
        // Callback optionnel pour vérifier si la transition a réussi
        if (future.get()->success) {
          // Log success
        }
      });
}

/**
 * @brief Change the active controllers according to given names in start and
 * stop. Will do so doing it's best effort and as soon as possible
 *
 * @param start
 * @param stop
 */
void OrchestratorNode::switch_ros2_controllers(
    const std::vector<std::string>& start,
    const std::vector<std::string>& stop) {
  auto request = std::make_shared<
      controller_manager_msgs::srv::SwitchController::Request>();
  request->activate_controllers = start;
  request->deactivate_controllers = stop;

  request->strictness =
      controller_manager_msgs::srv::SwitchController::Request::BEST_EFFORT;
  request->activate_asap = true;

  controller_manager_client_->async_send_request(
      request,
      [this](rclcpp::Client<controller_manager_msgs::srv::SwitchController>::
                 SharedFuture future) {
        if (!future.get()->ok) {
          RCLCPP_ERROR(this->get_logger(), "Failed to switch controllers!");
        }
      });
}

/**
 * @brief this program compiles the above ones into this one transitionning from
 * any state to the given one
 *
 * @param msg
 */
void OrchestratorNode::req_state_cb(Int8::UniquePtr msg) {
  int req_state_id = msg->data;
  if (req_state_id < 0 || req_state_id >= State::N_STATE) {
    RCLCPP_WARN(this->get_logger(), "Etat inconnu demandé : %d", req_state_id);
    return;
  }

  // Définition des contrôleurs pour plus de clarté
  const std::vector<std::string> VEL_CTRL = {"vel_ctrl"};
  const std::vector<std::string> EFF_CTRL = {"effort_ctrl"};
  const std::vector<std::string> NO_CTRL = {};

  const std::function<void()> transitions[N_STATE][N_STATE] = {
      // --- FROM IDLE (0) ---
      {[]() {},  // To IDLE
       // To COMPASS
       [this, VEL_CTRL, NO_CTRL]() {
         switch_ros2_controllers(VEL_CTRL, NO_CTRL);
         trigger_transition(compass_change_state_, LT_ACTIVATE);
       },
       // To ARIANE
       [this, EFF_CTRL, NO_CTRL]() {
         switch_ros2_controllers(EFF_CTRL, NO_CTRL);
         trigger_transition(ariane_change_state_, LT_ACTIVATE);
       },
       // To TUNING
       [this, EFF_CTRL, NO_CTRL]() {
         set_tuning_mode("effort");
         switch_ros2_controllers(EFF_CTRL, NO_CTRL);
         trigger_transition(tuning_change_state_, LT_ACTIVATE);
       }},

      // --- FROM COMPASS (1) ---
      {// To IDLE
       [this, NO_CTRL, VEL_CTRL]() {
         trigger_transition(compass_change_state_, LT_DEACTIVATE);
         switch_ros2_controllers(NO_CTRL, VEL_CTRL);
       },
       []() {},  // To COMPASS
       // To ARIANE
       [this, EFF_CTRL, VEL_CTRL]() {
         trigger_transition(compass_change_state_, LT_DEACTIVATE);
         switch_ros2_controllers(EFF_CTRL, VEL_CTRL);
         trigger_transition(ariane_change_state_, LT_ACTIVATE);
       },
       // To TUNING
       [this, VEL_CTRL]() {
         set_tuning_mode("velocity");
         trigger_transition(compass_change_state_, LT_DEACTIVATE);
         trigger_transition(tuning_change_state_, LT_ACTIVATE);
       }},

      // --- FROM ARIANE (2) ---
      {// To IDLE
       [this, NO_CTRL, EFF_CTRL]() {
         trigger_transition(ariane_change_state_, LT_DEACTIVATE);
         switch_ros2_controllers(NO_CTRL, EFF_CTRL);
       },
       // To COMPASS
       [this, VEL_CTRL, EFF_CTRL]() {
         trigger_transition(ariane_change_state_, LT_DEACTIVATE);
         switch_ros2_controllers(VEL_CTRL, EFF_CTRL);
         trigger_transition(compass_change_state_, LT_ACTIVATE);
       },
       []() {},  // To ARIANE
       // To TUNING
       [this, EFF_CTRL]() {
         set_tuning_mode("effort");
         trigger_transition(ariane_change_state_, LT_DEACTIVATE);
         trigger_transition(tuning_change_state_, LT_ACTIVATE);
       }},

      // --- FROM TUNING (3) ---
      {
          // To IDLE
          [this, NO_CTRL, VEL_CTRL, EFF_CTRL]() {
            trigger_transition(tuning_change_state_, LT_DEACTIVATE);
            switch_ros2_controllers(NO_CTRL, {"vel_ctrl", "effort_ctrl"});
          },
          // To COMPASS
          [this, VEL_CTRL]() {
            trigger_transition(tuning_change_state_, LT_DEACTIVATE);
            switch_ros2_controllers(VEL_CTRL, {"effort_ctrl"});
            trigger_transition(compass_change_state_, LT_ACTIVATE);
          },
          // To ARIANE (On force le retour en Effort)
          [this, EFF_CTRL]() {
            trigger_transition(tuning_change_state_, LT_DEACTIVATE);
            switch_ros2_controllers(EFF_CTRL, {"vel_ctrl"});
            trigger_transition(ariane_change_state_, LT_ACTIVATE);
          },
          []() {}  // To TUNING
      }};

  // Exécution de la transition
  transitions[state_][req_state_id]();

  state_ = static_cast<State>(req_state_id);
  RCLCPP_INFO(this->get_logger(), "Transition vers l'état %d terminée.",
              state_);
}

void OrchestratorNode::set_tuning_mode(const std::string& mode) {
  // On prépare le paramètre
  std::vector<rclcpp::Parameter> params;
  params.emplace_back("mode", mode);  // "velocity" ou "effort"

  // On envoie la requête au tuning_node
  tuning_params_client_->set_parameters(
      params, [](std::shared_future<
                  std::vector<rcl_interfaces::msg::SetParametersResult>>
                     future) {
        // Callback si besoin debug
        (void)future;
      });

  RCLCPP_INFO(get_logger(), "Configuring TuningNode to mode: %s", mode.c_str());
}

int main(int argc, char* argv[]) {
  rclcpp::init(argc, argv);
  auto node = std::make_shared<OrchestratorNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}