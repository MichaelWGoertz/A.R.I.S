#include <chrono>
#include <filesystem>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "behaviortree_cpp/bt_factory.h"
// Optional: uncomment if using Groot2 live monitoring
// #include "behaviortree_cpp/loggers/groot2_publisher.h"

namespace fs = std::filesystem;
using namespace std::chrono_literals;

// ... (Keep your DriveForward, DetectPlate, and StubAction classes here) ...

void registerAllNodes(BT::BehaviorTreeFactory& factory, rclcpp::Node::SharedPtr ros_node)
{
  factory.registerNodeType<DriveForward>("DriveForward", ros_node);
  factory.registerNodeType<DetectPlate>("DetectPlate", ros_node);
  factory.registerNodeType<StubAction>("GetNextLocation", ros_node);
  factory.registerNodeType<StubAction>("PublishPlateLocation", ros_node);
  factory.registerNodeType<StubAction>("NavigateToLocation", ros_node);
  factory.registerNodeType<StubAction>("PlateNotDetected", ros_node);
  factory.registerNodeType<StubAction>("PublishWeldLocation", ros_node);
  factory.registerNodeType<StubAction>("WeldCycle", ros_node);
  factory.registerNodeType<StubAction>("PublishWeightLocation", ros_node);
  factory.registerNodeType<StubAction>("WeightCycle", ros_node);
  factory.registerNodeType<StubAction>("UpdateMap", ros_node);
}

int main(int argc, char** argv)
{
  rclcpp::init(argc, argv);
  auto ros_node = std::make_shared<rclcpp::Node>("bt_gazebo_bridge");

  // Declare XML path as a ROS parameter so you don't hardcode paths
  ros_node->declare_parameter<std::string>("tree_xml_path", "/path/to/your/mission_tree.xml");
  std::string xml_path = ros_node->get_parameter("tree_xml_path").as_string();

  BT::BehaviorTreeFactory factory;
  registerAllNodes(factory, ros_node);

  auto last_write_time = fs::last_write_time(xml_path);
  auto tree = factory.createTreeFromFile(xml_path);
  // auto groot_publisher = std::make_unique<BT::Groot2Publisher>(tree);

  RCLCPP_INFO(ros_node->get_logger(), "Watching %s for live changes...", xml_path.c_str());

  rclcpp::WallRate loop_rate(100ms); // 10 Hz
  while (rclcpp::ok()) {
    rclcpp::spin_some(ros_node);

    // Check if the XML file was modified on disk
    std::error_code ec;
    auto current_write_time = fs::last_write_time(xml_path, ec);

    if (!ec && current_write_time != last_write_time) {
      RCLCPP_INFO(ros_node->get_logger(), "XML change detected! Reloading BehaviorTree...");
      try {
        // Safely halt active nodes (triggers onHalted() to stop Gazebo movement)
        tree.haltTree();

        // Parse the updated XML into a temporary tree first so syntax errors don't crash the node
        auto new_tree = factory.createTreeFromFile(xml_path);
        tree = std::move(new_tree);
        last_write_time = current_write_time;

        // If using Groot2Publisher, recreate it here:
        // groot_publisher.reset();
        // groot_publisher = std::make_unique<BT::Groot2Publisher>(tree);

        RCLCPP_INFO(ros_node->get_logger(), "BehaviorTree reloaded successfully.");
      } catch (const std::exception& e) {
        // Update timestamp so it doesn't spam errors until you save a fix
        last_write_time = current_write_time;
        RCLCPP_ERROR(ros_node->get_logger(), "Failed to reload XML (keeping old tree): %s", e.what());
      }
    }

    tree.tickOnce();
    loop_rate.sleep();
  }

  tree.haltTree();
  rclcpp::shutdown();
  return 0;
}
