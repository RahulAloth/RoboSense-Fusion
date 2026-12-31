# RoboSense-Fusion

A multi-sensor perception platform built on ROS 2, written in C++17.

![First LiDAR point cloud](doc/image/Lidar_first_point_cloud.png)

## 🚀 Project Aim

RoboSense-Fusion is a multi-sensor perception platform that uses ROS 2 as middleware. Its output can feed various fusion algorithms. It can run from recorded data (data-driven) or be connected directly to sensors. This project follows a data-driven development approach.

**Target environment:** Ubuntu 22.04 · ROS 2 Humble · C++17

## 🏁 Milestones

| Milestone | Description | Status |
|---|---|---|
| 1 | LiDAR `PointCloud2` pipeline | ✅ Achieved, November 2026 |

## 📦 Dataset Preparation (Phase 0)

### Downloads

| Dataset | Source | Approx. archive size | Contents |
|---|---|---:|---|
| nuScenes v1.0-mini | [nuScenes downloads](https://www.nuscenes.org/download) | 3.88 GB | 10 scenes with LiDAR, radar, cameras, calibration, ego poses and 3D annotations |
| nuScenes CAN bus expansion | [nuScenes downloads](https://www.nuscenes.org/download) | 0.73 GB | IMU, pose, steering, wheel speed and other vehicle signals |

Archive sizes are as listed on the download page.

> **Progress note:** The mini download command has been selected and the CAN bus expansion identified on the official download page. Completed downloads, extraction and file integrity have **not yet been verified** in this repository.

### Download and Extraction

```bash
mkdir -p ~/RoboSense-Fusion/data/nuscenes
cd ~/RoboSense-Fusion/data/nuscenes
wget https://www.nuscenes.org/data/v1.0-mini.tgz
tar -xzf v1.0-mini.tgz
```

Then download the **CAN bus expansion pack** from the [official download page](https://www.nuscenes.org/download) (choose a regional link). Extract it so that `can_bus/` sits alongside `v1.0-mini/`, `samples/` and `sweeps/`. See the [CAN bus tutorial](https://www.nuscenes.org/tutorials/can_bus_tutorial.html).

Expected layout:

```text
RoboSense-Fusion/
└── data/
    └── nuscenes/
        ├── v1.0-mini/
        ├── samples/
        ├── sweeps/
        ├── maps/
        └── can_bus/
```

> ⚠️ Do **not** commit datasets or archives to Git. Add `data/` to `.gitignore`.

### Basic Verification (To Do)

```bash
cd ~/RoboSense-Fusion/data/nuscenes
ls -ld v1.0-mini samples sweeps can_bus
ls v1.0-mini/scene.json
find can_bus -type f | head
```

After installing `nuscenes-devkit`, verify that the mini dataset loads, then list the available scenes and CAN messages. Check CAN signal availability per scene; do not assume every field is present.

## 🗺️ Next Milestone (Not Yet Implemented)

1. Create the ROS 2 Humble workspace and Python dataset player.
2. Replay the dataset as ROS 2 messages:

   | Data | Message type |
   |---|---|
   | LiDAR, radar | `sensor_msgs/msg/PointCloud2` |
   | Cameras | `sensor_msgs/msg/Image` + `CameraInfo` |
   | Vehicle signals | Appropriate standard messages |
   | Ground truth | `visualization_msgs/msg/MarkerArray` |

3. Publish `/clock` and TF transforms with consistent dataset timestamps.
4. Provide an RViz2 configuration and verify sensor alignment and playback.
5. Keep IMU-based ego-motion fusion for a later phase. Available IMU messages can be published during dataset-player development.

## 📚 Sources and Attribution

- [nuScenes official site and downloads](https://www.nuscenes.org/download)
- [nuScenes devkit](https://github.com/nutonomy/nuscenes-devkit)
- [nuScenes CAN bus tutorial](https://www.nuscenes.org/tutorials/can_bus_tutorial.html)
- [nuScenes CAN bus field documentation](https://github.com/nutonomy/nuscenes-devkit/blob/master/python-sdk/nuscenes/can_bus/README.md)
- Caesar, H. et al. (2020), **nuScenes: A multimodal dataset for autonomous driving**, CVPR. [Paper](https://arxiv.org/abs/1903.11027). Cite this work when publishing results based on nuScenes.

Review the dataset's license and terms of use before redistribution or commercial use. Dataset files are not included in this repository.