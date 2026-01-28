cmake_minimum_required(VERSION 3.8)
project(maquette_control)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_lifecycle REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(control_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(controller_manager_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(image_transport REQUIRED)
find_package(OpenCV REQUIRED)

# Add executables and link include files foreach node below
set(PKG_EXEC
    orchestrator_node
    ariane_node
    compass_node
    tuning_node
    camera_node)

foreach(exec_node ${PKG_EXEC})
  add_executable(${exec_node} src/${exec_node}.cpp)

  target_include_directories(${exec_node} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include/${PROJECT_NAME}>)
    
  target_compile_features(${exec_node} PUBLIC c_std_99 cxx_std_17)
endforeach()

# Add individual dependancies
ament_target_dependencies(orchestrator_node 
  "rclcpp" 
  "rclcpp_lifecycle"
  "std_msgs"
  "controller_manager_msgs"
)
ament_target_dependencies(ariane_node 
  "rclcpp" 
  "rclcpp_lifecycle" 
  "control_msgs" 
  "sensor_msgs"
  "cv_bridge"
  "image_transport"
)
target_link_libraries(ariane_node ${OpenCV_LIBS})
ament_target_dependencies(compass_node 
  "rclcpp" 
  "rclcpp_lifecycle" 
  "control_msgs" 
  "sensor_msgs"
)
ament_target_dependencies(tuning_node
  "rclcpp"
  "rclcpp_lifecycle"
  "control_msgs"
)
ament_target_dependencies(camera_node 
  "rclcpp" 
  "sensor_msgs"
  "cv_bridge"
  "OpenCV"
)
target_link_libraries(camera_node ${OpenCV_LIBS})

foreach(exec_node ${PKG_EXEC})
  install(TARGETS ${exec_node}
          DESTINATION lib/${PROJECT_NAME})
endforeach()

install(
  DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

ament_package()