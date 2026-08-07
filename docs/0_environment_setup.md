# Part 0: Environment Setup

This guide covers setting up the development environment, installing ROS 2 Jazzy, required robotics packages, MoveIt 2, and preparing the ROS 2 workspace.

---

## ROS 2 Installation

Follow the official **ROS 2 Jazzy Debian Package Installation** guide:

https://docs.ros.org/en/jazzy/Installation/Ubuntu-Install-Debs.html

### Terminal Sourcing Tip

Instead of relying on automatic terminal configuration, manually manage your ROS environment through `~/.bashrc`. This keeps the environment clean, explicit, and easier to debug.

Append the following lines to the end of your `~/.bashrc` file:

```bash
# ROS 2 Jazzy Environment
source /opt/ros/jazzy/setup.bash

# Colcon Autocomplete
source /usr/share/colcon_argcomplete/hook/colcon-argcomplete.bash
```

Reload the environment:

```
source ~/.bashrc
```

Verify the installation:

```
echo $ROS_DISTRO
```

Expected output:

```
jazzy
```

---

# **Required ROS 2 Robotics Packages**

Before installing MoveIt 2, install the packages required for robot description, visualization, simulation, and hardware control.

```
sudo apt update

sudo apt install \
ros-jazzy-xacro \
ros-jazzy-robot-state-publisher \
ros-jazzy-joint-state-publisher \
ros-jazzy-rviz2 \
ros-jazzy-ros2-control \
ros-jazzy-ros2-controllers \
ros-jazzy-ros-gz \
python3-colcon-common-extensions
```

## **Package Overview**

### **`xacro`**

Macro language used to create complex and reusable URDF robot descriptions.

### **`robot-state-publisher`**

Publishes TF transformations based on the robot URDF and joint states.

### **`joint-state-publisher`**

Useful for testing robot models without physical hardware.

### **`rviz2`**

3D visualization and debugging environment for ROS 2.

### **`ros2_control`**

Hardware abstraction framework for controlling real robots and simulated systems.

### **`ros2-controllers`**

Collection of standard controllers for robot joints and actuators.

### **`ros-gz`**

ROS 2 Jazzy integration with Gazebo Harmonic.

### **`colcon-common-extensions`**

Build tools and utilities required for ROS 2 workspace development.

---

# **MoveIt 2 Installation**

Follow the official MoveIt 2 installation guide:

https://moveit.ai/install-moveit2/binary/

Install MoveIt 2 for ROS 2 Jazzy:

```
sudo apt install ros-jazzy-moveit
```

For improved DDS compatibility in complex robotic systems, install Cyclone DDS:

```
sudo apt install ros-jazzy-rmw-cyclonedds-cpp
```

Add the following line to `~/.bashrc`:

```
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
```

Reload the environment:

```
source ~/.bashrc
```

Verify MoveIt 2 installation:

```
ros2 run moveit_setup_assistant moveit_setup_assistant
```

If the MoveIt Setup Assistant GUI opens, the installation is complete.

---

# **Workspace Setup**

Create a ROS 2 workspace:

```
mkdir -p ~/robot_ws/src
cd ~/robot_ws
```

The workspace will contain the main robot software packages.

Inside the `src` folder create:

## **`your_robot_description`**

Contains:

- URDF/XACRO robot models
- meshes and visual assets
- robot physical parameters
- kinematic description

---

## **`your_robot_bringup`**

Contains:

- launch files
- system startup configuration
- simulation and hardware bringup logic

---

## **`your_robot_commander`**

Contains:

- high-level robot control nodes
- task execution logic
- MoveIt command interfaces

---

# **Optional Future Packages**

## **`your_robot_interface`**

Create only if the project requires custom:

- ROS 2 messages
- services
- actions

---

## **MoveIt Configuration Package**

Generated later using the MoveIt Setup Assistant after the robot description package is ready.

This package contains:

- robot semantic description (SRDF)
- planning groups
- kinematics configuration
- controllers configuration
- motion planning parameters

---

# **Building the Workspace**

Always build the workspace from its root directory:

```
cd ~/robot_ws
colcon build
```

After building, source the workspace:

```
source install/setup.bash
```

For convenience, add the workspace overlay to `.bashrc`:

```
source ~/robot_ws/install/setup.bash
```

The order in `.bashrc` should be:

```
# ROS 2 Jazzy
source /opt/ros/jazzy/setup.bash

# Workspace overlay
source ~/robot_ws/install/setup.bash
```

---

**Important:** After modifying ROS packages, always run `colcon build` from the workspace root and source the workspace again to apply changes.

---

Once the workspace is initialized, development can begin by creating the robot URDF model inside the `your_robot_description` package.