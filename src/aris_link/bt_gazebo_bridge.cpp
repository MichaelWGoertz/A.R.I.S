#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <regex>
#include <sstream>
#include <string>
#include <thread>

#include "ament_index_cpp/get_package_share_directory.hpp"
#include "behaviortree_cpp/bt_factory.h"
#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"
// Optional: uncomment if using Groot2 live monitoring
// #include "behaviortree_cpp/loggers/groot2_publisher.h"

namespace fs = std::filesystem;
using namespace std::chrono_literals;

// Automatically handles ANY node and ANY port you create or edit in Groot2
class DynamicStubAction : public BT::SyncActionNode
{
public:
  DynamicStubAction(const std::string& name, const BT::NodeConfig& config, rclcpp::Node::SharedPtr ros_node)
    : BT::SyncActionNode(name, config), ros_node_(ros_node)
  {}

  static BT::PortsList providedPorts()
  {
    return {};
  }

  BT::NodeStatus tick() override
  {
    RCLCPP_INFO(ros_node_->get_logger(), "[Stub] Running: %s", this->name().c_str());

    // Populate common blackboard variables so Repeat loops and Poses don't fail
    if (config().blackboard) {
      int count = 0;
      if (!config().blackboard->get("plate_count", count)) {
        config().blackboard->set("plate_count", 2);
      }
      double val = 0.0;
      if (!config().blackboard->get("plate_goal_x", val)) {
        config().blackboard->set("plate_goal_x", 1.0);
        config().blackboard->set("plate_goal_y", 1.0);
      }
      if (!config().blackboard->get("offset_x", val)) {
        config().blackboard->set("offset_x", 0.25);
        config().blackboard->set("offset_y", -0.25);
      }
    }

    return BT::NodeStatus::SUCCESS;
  }

private:
  rclcpp::Node::SharedPtr ros_node_;
};

// Scans aris_simulation.xml and registers any unknown nodes & ports dynamically
void autoRegisterFromXML(BT::BehaviorTreeFactory& factory,
                         const std::string& xml_path,
                         rclcpp::Node::SharedPtr ros_node)
{
  std::ifstream file(xml_path);
  if (!file.is_open()) return;

  std::stringstream buffer;
  buffer << file.rdbuf();
  std::string xml = buffer.str();

  // Extract all <Action ID="..."> blocks from <TreeNodesModel>
  std::regex action_regex(R"(<Action\s+ID=\"([^\"]+)\"[^>]*>([\s\S]*?)</Action>|<Action\s+ID=\"([^\"]+)\"[^>]*/>)");
  std::regex port_regex(R"(<(input_port|output_port|inout_port)\s+name=\"([^\"]+)\")");

  auto actions_begin = std::sregex_iterator(xml.begin(), xml.end(), action_regex);
  auto actions_end = std::sregex_iterator();

  for (auto it = actions_begin; it != actions_end; ++it) {
    std::string id = (*it)[1].matched ? (*it)[1].str() : (*it)[3].str();
    std::string inner = (*it)[2].str();

    // Skip if you already registered a real C++ node for this ID
    if (factory.manifests().count(id) > 0) {
      continue;
    }

    BT::PortsList ports;
    auto ports_begin = std::sregex_iterator(inner.begin(), inner.end(), port_regex);
    auto ports_end = std::sregex_iterator();

    for (auto pit = ports_begin; pit != ports_end; ++pit) {
      std::string dir = (*pit)[1].str();
      std::string pname = (*pit)[2].str();

      if (dir == "input_port") {
        ports.insert(BT::InputPort<BT::AnyTypeAllowed>(pname));
      } else if (dir == "output_port") {
        ports.insert(BT::OutputPort<BT::AnyTypeAllowed>(pname));
      } else {
        ports.insert(BT::BidirectionalPort<BT::AnyTypeAllowed>(pname));
      }
    }

    BT::NodeBuilder builder = [ros_node](const std::string& name, const BT::NodeConfig& config) {
      return std::make_unique<DynamicStubAction>(name, config, ros_node);
    };

    factory.registerBuilder(BT::CreateManifest<DynamicStubAction>(id, ports), builder);
    RCLCPP_INFO(ros_node->get_logger(), "Auto-registered stub node from XML: %s", id.c_str());
  }
}

void registerRealNodes(BT::BehaviorTreeFactory& factory, rclcpp::Node::SharedPtr ros_node)
{
  // Add your real C++ action classes here as you implement them:
  // factory.registerNodeType<DriveForward>("DriveForward", ros_node);
  // factory.registerNodeType<DetectPlate>("DetectPlate", ros_node);
  (void)factory;
  (void)ros_node;
}

int main(int argc, char** argv)
{
  rclcpp::init(argc, argv);
  auto ros_node = std::make_shared<rclcpp::Node>("bt_gazebo_bridge");

  // Resolves automatically to: <workspace>/install/aris_behavior_tree/share/aris_behavior_tree/behavior_trees/aris_simulation.xml
  std::string default_xml =
    ament_index_cpp::get_package_share_directory("aris_behavior_tree") + "/behavior_trees/aris_simulation.xml";

  ros_node->declare_parameter<std::string>("tree_xml_path", default_xml);
  std::string xml_path = ros_node->get_parameter("tree_xml_path").as_string();

  auto buildTree = [&](BT::BehaviorTreeFactory& factory) -> BT::Tree {
    registerRealNodes(factory, ros_node);
    autoRegisterFromXML(factory, xml_path, ros_node);
    return factory.createTreeFromFile(xml_path);
  };

  BT::BehaviorTreeFactory factory;
  auto last_write_time = fs::last_write_time(xml_path);
  auto tree = buildTree(factory);
  // auto groot_publisher = std::make_unique<BT::Groot2Publisher>(tree);

  RCLCPP_INFO(ros_node->get_logger(), "Watching %s for live changes...", xml_path.c_str());

  rclcpp::WallRate loop_rate(100ms); // 10 Hz
  while (rclcpp::ok()) {
    rclcpp::spin_some(ros_node);

    std::error_code ec;
    auto current_write_time = fs::last_write_time(xml_path, ec);

    if (!ec && current_write_time != last_write_time && fs::file_size(xml_path, ec) > 0) {
      std::this_thread::sleep_for(50ms); // Wait for Groot2 to finish writing file
      RCLCPP_INFO(ros_node->get_logger(), "XML change detected! Reloading BehaviorTree...");
      try {
        tree.haltTree();

        BT::BehaviorTreeFactory new_factory;
        auto new_tree = buildTree(new_factory);

        tree = std::move(new_tree);
        factory = std::move(new_factory);
        last_write_time = current_write_time;

        // If using Groot2Publisher, recreate it here:
        // groot_publisher.reset();
        // groot_publisher = std::make_unique<BT::Groot2Publisher>(tree);

        RCLCPP_INFO(ros_node->get_logger(), "BehaviorTree reloaded successfully.");
      } catch (const std::exception& e) {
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
