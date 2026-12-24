# RoboSense-Fusion

## Dataset preparation (Phase 0)

RoboSense-Fusion is a planned ROS 2 / C++17 multi-sensor perception project. The first milestone is **dataset replay through ROS 2 messages and visualization in RViz2**, before implementing perception algorithms.

**Target environment:** Ubuntu 24.04, ROS 2 Jazzy, C++17 core, Python dataset player.

### Dataset downloads

| Dataset | Source | Approximate archive size | Purpose |
|---|---|---:|---|
| nuScenes v1.0-mini | [Official nuScenes downloads](https://www.nuscenes.org/download) | 3.88 GB (download-page listing) | 10 scenes with LiDAR, radar, cameras, calibration, ego poses and 3D annotations |
| nuScenes CAN bus expansion | [Official nuScenes downloads](https://www.nuscenes.org/download) | 0.73 GB (download-page listing) | Additional IMU, pose, steering, wheel-speed and other vehicle signals |

**Progress note:** The mini download command was selected and the CAN bus expansion was identified on the official download page. Actual completed downloads, extraction and file integrity have **not yet been verified** in this repository.

### Download and extraction

```bash
mkdir -p ~/RoboSense-Fusion/data/nuscenes
cd ~/RoboSense-Fusion/data/nuscenes
wget https://www.nuscenes.org/data/v1.0-mini.tgz
tar -xzf v1.0-mini.tgz
```

Download the **CAN bus expansion pack** from the [official download page](https://www.nuscenes.org/download) (choose a regional download link). Extract the archive so the `can_bus/` directory sits alongside `v1.0-mini/`, `samples/` and `sweeps/` in the nuScenes root. The official tutorial describes this location: [CAN bus tutorial](https://www.nuscenes.org/tutorials/can_bus_tutorial.html).

Expected directory layout after extraction:

```text
RoboSense-Fusion/
  data/
    nuscenes/
      v1.0-mini/
      samples/
      sweeps/
      maps/
      can_bus/
```

Do **not** commit datasets or downloaded archives to Git. Add `data/` to `.gitignore`.

### Basic verification (to do)

```bash
cd ~/RoboSense-Fusion/data/nuscenes
ls -ld v1.0-mini samples sweeps can_bus
ls v1.0-mini/scene.json
find can_bus -type f | head
```

After installing `nuscenes-devkit`, verify that the mini dataset loads and list the available scenes and CAN messages. CAN signal availability should be checked per scene; do not assume every field is present.

### Next milestone (not yet implemented)

1. Create the ROS 2 Jazzy workspace and Python dataset player.
2. Replay LiDAR and radar as `sensor_msgs/msg/PointCloud2`, cameras as `sensor_msgs/msg/Image` plus `CameraInfo`, vehicle signals as appropriate standard messages, and ground truth as `visualization_msgs/msg/MarkerArray`.
3. Publish `/clock` and TF transforms with consistent dataset timestamps.
4. Provide an RViz2 configuration and verify sensor alignment and playback.
5. Keep IMU-based ego-motion fusion for a later phase; publishing available IMU messages can happen during dataset-player development.

### Sources and attribution

- [nuScenes official site and download page](https://www.nuscenes.org/download)
- [nuScenes devkit](https://github.com/nutonomy/nuscenes-devkit)
- [nuScenes CAN bus tutorial](https://www.nuscenes.org/tutorials/can_bus_tutorial.html)
- [nuScenes CAN bus field documentation](https://github.com/nutonomy/nuscenes-devkit/blob/master/python-sdk/nuscenes/can_bus/README.md)
- Caesar, H. et al. (2020), **nuScenes: A multimodal dataset for autonomous driving**, CVPR. [Paper](https://arxiv.org/abs/1903.11027). Cite this work when publishing results based on nuScenes.

Review the dataset's license and terms of use before redistribution or commercial use. Dataset files are not included in this repository.
