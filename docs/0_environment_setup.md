# Part 0: Environment Setup

This guide covers setting up the environment, installing ROS 2 Humble/MoveIt 2 packages, and preparing the workspace.

---

## ROS 2 Installation

Follow the official [ROS 2 Humble Debian Package Installation](https://docs.ros.org/en/humble/Installation/Ubuntu-Install-Debs.html) guide.

### Terminal Sourcing Tip
Instead of using automated terminal scripts, open your `~/.bashrc` file manually with a text editor to add your setup lines. This keeps your environment clean and easy to track.

To enable environment sourcing and build tool autocomplete, append these lines to the end of your `~/.bashrc`:

```bash
# ROS 2 Environment
source /opt/ros/humble/setup.bash

# Colcon Autocomplete
source /usr/share/colcon_argcomplete/hook/colcon-argcomplete.bash
```



## MoveIt 2 installation

Follow the official guide to install the binary packages: [MoveIt 2 Binary Installation](https://moveit.ai/install-moveit2/binary/).

Remember to add this line to your `~/.bashrc`:

```bash
export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp
```

## Workspace Setup

Create a workspace directory. Inside the `src` folder, initialize these three core ROS 2 packages:

* **`your_robot_description`**: Contains the URDF/XACRO models and visual assets.
* **`your_robot_bringup`**: Contains launch files and top-level system configurations.
* **`your_robot_commander`**: Contains high-level control nodes.

### Optional & Future Packages
* **`your_robot_interface`**: Create this only if your project requires custom ROS 2 messages, services, or actions.
* **MoveIt Config Package**: The configuration package will be generated later once the `your_robot_description` package is ready.

> **Important:** Always run `colcon build` from your workspace root directory after making changes to your packages to apply the updates.

Once the workspace is initialized, you can begin developing the robot's URDF model within the `your_robot_description` package.