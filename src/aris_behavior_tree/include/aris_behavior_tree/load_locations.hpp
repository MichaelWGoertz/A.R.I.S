
#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <filesystem>
#include <cmath>
#include <limits>

#include "behaviortree_cpp/action_node.h"
#include "ament_index_cpp/get_package_share_directory.hpp"
#include "yaml-cpp/yaml.h"


struct PlateLocation
{
	double x;
	double y;
	double yaw;
};

using PlateLocations = std::vector<PlateLocation>;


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
		std::string file;

		if (!getInput("file", file))
		{
			std::cerr
				<< "[LoadLocations] Missing file input"
				<< std::endl;

			return BT::NodeStatus::FAILURE;
		}

		try
		{
			std::filesystem::path file_path(file);

			// Resolve relative filenames from package config
			if (!file_path.is_absolute())
			{
				std::string package_path =
					ament_index_cpp::get_package_share_directory(
						"aris_behavior_tree");

				file_path =
					std::filesystem::path(package_path)
					/ "config"
					/ file_path;
			}

			YAML::Node config =
				YAML::LoadFile(file_path.string());

			YAML::Node plates = config["plates"];

			if (!plates || !plates.IsSequence())
			{
				std::cerr
					<< "[LoadLocations] Invalid plates list"
					<< std::endl;

				return BT::NodeStatus::FAILURE;
			}

			PlateLocations locations;

			for (const auto& plate : plates)
			{
				PlateLocation location;

				location.x = plate["x"].as<double>();
				location.y = plate["y"].as<double>();

				location.yaw = plate["yaw"]
					? plate["yaw"].as<double>()
					: 0.0;

				if (!std::isfinite(location.x) ||
					!std::isfinite(location.y) ||
					!std::isfinite(location.yaw))
				{
					std::cerr
						<< "[LoadLocations] Invalid coordinates"
						<< std::endl;

					return BT::NodeStatus::FAILURE;
				}

				locations.push_back(location);
			}

			if (locations.empty() ||
				locations.size() >
				static_cast<std::size_t>(
					std::numeric_limits<int>::max()))
			{
				std::cerr
					<< "[LoadLocations] Invalid plate count"
					<< std::endl;

				return BT::NodeStatus::FAILURE;
			}

			auto result_locations =
				setOutput("locations", locations);

			auto result_count =
				setOutput(
					"count",
					static_cast<int>(locations.size()));

			if (!result_locations || !result_count)
			{
				return BT::NodeStatus::FAILURE;
			}

			std::cout
				<< "[LoadLocations] Loaded "
				<< locations.size()
				<< " plates from "
				<< file_path.string()
				<< std::endl;

			return BT::NodeStatus::SUCCESS;
		}
		catch (const std::exception& e)
		{
			std::cerr
				<< "[LoadLocations] Error: "
				<< e.what()
				<< std::endl;

			return BT::NodeStatus::FAILURE;
		}
	}
};
