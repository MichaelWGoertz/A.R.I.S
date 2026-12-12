#include <chrono>
#include <filesystem>
#include <memory>
#include <string>
#include <exception>
#include <utility>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"

#include "behaviortree_cpp/bt_factory.h"
#include "behaviortree_cpp/loggers/bt_cout_logger.h"

#include "ament_index_cpp/get_package_share_directory.hpp"

// A.R.I.S. behavior tree nodes
#include "aris_behavior_tree/load_locations.hpp"
#include "aris_behavior_tree/get_next_location.hpp"
#include "aris_behavior_tree/calculate_pose.hpp"
#include "aris_behavior_tree/navigate_to_pose.hpp"

namespace fs = std::filesystem;
using namespace std::chrono_literals;

void registerAllNodes(
	BT::BehaviorTreeFactory& factory,
	rclcpp::Node::SharedPtr ros_node)
{
	factory.registerNodeType<LoadLocations>(
		"LoadLocations");

	factory.registerNodeType<GetNextLocation>(
		"GetNextLocation");

	factory.registerNodeType<CalculatePose>(
		"CalculatePose");

	factory.registerNodeType<NavigateToPose>(
		"NavigateToPose", ros_node);
}

int main(int argc, char** argv)
{
	rclcpp::init(argc, argv);

	auto ros_node =
		std::make_shared<rclcpp::Node>(
			"bt_gazebo_bridge");

	// Get the package share directory
	std::string package_share =
		ament_index_cpp::get_package_share_directory(
			"aris_behavior_tree");

	// Set default behavior tree XML path
	std::string default_xml_path =
		package_share + "/behavior_trees/aris_simulation.xml";

	// Declare behavior tree XML path
	ros_node->declare_parameter<std::string>(
		"tree_xml_path", default_xml_path);

	std::string xml_path =
		ros_node->get_parameter(
			"tree_xml_path").as_string();

	// Verify XML file exists
	if (xml_path.empty() || !fs::is_regular_file(xml_path))
	{
		RCLCPP_ERROR(
			ros_node->get_logger(),
			"Invalid behavior tree XML path: %s",
			xml_path.c_str());

		rclcpp::shutdown();
		return 1;
	}

	// Register behavior tree nodes
	BT::BehaviorTreeFactory factory;

	registerAllNodes(factory, ros_node);

	try
	{
		auto last_write_time =
			fs::last_write_time(xml_path);

		auto tree =
			factory.createTreeFromFile(xml_path);

		// Create behavior tree console logger
		auto logger =
			std::make_unique<BT::StdCoutLogger>(tree);

		RCLCPP_INFO(
			ros_node->get_logger(),
			"Behavior tree loaded: %s",
			xml_path.c_str());

		// Create Nav2 action client for startup verification
		auto nav_client =
			rclcpp_action::create_client<
				nav2_msgs::action::NavigateToPose>(
					ros_node, "navigate_to_pose");

		RCLCPP_INFO(
			ros_node->get_logger(),
			"Waiting for Nav2 action server...");

		// Wait until Nav2 action server is available
		while (rclcpp::ok() &&
			!nav_client->wait_for_action_server(2s))
		{
			RCLCPP_WARN(
				ros_node->get_logger(),
				"Nav2 action server unavailable. Waiting...");
		}

		if (!rclcpp::ok())
		{
			return 0;
		}

		RCLCPP_INFO(
			ros_node->get_logger(),
			"Nav2 action server available");

		RCLCPP_INFO(
			ros_node->get_logger(),
			"Watching XML for changes");

		// Execute at 10 Hz
		rclcpp::WallRate loop_rate(100ms);

		bool mission_complete = false;

		while (rclcpp::ok())
		{
			// Process Nav2 action callbacks
			rclcpp::spin_some(ros_node);

			// Check for XML modifications
			std::error_code ec;

			auto current_write_time =
				fs::last_write_time(xml_path, ec);

			if (!ec &&
				current_write_time != last_write_time)
			{
				RCLCPP_INFO(
					ros_node->get_logger(),
					"XML change detected");

				last_write_time = current_write_time;

				try
				{
					// Validate new tree before replacing old tree
					auto new_tree =
						factory.createTreeFromFile(xml_path);

					// Halt active navigation
					tree.haltTree();

					// Destroy logger attached to old tree
					logger.reset();

					// Replace behavior tree
					tree = std::move(new_tree);

					// Attach logger to new tree
					logger =
						std::make_unique<BT::StdCoutLogger>(
							tree);

					mission_complete = false;

					RCLCPP_INFO(
						ros_node->get_logger(),
						"Behavior tree reloaded");
				}
				catch (const std::exception& e)
				{
					RCLCPP_ERROR(
						ros_node->get_logger(),
						"Failed to reload XML: %s",
						e.what());
				}
			}

			// Execute behavior tree
			if (!mission_complete)
			{
				BT::NodeStatus status =
					tree.tickOnce();

				if (status == BT::NodeStatus::SUCCESS)
				{
					RCLCPP_INFO(
						ros_node->get_logger(),
						"Mission completed successfully");

					mission_complete = true;
				}
				else if (status == BT::NodeStatus::FAILURE)
				{
					RCLCPP_ERROR(
						ros_node->get_logger(),
						"Mission failed");

					mission_complete = true;
				}
			}

			loop_rate.sleep();
		}

		// Stop behavior tree before shutdown
		tree.haltTree();

		// Destroy logger before destroying tree
		logger.reset();
	}
	catch (const std::exception& e)
	{
		RCLCPP_ERROR(
			ros_node->get_logger(),
			"Behavior tree error: %s",
			e.what());

		rclcpp::shutdown();
		return 1;
	}

	rclcpp::shutdown();

	return 0;
}