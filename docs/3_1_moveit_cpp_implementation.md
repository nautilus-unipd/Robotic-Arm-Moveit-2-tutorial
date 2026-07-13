# Part 3.1: MoveIt C++ Implementation

It is time to actually program an application that moves the robot through code. We will start by creating a dedicated package that will contain these source files and implementation targets.

### Creating the Commander Package

Create a new C++ package in your workspace source folder named `your_arm_commander` and add a dependency to `rclcpp`, since we are going to need the basic ROS infrastructure.

You can do it right from the moment of creation with this command:

```bash
ros2 pkg create your_robot_commander --build-type ament_cmake --dependencies rclcpp
```

### Creating the Test File

Inside the `src/` folder of your package, create a new file named `test.cpp`. This file will be the dedicated space where we write and test the basic functionalities to control the robot.

### Basic Infrastructure of the Code

In the new file, add the following include directives:

```cpp
#include <rclcpp/rclcpp.hpp>
#include <moveit/move_group_interface/move_group_interface.h>
```

> 💡 **Note:** Depending on your system environment and specific library versions, you might need to use `.h` or `.hpp` for the MoveIt interface header. Test which one compiles successfully on your setup.

Now, let's establish the basic ROS 2 node boilerplate and lifecycle structure:

```cpp
int main(int argc, char** argv)
{
  rclcpp::init(argc, argv);

  auto node = std::make_shared<rclcpp::Node>("test");

  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(node);
  auto spinner = std::thread([&executor]() { executor.spin(); });

  // We are going to start from here

  rclcpp::shutdown();
  spinner.join();
  return 0;
}
```

### Initializing the MoveGroup Interface

Now it is time to finally start using MoveIt 2. The first step is creating a `MoveGroupInterface` for the specific part of the robot you want to control. In our case, it is going to be our arm (or any planning group you have declared previously):

```cpp
auto arm = moveit::planning_interface::MoveGroupInterface(node, "arm");
```

It needs a node in which to operate and the name of the group.

### Setting Velocity and Acceleration Scaling Factors (Optional)

To make the simulation run smoother, you can add these lines to modify the scaling factors. These match the maximum limit values registered in your `joint_limits.yaml` file:

```cpp
arm.setMaxVelocityScalingFactor(1.0);
arm.setMaxAccelerationScalingFactor(1.0);
```

### Moving to a Pre-defined Target (Named Goal)

Let's start with an easy task: commanding the robot to move to an already registered goal. These correspond to the robot poses saved during the initial configuration phase.

Before defining the target (and for any movement from now on), you should always explicitly set the current position as the starting point of the trajectory:

```cpp
arm.setStartStateToCurrentState();
```

Now, set the target by passing the string identifier of your desired pre-defined pose:

```cpp
arm.setNamedTarget("pose_1");
```

Now that we have a target, it is time for the planning phase. MoveIt has the target position and needs to calculate the way to get there.

First, create the plan storage object:

```cpp
moveit::planning_interface::MoveGroupInterface::Plan plan1;
```

Now we need to check if the plan is feasible, meaning it can be safely done. We do this by calling the planning function and verifying if it successfully found a valid trajectory:

```cpp
bool success1 = (arm.plan(plan1) == moveit::core::MoveItErrorCode::SUCCESS);
```

1. `arm.plan(plan1)` runs the mathematical planning solver to calculate the path.
2. The output is compared against the official success status type from MoveIt (`moveit::core::MoveItErrorCode::SUCCESS`).
3. The final result (true or false) is stored directly in a `bool` variable.

Now we can try to execute the plan. If the planning phase failed, we can use the boolean flag we created previously to bypass the execution safely:

```cpp
if (success1)
{
  arm.execute(plan1);
}
```

### Summary of the Movement Pipeline

The core MoveIt 2 implementation pipeline is now complete. Regardless of how you choose to command the robot, the structural workflow remains exactly the same:

1. **Set the start state** to the current position.
2. **Define the target input** (the only step that changes).
3. **Compute the plan** and verify its success.
4. **Execute the trajectory** if the plan is valid.

Other movement modalities (such as joint space configurations or cartesian coordinates) simply alter the type of input data you pass to the interface before triggering the planning sequence.

### Configuring

We will look into the other movement modalities later. For now, let's prepare to test the code we have written by registering the new executable in your package's `CMakeLists.txt` file.

