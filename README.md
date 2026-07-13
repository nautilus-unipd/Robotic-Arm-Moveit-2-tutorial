# WorkPipeline: Developing a MoveIt 2 Architecture Ready for Hardware Integration

This repository serves as a step-by-step guide to setting up and structuring a MoveIt 2 architecture within a ROS 2 environment. 

## Project Intent & Scope
The core focus of this guide is to teach you **how to design and implement the software foundation** yourself. 

> **Important** : The provided examples are for educational reference and architectural comparison only. Do NOT deploy them as-is.

The ultimate goal is to build a structured, modular software base that is fully prepared to interface with low-level controllers or middleware (like ros2_control) when transitioning to physical hardware.

> **Project-Specific Notice**: This architecture was designed around a specific robotic project, the Nautilus Robotic Arm. Adapting it to a different robot or setup will introduce significant changes to the system's final configuration and outcome.

## System Requirements

This architecture is built and verified using a specific environment configuration. To minimize compatibility issues, it is recommended to match the following stack:

| Component | Target Version |
| :--- | :--- |
| **Operating System** | Ubuntu 22.04 LTS (Jammy Jellyfish) |
| **ROS 2 Distribution** | Humble Hawksbill |
| **Motion Planning** | MoveIt 2 (Humble Releasee) |
| **Middleware / Control** | `ros2_control` & `ros2_controllers` |
| **Build System** | Colcon (with CMake / C++17 or newer) |

> 💡 **Compatibility Note:** If you are running a newer distribution (like Ubuntu 24.04 with ROS 2 Jazzy), you can still follow the structural logic of this guide, but expect differences in launch file syntax, dependency names, and API interfaces.


## Documentation & Theoretical Background
Here is a brief introduction to the theory of what we are going to do: [Click here to view the PDF document](docs/Theory.pdf)


## 🗺️ Navigation & Guides

Click on any section below to open the detailed documentation:

* **[Part 0: Environment Setup](./docs/0_environment_setup.md)** – Prepare the development environment, install all required packages and dependencies, and initialize the base workspace.

* **[Part 1: Robot description and Urdf](./docs/1_robot_description_and_urdf.md)** – Learn the structure of the URDF file and how to customize it for your specific robot configuration.
  
* **[Part 2.1: MoveIt Configuration](./docs/2_1_moveit_configuration.md)** – How to generate and configure your MoveIt 2 packages once the URDF is complete.

* **[Part 2.2: Configuration Overview](./docs/2_2_configuration_overview.md)** – Study and modify accordingly the files generated with the MoveIt configuration.

* **[Part 2.3: Bringup Configuration](./docs/2_3_bringup_configuration.md)** – Configure the main launch files to initialize hardware drivers or simulations alongside MoveIt 2.

* **[Part 3.1: MoveIt C++ Implementation](./docs/3_1_moveit_cpp_implementation.md)** – Develop a custom C++ application using the MoveIt 2 API to programmatically control the robotic arm.

* **[Part 3.2: MoveIt C++ Commander Class Implementation](./docs/3_2_moveit_cpp_commander.md)** – Build an object-oriented C++ abstraction class to streamline pose orchestration, trajectory planning, and state management.
