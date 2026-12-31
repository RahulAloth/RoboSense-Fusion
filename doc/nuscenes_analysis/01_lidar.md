# nuScenes LiDAR Sensor Data Analysis

## 1. Objective

Analyze the nuScenes LiDAR data format, measurement fields, timestamps, coordinate conventions, and memory requirements.

This document supports RoboSense-Fusion, a ROS 2-based perception system intended for eventual physical-sensor integration and HPC optimization. **Validated observations**, **design decisions**, and **unverified proposals** are distinguished throughout.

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

Each source point contains five little-endian 32-bit floating-point values.

| Field | Source type | Unit | Description |
|---|---|---|---|
| X | float32 | m | X coordinate |
| Y | float32 | m | Y coordinate |
| Z | float32 | m | Z coordinate |
| Intensity | float32 | Sensor-dependent | Return intensity |
| Ring | float32 | Index | LiDAR channel/ring identifier |

Each source point occupies **5 x 4 = 20 bytes**. `ring` is stored as float32 but represents a discrete channel index. Source format and optimized ROS message format are separate concepts.

## 4. Verified Dataset Observations

### 4.1 One decoded sweep

| Parameter | Observed value |
|---|---:|
| Number of points | 34,752 |
| Values per point | 5 |
| Data type | float32 |
| File size | 695,040 bytes (~679 KiB) |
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

### 4.3 Full-dataset datatype evidence

Script: `scripts/validate_lidar_datatypes.py` (place the supplied validator at this location). Evidence: `lidar_datatype_evidence.json`.

| Field | Observed minimum | Observed maximum | Non-finite | Non-integer | Lossless UINT8? |
|---|---:|---:|---:|---:|---|
| X | -104.03880310058594 | 105.12046813964844 | 0 | 136,627,100 | No |
| Y | -105.20420837402344 | 104.7584457397461 | 0 | 136,627,100 | No |
| Z | -52.601654052734375 | 19.536699295043945 | 0 | 136,627,149 | No |
| Intensity | 0 | 255 | 0 | 0 | **Yes** |
| Ring | 0 | 31 | 0 | 0 | **Yes** |

- Total records: **3,935**; validated: **3,935**; total points: **136,627,168**; errors: **0**.
- Every observed intensity and ring value is an integer within the UINT8 range. Conversion to UINT8 preserves their **numerical values**, not their original float32 byte patterns.
- XYZ contains fractional and negative coordinates. Direct conversion to unsigned integers is not lossless.
- These results apply to the validated nuScenes files, **not automatically to future physical LiDARs**.

**Result: PASS** for the implemented datatype and numerical-range checks.

## 5. Timestamp Information

Example filename:

`n008-2018-08-01-15-16-36-0400__LIDAR_TOP__1533151603597909.pcd.bin`

The filename includes a timestamp in microseconds. The acquisition timestamp should be taken from the corresponding `sample_data.json` record. All 3,935 filename timestamps were checked against their metadata and matched.

The five-field binary point format does **not** include per-point timestamps. Sweep-level metadata validation does not establish timing for each individual laser return.

## 6. Coordinate Frames

LiDAR points are expressed in the LiDAR sensor frame. The required transform chain is:

1. LiDAR sensor frame to ego-vehicle frame using `calibrated_sensor.json`.
2. Ego-vehicle frame to global frame using `ego_pose.json`.

For column-vector coordinates:

`T_global_lidar = T_global_ego @ T_ego_lidar`

nuScenes quaternion order is `[w, x, y, z]`. The calibration validator checked metadata references, finite translation values, quaternion normalization, rotation matrix orthogonality/determinant, and forward/inverse transform consistency for 3,935 records. This is a **mathematical consistency check**, not an independent measurement of physical calibration accuracy.

## 7. ROS 2 Interface and Memory Layout

### 7.1 Interface

| Parameter | Proposal |
|---|---|
| Topic | `/sensors/lidar/points` |
| Message | `sensor_msgs/msg/PointCloud2` |
| Fields | `x`, `y`, `z`, `intensity`, `ring` |
| Header timestamp | Metadata acquisition time converted to ROS time |
| Header frame ID | LiDAR sensor frame, e.g. `lidar_top` |

