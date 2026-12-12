
#pragma once

#include <string>
#include <iostream>
#include <cstddef>

#include "behaviortree_cpp/action_node.h"
#include "aris_behavior_tree/load_locations.hpp"


class GetNextLocation : public BT::SyncActionNode
{
public:

	GetNextLocation(
		const std::string& name,
		const BT::NodeConfig& config)
		: BT::SyncActionNode(name, config)
	{
	}

	static BT::PortsList providedPorts()
	{
		return {
			BT::InputPort<PlateLocations>("locations"),
			BT::OutputPort<double>("current_x"),
			BT::OutputPort<double>("current_y"),
			BT::OutputPort<double>("current_yaw")
		};
	}

	BT::NodeStatus tick() override
	{
		auto locations =
			getInput<PlateLocations>("locations");

		if (!locations)
		{
			std::cerr
				<< "[GetNextLocation] Missing locations input"
				<< std::endl;

			return BT::NodeStatus::FAILURE;
		}

		const auto& plates = locations.value();

		if (current_index_ >= plates.size())
		{
			std::cerr
				<< "[GetNextLocation] No remaining plates"
				<< std::endl;

			return BT::NodeStatus::FAILURE;
		}

		const PlateLocation& plate =
			plates[current_index_];

		auto result_x =
			setOutput("current_x", plate.x);

		auto result_y =
			setOutput("current_y", plate.y);

		auto result_yaw =
			setOutput("current_yaw", plate.yaw);

		if (!result_x || !result_y || !result_yaw)
		{
			return BT::NodeStatus::FAILURE;
		}

		std::cout
			<< "[GetNextLocation] Plate "
			<< current_index_ + 1
			<< " / " << plates.size()
			<< " | X: " << plate.x
			<< " | Y: " << plate.y
			<< " | Yaw: " << plate.yaw
			<< std::endl;

		current_index_++;

		return BT::NodeStatus::SUCCESS;
	}

private:

	std::size_t current_index_ = 0;
};
