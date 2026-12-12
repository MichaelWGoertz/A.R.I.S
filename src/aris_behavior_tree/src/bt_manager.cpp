#include <memory>
#include <string>
#include <exception>

#include "rclcpp/rclcpp.hpp"
#include "ament_index_cpp/get_package_share_directory.hpp"
#include "behaviortree_cpp/bt_factory.h"
#include "behaviortree_cpp/loggers/groot2_publisher.h"

#include "aris_behavior_tree/load_locations.hpp"
#include "aris_behavior_tree/get_next_location.hpp"
#include "aris_behavior_tree/calculate_pose.hpp"
#include "aris_behavior_tree/navigate_to_pose.hpp"

int main(int argc, char** argv)
{
	rclcpp::init(argc, argv);
	auto node = rclcpp::Node::make_shared("bt_manager");
	int exit_code = 1;

	try
	{
		const auto package_path =
			ament_index_cpp::get_package_share_directory("aris_behavior_tree");

		const auto tree_file = node->declare_parameter<std::string>(
			"tree_file", package_path + "/behavior_trees/simulation_welding.xml");
		const auto locations_file = node->declare_parameter<std::string>(
			"locations_file", package_path + "/config/plate_locations.yaml");

		BT::BehaviorTreeFactory factory;
		factory.registerNodeType<LoadLocations>("LoadLocations");
		factory.registerNodeType<GetNextLocation>("GetNextLocation");
		factory.registerNodeType<CalculatePose>("CalculatePose");
		factory.registerNodeType<NavigateToPose>("NavigateToPose", node);

		auto blackboard = BT::Blackboard::create();
		blackboard->set("node", node);
		blackboard->set("locations_file", locations_file);

		auto tree = factory.createTreeFromFile(tree_file, blackboard);
		BT::Groot2Publisher groot_publisher(tree, 1667);

		RCLCPP_INFO(node->get_logger(), "Tree: %s", tree_file.c_str());
		RCLCPP_INFO(node->get_logger(), "Plate locations: %s", locations_file.c_str());
		RCLCPP_INFO(node->get_logger(), "Groot2 monitoring on port 1667");

		rclcpp::WallRate rate(20.0);
		auto status = BT::NodeStatus::RUNNING;

		try
		{
			while (rclcpp::ok() && status == BT::NodeStatus::RUNNING)
			{
				rclcpp::spin_some(node);
				status = tree.tickExactlyOnce();
				if (status == BT::NodeStatus::RUNNING)
				{
					rate.sleep();
				}
			}
		}
		catch (...)
		{
			tree.haltTree();
			throw;
		}

		tree.haltTree();

		if (status == BT::NodeStatus::SUCCESS)
		{
			RCLCPP_INFO(node->get_logger(), "Welding mission completed successfully.");
			exit_code = 0;
		}
		else if (status == BT::NodeStatus::FAILURE)
		{
			RCLCPP_ERROR(node->get_logger(), "Welding mission failed.");
		}
		else
		{
			RCLCPP_WARN(node->get_logger(), "Welding mission interrupted.");
		}
	}
	catch (const std::exception& e)
	{
		RCLCPP_ERROR(node->get_logger(), "Behavior tree error: %s", e.what());
	}

	if (rclcpp::ok())
	{
		rclcpp::shutdown();
	}
	return exit_code;
}
