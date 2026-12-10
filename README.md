# A.R.I.S. — Robotics Software

ROS 2 development environment and software repository for the A.R.I.S. autonomous mobile robot.

This repository uses Docker to provide a consistent development environment for all team members. Rather than installing ROS 2 and its dependencies directly on each computer, developers use a shared Docker configuration.

This ensures that everyone develops using the same ROS 2 distribution, Ubuntu version, and software dependencies.

---

# Table of Contents

1. [Development Environment Overview](#overview)
2. [Initial Computer Setup](#setup)
   - [Windows Requirements](#windows)
   - [1. Install WSL 2 and Ubuntu](#wsl)
   - [2. Install Docker Desktop](#docker-desktop)
   - [3. Install Visual Studio Code](#vscode)
   - [4. Install Git and GitHub CLI](#git)
3. [Download the Repository](#download)
4. [Configure Your Development Environment](#configure)
5. [Building and Running Docker](#build-docker)
6. [Working in VS Code](#working-vscode)
7. [ROS 2 Workspace Setup](#ros2-setup)
8. [Running the Gazebo Simulation](#gazebo)
9. [BehaviorTree-to-Gazebo Live Bridge (`aris_link`)](#bt-bridge)
10. [Daily Development Workflow](#daily-workflow)
11. [Git and Team Collaboration](#git-collaboration)
12. [Common Docker Commands](#docker-commands)
13. [Troubleshooting](#troubleshooting)

---

<a id="overview"></a>
# Development Environment Overview

The development environment consists of:

| Component | Purpose |
|---|---|
| Ubuntu 22.04 | Operating system inside Docker |
| ROS 2 Humble | Robotics middleware |
| Docker | Runs the development environment |
| Docker Compose | Manages the development container |
| VS Code | Code editor and development interface |
| Git | Version control |
| GitHub | Shared repository and team collaboration |

The Docker container provides all required ROS 2 dependencies and development tools.

The project repository is mounted directly into the container. This means that files edited inside Docker are automatically saved to your computer.

## Repository Structure

```text
A.R.I.S/
│
├── .devcontainer/
│   └── devcontainer.json
│
├── src/
│   ├── robot_description/
│   ├── robot_control/
│   ├── robot_navigation/
│   ├── aris_behavior_tree/
│   ├── aris_link/
│   └── ...
│
├── config/
│
├── documentation/
│
├── scripts/
│
├── Dockerfile
├── compose.yaml
├── .dockerignore
├── .gitignore
└── README.md
```

| Directory | Contents |
|---|---|
| `.devcontainer/` | VS Code Docker configuration |
| `src/` | ROS 2 packages and robot software |
| `config/` | Configuration files for sensors, motors, and navigation |
| `documentation/` | Technical documentation, diagrams, and instructions |
| `scripts/` | Utility and automation scripts |

---

<a id="setup"></a>
# Initial Computer Setup

Follow these instructions when setting up a new computer for the first time.

<a id="windows"></a>
## Windows Requirements

For Windows development, the following software is required:

- Windows 10 or 11 with WSL 2 support
- Ubuntu 22.04 or another compatible WSL 2 distribution
- Docker Desktop
- Visual Studio Code

You do NOT need to install ROS 2 directly on Windows or inside your Ubuntu WSL installation. ROS 2 is installed inside Docker.

<a id="wsl"></a>
## 1. Install WSL 2 and Ubuntu

Open PowerShell as Administrator.

Install WSL and Ubuntu 22.04:

```powershell
wsl --install -d Ubuntu-22.04
```

Restart your computer if prompted.

Open Ubuntu and create a Linux username and password.

Update WSL:

```powershell
wsl --update
```

Verify your installation:

```powershell
wsl -l -v
```

Make sure your Ubuntu distribution is running using WSL version 2.

If necessary:

```powershell
wsl --set-version Ubuntu-22.04 2
```

<a id="docker-desktop"></a>
## 2. Install Docker Desktop

Download Docker Desktop:

https://www.docker.com/products/docker-desktop/

Install Docker Desktop for Windows.

After installation:

1. Open Docker Desktop.
2. Navigate to Settings.
3. Under General, enable **Use the WSL 2 based engine**.
4. Navigate to Resources → WSL Integration.
5. Enable integration for your Ubuntu distribution.
6. Apply the changes.

Make sure Docker Desktop is running before proceeding.

Do not separately install Docker Engine inside Ubuntu.

<a id="vscode"></a>
## 3. Install Visual Studio Code

Download Visual Studio Code:

https://code.visualstudio.com/

Install the following extensions:

| Extension | Publisher |
|---|---|
| Dev Containers | Microsoft |
| WSL | Microsoft |

These extensions allow VS Code to connect to Ubuntu and directly edit files inside the Docker container.

<a id="git"></a>
## 4. Install Git and GitHub CLI

Open your Ubuntu terminal.

Update Ubuntu:

```bash
sudo apt update
```

Install Git:

```bash
sudo apt install git -y
```

Install GitHub CLI:

```bash
sudo apt install gh -y
```

Verify both installations:

```bash
git --version
gh --version
```

### Configure Git

Set your Git identity:

```bash
git config --global user.name "Your Name"

git config --global user.email "your-github-email@example.com"
```

Use the email associated with your GitHub account.

### Authenticate with GitHub

Run:

```bash
gh auth login
```

Select:

- GitHub.com
- HTTPS
- Yes, authenticate Git with your GitHub credentials
- Login with a web browser

Follow the browser instructions and authorize GitHub CLI.

Verify authentication:

```bash
gh auth status
```

You should now be authenticated with GitHub.

---

<a id="download"></a>
# Download the Repository

Once all required software is installed, download the A.R.I.S. repository.

Open your Ubuntu terminal.

Create a directory for your projects:

```bash
mkdir -p ~/ARIS

cd ~/ARIS
```

Clone the repository:

```bash
git clone [https://github.com/USERNAME/REPOSITORY.git](https://github.com/USERNAME/REPOSITORY.git)
```

Replace `USERNAME/REPOSITORY` with the actual GitHub repository address.

Navigate into the project:

```bash
cd REPOSITORY
```

Verify that the repository was downloaded:

```bash
ls -la
```

You should see the Dockerfile, Compose configuration, and project directories.

---

<a id="configure"></a>
# Configure Your Development Environment

The Docker configuration uses Linux user and group IDs to prevent file permission problems when working with files shared between Ubuntu and Docker.

Find your user and group IDs:

```bash
id -u

id -g
```

Create a `.env` file in the repository root:

```bash
nano .env
```

Enter your actual user and group IDs:

```text
LOCAL_UID=1000
LOCAL_GID=1000
```

Replace these values with the results of the commands above if they differ.

Save the file.

The `.env` file is local to your computer and should NOT be committed to GitHub.

Make sure `.env` is listed in `.gitignore`.

---

<a id="build-docker"></a>
# Building and Running Docker

Docker provides the complete ROS 2 development environment.

All commands in this section should be run from the repository root, outside the Docker container, unless otherwise specified.

## 1. Build the Docker image

The first time you download the repository, build the Docker image:

```bash
docker compose build
```

This will:

- Download the ROS 2 Humble Desktop Full base image.
- Install development dependencies.
- Configure the ROS 2 environment.
- Create the development user.
- Build the A.R.I.S. development image.

The initial build may take several minutes.

You only need to rebuild the image when the Dockerfile or installed dependencies change.

## 2. Start the Docker container

Start the development container:

```bash
docker compose up -d
```

The container will run in the background.

## 3. Enter the Docker container

To open an interactive terminal:

```bash
docker compose exec robot-dev bash
```

You are now working inside the Docker environment.

Verify the environment:

```bash
whoami

echo $ROS_DISTRO

pwd
```

Expected output:

```text
robot
humble
/workspace/aris
```

All project files are accessible from:

```text
/workspace/aris
```

## 4. Exit the Docker container

To leave the container terminal:

```bash
exit
```

This does NOT stop the container.

## 5. Stop the Docker container

When finished working:

```bash
docker compose down
```

This stops and removes the container.

Your source code and repository files are not deleted.

---

<a id="working-vscode"></a>
# Working in VS Code

VS Code can connect directly to the Docker container, allowing you to edit and run code without manually entering Docker commands.

From your Ubuntu terminal, navigate to the repository:

```bash
cd ~/ARIS/REPOSITORY
```

Open VS Code:

```bash
code .
```

Make sure VS Code is connected to WSL.

Press:

```text
Ctrl + Shift + P
```

Search for:

```text
Dev Containers: Reopen in Container
```

Select the command.

VS Code will build or start the Docker environment and connect to it.

The first connection may take a few minutes.

Once connected, open a new VS Code terminal.

You should automatically be inside:

```text
/workspace/aris
```

Verify:

```bash
whoami
```

Expected:

```text
robot
```

You can now edit, build, and execute ROS 2 software directly inside VS Code.

**Important:** VS Code may automatically start or stop the Docker Compose service when connecting or disconnecting. If the container is not running, you can always start it manually with `docker compose up -d`.

---

<a id="ros2-setup"></a>
# ROS 2 Workspace Setup

The ROS 2 workspace is located at:

```text
/workspace/aris
```

ROS 2 packages are stored inside:

```text
/workspace/aris/src
```

## Install ROS dependencies

After downloading new ROS 2 packages, install their dependencies:

```bash
rosdep update

rosdep install --from-paths src --ignore-src -r -y
```

This checks package.xml files and installs missing system dependencies.

## Build the ROS 2 workspace

From the workspace root:

```bash
colcon build
```

To build a specific package:

```bash
colcon build --packages-select PACKAGE_NAME
```

After building, source the workspace:

```bash
source install/setup.bash
```

The Docker environment automatically sources ROS 2 Humble when opening a Bash terminal. You must also source the workspace after building it in a new terminal.

## Run ROS 2 packages

List available packages:

```bash
ros2 pkg list
```

Run a node:

```bash
ros2 run PACKAGE_NAME EXECUTABLE_NAME
```

Launch a system:

```bash
ros2 launch PACKAGE_NAME LAUNCH_FILE.launch.py
```

---

<a id="gazebo"></a>
# Running the Gazebo Simulation

The `aris_demo` package contains the robot URDF (`urdf/robot.urdf.xacro`), CAD meshes (`meshes/`), and Gazebo launch configuration (`launch/gazebo.launch.py`) with a differential-drive controller bridged to `/cmd_vel` and `/odom`.

## 1. Prerequisites (GUI Display Support)

Gazebo requires GUI forwarding from Docker to your host screen:

- **Windows 11 (WSLg):** GUI apps work out of the box if WSL is up to date (`wsl --update` in PowerShell) and `DISPLAY` is forwarded in `compose.yaml`.
- **Windows 10:** Install and run an X server such as VcXsrv (with **Disable access control** checked) before starting the container.
- **Native Ubuntu:** Allow Docker access to your X session on the host before launching:
  ```bash
  xhost +local:docker
  ```

## 2. Build the Simulation Package

Enter the running Docker container:

```bash
docker compose exec robot-dev bash
# Note: if your container is named amr-dev, run: docker exec -it amr-dev bash
```

Inside `/workspace/aris`, build `aris_demo` with `--symlink-install` so edits to URDF or launch files take effect immediately without rebuilding:

```bash
cd /workspace/aris
colcon build --packages-select aris_demo --symlink-install
source install/setup.bash
```

*(If `colcon build` reports a `File exists` or missing symlink error from an earlier build, clear the cached folders first with `rm -rf build/aris_demo install/aris_demo` and re-run `colcon build`.)*

## 3. Launch Gazebo

Start the simulation inside the container:

```bash
ros2 launch aris_demo gazebo.launch.py
```

### Finding the Robot in Gazebo

Because the CAD assembly origin is offset from `(0, 0, 0)`, the robot spawns slightly off-center from the world origin:

1. Open the **Entity Tree** panel on the left side of the Gazebo window.
2. Right-click **`aris_robot`** and select **Move To** to snap the camera to the robot.
3. *(Optional)* Right-click **`aris_robot`** → **View → Collisions** to inspect the physics collision geometry.

## 4. Drive the Robot with Keyboard Teleop

Keep Gazebo running in your first terminal, then open a **second terminal** into the container:

```bash
docker compose exec robot-dev bash
```

If `teleop_twist_keyboard` is not yet installed in your container, install it:

```bash
sudo apt update && sudo apt install -y ros-$ROS_DISTRO-teleop-twist-keyboard
```

*(If running as `root` inside the container, omit `sudo`.)*

Source the workspace and start keyboard control:

```bash
source /workspace/aris/install/setup.bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard
```

### Teleop Controls

| Key | Action |
|---|---|
| `i` | Drive forward |
| `,` | Drive reverse |
| `j` | Rotate counter-clockwise (skid-steer left) |
| `l` | Rotate clockwise (skid-steer right) |
| `k` | Stop |
| `q` / `z` | Increase / decrease max linear and angular speed |

*(Keep the terminal running `teleop_twist_keyboard` focused so it captures your keystrokes.)*

## 5. Gazebo Troubleshooting

- **Gazebo window fails to open or crashes on launch:** Verify `echo $DISPLAY` is non-empty inside the container. If GPU hardware acceleration fails inside WSL2, launch with software rendering:
  ```bash
  LIBGL_ALWAYS_SOFTWARE=1 ros2 launch aris_demo gazebo.launch.py
  ```
- **Robot does not move when pressing teleop keys:** Confirm `/cmd_vel` is bridged by running `ros2 topic info /cmd_vel` in a container terminal—both a publisher (`teleop_twist_keyboard`) and subscriber (`ros_gz_bridge`) should appear.
- **Dirty `git status` after building:** Running `colcon build` updates local files in `build/`, `install/`, and `log/`. Always revert those folders (`git checkout -- build/ install/ log/`) before committing source changes in `src/`.

---

<a id="bt-bridge"></a>
# BehaviorTree-to-Gazebo Live Bridge (`aris_link`)

`bt_gazebo_bridge` links Groot2 behavior tree edits (`aris_simulation.xml`) directly to ROS 2 and Gazebo with automatic hot-reloading. Any new `<Action>` nodes or ports added in Groot2 are automatically registered as stub actions so you can test tree logic immediately without recompiling C++.

## 1. Prerequisites

- ROS 2 Humble (pre-installed in the Docker container)
- `behaviortree_cpp` (v4)
- `ament_index_cpp`
- Groot2 (for visual editing)

## 2. Build Instructions

Inside `/workspace/aris` in your Docker container, always build with `--symlink-install` so ROS 2 links directly to the source XML file in Git rather than a static copy:

```bash
cd /workspace/aris
colcon build --packages-select aris_behavior_tree aris_link --symlink-install
source install/setup.bash
```

## 3. Running the Bridge

Start the bridge node using the default `aris_simulation.xml` from `aris_behavior_tree`:
