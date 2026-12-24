# nuScenes LiDAR Sensor Data Analysis

## 1. Objective

Analyze the nuScenes LiDAR data format, measurement fields, timestamps, coordinate conventions, and memory requirements.

This document supports RoboSense-Fusion, a ROS 2-based perception system intended for eventual physical-sensor integration and HPC optimization.

## 2. Sensor Information

| Parameter | Value |
|---|---|
| Dataset | nuScenes mini |
| Sensor | LIDAR_TOP |
| Sensor type | 3D LiDAR |
| Data format | Binary point cloud |
| File extension | `.pcd.bin` |
| Storage directories | `samples/LIDAR_TOP`, `sweeps/LIDAR_TOP` |

## 3. Binary Data Structure

Each LiDAR point contains five 32-bit floating-point values.

| Field | Data type | Unit | Description |
|---|---|---|---|
| X | float32 | m | X coordinate |
| Y | float32 | m | Y coordinate |
| Z | float32 | m | Z coordinate |
| Intensity | float32 | Sensor-dependent | Return intensity |
| Ring | float32 | Index | LiDAR channel/ring identifier |

Each point occupies **5 x 4 = 20 bytes**. The `ring` value is stored as float32 but represents a discrete channel index.

## 4. Verified Dataset Observations

### 4.1 One decoded sweep

| Parameter | Observed value |
|---|---|
| Number of points | 34,752 |
| Values per point | 5 |
| Data type | float32 |
| Approximate file size | 679 KiB (695,040 bytes) |
| X minimum | -101.02658 m |
| X maximum | 86.04492 m |
| Y minimum | -97.28308 m |
| Y maximum | 84.23360 m |
| Z minimum | -10.430884 m |
| Z maximum | 15.868715 m |

These values describe one sweep, not universal sensor limits.

### 4.2 Full mini dataset: validated results

| Parameter | Result |
|---|---:|
| LiDAR binary files | 3,935 |
| Validated files | 3,935 |
| Failed files | 0 |
| Total LiDAR points | 136,627,168 |
| Total float32 values (calculated) | 683,135,840 |
| Total point payload (calculated) | 2,732,543,360 bytes (~2.73 GB) |
| Average points per sweep (calculated) | ~34,721 |
| Average point payload per sweep (calculated) | ~694,420 bytes (~678 KiB) |
| Binary validation warnings | 0 |

The mini dataset contains approximately ten separate ~20-second scenes; it is not one continuous recording. Exact scene duration can be calculated from scene-specific metadata.

## 5. Timestamp Information

Example filename:

`n008-2018-08-01-15-16-36-0400__LIDAR_TOP__1533151603597909.pcd.bin`

The filename includes a timestamp in microseconds. The acquisition timestamp should be taken from the corresponding `sample_data.json` record. All 3,935 file-name timestamps were checked against their metadata and matched.

The five-field binary point format does **not** include per-point timestamps. Sweep-level metadata validation does not establish timing for each individual laser return.

## 6. Coordinate Frames

LiDAR points are expressed in the LiDAR sensor frame. The required transform chain is:

1. LiDAR sensor frame to ego-vehicle frame using `calibrated_sensor.json`.
2. Ego-vehicle frame to global frame using `ego_pose.json`.

For column-vector coordinates, the combined transform is:

`T_global_lidar = T_global_ego @ T_ego_lidar`

nuScenes quaternion order is `[w, x, y, z]`. The calibration validator checked metadata references, finite translation values, quaternion normalization, rotation matrix orthogonality/determinant, and forward/inverse transform consistency for 3,935 records. This is a **mathematical consistency check**, not an independent measurement of physical calibration accuracy.

## 7. ROS 2 Interface Proposal

| Parameter | Proposal |
|---|---|
| Topic | `/sensors/lidar/points` |
| Message | `sensor_msgs/msg/PointCloud2` |
| Fields | `x`, `y`, `z`, `intensity`, `ring` |
| Header timestamp | Metadata acquisition time converted to ROS time |
| Header frame ID | LiDAR sensor frame, e.g. `lidar_top` |

ROS 2 message layout, timestamp behavior, and RViz2 display have not yet been validated.

## 8. Validation Results

### 8.1 Binary decoding of one sweep

- Decoded one LiDAR `.pcd.bin` file as five float32 values per point.
- Inspected point count and XYZ coordinate ranges.

### 8.2 Timestamp validation

Script: `scripts/validate_lidar_timestamps.py`

- Total records: **3,935**
- Validated: **3,935**
- Missing files: **0**
- Filename/metadata timestamp mismatches: **0**

**Result: PASS** for the implemented checks.

### 8.3 Calibration metadata validation

