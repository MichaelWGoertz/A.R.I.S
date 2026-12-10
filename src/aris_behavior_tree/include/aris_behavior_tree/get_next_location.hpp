
#pragma once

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

            BT::OutputPort<geometry_msgs::msg::PoseStamped>(
                "goal")
        };
    }

    BT::NodeStatus tick() override
    {
        auto locations =
            getInput<PlateLocations>("locations");

        if (!locations)
        {
            return BT::NodeStatus::FAILURE;
        }

        const auto& plates = locations.value();

        if (current_index_ >= plates.size())
        {
            return BT::NodeStatus::FAILURE;
        }

        setOutput("goal", plates[current_index_]);

        current_index_++;

        return BT::NodeStatus::SUCCESS;
    }

private:

    std::size_t current_index_ = 0;
};
