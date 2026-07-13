# Part 2.1: MoveIt Configuration

Once your URDF file is complete—ensuring all collision tags are accurately defined, as MoveIt relies heavily on them for path planning—it is time to configure the model for MoveIt 2.

> ⚠️ **Important:** Any modification made to the URDF after this point will break your configuration downstream. Ensure you have a definitive, fully working URDF model before proceeding.

## Launching the MoveIt Setup Assistant

To integrate your robot with MoveIt 2, we will generate a dedicated configuration package (e.g., `your_robot_config`) using the graphical **MoveIt Setup Assistant**.

If MoveIt 2 is installed correctly, open a new terminal and run the following command to launch the interface:

```bash
ros2 launch moveit_setup_assistant setup_assistant.launch.py
```

A new window should appear showing the start screen section.

## Create a New Configuration Package

Click on **Create New MoveIt Configuration Package**, then browse to or provide the path of your main, top-level XACRO file (the one that defines your robot model name) and load it.

If there are no problems, the files will load and you will see your robot render inside the assistant. 

Now we can proceed with the configuration.

### Self-Collisions

This section is used to disable obvious collision checks (such as between consecutive links that are physically locked together anyway) to make path-planning computations lighter. Simply click on **Generate Collision Matrix** and let the assistant compute it automatically.

### Virtual Joints

This step creates a connection between your robot's base link and an external reference frame. 

Click **Add Virtual Joint**, give it a name (e.g., `world_joint`), set the child link to your robot's base link, and attach it to the `world` frame.

### Planning Groups

Planning groups define the collections of joints and links that MoveIt 2 will use for motion planning and collision checking. 

### Configure the Group Settings
Click **Add Group** and fill out the fields:
* **Group Name**: `arm`
* **Kinematic Solver**: `kdl_kinematics_plugin/KDLKinematicsPlugin` (the standard solver)
* **Kin. Search Resolution**: `0.005`
* **Kin. Search Timeout (sec)**: `0.005`

### 2. Add Components to Group
Click on **Add Joints**, select all the individual joints that should belong to this moving group, click the **>** arrow to move them to the selected list, and click **Save**.

Repeat this process to add every planning group your application requires. While the standard KDL solver works perfectly for serial chains like an arm, note that for a gripper group you will typically select **None** for the kinematic solver, as it only requires direct joint control rather than inverse kinematics.

### Robot Poses

This step is optional but highly recommended. It allows you to predefine default poses (such as `home` or `ready`), making it much easier to command the robot to those exact configurations later in your code.

To define a pose:
1. Go to the **Robot Poses** subsection and click **Add Pose**.
2. Give the pose a descriptive name.
3. Use the sliders to set the positions of the joints.
4. Click **Save**.

### End Effectors

If your robot features an end effector (such as a gripper), you should register it in the **End Effectors** subsection after defining its corresponding planning group.

To configure it:
1. Go to the **End Effectors** tab and click **Add End Effector**.
2. **End Effector Name**: Give it a descriptive name (e.g., `gripper`).
3. **End Effector Group**: Select the planning group associated with the tool (e.g., your gripper group).
4. **Parent Link**: Select the link it is physically attached to (in our case, the `tool_link` or the final link of the arm).
5. **Parent Group (Optional)**: Select the main manipulator group it connects to (in our case, the `arm` group).

### Passive Joints

If your robot contains joints that do not receive active commands (for example, passive wheels), remember to add them in the **Passive Joints** subsection. MoveIt 2 will skip planning for these unactuated joints while maintaining their presence in the kinematic tree.

### ROS 2 Control Interface

This section is for more advanced control setups. For basic configurations, it automatically generates the ROS 2 Control interface files that act as the physical bridge between your high-level MoveIt application and the underlying hardware or simulation.

When configuring the interfaces for your joints:

* **Command Interfaces**: These define the types of commands you actively send to the hardware. For now, we are only interested in checking **position**.
* **State Interfaces**: These define the feedback data read back from the joints (what the physical hardware or simulator communicates back to the system during and after a movement). For basic setups, we are only interested in tracking **position**.

Once you have selected the appropriate checkboxes, click on **Add Interfaces**.

### ROS 2 Controllers & MoveIt Controllers

These sections generate the actual software controllers required to coordinate actions between ROS 2 Control and MoveIt 2. You do not need to configure these manually; simply click the automatic generation button in each section, and the assistant will create the necessary configuration files for you.

### Perception, Launch Files, and Author Information

The configuration work is essentially complete:

* **Perception**: Since this basic setup does not use any 3D sensors (like depth cameras or LiDAR), you can completely skip this section.
* **Launch Files**: Keep all the default launch files selected for generation.
* **Author Information**: Fill out the required name and email fields to finalize the package metadata.

## 2.11 Generating the Configuration Package

Once everything else is completed, you are ready to save and export your new configuration package:

1. Browse to your workspace source directory (`~/your_ws/src/`).
2. Set the package name (following the convention `your_robot_config`).
3. Click **Generate Package**.

After the generation finishes, you can close the assistant. The new package folder will now appear inside your workspace source tree, ready to be built with `colcon build`.


