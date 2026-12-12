
#pragma once

#include <string>
#include <iostream>

#include "behaviortree_cpp/action_node.h"


class CalculatePose : public BT::SyncActionNode
{
public:

	CalculatePose(
		const std::string& name,
		const BT::NodeConfig& config)
		: BT::SyncActionNode(name, config)
	{
	}

	static BT::PortsList providedPorts()
	{
		return {
			BT::InputPort<std::string>("Type"),
			BT::OutputPort<double>("offset_x"),
			BT::OutputPort<double>("offset_y")
		};
	}

	BT::NodeStatus tick() override
	{
		std::string type;

		if (!getInput("Type", type))
		{
			std::cerr
				<< "[CalculatePose] Missing Type input"
				<< std::endl;

			return BT::NodeStatus::FAILURE;
		}

		double offset_x = 0.0;
		double offset_y = 0.0;

		if (type == "welder")
		{
			offset_x = 0.4067;
			offset_y = 0.0;
		}
		else if (type == "compression")
		{
			offset_x = 0.30;
			offset_y = 0.0;
		}
		else if (type == "sensor")
		{
			offset_x = 0.66494;
			offset_y = 0.0;
		}
		else
		{
			std::cerr
				<< "[CalculatePose] Invalid Type: "
				<< type
				<< std::endl;

			return BT::NodeStatus::FAILURE;
		}

		auto result_x =
			setOutput("offset_x", offset_x);

		auto result_y =
			setOutput("offset_y", offset_y);

		if (!result_x || !result_y)
		{
			return BT::NodeStatus::FAILURE;
		}

		std::cout
			<< "[CalculatePose] Type: " << type
			<< " | Offset X: " << offset_x
			<< " | Offset Y: " << offset_y
			<< std::endl;

		return BT::NodeStatus::SUCCESS;
	}
};