Use ROS 2's existing generated message type; no custom `.msg` is needed for these fields. The sensor adapter populates the message. ROS 2 message layout, timestamp behavior, and RViz2 display have **not yet been validated**.

### 7.2 Reference layout: 20 bytes per point

| Field | Type | Offset | Bytes |
|---|---|---:|---:|
| x | FLOAT32 | 0 | 4 |
| y | FLOAT32 | 4 | 4 |
| z | FLOAT32 | 8 | 4 |
| intensity | FLOAT32 | 12 | 4 |
| ring | FLOAT32 | 16 | 4 |

This exactly matches the validated binary payload and is the **reference implementation**.

### 7.3 Optimized candidate: 16 bytes per point

| Field | Type | Offset | Bytes |
|---|---|---:|---:|
| x | FLOAT32 | 0 | 4 |
| y | FLOAT32 | 4 | 4 |
| z | FLOAT32 | 8 | 4 |
| intensity | UINT8 | 12 | 1 |
| ring | UINT8 | 13 | 1 |
| reserved/padding | unused | 14 | 2 |

**Proposed** `point_step = 16`, `height = 1`, `width = number_of_points`, and `row_step = 16 * width`. The two reserved bytes are padding, **not another FLOAT32 measurement**. The message builder must explicitly ensure the correct stride and data-buffer length; declaring five fields alone does not automatically establish the 16-byte stride.

This proposal retains native FLOAT32 XYZ while reducing payload by **20%** relative to the 20-byte baseline. Compatibility with downstream consumers and measured latency remain open.

### 7.4 Additional experimental layouts

- **14 bytes/point:** FLOAT32 XYZ + UINT8 intensity + UINT8 ring, tightly packed. Smaller, but alignment and consumer support require testing.
- **8 bytes/point:** INT16 XYZ at 1 cm increments + UINT8 intensity + UINT8 ring. The observed XYZ ranges fit signed INT16 at this scale; rounding introduces at most **5 mm error per axis**, assuming no clipping. Quantization cannot recover discarded coordinate precision, and scale metadata/consumer interpretation must be designed explicitly.

Neither experimental layout is approved as the common ROS 2 interface. A smaller payload does not itself establish lower end-to-end latency.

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

### 8.5 Datatype-range validation

Script: `scripts/validate_lidar_datatypes.py`; report: `lidar_datatype_evidence.json`.

- Total records: **3,935**
- Validated: **3,935**
- Total points: **136,627,168**
- Errors: **0**
- `intensity`: integers 0–255, lossless numerical conversion to UINT8.
- `ring`: integers 0–31, lossless numerical conversion to UINT8.
- XYZ: fractional signed values; fixed-point quantization requires a separate error assessment.

**Result: PASS** for the implemented datatype checks.

These checks do **not** establish authenticity against trusted original-file checksums, correctness of physical calibration, per-point timing, or performance of an optimized ROS message.

### 8.6 Pending validation

- ROS 2 message layout, padding, and timestamp behavior.
- RViz2 visualization and consumer compatibility with UINT8 intensity/ring.
- Cross-sensor synchronization.
- End-to-end memory and latency comparison of 20-, 16-, 14-, and optional 8-byte layouts.

## 9. Open Questions

- How can per-point acquisition times be reconstructed or estimated when absent from the point records?
- Which exact frame conventions should the ROS 2 TF tree expose?
- How should ego-motion compensation be implemented and tested?
- What is the relationship between keyframes and intermediate sweeps in the playback pipeline?
- How should LiDAR, radar, and camera timestamps be aligned?
- What queue depth and overflow policy meet the measured latency requirements?
- Do downstream ROS 2 algorithms and RViz2 handle UINT8 intensity/ring fields as intended?
- Does the 16-byte layout improve end-to-end performance on the target Jetson hardware?

## 10. Implementation Status

### Completed

