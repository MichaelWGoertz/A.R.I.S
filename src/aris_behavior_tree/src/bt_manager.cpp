
#include <chrono>
#include <memory>
#include <string>
#include <exception>

#include "rclcpp/rclcpp.hpp"
#include "ament_index_cpp/get_package_share_directory.hpp"

#include "behaviortree_cpp/bt_factory.h"
#include "behaviortree_cpp/loggers/groot2_publisher.h"

// Custom behavior tree nodes
#include "aris_behavior_tree/load_locations.hpp"
#include "aris_behavior_tree/get_next_location.hpp"
#include "aris_behavior_tree/calculate_pose.hpp"
#include "aris_behavior_tree/navigate_to_pose.hpp"

using namespace std::chrono_literals;

int main(int argc, char** argv)
{
	// Initialize ROS2
	rclcpp::init(argc, argv);

	auto node = rclcpp::Node::make_shared("bt_manager");

	// Get package directory
	std::string package_path =
		ament_index_cpp::get_package_share_directory(
			"aris_behavior_tree");

	// Declare file path parameters
	node->declare_parameter<std::string>(
		"tree_file",
		package_path + "/behavior_trees/aris_simulation.xml");

	node->declare_parameter<std::string>(
		"locations_file",
		package_path + "/config/plate_locations.yaml");

	std::string tree_file =
		node->get_parameter("tree_file").as_string();

	std::string locations_file =
		node->get_parameter("locations_file").as_string();

	try
	{
		// Create behavior tree factory
		BT::BehaviorTreeFactory factory;

		// Register custom behavior tree nodes
		factory.registerNodeType<LoadLocations>(
			"LoadLocations");

		factory.registerNodeType<GetNextLocation>(
			"GetNextLocation");

		factory.registerNodeType<CalculatePose>(
			"CalculatePose");

		factory.registerNodeType<NavigateToPose>(
			"NavigateToPose", node);

		// Initialize blackboard
		auto blackboard = BT::Blackboard::create();

		blackboard->set("node", node);
		blackboard->set("locations_file", locations_file);

		// Load behavior tree
		auto tree = factory.createTreeFromFile(
			tree_file,
			blackboard);

		// Enable Groot2 monitoring
		BT::Groot2Publisher groot_publisher(tree, 1667);

		RCLCPP_INFO(
			node->get_logger(),
			"Behavior tree loaded: %s",
			tree_file.c_str());

		RCLCPP_INFO(
			node->get_logger(),
			"Plate locations loaded from: %s",
			locations_file.c_str());

		RCLCPP_INFO(
			node->get_logger(),
			"Groot2 monitoring enabled on port 1667");

		// Execute behavior tree at 20 Hz
		rclcpp::WallRate loop_rate(20.0);

		BT::NodeStatus status = BT::NodeStatus::RUNNING;

		while (rclcpp::ok() &&
			   status == BT::NodeStatus::RUNNING)
		{
			// Process ROS2 callbacks
			rclcpp::spin_some(node);

			// Tick behavior tree
			status = tree.tickExactlyOnce();

			loop_rate.sleep();
		}

		// Halt all active behavior tree nodes
		tree.haltTree();

		// Report mission status
		if (status == BT::NodeStatus::SUCCESS)
		{
			RCLCPP_INFO(
				node->get_logger(),
				"Welding mission completed successfully.");
		}
		else if (status == BT::NodeStatus::FAILURE)
		{
			RCLCPP_ERROR(
				node->get_logger(),
				"Welding mission failed.");
		}
		else
		{
			RCLCPP_WARN(
				node->get_logger(),
				"Welding mission interrupted.");
		}
	}
	catch (const std::exception& e)
	{
		RCLCPP_ERROR(
			node->get_logger(),
			"Behavior tree error: %s",
			e.what());

		if (rclcpp::ok())
		{
			rclcpp::shutdown();
		}

		return 1;
	}

	if (rclcpp::ok())
	{
		rclcpp::shutdown();
	}

	return 0;
}
