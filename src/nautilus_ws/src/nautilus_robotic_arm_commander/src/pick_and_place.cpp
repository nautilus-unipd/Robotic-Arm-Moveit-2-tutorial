#include <rclcpp/rclcpp.hpp>
#include <moveit_msgs/msg/planning_scene.hpp>
#include <moveit/planning_scene_interface/planning_scene_interface.h>
#include <moveit_msgs/msg/collision_object.hpp>
#include <shape_msgs/msg/solid_primitive.hpp>
#include <geometry_msgs/msg/pose.hpp>
#include <nautilus_robotic_arm_interfaces/msg/pose_command.hpp>
#include <example_interfaces/msg/bool.hpp>
#include <chrono>
#include <thread>

using namespace std::chrono_literals;

class HybridDirectorNode : public rclcpp::Node
{
public:
  HybridDirectorNode() : Node("hybrid_director_node")
  {
    // 1. Setup Publishers to talk to MoveIt and the Commander
    pose_pub_ = this->create_publisher<nautilus_robotic_arm_interfaces::msg::PoseCommand>("pose_command", 10);
    gripper_pub_ = this->create_publisher<example_interfaces::msg::Bool>("open_gripper", 10);

    // 2. Launch the task execution in a separate thread so ROS 2 can spin in the background
    task_thread_ = std::thread(std::bind(&HybridDirectorNode::executePipeline, this));
  }

  ~HybridDirectorNode()
  {
    if (task_thread_.joinable())
    {
      task_thread_.join();
    }
  }

  // Mimics the MTC setup method
  void setupPlanningScene()
  {
    RCLCPP_INFO(this->get_logger(), "Stage 1: Setting up Planning Scene");

    moveit_msgs::msg::CollisionObject box;
    box.header.frame_id = "base_link";
    box.id = "target_box";

    shape_msgs::msg::SolidPrimitive primitive;
    primitive.type = primitive.BOX;
    primitive.dimensions = { 0.05, 0.05, 0.05 };

    geometry_msgs::msg::Pose pose;
    pose.orientation.w = 1.0;
    pose.position.x = 0.80;
    pose.position.y = 0.0;
    pose.position.z = 0.13;

    box.primitives.push_back(primitive);
    box.primitive_poses.push_back(pose);
    box.operation = box.ADD;

    // Use the interface instead of the raw publisher
    moveit::planning_interface::PlanningSceneInterface psi;
    psi.applyCollisionObject(box);
  }

  // Mimics the MTC doTask method, but uses your Commander topics
  void doTask()
  {
    RCLCPP_INFO(this->get_logger(), "Stage 2: Beginning Task Sequence");

    // Stage: Open Hand
    RCLCPP_INFO(this->get_logger(), "-> Opening Gripper");
    commandGripper(true);
    std::this_thread::sleep_for(2s);  // Wait for physical execution

    // Stage: Pre-Grasp Approach (Stop slightly short of the box)
    RCLCPP_INFO(this->get_logger(), "-> Moving to Pre-Grasp");
    commandPose(0.70, 0.0, 0.13);
    std::this_thread::sleep_for(4s);

    // Stage: Grasp Approach (Move forward to surround the box)
    RCLCPP_INFO(this->get_logger(), "-> Moving to Grasp");
    commandPose(0.75, 0.0, 0.13);
    std::this_thread::sleep_for(3s);

    // Stage: Attach Object (Disable Collisions!)
    RCLCPP_INFO(this->get_logger(), "-> Attaching Object to Robot");
    attachObject(true);
    std::this_thread::sleep_for(1s);

    // Stage: Close Hand
    RCLCPP_INFO(this->get_logger(), "-> Closing Gripper");
    commandGripper(false);
    std::this_thread::sleep_for(2s);

    // Stage: Lift
    RCLCPP_INFO(this->get_logger(), "-> Lifting Object");
    commandPose(0.50, 0.0, 0.13);  // Raise Z by 12cm
    std::this_thread::sleep_for(4s);

    RCLCPP_INFO(this->get_logger(), "Task Complete!");
  }

private:
  // Wrapper to run the sequence in order
  void executePipeline()
  {
    // Wait for DDS network discovery before publishing
    std::this_thread::sleep_for(2s);

    setupPlanningScene();
    std::this_thread::sleep_for(1s);  // Let the scene update

    doTask();
  }

  // Helper method to publish poses
  void commandPose(double x, double y, double z)
  {
    auto msg = nautilus_robotic_arm_interfaces::msg::PoseCommand();
    msg.x = x;
    msg.y = y;
    msg.z = z;
    pose_pub_->publish(msg);
  }

  // Helper method to publish gripper state
  void commandGripper(bool open)
  {
    auto msg = example_interfaces::msg::Bool();
    msg.data = open;
    gripper_pub_->publish(msg);
  }

  // Helper method to attach or detach the box from the planning scene
  void attachObject(bool attach)
  {
    moveit_msgs::msg::AttachedCollisionObject attached_box;
    attached_box.link_name = "tool_link";
    attached_box.object.id = "target_box";

    if (attach)
    {
      attached_box.object.operation = attached_box.object.ADD;
      // You can assign the whitelist array cleanly like this:
      attached_box.touch_links = { "gripper_base_link", "gripper_left_finger_link", "gripper_right_finger_link" };
    }
    else
    {
      attached_box.object.operation = attached_box.object.REMOVE;
    }

    // Use the interface to safely attach it without triggering the ghost robot
    moveit::planning_interface::PlanningSceneInterface psi;
    psi.applyAttachedCollisionObject(attached_box);

    if (attach)
    {
      RCLCPP_INFO(this->get_logger(), "Object attached cleanly.");
    }
    else
    {
      RCLCPP_INFO(this->get_logger(), "Object detached cleanly.");
    }
  }

  rclcpp::Publisher<nautilus_robotic_arm_interfaces::msg::PoseCommand>::SharedPtr pose_pub_;
  rclcpp::Publisher<example_interfaces::msg::Bool>::SharedPtr gripper_pub_;
  std::thread task_thread_;
};

int main(int argc, char** argv)
{
  rclcpp::init(argc, argv);

  auto node = std::make_shared<HybridDirectorNode>();

  // The main thread strictly handles ROS 2 network traffic (spinning)
  // while the task_thread_ executes the setupPlanningScene() and doTask() sequence.
  rclcpp::spin(node);

  rclcpp::shutdown();
  return 0;
}