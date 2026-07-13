### Part 3.2: Commander

Now that you have the basics of how to move the arm, you can start building the **Commander**. The role of this class is to act as the bridge between your commands and the robot system using ROS 2 nodes.

## Setup

Create a `commander.cpp` file inside the `src` folder.

Add these includes at the top of the `commander.cpp` file:

```cpp
#include <rclcpp/rclcpp.hpp>
#include <moveit/move_group_interface/move_group_interface.h>
#include <example_interfaces/msg/bool.hpp>
#include <example_interfaces/msg/float64_multi_array.hpp>
#include <your_robot_interfaces/msg/pose_command.hpp>
```

> **Notice:** A custom message interface (`your_robot_interfaces/msg/pose_command.hpp`) is being used here. Because custom message generation is a standard ROS 2 concept rather than a MoveIt 2 specific feature, it will not be covered in depth within this guide.

Now it's time to build the class. What we need is a node that will contain the move groups. Since the Commander is not the node itself but uses it, the node should be passed to it via the constructor.

Add this code to start:

```cpp
public:
  Commander(std::shared_ptr<rclcpp::Node> node)
  {
    node_ = node;
  }

private:
  std::shared_ptr<rclcpp::Node> node_;
```
Now the node we are going to use is safely saved inside the commander.

Lets add a namespace to make the code more clean:

```cpp
using MoveGroupInterface = moveit::planning_interface::MoveGroupInterface;
```

Next, we need to initialize the move group pointers. Add them inside the `private` section:

```cpp
std::shared_ptr<MoveGroupInterface> arm_;
std::shared_ptr<MoveGroupInterface> gripper_;
```

Initialize them inside the body of your constructor:

```cpp
arm_ = std::make_shared<moveit::planning_interface::MoveGroupInterface>(node_, "arm");
gripper_ = std::make_shared<moveit::planning_interface::MoveGroupInterface>(node_, "gripper");
```

As we did in the test, we can also set the scaling factors for the arm:

```cpp
arm_->setMaxVelocityScalingFactor(1.0);
arm_->setMaxAccelerationScalingFactor(1.0);
```

To complete the basics, add this `main` function at the bottom of your file so that the node can actually start execution:

```cpp
int main(int argc, char** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("commander");
  auto commander = Commander(node);
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```
We can now begin developing our commander.

## Methods

What we are going to do is follow the same process we used in the test, but adapt it to work within a class structure.

### Planning and Execution

After any action is performed, the software needs to plan the trajectory and execute it. Let's add a dedicated method to handle this functionality (obviously inside the `private`section).

Create the method that takes the specific interface it will plan for as an argument:

```cpp
void planAndExecute(const std::shared_ptr<MoveGroupInterface>& interface)
```
And then we follow the same logic as before: create a plan, check if the trajectory is feasible, and execute it if the planning succeeds:

```cpp
MoveGroupInterface::Plan plan;
bool success = (interface->plan(plan) == moveit::core::MoveItErrorCode::SUCCESS);

if (success)
{
  interface->execute(plan);
}
```

### Movement Towards the Target

We can now add all the methods for planning. I am going to be brief here since it is the same as the test script, but adapted to use our class pointers.

#### Named Target

```cpp
void goToNamedTarget(const std::string& name)
{
  arm_->setStartStateToCurrentState();
  arm_->setNamedTarget(name);planAndExecute(arm_);
}
```

#### Joint Target

```cpp
void goToJointTarget(const std::vector<double>& joints)
{
  arm_->setStartStateToCurrentState();
  arm_->setJointValueTarget(joints);
  planAndExecute(arm_);
}
```

#### Open and Close the Gripper

```cpp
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
```


#### Pose Target

Here, I am using a different function since I do not care about the roll, pitch, and yaw (RPY).

```cpp
void goToPoseTarget(double x, double y, double z)
{
  arm_->setStartStateToCurrentState();
  arm_->setPositionTarget(x, y, z, "tool_link");
  planAndExecute(arm_);
}
```

### Adding ROS Communication

Now we can add the final step: ROS communication, which allows us to actually receive instructions and execute them. 

We are going to implement this using subscribers. Here is what we need to do:

1. Create the subscriber.
2. Provide a callback method that defines what the subscriber will do once it receives a message.
3. Add all the secondary boilerplate code that is required.

Since the pattern is identical for all of them, we can group everything together.

#### Includes


```cpp
#include <example_interfaces/msg/bool.hpp>
#include <example_interfaces/msg/float64_multi_array.hpp>
#include <your_robot_interfaces/msg/pose_command.hpp>
```

#### Type Aliases

```cpp
using Bool = example_interfaces::msg::Bool;
using FloatArray = example_interfaces::msg::Float64MultiArray;
using PoseCmd = your_robot_interfaces::msg::PoseCommand;
using namespace std::placeholders;
```



#### Subscriber Initialization

In the constructor:

```cpp
open_gripper_sub_ =
    node_->create_subscription<Bool>("open_gripper", 10, std::bind(&Commander::openGripperCallback, this, _1));

joint_cmd_sub_ =
    node_->create_subscription<FloatArray>("joint_command", 10, std::bind(&Commander::jointCmdCallback, this, _1));

pose_cmd_sub_ =
    node_->create_subscription<PoseCmd>("pose_command", 10, std::bind(&Commander::poseCmdCallback, this, _1));
```

In `private`:
```cpp
rclcpp::Subscription<Bool>::SharedPtr open_gripper_sub_;
rclcpp::Subscription<FloatArray>::SharedPtr joint_cmd_sub_;
rclcpp::Subscription<PoseCmd>::SharedPtr pose_cmd_sub_;
```


Remember to add the required modifications to your `CMakeLists.txt` and `package.xml` files, and you are good to go! 

Build your workspace, launch the bringup and commander nodes, and by publishing to those subscribers, you should now see the robot moving in RViz.




