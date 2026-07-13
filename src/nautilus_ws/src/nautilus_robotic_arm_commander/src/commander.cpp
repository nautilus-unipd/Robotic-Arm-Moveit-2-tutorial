#include <rclcpp/rclcpp.hpp>
#include <moveit/move_group_interface/move_group_interface.h>
#include <example_interfaces/msg/bool.hpp>
#include <example_interfaces/msg/float64_multi_array.hpp>
#include <nautilus_robotic_arm_interfaces/msg/pose_command.hpp>

using MoveGroupInterface = moveit::planning_interface::MoveGroupInterface;
using Bool = example_interfaces::msg::Bool;
using FloatArray = example_interfaces::msg::Float64MultiArray;
using PoseCmd = nautilus_robotic_arm_interfaces::msg::PoseCommand;
using namespace std::placeholders;

class Commander
{
public:
  Commander(std::shared_ptr<rclcpp::Node> node)
  {
    node_ = node;
    arm_ = std::make_shared<MoveGroupInterface>(node_, "arm");
    arm_->setMaxVelocityScalingFactor(1.0);
    arm_->setMaxAccelerationScalingFactor(1.0);
    gripper_ = std::make_shared<MoveGroupInterface>(node_, "gripper");

    open_gripper_sub_ =
        node_->create_subscription<Bool>("open_gripper", 10, std::bind(&Commander::openGripperCallback, this, _1));

    joint_cmd_sub_ =
        node_->create_subscription<FloatArray>("joint_command", 10, std::bind(&Commander::jointCmdCallback, this, _1));

    pose_cmd_sub_ =
        node_->create_subscription<PoseCmd>("pose_command", 10, std::bind(&Commander::poseCmdCallback, this, _1));
  }

  void goToNamedTarget(const std::string& name)
  {
    arm_->setStartStateToCurrentState();
    arm_->setNamedTarget(name);
    planAndExecute(arm_);
  }

  void goToJointTarget(const std::vector<double>& joints)
  {
    arm_->setStartStateToCurrentState();
    arm_->setJointValueTarget(joints);
    planAndExecute(arm_);
  }

  void goToPoseTarget(double x, double y, double z)
  {
    arm_->setStartStateToCurrentState();

    arm_->setPositionTarget(x, y, z, "tool_link");
    planAndExecute(arm_);
  }

  void openGripper()
  {
    gripper_->setStartStateToCurrentState();
    gripper_->setNamedTarget("gripper_open");
    planAndExecute(gripper_);
  }

  void closeGripper()
  {
    gripper_->setStartStateToCurrentState();
    gripper_->setNamedTarget("gripper_closed");
    planAndExecute(gripper_);
  }

private:
  void planAndExecute(const std::shared_ptr<MoveGroupInterface>& interface)
  {
    MoveGroupInterface::Plan plan;
    bool success = (interface->plan(plan) == moveit::core::MoveItErrorCode::SUCCESS);

    if (success)
    {
      interface->execute(plan);
    }
  }

  void openGripperCallback(const Bool& msg)
  {
    if (msg.data)
    {
      openGripper();
    }
    else
    {
      closeGripper();
    }
  }

  void jointCmdCallback(const FloatArray& msg)
  {
    auto joints = msg.data;

    if (joints.size() == 3)
    {
      goToJointTarget(joints);
    }
  }

  void poseCmdCallback(const PoseCmd& msg)
  {
    goToPoseTarget(msg.x, msg.y, msg.z);
  }

  std::shared_ptr<rclcpp::Node> node_;
  std::shared_ptr<MoveGroupInterface> arm_;
  std::shared_ptr<MoveGroupInterface> gripper_;

  rclcpp::Subscription<Bool>::SharedPtr open_gripper_sub_;
  rclcpp::Subscription<FloatArray>::SharedPtr joint_cmd_sub_;
  rclcpp::Subscription<PoseCmd>::SharedPtr pose_cmd_sub_;
};

int main(int argc, char** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("commander");
  auto commander = Commander(node);
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}