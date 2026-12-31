# 04 LiDAR Visualization in RViz2

## Purpose
Document the observed end-to-end visualization of a nuScenes LiDAR sweep through the RoboSense-Fusion ROS 2 pipeline. This is an implementation record, not a claim that all integration or validation tests have passed.

## Pipeline
nuScenes `.pcd.bin` sweep → LiDAR binary reader → PointCloud2 converter → `lidar_publisher` → `/points` → RViz2 PointCloud2 display.

## Observed ROS 2 interface
- Node: `lidar_publisher`
- Topic: `/points`
- Message type: `sensor_msgs/msg/PointCloud2`
- Frame ID: `lidar_link`
- Publisher QoS: `BEST_EFFORT`, `VOLATILE`
- Example cloud: `height=1`, `width=34752`, `point_step=20`, `row_step=695040`, `is_bigendian=false`, `is_dense=true` (reported, not independently validated)
- Fields: `x` FLOAT32 offset 0, `y` FLOAT32 offset 4, `z` FLOAT32 offset 8, `intensity` UINT8 offset 12, `ring` UINT8 offset 13, `time` FLOAT32 offset 16.
- Layout check: 34752 × 20 = 695040 bytes.

## Reproduce the visualization
From the workspace root, with ROS 2 Humble installed:

```bash
source /opt/ros/humble/setup.bash
source ~/RoboSense-Fusion/install/setup.bash
ros2 run robosense_lidar robosense_lidar_node --ros-args -p file_path:=/home/rahul/RoboSense-Fusion/data/nuscenes/sweeps/LIDAR_TOP/n008-2018-08-01-15-16-36-0400__LIDAR_TOP__1533151603597909.pcd.bin
```

In another terminal:

```bash
source /opt/ros/humble/setup.bash
rviz2
```

In RViz2, add a **PointCloud2** display and set:
- Topic: `/points`
- Reliability: **Best Effort**
- Durability: **Volatile**
- Style: **Points**, size: **3 pixels**
- Position Transformer: **XYZ**
- Color Transformer: **Intensity**, channel: `intensity`
- Fixed Frame used during demonstration: `lidar_link`

## Evidence from observed session
- `ros2 topic info /points -v` showed one publisher named `lidar_publisher`.
- `ros2 topic echo /points --once` returned a populated cloud with 34,752 points.
- `ros2 topic hz /points` showed approximately 0.8–1.0 Hz during observation, with occasional intervals near 3 seconds.
- RViz2 screenshot showed **PointCloud2 Status: OK**, **Transform: OK**, 34,752 points from one message, and an intensity-colored cloud.

## Known issue and limitations
- RViz2 **Global Status: Warn** remained: `No tf data. Actual error: Frame [lidar_link] does not exist`. The PointCloud2 display nevertheless showed points and reported Transform OK. The global TF warning is **unresolved**, not a visualization failure.
- No static transform should be invented without defining the real coordinate-frame relationship. For a standalone cloud, inspect TF configuration and decide whether a frame publisher is required.
- Point coordinate accuracy, timestamp semantics, calibration, performance stability, and saved `.rviz` configuration were **not verified** in this session.

## Follow-up
1. Save RViz2 configuration to `config/rviz/lidar_visualization.rviz` and test loading it with `rviz2 -d config/rviz/lidar_visualization.rviz`.
2. Investigate the global TF warning.
3. Measure publisher timing over a longer interval if stable frequency is required.
4. Record integration verification in `doc/verification/02_lidar_verification_results.md` without replacing existing test history.

## References
- ROS 2 Humble RViz User Guide: https://docs.ros.org/en/humble/Tutorials/Intermediate/RViz/RViz-User-Guide/RViz-User-Guide.html
- ROS 2 Humble QoS settings: https://docs.ros.org/en/humble/Concepts/Intermediate/About-Quality-of-Service-Settings.html

