
#pragma once

#include <vector>
#include <string>

#include "behaviortree_cpp/action_node.h"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "tf2/LinearMath/Quaternion.h"
#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp"

#include <yaml-cpp/yaml.h>

using PlateLocations =
    std::vector<geometry_msgs::msg::PoseStamped>;

class LoadLocations : public BT::SyncActionNode
{
public:

    LoadLocations(
        const std::string& name,
        const BT::NodeConfig& config)
        : BT::SyncActionNode(name, config)
    {
    }

    static BT::PortsList providedPorts()
    {
        return {
            BT::InputPort<std::string>("file"),
            BT::OutputPort<PlateLocations>("locations"),
            BT::OutputPort<int>("count")
        };
    }

    BT::NodeStatus tick() override
    {
        auto file = getInput<std::string>("file");

        if (!file)
        {
            return BT::NodeStatus::FAILURE;
        }

        PlateLocations locations;

        try
        {
            YAML::Node config =
                YAML::LoadFile(file.value());

            for (const auto& plate : config["plates"])
            {
                geometry_msgs::msg::PoseStamped pose;

                pose.header.frame_id = "map";

                pose.pose.position.x =
                    plate["x"].as<double>();

                pose.pose.position.y =
                    plate["y"].as<double>();

                double yaw =
                    plate["yaw"].as<double>();

                tf2::Quaternion q;
                q.setRPY(0.0, 0.0, yaw);

                pose.pose.orientation = tf2::toMsg(q);

                locations.push_back(pose);
            }
        }
        catch (const YAML::Exception&)
        {
            return BT::NodeStatus::FAILURE;
        }

        if (locations.empty())
        {
            return BT::NodeStatus::FAILURE;
        }

        setOutput("locations", locations);

        setOutput(
            "count",
            static_cast<int>(locations.size()));

        return BT::NodeStatus::SUCCESS;
    }
};
