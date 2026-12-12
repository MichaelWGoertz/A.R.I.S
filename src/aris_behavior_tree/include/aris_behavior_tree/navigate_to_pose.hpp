
#pragma once

#include <string>
#include <memory>
#include <cmath>
#include <chrono>
#include <atomic>

#include "behaviortree_cpp/action_node.h"

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"

#include "geometry_msgs/msg/pose_stamped.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"

#include "tf2/LinearMath/Quaternion.h"
#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp"


class NavigateToPose : public BT::StatefulActionNode
{
public:

	using NavAction = nav2_msgs::action::NavigateToPose;

	using GoalHandle =
		rclcpp_action::ClientGoalHandle<NavAction>;

	using ActionClient =
		rclcpp_action::Client<NavAction>;


	NavigateToPose(
		const std::string& name,
		const BT::NodeConfig& config,
		const rclcpp::Node::SharedPtr& node)
		: BT::StatefulActionNode(name, config),
		  node_(node)
	{
		action_client_ =
			rclcpp_action::create_client<NavAction>(
				node_,
				"navigate_to_pose");
	}

	static BT::PortsList providedPorts()
	{
		return {
			BT::InputPort<double>("current_x"),
			BT::InputPort<double>("current_y"),
			BT::InputPort<double>(
				"current_yaw", 0.0, "Desired robot yaw"),
			BT::InputPort<double>("offset_x"),
			BT::InputPort<double>("offset_y")
		};
	}


	BT::NodeStatus onStart() override
	{
		double current_x;
		double current_y;
		double current_yaw;

		double offset_x;
		double offset_y;

		if (!getInput("current_x", current_x) ||
			!getInput("current_y", current_y) ||
			!getInput("current_yaw", current_yaw) ||
			!getInput("offset_x", offset_x) ||
			!getInput("offset_y", offset_y))
		{
			RCLCPP_ERROR(
				node_->get_logger(),
				"[NavigateToPose] Missing input ports");

			return BT::NodeStatus::FAILURE;
		}

		if (!std::isfinite(current_x) ||
			!std::isfinite(current_y) ||
			!std::isfinite(current_yaw) ||
			!std::isfinite(offset_x) ||
			!std::isfinite(offset_y))
		{
			RCLCPP_ERROR(
				node_->get_logger(),
				"[NavigateToPose] Invalid coordinates");

			return BT::NodeStatus::FAILURE;
		}

		if (!action_client_->action_server_is_ready())
		{
			RCLCPP_ERROR(
				node_->get_logger(),
				"[NavigateToPose] Nav2 action server unavailable");

			return BT::NodeStatus::FAILURE;
		}

		// Rotate component offsets into the map frame
		double rotated_offset_x =
			offset_x * std::cos(current_yaw)
			- offset_y * std::sin(current_yaw);

		double rotated_offset_y =
			offset_x * std::sin(current_yaw)
			+ offset_y * std::cos(current_yaw);

		// Calculate the required robot base position
		double goal_x =
			current_x - rotated_offset_x;

		double goal_y =
			current_y - rotated_offset_y;

		// Create the Nav2 goal
		NavAction::Goal goal;

		goal.pose.header.frame_id = "map";
		goal.pose.header.stamp = node_->now();

		goal.pose.pose.position.x = goal_x;
		goal.pose.pose.position.y = goal_y;
		goal.pose.pose.position.z = 0.0;

		// Set the desired robot orientation
		tf2::Quaternion quaternion;

		quaternion.setRPY(
			0.0,
			0.0,
			current_yaw);

		quaternion.normalize();

		goal.pose.pose.orientation =
			tf2::toMsg(quaternion);

		// Use a separate state for each navigation request
		state_ = std::make_shared<NavigationState>();

		auto state = state_;
		std::weak_ptr<ActionClient> weak_client =
			action_client_;

		ActionClient::SendGoalOptions options;

		// Handle goal acceptance or rejection
		options.goal_response_callback =
			[state, weak_client](
				GoalHandle::SharedPtr goal_handle)
			{
				if (!goal_handle)
				{
					state->status.store(
						BT::NodeStatus::FAILURE);

					return;
				}

				state->goal_handle = goal_handle;

				// Handle a halt before goal acceptance
				if (state->halt_requested.load())
				{
					if (auto client = weak_client.lock())
					{
						client->async_cancel_goal(goal_handle);
					}
				}
			};

		// Handle the final navigation result
		options.result_callback =
			[state](
				const GoalHandle::WrappedResult& result)
			{
				if (result.code ==
					rclcpp_action::ResultCode::SUCCEEDED)
				{
					state->status.store(
						BT::NodeStatus::SUCCESS);
				}
				else
				{
					state->status.store(
						BT::NodeStatus::FAILURE);
				}
			};

		RCLCPP_INFO(
			node_->get_logger(),
			"[NavigateToPose] Plate: (%.3f, %.3f) "
			"| Goal: (%.3f, %.3f) | Yaw: %.3f",
			current_x,
			current_y,
			goal_x,
			goal_y,
			current_yaw);

		try
		{
			action_client_->async_send_goal(
				goal,
				options);
		}
		catch (const std::exception& e)
		{
			RCLCPP_ERROR(
				node_->get_logger(),
				"[NavigateToPose] %s",
				e.what());

			return BT::NodeStatus::FAILURE;
		}

		start_time_ = std::chrono::steady_clock::now();

		return BT::NodeStatus::RUNNING;
	}


	BT::NodeStatus onRunning() override
	{
		if (!state_)
		{
			return BT::NodeStatus::FAILURE;
		}

		BT::NodeStatus status =
			state_->status.load();

		if (status == BT::NodeStatus::SUCCESS)
		{
			RCLCPP_INFO(
				node_->get_logger(),
				"[NavigateToPose] Goal reached");

			return BT::NodeStatus::SUCCESS;
		}

		if (status == BT::NodeStatus::FAILURE)
		{
			RCLCPP_ERROR(
				node_->get_logger(),
				"[NavigateToPose] Navigation failed");

			return BT::NodeStatus::FAILURE;
		}

		// Navigation timeout
		auto elapsed =
			std::chrono::steady_clock::now()
			- start_time_;

		if (elapsed > std::chrono::seconds(120))
		{
			RCLCPP_ERROR(
				node_->get_logger(),
				"[NavigateToPose] Navigation timed out");

			cancelNavigation();

			return BT::NodeStatus::FAILURE;
		}

		return BT::NodeStatus::RUNNING;
	}


	void onHalted() override
	{
		cancelNavigation();

		RCLCPP_WARN(
			node_->get_logger(),
			"[NavigateToPose] Navigation halted");
	}


private:

	struct NavigationState
	{
		std::atomic<BT::NodeStatus> status{
			BT::NodeStatus::RUNNING};

		std::atomic<bool> halt_requested{false};

		GoalHandle::SharedPtr goal_handle;
	};

	void cancelNavigation()
	{
		if (!state_)
		{
			return;
		}

		state_->halt_requested.store(true);

		if (state_->goal_handle)
		{
			try
			{
				action_client_->async_cancel_goal(
					state_->goal_handle);
			}
			catch (const std::exception& e)
			{
				RCLCPP_WARN(
					node_->get_logger(),
					"[NavigateToPose] Cancel error: %s",
					e.what());
			}
		}
	}

	rclcpp::Node::SharedPtr node_;

	ActionClient::SharedPtr action_client_;

	std::shared_ptr<NavigationState> state_;

	std::chrono::steady_clock::time_point start_time_;
};
