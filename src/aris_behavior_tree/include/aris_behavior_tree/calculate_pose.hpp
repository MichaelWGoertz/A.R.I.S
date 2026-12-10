
#pragma once

#include <string>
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
		auto type = getInput<std::string>("Type");

		if (!type)
		{
			return BT::NodeStatus::FAILURE;
		}

		double offset_x = 0.0;
		double offset_y = 0.0;

        //need to determine offset from robot origin
        //also where is the robot origin?
		if (type.value() == "welder")
		{
			offset_x = 0.30;
			offset_y = 0.0;
		}
		else if (type.value() == "compression")
		{
			offset_x = -0.30;
			offset_y = 0.0;
		}
		else
		{
			return BT::NodeStatus::FAILURE;
		}

		setOutput("offset_x", offset_x);
		setOutput("offset_y", offset_y);

		return BT::NodeStatus::SUCCESS;
	}
};
