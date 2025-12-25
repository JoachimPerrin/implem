cmake_minimum_required(VERSION 3.8)
project(maquette_hardware)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(rclcpp_lifecycle REQUIRED)

add_executable(sensor_node src/sensor_node.cpp)
target_include_directories(sensor_node PRIVATE
$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
$<INSTALL_INTERFACE:include>)

ament_target_dependencies(imu_node "rclcpp" "std_msgs" "rclcpp_lifecycle")

install(TARGETS
  sensor_node
  DESTINATION lib/${PROJECT_NAME})

ament_package()
