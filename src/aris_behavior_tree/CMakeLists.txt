
cmake_minimum_required(VERSION 3.8)
project(aris_behavior_tree)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ament_cmake REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(behaviortree_cpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(nav2_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(yaml-cpp REQUIRED)

# BT Manager
add_executable(bt_manager
	src/bt_manager.cpp
)

target_include_directories(bt_manager PRIVATE
	include
)

ament_target_dependencies(bt_manager
	ament_index_cpp
	rclcpp
	rclcpp_action
	behaviortree_cpp
	geometry_msgs
	nav2_msgs
	tf2
	tf2_geometry_msgs
)

target_link_libraries(bt_manager
	yaml-cpp
)

# BT Gazebo Bridge
add_executable(bt_gazebo_bridge
	src/bt_gazebo_bridge.cpp
)

target_include_directories(bt_gazebo_bridge PRIVATE
	include
)

ament_target_dependencies(bt_gazebo_bridge
	ament_index_cpp
	rclcpp
	rclcpp_action
	behaviortree_cpp
	geometry_msgs
	nav2_msgs
	tf2
	tf2_geometry_msgs
)

target_link_libraries(bt_gazebo_bridge
	yaml-cpp
)

# Install executables
install(TARGETS
	bt_manager
	bt_gazebo_bridge
	DESTINATION lib/${PROJECT_NAME}
)

# Install behavior trees and configuration files
install(DIRECTORY
	behavior_trees
	config
	DESTINATION share/${PROJECT_NAME}
)

# Install header files
install(DIRECTORY
	include/
	DESTINATION include
)

ament_package()
