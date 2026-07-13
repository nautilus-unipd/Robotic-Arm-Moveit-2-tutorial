cmake_minimum_required(VERSION 3.8)
project(nautilus_robotic_arm_commander)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(moveit_ros_planning_interface REQUIRED)
find_package(example_interfaces REQUIRED)
find_package(nautilus_robotic_arm_interfaces REQUIRED)



add_executable(test_moveit src/test_moveit.cpp)
ament_target_dependencies(
  test_moveit
  rclcpp
  moveit_ros_planning_interface
)

add_executable(commander src/commander.cpp)

ament_target_dependencies(
  commander
  rclcpp
  moveit_ros_planning_interface
  example_interfaces
  nautilus_robotic_arm_interfaces
)

add_executable(pick_and_place src/pick_and_place.cpp)

ament_target_dependencies(
  pick_and_place
  rclcpp
  example_interfaces
  moveit_ros_planning_interface
  geometry_msgs
  shape_msgs
  moveit_msgs
  nautilus_robotic_arm_interfaces
)

install(TARGETS
  test_moveit
  commander
  pick_and_place
  DESTINATION lib/${PROJECT_NAME}/
)

ament_package()