Script: `scripts/validate_calibration.py`

- Total records: **3,935**
- Validated: **3,935**
- Errors: **0**

Checks: calibration/ego-pose references, translation and quaternion validity, rotation orthogonality and determinant, and transform inverse consistency.

**Result: PASS** for metadata mathematical consistency.

### 8.4 Comprehensive binary structure and numerical validation

Script: `scripts/validate_lidar_binary.py`

- Total files: **3,935**
- Validated files: **3,935**
- Failed files: **0**
- Total points: **136,627,168**
- Warnings: **0**

Checks: file readability, nonempty payloads, 20-byte point alignment, finite float32 values, integer ring indices 0–31, and warning-level point-count/range checks.

**Result: PASS** for the implemented structural and numerical checks.

This does **not** establish authenticity against trusted original-file checksums, correctness of physical calibration, or per-point timing.

### 8.5 Pending validation

- Independent checksum verification, if trusted reference hashes become available.
- Per-point timing and motion compensation.
- ROS 2 message layout and timestamp behavior.
- RViz2 visualization.
- Cross-sensor synchronization.

## 9. Open Questions

- How can per-point acquisition times be reconstructed or estimated when absent from the point records?
- Which exact frame conventions should the ROS 2 TF tree expose?
- How should ego-motion compensation be implemented and tested?
- What is the relationship between keyframes and intermediate sweeps in the playback pipeline?
- How should LiDAR, radar, and camera timestamps be aligned?
- What queue depth and overflow policy meet the measured latency requirements?

## 10. Implementation Status

### Completed

- [x] Located LiDAR sweep files.
- [x] Decoded one binary sweep and inspected XYZ ranges.
- [x] Validated filename/metadata timestamps for 3,935 records.
- [x] Validated calibration and ego-pose metadata for 3,935 records.
- [x] Validated quaternion and transform mathematical consistency.
- [x] Validated binary structure across 3,935 files.
- [x] Checked finite values and ring indices across all 136,627,168 points.

### Pending

- [ ] Independently verify original-file checksums (if reference hashes are available).
- [ ] Implement ROS 2 C++ LiDAR publisher.
- [ ] Publish and inspect `PointCloud2` messages.
- [ ] Implement TF2 coordinate transformations.
- [ ] Visualize LiDAR measurements in RViz2.
- [ ] Implement multi-sensor synchronization.
- [ ] Evaluate motion compensation.
- [ ] Benchmark memory footprint, throughput, and end-to-end latency.

## 11. HPC Memory and Real-Time Processing Considerations

### 11.1 Raw LiDAR memory estimate

From the measured dataset averages:

- Average points per scan: ~34,721.
- Bytes per point: 20.
- Average raw scan payload: ~694,420 bytes (~678 KiB).
- At a nominal 20 Hz, average raw point throughput is ~13.9 MB/s (decimal MB), excluding transport and processing overhead.

These are **average payload estimates**, not peak-memory requirements.

### 11.2 Initial buffer proposal (not yet implemented)

Propose a **bounded five-scan ring buffer** as a starting point for development. At the observed average scan size this holds ~3.47 MB of point payload, representing five scan intervals (~250 ms at 20 Hz). Actual allocation must use measured maximum scan sizes plus appropriate headroom.

Buffer capacity does not imply acceptable processing latency. A nominal per-scan processing budget below 50 ms is a **proposed target**, not a measured result or guaranteed deadline.

### 11.3 Further memory consumers

The HPC budget must also include transformed/filtered clouds, clustering and segmentation scratch memory, ROS 2 middleware queues/copies, camera and radar buffers, inference tensors, and allocator overhead. Their sizes have **not yet been measured**.

### 11.4 Design and benchmarking plan

- Use bounded queues with a defined overflow/drop policy.
- Preallocate and reuse large scan buffers where practical.
- Measure worst-case scan size, peak RAM, allocation counts, CPU usage, throughput, and end-to-end latency.
- Compare baseline and optimized implementations using the same scene and playback conditions.
- Do not assume zero-copy delivery without verifying the chosen ROS 2 middleware and execution path.

## References

- [Official nuScenes dataset](https://www.nuscenes.org/nuscenes)
- [Official nuScenes data schema](https://github.com/nutonomy/nuscenes-devkit/blob/master/docs/schema_nuscenes.md)
- [nuScenes LiDAR binary format discussion](https://github.com/nutonomy/nuscenes-devkit/issues/17)
- [ROS 2 PointCloud2 message definition](https://docs.ros.org/en/ros2_packages/rolling/api/sensor_msgs/msg/PointCloud2.html)

Measured validation counts in this document were supplied from RoboSense-Fusion local validator output; they are not independent public dataset statistics.
