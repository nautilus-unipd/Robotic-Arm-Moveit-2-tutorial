# Part 2.2: Configuration Overview

Once the files are generated, the setup is not completely finished. We need to understand the package structure because the MoveIt Setup Assistant does not do everything. Knowing how these files work allows you to manually modify them later for specific hardware or simulation requirements.

Here is a brief overview of the key configuration files we need to check. Note that many generated files already contain inline comments explaining their behavior. If a specific file isn't covered below, it is either self-explanatory or the built-in comments provide enough context. 

The entire `launch/` folder can remain untouched, as the default generated launch files work perfectly out of the box.

## `config/` Folder

### `joint_limits.yaml`
This file defines the velocity and acceleration boundaries for each joint of your robot. 

* **Scaling Factors**: The `default_velocity_scaling_factor` and `default_acceleration_scaling_factor` parameters are highly useful if you want to cap the robot's default speed (e.g., for safety on real hardware). For pure simulations, you can safely set both values to `1.0`.
* **Joint Rules**: The rest of the file explicitly lists each joint, whether its limits are active, and its maximum thresholds. For example:

```yaml
joint_limits:
  gripper_left_finger_joint:
    has_velocity_limits: true
    max_velocity: 1.0
    has_acceleration_limits: true
    max_acceleration: 1.0
```

> ⚠️ **Important:** The MoveIt Setup Assistant often exports these numerical limits as integers (e.g., `1`). You **must** manually change them to explicit double values (e.g., `1.0`). If left as integers, the simulation will fail to launch properly because the parser strictly requires floating-point types.   


### `kinematics.yaml`
This file defines the inverse kinematics (IK) solver and its resolution parameters for each planning group. For example:

```yaml
arm:
  kinematics_solver: kdl_kinematics_plugin/KDLKinematicsPlugin
  kinematics_solver_search_resolution: 0.0050000000000000001
  kinematics_solver_timeout: 0.0050000000000000001
```

> ⚠️ **Important Note:** The standard KDL solver expects a classic 6-DoF or 7-DoF robotic arm. If your manipulator has fewer degrees of freedom (such as a 3-DoF arm), the default solver will fail to find solutions. A quick fix is to append the following parameter under your planning group:
>
> ```yaml
> position_only_ik: true
> ```
> 
> This forces the planner to find a valid tool position while ignoring the orientation ($roll$, $pitch$, and $yaw$). If your application strictly requires partial orientation control (such as with a 4-DoF or 5-DoF robot), you will need to look into alternative kinematic solvers. This topic falls outside the scope of this guide.



### `moveit_controllers.yaml` and `ros2_controllers.yaml`
These files define the software controllers generated automatically by the Setup Assistant.

* **`ros2_controllers.yaml`**: This configuration handles the lower-level hardware interfaces and will be actively utilized later when we build the final bringup package.
* **`moveit_controllers.yaml`**: This file tells MoveIt how to communicate with the ROS 2 controllers via action interfaces. 

> ⚠️ **Important Note:** To avoid potential namespace mismatch issues between MoveIt 2 and ROS 2 Control during execution, it is highly recommended to explicitly append the action namespace and default status to the end of each controller group inside `moveit_controllers.yaml`. 
>
> For example, make sure your controller entries include:
>
> ```yaml
>     action_ns: follow_joint_trajectory
>     default: true
> ```
>
> Adding these fields ensures that the trajectory action client connects correctly, helping your simulation or real hardware launch without communication drops.

### `moveit.rviz`
This is a standard RViz2 configuration file.

### `your_robot.ros2_control.xacro`
Contains all the necessary XML tags to make your URDF compatible with the `ros2_control` framework. It maps the hardware interfaces, command types (e.g., position), and state feedback types for every joint.

### `your_robot.srdf` (Semantic Robot Description Format)
Stores the structural and semantic metadata generated during the setup process. This includes your planning groups, predefined robot poses, virtual joints, end-effector definitions, and the disabled collision matrix pairs.

### `your_robot.urdf.xacro`
This is the main wrapper or head file. It ties everything together by including your original robot description URDF/Xacro from the description package, alongside the newly generated semantic and control properties.


## Launching and Verifying the Configuration

Now that all configuration files are reviewed and tweaked, your package is ready. To verify that everything works correctly, build your workspace and launch the generated display utilities with:

```bash
ros2 launch your_robot_config demo.launch.py
```


Once RViz2 opens, you should see the **Motion Planning** display panel on the left side of the screen and interactive markers around your robot's end-effector. If the panel is missing, you can manually add it by clicking **Add** in the Displays panel and selecting **Motion Planning**.

To test your new configuration environment:

1. Locate the **Motion Planning** window pane.
2. Navigate to the **Context** tab within that window.
3. Change the **Planning Library** field to **OMPL** (Open Motion Planning Library).
4. Switch over to the **Planning** tab, choose a random target state or use the interactive sphere markers on the robot to drag the tool to a new pose, and click **Plan and Execute**. 

You should see your robot plan and visualize a smooth path straight to the destination configuration.