To ensure CMake can locate the necessary libraries during compilation, add these `find_package` lines near the top of your `CMakeLists.txt` file (typically right after `find_package(ament_cmake REQUIRED)`):

```cmake
find_package(rclcpp REQUIRED)
find_package(moveit_ros_planning_interface REQUIRED)
```
Add the following configuration blocks toward the bottom of the file, right before `ament_package()`:

```cmake
add_executable(test src/test.cpp)
ament_target_dependencies(
  test
  rclcpp
  moveit_ros_planning_interface
)

install(TARGETS
  test
  DESTINATION lib/${PROJECT_NAME}/
)
```

Then, open the `package.xml` file and add these dependencies (if you created the package with the command given previously, you should already have the `rclcpp` dependency):

```xml
<depend>rclcpp</depend>
<depend>moveit_ros_planning_interface</depend>
```

### Testing the Implementation

If everything has been set up correctly, the build should work and we can start testing:

1. **Launch your bringup package** to spin up the robot simulation, controllers, and MoveIt environment.
2. **Open another terminal** and run the execution command:

```bash
ros2 run your_robot_commander test
```

> **Note:** Remember to match your exact package and executable name

Now you should see the robot in the RViz simulation run and execute the plan.

### Alternative Ways to Move the Robot

Let us explore the other methods available to command the robot to move.

#### Moving via Joint Goals

With this approach, we are basically going to replicate the functionality of the `joint_state_publisher_gui`, but entirely controlled through our code.

First, create a valid vector of joint values. By valid, I mean values that the robot can actually achieve without entering into a collision or going outside its joint limits (you can play around with the description display setup in RViz to find some valid values).

Create the vector:

```cpp
std::vector<double> joints = { 0.0, 0.0, 0.5 };
```

Give these values as target to the arm with this function (insted of the `.setNamedTarget()` function):

```cpp
arm.setJointValueTarget(joints);
```

> ⚠️ **Attention:** The number of values provided in the vector must correspond exactly to the number of joints your moving group has.

Then, create a plan as previously done and execute it.

#### Moving via Pose Goals

This is the most useful method among them: it allows you to specify a precise position in 3D space, and the planner will automatically calculate a safe trajectory to reach that exact point.

**Remember:** The behavior changes based on the amount of Degrees of Freedom (DoF) your robot has:
* **For 6/7 DoF robots:** The default planner is already completely functional and working out of the box.
* **For 3 DoF robots:** If you have a 3 DoF robot and have added the necessary components in the previous steps to ignore Roll, Pitch, and Yaw (R, P, Y), you should also be perfectly fine.

To add the Roll, Pitch, and Yaw (R, P, Y) orientation components, we will use a quaternion:

```cpp
tf2::Quaternion q;
q.setRPY(1.5708, 0.0, 1.5708);
q = q.normalize();
```

Now let's create the pose:

```cpp
geometry_msgs::msg::PoseStamped target_pose;
```

Give it the root frame of your move group:

```cpp
target_pose.header.frame_id = "base_link";
```
Set the specifics of the pose, using the quaternion elements we calculated to simplify the orientation assignment process:

```cpp
target_pose.pose.position.x = 0.5;
target_pose.pose.position.y = 0.0;
target_pose.pose.position.z = 0.13;
target_pose.pose.orientation.x = q.getX();
target_pose.pose.orientation.y = q.getY();
target_pose.pose.orientation.z = q.getZ();
target_pose.pose.orientation.w = q.getW();
```

> ⚠️ **Remember:** This pose takes into account only the specific move group in question. This means the planner will try to place the final link of that group (in our case, the tool link) into that exact position. Because of this, you must account for the physical dimensions of any other attached components (such as a gripper in our case) when defining a pose so that it does not cause a collision.

The pose configuration is complete. Give these values as a target to the arm with this function (instead of the `.setNamedTarget()` function used earlier):

```cpp
arm.setPoseTarget(target_pose);
```

Then, create a plan as previously done and execute it.

#### Cartesian Path

A cartesian path is basically the movement following the axis, in a linear way.

> ⚠️ **Attention:** If you don't have a 6/7 DoF arm, the cartesian path will not compute.

Since this guide is specifically for a 3 DoF robotic arm, Cartesian paths will not be addressed in this guide.




