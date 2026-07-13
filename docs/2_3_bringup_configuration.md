# Part 3: Bringup Configuration

We can now work on a bringup package, whose purpose is to initialize the simulation smoothly with all that is needed.

### Package Generation

Create a new package in your workspace called `your_robot_bringup` containing a `launch` and a `config` folder.

Remember to update your `CMakeLists.txt` file to install the newly created directories. This ensures that the configuration and launch files are correctly deployed to the workspace installation folder.

### Isolating Configuration Files

To avoid future issues, we are not going to use the files directly from the configuration package. This decouples our configuration, ensuring that if files are modified in the configuration package later on, it won't break the stability of the bringup setup.

1. Locate the `ros2_controllers.yaml` file inside the `config/` folder of your MoveIt configuration package.
2. Copy it into the `config/` folder of your new `your_robot_bringup` package.
3. Locate the `your_robot.ros2_control.xacro` file inside the `config/` folder of your MoveIt configuration package.
4. Copy it into the `urdf/` folder of your new `your_robot_description` package.

This structure allows your main description package to house all physical and hardware interface properties together.

Remember to add the Xacro include statement inside your main head file in the description package. This links the newly copied `your_robot.ros2_control.xacro` configurations back into your central robot model definition.

### Adaptation of the `ros2_control` file

Open the newly copied `your_robot.ros2_control.xacro` file and remove the outer Xacro macro definition wrapping the contents, along with any internal Xacro properties. The file should only contain the raw `<ros2_control>` block.

Inside your `your_robot.ros2_control.xacro` file, locate any parameters defining initial joint states. Since we have decoupled the files from the main configuration directory, modify all initial position values to a default of `0.0` for simplicity:

```xml
<state_interface name="position">
  <param name="initial_value">0.0</param>
</state_interface>
```

Also, change the name parameter at the beginning of the `<ros2_control>`:

```xml
<ros2_control name="example" type="system">
```

### Writing the Launch File

We can now start writing the core bringup launcher. Add a new file named `your_robot.launch.xml` inside the `launch/` folder of your bringup package.

The structure and initialization process follow a similar pattern to other launch configurations you have built, so you can safely use the main launch file from your description package as a baseline to start building upon.

### Adapting the Description Launch File

Using the launch file from your description package as a base, perform the following modifications to adapt it for the bringup pipeline:

1. **Keep the URDF Path**: Leave the robot description and URDF Xacro path resolution logic untouched, as it points to the exact same asset file.
2. **Remove the Joint State Publisher**: Remove the `joint_state_publisher` or `joint_state_publisher_gui` node entirely. This responsibility will now be handled by the hardware interface controller we are going to add.
3. **Add the Controller Manager**: Add the `ros2_control_node` executable right after your `robot_state_publisher` node definition. In ROS 2 Humble, you must explicitly remap the node's local reference to the global `/robot_description` topic for the controller manager to initialize correctly:

```xml
<node pkg="controller_manager" exec="ros2_control_node">
    <param from="$(find-pkg-share your_robot_bringup)/config/ros2_controllers.yaml" />
    <remap from="~/robot_description" to="/robot_description" /> 
</node>
```


### Spawning the Controllers

Now it is time to initialize the actual controller nodes. Use the `spawner` tool from the `controller_manager` package to load and start the joint state broadcaster along with your specific robot components trajectory controllers: you can see their names in the `ros2_controllers.yaml` file.

In our case:

```xml
<node pkg="controller_manager" exec="spawner" args="joint_state_broadcaster" />
<node pkg="controller_manager" exec="spawner" args="arm_controller" />
<node pkg="controller_manager" exec="spawner" args="gripper_controller" />
```

The last step required to complete your unified bringup setup is to embed the MoveIt 2 motion planning pipeline. Add the following inclusion tag to your file to launch the default `move_group` node from your configuration package:

```xml
<include file="$(find-pkg-share your_robot_config)/launch/move_group.launch.py" />
```

### Updating Package Dependencies

The launch configurations are complete. To ensure everything resolves during runtime, update your `package.xml` file inside the bringup package to include these essential execution dependencies:

```xml
<exec_depend>your_robot_description</exec_depend>
<exec_depend>your_robot_config</exec_depend>
<exec_depend>robot_state_publisher</exec_depend>
<exec_depend>controller_manager</exec_depend>
<exec_depend>rviz2</exec_depend>
```

After appending these tags, save your file and run a workspace build to compile the package.

### Customizing and Saving the RViz2 Workspace

> ⚠️ **Notice:** If you run RViz2 using the default configuration carried over from your description package, you will notice that the **Motion Planning** display option is completely missing.
> 
> To fix this and preserve your environment layout:
> 
> 1. With RViz2 running, navigate to the **Displays** panel on the left.
> 2. Click **Add**, scroll through the list, select **Motion Planning**, and click **OK**.
> 3. Arrange your windows, panels, and target markers to your preference.
> 4. Go to **File -> Save Config As** in the top menu bar.
> 5. Save the new profile inside the `config/` directory of your bringup package (e.g., as `bringup.rviz`).
> 6. Update your `your_robot.launch.xml` file to point its RViz parameter paths to this newly generated configuration file so it loads automatically on the next launch.
