# RoboSense-Fusion

ROS2‑based Multi‑Sensor Perception Framework in Modern C++

RoboSense‑Fusion is a modular ROS2 perception engine written in Modern C++ (C++20). It targets indoor mobile robots operating in factory or warehouse environments and is designed to run both on a development PC and later on embedded SoCs such as NVIDIA Jetson, TI Jacinto, or NXP platforms.

The system provides a complete perception pipeline: radar, camera, vehicle dynamics, detection, tracking, and multi‑sensor fusion.

A modular ROS 2 / C++17 perception project for sensor-data integration and visualization.

## Project status

**Under development.** The current milestone focuses on a LiDAR point-cloud pipeline and RViz2 visualization. This is a prototype, not a production-ready perception stack.

## Current components

- **LiDAR data adapter:** Reads LiDAR point data from nuScenes binary sweeps.
- **PointCloud2 converter:** Converts point data to ROS 2 `sensor_msgs/msg/PointCloud2`.
- **LiDAR publisher:** Publishes point clouds to a ROS 2 topic (`/points` in the current setup).
- **RViz2 visualization:** Displays the published point cloud.
- **Unit tests:** Tests have been implemented for conversion and publishing components.

## Environment

- Ubuntu 22.04
- ROS 2 Humble
- C++17
- CMake / colcon
- RViz2

## Build

From the workspace root:

```bash
source /opt/ros/humble/setup.bash
colcon build --packages-select robosense_lidar
source install/setup.bash
```

## Test

```bash
colcon test --packages-select robosense_lidar
colcon test-result --verbose
```

## Visualization

Start the LiDAR publisher using the executable or launch file configured in your workspace. Then, in a separate terminal:

```bash
source /opt/ros/humble/setup.bash
source install/setup.bash
rviz2
```

In RViz2:

1. Set **Fixed Frame** to the frame ID used by the published cloud.
2. Add a **PointCloud2** display.
3. Set its topic to `/points` (or the configured topic).
4. Adjust point size and coloring as needed.

Check the active topic and its metadata with:

```bash
ros2 topic list
ros2 topic info /points
ros2 topic echo /points --once
```

> **Note:** The exact publisher launch command, input data path, and frame ID depend on your local configuration and are intentionally not assumed here.

## Documentation

The `doc/` directory contains detailed design, implementation, and verification notes:

- `doc/architecture/01_system_architecture.md`
- `doc/architecture/02_lidar_adapter_architecture.md`
- `doc/architecture/03_ros2_interface_design.md`
- `doc/implementation/02_pointcloud2_converter.md`
- `doc/implementation/03_lidar_publisher.md`
- `doc/verification/01_verification_strategy.md`
- `doc/verification/02_lidar_verification_results.md`

## Roadmap

- [x] LiDAR point-data conversion to PointCloud2
- [x] ROS 2 LiDAR publisher implementation
- [x] Component unit tests
- [ ] Complete and document end-to-end RViz2 visualization validation
- [ ] Integrate the pipeline into a coordinated application entry point
- [ ] Expand sensor adapters and perception capabilities
- [ ] End-to-end integration testing

## Scope

The project aims to keep sensor-specific input handling separate from common ROS 2 message interfaces so additional sensor sources can be integrated later.

## License

License not yet specified.
