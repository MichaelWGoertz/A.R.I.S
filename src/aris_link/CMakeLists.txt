cmake_minimum_required(VERSION 3.8)
project(aris_link)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(behaviortree_cpp REQUIRED)
find_package(ament_index_cpp REQUIRED)

# Build the executable (points directly to bt_gazebo_bridge.cpp in aris_link/)
add_executable(bt_gazebo_bridge bt_gazebo_bridge.cpp)

ament_target_dependencies(bt_gazebo_bridge
  rclcpp
  geometry_msgs
  behaviortree_cpp
  ament_index_cpp
)

# Install executable so 'ros2 run aris_link bt_gazebo_bridge' finds it
install(TARGETS bt_gazebo_bridge
  DESTINATION lib/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
