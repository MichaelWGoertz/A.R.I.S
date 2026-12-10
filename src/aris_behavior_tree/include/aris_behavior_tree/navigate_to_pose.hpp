
#pragma once

#include <cmath>
#include <chrono>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"

#include "behaviortree_cpp/action_node.h"

#include "geometry_msgs/msg/pose_stamped.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"

#include "tf2/utils.hpp"
#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp"

class NavigateToPose : public BT::StatefulActionNode
{
public:

	using NavAction = nav2_msgs::action::NavigateToPose;
	using GoalHandle = rclcpp_action::ClientGoalHandle<NavAction>;

	NavigateToPose(
		const std::string& name,
		const BT::NodeConfig& config,
		rclcpp::Node::SharedPtr node)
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
			BT::InputPort<geometry_msgs::msg::PoseStamped>(
				"goal"),

			BT::InputPort<double>(
				"offset_x", 0.0, "Component X offset"),

			BT::InputPort<double>(
				"offset_y", 0.0, "Component Y offset")
		};
	}

	BT::NodeStatus onStart() override
	{
		// Read behavior tree inputs
		auto goal_input =
			getInput<geometry_msgs::msg::PoseStamped>(
				"goal");

		auto offset_x = getInput<double>("offset_x");
		auto offset_y = getInput<double>("offset_y");

		if (!goal_input || !offset_x || !offset_y)
		{
			RCLCPP_ERROR(
				node_->get_logger(),
				"Missing NavigateToPose inputs");

			return BT::NodeStatus::FAILURE;
		}

		// Check if Nav2 is available
		if (!action_client_->action_server_is_ready())
		{
			RCLCPP_ERROR(
				node_->get_logger(),
				"Nav2 action server unavailable");

			return BT::NodeStatus::FAILURE;
		}

		// Copy original plate location
		auto target_pose = goal_input.value();

		double yaw = tf2::getYaw(
			target_pose.pose.orientation);

		double dx = offset_x.value();
		double dy = offset_y.value();

		// Calculate robot position required to
		// align the selected component with the plate
		target_pose.pose.position.x -=
			dx * std::cos(yaw) -
			dy * std::sin(yaw);

		target_pose.pose.position.y -=
			dx * std::sin(yaw) +
			dy * std::cos(yaw);

		target_pose.header.stamp = node_->now();

		// Create Nav2 action goal
		NavAction::Goal nav_goal;
		nav_goal.pose = target_pose;

		RCLCPP_INFO(
			node_->get_logger(),
			"Navigating to X: %.3f, Y: %.3f, Yaw: %.3f",
			target_pose.pose.position.x,
			target_pose.pose.position.y,
			yaw);

		RCLCPP_INFO(
			node_->get_logger(),
			"Component offsets: X: %.3f, Y: %.3f",
			dx,
			dy);

		// Create independent state for this goal
		state_ = std::make_shared<NavigationState>();

		auto state = state_;
		auto client = action_client_;

		rclcpp_action::Client<NavAction>::SendGoalOptions
			options;

		// Called when Nav2 accepts or rejects the goal
		options.goal_response_callback =
			[state, client](GoalHandle::SharedPtr handle)
			{
				state->goal_handle = handle;

				if (!handle)
				{
					state->status =
						BT::NodeStatus::FAILURE;
				}
				else if (state->halted)
				{
					client->async_cancel_goal(handle);
				}
			};

		// Called when navigation finishes
		options.result_callback =
			[state](const GoalHandle::WrappedResult& result)
			{
				if (state->halted)
				{
					return;
				}

				if (result.code ==
					rclcpp_action::ResultCode::SUCCEEDED)
				{
					state->status =
						BT::NodeStatus::SUCCESS;
				}
				else
				{
					state->status =
						BT::NodeStatus::FAILURE;
				}
			};

		// Send goal asynchronously
		action_client_->async_send_goal(
			nav_goal,
			options);

		return BT::NodeStatus::RUNNING;
	}

	BT::NodeStatus onRunning() override
	{
		if (!state_)
		{
			return BT::NodeStatus::FAILURE;
		}

		if (state_->status == BT::NodeStatus::SUCCESS)
		{
			RCLCPP_INFO(
				node_->get_logger(),
				"Navigation goal reached");
		}
		else if (state_->status == BT::NodeStatus::FAILURE)
		{
			RCLCPP_ERROR(
				node_->get_logger(),
				"Navigation failed");
		}

		return state_->status;
	}

	void onHalted() override
	{
		RCLCPP_WARN(
			node_->get_logger(),
			"Navigation halted");

		if (state_)
		{
			state_->halted = true;

			if (state_->goal_handle)
			{
				action_client_->async_cancel_goal(
					state_->goal_handle);
			}

			state_.reset();
		}
	}

private:

	struct NavigationState
	{
		BT::NodeStatus status = BT::NodeStatus::RUNNING;
		GoalHandle::SharedPtr goal_handle;
		bool halted = false;
	};

	rclcpp::Node::SharedPtr node_;

	rclcpp_action::Client<NavAction>::SharedPtr
		action_client_;

	std::shared_ptr<NavigationState> state_;
};
