# Part 1: Robot Description & URDF

First, update the package structure by adding the required directories and removing the default source folders:
* **Add**: `urdf/`, `rviz/`, and `launch/` folders.
* **Remove**: The default `include/` and `src/` folders.

Here is what we are going to use each directory for:

* **`urdf/`**: Stores all XML/XACRO description files.
* **`rviz/`**: Holds saved RViz visualization configurations.
* **`launch/`**: Houses the launch files used to spin up simulations and nodes.

Second, modify the `CMakeLists.txt` file to install these asset directories to the share directory so ROS 2 can locate them at runtime:

```cmake
install(
  DIRECTORY launch rviz urdf
  DESTINATION share/${PROJECT_NAME}
)
```

Remember to source your environment. After building for the first time, use:

```bash
source ~/your_ws/install/setup.bash
```

## URDF Structure

The URDF (Unified Robot Description Format) is an XML file used to describe a robot. While a CAD model shows exactly what a robot looks like, the URDF focuses on kinematics and movement—it defines what the robot can do rather than its exact aesthetic details.

This section covers the foundational concepts. For advanced configurations and specifications, refer to the [Official URDF Documentation](https://wiki.ros.org/urdf).

To keep the project modular and organized, we will use XACRO (XML Macros) to split the robot description into separate files. 

Create the following files inside your `urdf/` directory:

* **`common_properties.xacro`**: Stores shared constants like materials, colors, and macro definitions.
* **`robot.urdf.xacro`**: The main top-level file that aggregates and connects all pieces.
* **Component sub-files**: You can create as many component files as your robot requires. For this guide, we will use two—one for the **arm** and one for the **gripper**—saved as `arm.xacro` and `gripper.xacro`.

*Note: The hardware interface configuration (`.ros2_control.xacro`) will be introduced later during the bringup section.*

### General Setup

Each XACRO file must be wrapped inside the root robot tags:

```xml
<?xml version="1.0"?>
<robot xmlns:xacro="http://www.ros.org/wiki/xacro">
    <!-- ... -->
</robot>
```

However, only the main top-level file (`robot.urdf.xacro`) needs to declare the robot's name attribute:

```xml
<?xml version="1.0"?>
<robot name="robotic_arm" xmlns:xacro="http://www.ros.org/wiki/xacro">
    <!-- ... -->
</robot>
```

## Critical Engineering Note: DH vs URDF Is Not a 1:1 Translation

If your robot is designed from a Denavit-Hartenberg (DH) table, do **not** try to copy DH rows directly into URDF `<origin>` and `<axis>` values as a literal one-to-one mapping.

Why this matters:

* In DH, the variable transform (joint rotation/translation) is defined inside a specific chained convention.
* In URDF, each joint defines a parent-to-child fixed transform (`<origin>`) plus a local motion axis (`<axis>`) applied at runtime.
* Treating them as equivalent without reconstructing real link frames usually creates offset errors, wrong joint axes, and a broken kinematic chain.

Recommended workflow (industry practice):

1. Use DH as a **design reference**, not as direct XML values.
2. Build URDF from the **physical assembly frames** (where each real joint axis is, and where each child link frame is mounted).
3. Verify every joint axis orientation in RViz with TF enabled.
4. Let ROS/MoveIt parse the resulting URDF tree; do not write custom IK only to "convert" DH to URDF.

In short: URDF must describe the robot **as built**. Once the geometry and joint frames are correct, the ROS kinematics stack can work on the correct tree automatically.

## Common Properties

This file defines reusable elements such as material colors or mathematical constants (like radians) to avoid duplicating values across your files:

```xml
<material name="grey">
    <color rgba="0.5 0.5 0.5 1" />
</material>

<xacro:property name="deg90" value="${pi/2}" />
```

## Robotic Components

A URDF model relies on two primary elements: **links** and **joints**. 
* **Links** represent the structural, physical parts of the robot.
* **Joints** connect these links together and define how they can move relative to one another.

### Links

Here is a basic link definition:

```xml
<link name="base_link">
    <visual>
        <geometry>
            <cylinder radius="0.24" length="0.03" />
        </geometry>
        <origin xyz="0 0 0.015" rpy="0 0 0" />
        <material name="grey" />
    </visual>
    <collision>
        <geometry>
            <cylinder radius="0.24" length="0.03" />
        </geometry>
        <origin xyz="0 0 0.015" rpy="0 0 0" />
    </collision>
</link>
```

A standard link includes two primary geometry tags:

* **`<visual>`**: Controls how the robot appears in visualization software like RViz (handles geometry shapes, CAD meshes, and materials).
* **`<collision>`**: Defines the simplified physical boundaries used by physics engines and MoveIt 2 to calculate contact and prevent self-collisions.

For real simulation and hardware-oriented workflows, a link should also include:

* **`<inertial>`**: Defines mass, center of mass, and inertia tensor. Without this block, the model is only suitable for basic visualization and can fail in physics-based tools and dynamic computations.

Within these blocks, you will find the following core properties:

* **`<geometry>`**: Defines the shape of the component. In the example above, a standard URDF `<cylinder>` is used, but this can also reference custom CAD meshes.
* **`<origin>`**: Sets the spatial offset (`xyz`) and rotational orientation (`rpy` for Roll-Pitch-Yaw) of the geometry relative to the link's origin. This must be adjusted carefully based on where your link geometry lies in reference to its parent joint.
* **`<material>`**: Assigns a visual color or texture (which can be referenced from your `common_properties.xacro` file).

### Inertial Is Mandatory Beyond Visualization

If you plan to use Gazebo (or any physics-based simulator), model-based control, or dynamic calculations, every moving link must have realistic inertial properties.

At minimum, define:

* total mass
* center of mass pose
* inertia tensor components (`ixx`, `iyy`, `izz`, `ixy`, `ixz`, `iyz`)

Example:

```xml
<link name="shoulder_link">
    <visual>
        <geometry>
            <box size="0.03 0.03 0.1" />
        </geometry>
        <origin xyz="0.08 0 0.05" rpy="0 0 0" />
        <material name="blue" />
    </visual>

    <collision>
        <geometry>
            <box size="0.03 0.03 0.1" />
        </geometry>
        <origin xyz="0.08 0 0.05" rpy="0 0 0" />
    </collision>

    <inertial>
        <origin xyz="0.08 0 0.05" rpy="0 0 0" />
        <mass value="0.45" />
        <inertia ixx="0.0005" ixy="0.0" ixz="0.0"
                 iyy="0.0007" iyz="0.0"
                 izz="0.0006" />
    </inertial>
</link>
```

> ⚠️ **Important:** Placeholder values are acceptable only for early tests. Before deployment, replace them with values from CAD, measurements, or manufacturer data.

> **Tip:** The collision geometry is often slightly larger than the visual mesh to accommodate physical imperfections. For simplicity, this guide keeps them identical.

The root link of the robot should always be named `base_link`. This signals to the ROS environment that this link serves as the foundational reference frame for the entire coordinate tree, meaning all subsequent joints and links branch off from it.

Notice that the geometry origin in the `base_link` example is slightly shifted upward on the Z-axis (`xyz="0 0 0.015"`). Because the default root origin of the world rests at `0 0 0`, placing a flat cylinder exactly at zero without this offset would split it across the ground plane, causing half of the robot's base to clip underneath the floor.

To define a joint, we need a second link to connect to. For this example, we will use a `shoulder_link`:

```xml
<link name="shoulder_link">
    <visual>
        <geometry>
            <box size="0.03 0.03 0.1" />
        </geometry>
        <origin xyz="0.08 0 0.05" rpy="0 0 0" />
        <material name="blue" />
    </visual>
    <collision>
        <geometry>
            <box size="0.03 0.03 0.1" />
        </geometry>
        <origin xyz="0.08 0 0.05" rpy="0 0 0" />
    </collision>
</link>
```

> **Crucial Coordinate Note:** It will become clearer once we visualize the robot, but notice how the geometry of the `shoulder_link` is shifted (`xyz="0.08 0 0.05"`).
> This is because a link's geometry origin is evaluated relative to its **parent joint**, not the previous link. Since our joint will be placed right at the top center of the base cylinder, the shoulder's box geometry is positioned directly with respect to that joint frame. Keep this chaining behavior in mind as you stack components.


### Joints

Once you have defined two links, you can connect them using a joint. Here is an example connecting our `base_link` and `shoulder_link`:

```xml
<joint name="joint1" type="revolute">
    <parent link="base_link" />
    <child link="shoulder_link" />
    <origin xyz="0 0 0.03" rpy="0 0 0" />
    <axis xyz="0 0 1" />
    <limit lower="-${deg90}" upper="${deg90}" effort="100" velocity="100" />
</joint>
```
Here is what each tag within the joint definition controls:

* **`type`**: Specifies the nature of the joint's movement. Common types include:
  * `"revolute"`: A rotational joint with specified angle boundaries (used in this example).
  * `"continuous"`: A continuous rotational joint with no upper or lower limits (like a wheel).
  * `"prismatic"`: A linear sliding joint that moves along a single axis (like a drawer).
  * `"fixed"`: A rigid connection where no relative motion between parent and child is permitted.
* **`<parent>`**: The existing link that serves as the anchor or reference point for this joint.
* **`<child>`**: The new link being attached. Its physical movement depends directly on how this joint moves relative to the parent.
* **`<origin>`**: Sets where the physical center of the joint is located and oriented relative to the parent link's coordinate frame. In this example, it sits exactly **0.03 meters** directly above the base link's center.
* **`<axis>`**: Defines the axis of rotation or translation using normalized coordinates `(x, y, z)`. Setting `xyz="0 0 1"` means the joint rotates purely around the local Z-axis (acting like a turntable).
* **`<limit>`**: Enforces physical boundaries (mandatory for `revolute` and `prismatic` joints):
  * `lower` / `upper`: The minimum and maximum constraints defined in radians for rotational joints or meters for linear ones.
  * `effort`: The maximum force or torque capacity allowed for the joint.
  * `velocity`: The maximum allowable joint speed.


With these concepts understood, you can now construct your own URDF file by continuously chaining links and joints together. Every new part you add follows this precise cycle: define a link, create a joint to attach it to an existing link, and position its geometry based on that joint's origin.

## Top-Level XACRO Setup

Now it is time to connect your main robot description file to your common properties and individual component sub-files. To merge these separate configurations into your main top-level file, use the `<xacro:include>` tag:

```xml
<xacro:include filename="common_properties.xacro" />
<xacro:include filename="arm.xacro" />
```
> 💡 **Note:** Connecting the separate components together (like mounting the gripper to the end of the arm) is slightly more involved. To keep things clean, we will handle those final structural connections later, once we have verified that the individual files compile and load correctly.

## Launch File and RViz

To verify your URDF configuration, we will visualize the robot inside **RViz** (ROS Visualization).

>**RViz vs. Gazebo:**
> RViz is a visualizer, not a physics simulator like Gazebo. It shows exactly what the robot *thinks* it is doing based on joint frames and transforms, rather than simulating physical forces like gravity or collisions.
>
>This also means a model can look correct in RViz while still being unusable in physics simulation if inertial data is missing or unrealistic.

To prepare the launch file, create a file named `display.launch.xml` inside your package's `launch/` directory:

```xml
<launch>
    <let name="urdf_path"
        value="$(find-pkg-share your_robot_description)/urdf/robot.urdf.xacro" />

    <node pkg="robot_state_publisher" exec="robot_state_publisher">
        <param name="robot_description"
            value="$(command 'xacro $(var urdf_path)')" />
    </node>

    <node pkg="joint_state_publisher_gui" exec="joint_state_publisher_gui" />

    <node pkg="rviz2" exec="rviz2" output="screen"/>
</launch>
```

Here is what each component in the launch file does:

* **`<let name="urdf_path" ... />`**: A convenience variable that stores the absolute path to your main XACRO file. Make sure to replace `your_robot_description` and `robot.urdf.xacro` with your actual package name and top-level file name.
* **`robot_state_publisher`**: This node parses your XACRO file into a raw URDF string, reads the current joint positions, and constantly calculates and broadcasts the 3D coordinate transforms (`/tf`) for every link in the robot tree.
* **`joint_state_publisher_gui`**: Spawns a small window with interactive sliders for every non-fixed joint. Moving a slider simulates physical joint movement, publishing joint position data (`/joint_states`) that other nodes can read.
* **`rviz2`**: Launches the ROS 2 visualization environment so you can view your robot's structural geometry, axes, and motion updates in real time.

Once your files are configured correctly, build your workspace and execute the following command to spin up RViz:

```bash
ros2 launch your_robot_description display.launch.xml
```

### Configuring RViz

When RViz opens for the first time, the display grid will likely be blank and show errors. Follow these steps to configure your visualization:

1. **Set the Fixed Frame**: On the left panel under **Displays**, locate the **Global Options** section. Change the **Fixed Frame** field from `map` to `base_link`. The status errors should immediately clear out.

2. **Add the Robot Model**: Click the **Add** button at the bottom left of the panel. In the popup window, expand `rviz_default_plugins`, select **RobotModel**, and click **OK**. You will now see a new `RobotModel` entry appear in your Displays list.

3. **Set the Description Topic**: Expand the newly added **RobotModel** dropdown section in the Displays panel. Locate the **Description Topic** field and change it to `/robot_description`. Your robot's 3D model will now render perfectly in the center of the grid.

4. **Add the Coordinate Frames (TF)**: Click the **Add** button at the bottom left again. Under `rviz_default_plugins`, select **TF** and click **OK**. This will display the coordinate axes for each link and joint, allowing you to see exactly how your robot's frame tree is structured and moving.

By default, RViz only renders your robot's visual meshes. If you want to inspect your collision geometry instead:

1. Expand the **RobotModel** dropdown in the left panel.
2. Check the **Collision Enabled** box.
3. Uncheck the **Visual Enabled** box.

### Saving Your RViz Configuration

To avoid manually reconfiguring these panels every time you launch the visualization, you should save your setup:

1. In RViz, go to **File** > **Save Config As**.
2. Save the configuration file inside your `your_robot_description` package under the directory named `rviz/` (e.g., `rviz/urdf_config.rviz`).

Once saved, you can update your `display.launch.xml` file to automatically load this configuration on startup.

To do this, add a new variable near the top of your `display.launch.xml` file to track down your saved `.rviz` file:

```xml
<let name="rviz_config_path"
    value="$(find-pkg-share your_robot_description)/rviz/urdf_config.rviz" />
```

Finally, update your `rviz2` node declaration near the bottom of the launch file to include the `-d` argument. This tells RViz to load your custom setup automatically on startup:

```xml
<node pkg="rviz2" exec="rviz2" output="screen" args="-d $(var rviz_config_path)" />
```

## Linking Multiple Robot Components Together

When assembling a complex robot from separate modular files (such as combining a standalone arm and a gripper), you must explicitly define how their coordinate trees connect. To achieve this, follow this three-step structural workflow:

1. **Establish a Primary Reference**: Ensure that only one of your main component files defines the absolute root `base_link`. This file acts as the structural foundation for the entire assembly.
2. **Create an Attachment Interface**: In that foundational component, define a "virtual" or fake link (a frame with no physical visual or collision geometry) at the exact structural point where the next component should attach.
3. **Bind the Components in the Top-Level File**: Modify your top-level main XACRO file to declare a joint that bridges the two components together, using the attachment interface link as the `<parent>` and the new component's root link as the `<child>`.

### Example: Attaching a Gripper to the Arm

Let's look at how to attach a modular gripper assembly. Your gripper file defines its own root link, which acts as the physical mounting surface:

```xml
<link name="gripper_base_link">
    <visual>
        <geometry>
            <box size="0.2 0.06 0.02" />
        </geometry>
        <origin xyz="0 0 0.01" rpy="0 0 0" />
        <material name="dark_green" />
    </visual>
    <collision>
        <geometry>
            <box size="0.2 0.06 0.02" />
        </geometry>
        <origin xyz="0 0 0.01" rpy="0 0 0" />
    </collision>
</link>
```

To attach a new component, you only need to look at its root link (e.g., `gripper_base_link`). Inside your **base component**, you create a "fake" (virtual) frame and a joint to mark exactly where the mounting point sits:

```xml
<link name="tool_link"/>

<joint name="carriage_tool_joint" type="fixed">
    <parent link="carriage_link" />
    <child link="tool_link" />
    <origin xyz="0.3 0 0" rpy="${deg90} 0 ${deg90}" />
    <axis xyz="0 0 0" />
</joint>
```

> **Note:** The joint type here is set to `fixed` because this is a rigid mounting interface—the attachment point should not move independently of the arm.

### Connecting the Components

Now, let's actually bridge them together. Inside your top-level main XACRO file, ensure you have included your component file, then add a final `fixed` joint to connect your base component's tool frame to the new component's root link:

```xml
<joint name="gripper_base_joint" type="fixed">
    <parent link="tool_link" />
    <child link="gripper_base_link" />
    <origin xyz="0 0 0" rpy="0 0 0" />
</joint>
```

With this joint added, the structural chain is complete. You can now build your workspace and run your launch file to see both components properly attached and visualized together in RViz!

---

### Additional Features: Joint Mimicking

When working with components like grippers, you often have symmetrical parts (e.g., left and right fingers) that should move together. Instead of controlling them separately, you can use the `<mimic>` tag inside a joint definition to copy the movement of another joint:

```xml
<mimic joint="gripper_left_finger_joint" multiplier="-1.0" />
```