- [x] Located LiDAR sweep files.
- [x] Decoded one binary sweep and inspected XYZ ranges.
- [x] Validated filename/metadata timestamps for 3,935 records.
- [x] Validated calibration and ego-pose metadata for 3,935 records.
- [x] Validated quaternion and transform mathematical consistency.
- [x] Validated binary structure across 3,935 files.
- [x] Checked finite values and ring indices across all 136,627,168 points.
- [x] Audited datatype ranges across all 136,627,168 points.
- [x] Established that intensity and ring can be numerically represented as UINT8 in this dataset.

### Pending

- [ ] Implement ROS 2 C++ LiDAR publisher.
- [ ] Implement and verify the 16-byte optimized PointCloud2 layout.
- [ ] Publish and inspect `PointCloud2` messages.
- [ ] Implement TF2 coordinate transformations.
- [ ] Visualize LiDAR measurements in RViz2.
- [ ] Implement multi-sensor synchronization.
- [ ] Evaluate motion compensation.
- [ ] Benchmark memory footprint, throughput, and end-to-end latency.
- [ ] Compare optional fixed-point XYZ against FLOAT32 using measured error and algorithm outcomes.

## 11. HPC Memory and Real-Time Processing Considerations

### 11.1 Payload estimates

Using 136,627,168 measured points:

| Layout | Bytes/point | Full-dataset point payload | Reduction vs. baseline |
|---|---:|---:|---:|
| Source/reference | 20 | 2,732,543,360 bytes | 0% |
| Proposed aligned layout | 16 | 2,186,034,688 bytes | 20% |
| Experimental packed layout | 14 | 1,912,780,352 bytes | 30% |
| Experimental fixed-point layout | 8 | 1,093,017,344 bytes | 60% |

These are **calculated point-payload sizes**, not measured memory allocations or runtime performance. The source files remain 20 bytes per point unless separately converted and stored.

Average points per scan: ~34,721. At nominal 20 Hz, average source point throughput is ~13.9 MB/s (decimal MB), excluding transport and processing overhead. The proposed 16-byte layout would carry ~11.1 MB/s of point payload under the same assumptions. These are average estimates, not peaks.

### 11.2 Initial buffer proposal (not yet implemented)

Propose a **bounded five-scan ring buffer** as a starting point. At observed average scan size this holds ~3.47 MB in the original 20-byte layout, or ~2.78 MB in the proposed 16-byte layout. Five nominal scan intervals at 20 Hz represent ~250 ms. Actual allocation must use measured maximum scan sizes plus headroom.

Buffer capacity does not imply acceptable latency. A nominal per-scan processing budget below 50 ms is a **proposed target**, not a measured deadline.

### 11.3 Further memory consumers

The HPC budget must also include transformed/filtered clouds, clustering and segmentation scratch memory, ROS 2 middleware queues/copies, camera and radar buffers, inference tensors, and allocator overhead. Their sizes have **not yet been measured**.

### 11.4 Design and benchmarking plan

- Use bounded queues with a defined overflow/drop policy.
- Preallocate and reuse large scan buffers where practical.
- Measure worst-case scan size, peak RAM, allocation counts, CPU usage, throughput, and end-to-end latency.
- Compare baseline and optimized implementations using identical scene and playback conditions.
- Check consumer compatibility and point-field offsets before deploying an optimized message.
- Do not assume zero-copy delivery without verifying the chosen ROS 2 middleware and execution path.
- Measure conversion overhead separately from ROS 2 transport and perception latency on the target Jetson platform.

## References

- [Official nuScenes dataset](https://www.nuscenes.org/)
- [Official nuScenes data schema](https://www.nuscenes.org/public/tutorials/nuscenes_tutorial.html)
- [ROS 2 PointCloud2 message definition](https://docs.ros.org/en/humble/p/sensor_msgs/msg/PointCloud2.html)
- Local evidence: `scripts/validate_lidar_timestamps.py`, `scripts/validate_calibration.py`, `scripts/validate_lidar_binary.py`, `scripts/validate_lidar_datatypes.py`, and `lidar_datatype_evidence.json`.

Measured validation counts in this document were supplied from RoboSense-Fusion local validator output; they are **not independent public dataset statistics**.
