# A.R.I.S. — Robotics Software

ROS 2 development environment and software repository for the A.R.I.S. autonomous mobile robot.

This repository uses Docker to provide a consistent development environment for all team members. Rather than installing ROS 2 and its dependencies directly on each computer, developers use a shared Docker configuration.

This ensures that everyone develops using the same ROS 2 distribution, Ubuntu version, and software dependencies.

---

# Table of Contents

1. [Development Environment Overview](#development-environment-overview)
2. [Initial Computer Setup](#initial-computer-setup)
   - [Windows Requirements](#windows-requirements)
   - [1. Install WSL 2 and Ubuntu](#1-install-wsl-2-and-ubuntu)
   - [2. Install Docker Desktop](#2-install-docker-desktop)
   - [3. Install Visual Studio Code](#3-install-visual-studio-code)
   - [4. Install Git and GitHub CLI](#4-install-git-and-github-cli)
3. [Download the Repository](#download-the-repository)
4. [Configure Your Development Environment](#configure-your-development-environment)
5. [Building and Running Docker](#building-and-running-docker)
6. [Working in VS Code](#working-in-vs-code)
7. [ROS 2 Workspace Setup](#ros-2-workspace-setup)
8. [Running the Gazebo Simulation](#running-the-gazebo-simulation)
9. [BehaviorTree-to-Gazebo Live Bridge (`aris_link`)](#behaviortree-to-gazebo-live-bridge-aris_link)
10. [Daily Development Workflow](#daily-development-workflow)
11. [Git and Team Collaboration](#git-and-team-collaboration)
12. [Common Docker Commands](#common-docker-commands)
13. [Troubleshooting](#troubleshooting)

---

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
