# nuScenes LiDAR to ROS 2 PointCloud2 Integration

**Project:** RoboSense-Fusion  
**Document ID:** INT-LIDAR-002  
**Status:** Proposed, not implemented or integration-validated  
**Target:** ROS 2 Humble, C++  
**Scope:** nuScenes `.pcd.bin` to `sensor_msgs/msg/PointCloud2` conversion

## 1. Objective

Define the integration contract, conversion rules, error handling, and verification criteria for converting validated nuScenes `LIDAR_TOP` binary point records into a ROS 2 `PointCloud2` message. Keep dataset-specific reading separate from ROS message construction and publishing.

This is an **integration specification**, not evidence that the software has been implemented or tested.

## 2. Scope and exclusions

**Included:** binary reading, point count validation, numeric field conversion, explicit point layout, sweep timestamp and frame identifier assignment, integration verification.

**Excluded from this milestone:** Ethernet/UDP sensor acquisition, physical sensor decoding, deskewing, estimated per-point timestamps, coordinate rotation, TF transforms, multi-sensor fusion, and performance claims.

ROS 2 publishing and RViz2 are subsequent integration stages; their interfaces are identified here, but they are not part of the reader/converter verification boundary.

## 3. Input contract

**Source:** `.pcd.bin` path from nuScenes metadata; corresponding `sample_data.json` record provides the sweep acquisition timestamp.

| Field | Source type | Offset | Size |
|---|---|---:|---:|
| x | little-endian FLOAT32 | 0 | 4 |
| y | little-endian FLOAT32 | 4 | 4 |
| z | little-endian FLOAT32 | 8 | 4 |
| intensity | little-endian FLOAT32 | 12 | 4 |
| ring | little-endian FLOAT32 | 16 | 4 |

**Input record size: 20 bytes.** File length must be positive and divisible by 20. No point-level timestamp is present. No coordinate transformation is applied.

### 3.1 Dataset evidence

Local validators reported:

- **3,935/3,935** LiDAR files validated, **0** errors.
- **136,627,168** total points; no non-finite values.
- Intensity: integer values **0–255**; ring: integer values **0–31**.
- Both intensity and ring can be converted to `UINT8` **without numerical loss for this dataset**.

Evidence file: `lidar_datatype_evidence.json`. These are user-reported local measurements, not independently verified source checksums or universal physical-LiDAR limits.

## 4. Output contract

**Message:** `sensor_msgs::msg::PointCloud2` (existing ROS 2 generated type; no custom `.msg`).

### 4.1 Proposed 16-byte point layout

| Field | PointField type | Byte offset | Size |
|---|---|---:|---:|
| x | FLOAT32 | 0 | 4 |
| y | FLOAT32 | 4 | 4 |
| z | FLOAT32 | 8 | 4 |
| intensity | UINT8 | 12 | 1 |
| ring | UINT8 | 13 | 1 |
| reserved padding | 2 UINT8 bytes | 14 | 2 |

**Point stride:** 16 bytes. **Padding:** zero-filled, never interpreted as sensor data.

Message properties:

- `height = 1`; `width = number_of_points`.
- `point_step = 16`; `row_step = 16 * width`.
- `data.size() = row_step * height`.
- `is_bigendian = false` for the intended little-endian representation.
- `is_dense = true` only after verifying that the emitted XYZ values are finite.
- `header.stamp` is derived from the matching `sample_data.json` acquisition timestamp (microseconds converted to ROS seconds/nanoseconds).
- `header.frame_id` identifies the source LiDAR frame, initially `lidar_top`; it must agree with the TF naming policy.

**Important:** `PointCloud2Modifier::setPointCloud2Fields()` does not automatically add padding. Implementation must explicitly define and test the 16-byte stride, whether by declaring a two-byte reserved field or by constructing field metadata and buffer layout manually. If a reserved field is exposed, consumers should ignore it. Do not assume `resize()` alone creates 16-byte records from five fields totaling 14 bytes.

### 4.2 Reference baseline

Keep the original **20-byte FLOAT32 x/y/z/intensity/ring** representation available for comparison. The proposed 16-byte layout is an optimization candidate, not yet validated for all downstream consumers.

## 5. Component boundaries

| Component | Owns | Must not own |
|---|---|---|
| `NuScenesLidarReader` | Source path handling, file validation, binary decoding | ROS publishing, RViz2, playback scheduling |
| `PointCloud2Converter` | Field mapping, `UINT8` conversion, stride, padding, message consistency | Filesystem access, JSON parsing, network reception |
| `LidarPublisherNode` (later) | Topic, QoS, ROS publishing | nuScenes-specific binary decoding |
| Metadata/playback controller (later) | Sweep selection, acquisition timestamp, scheduling | Point-field conversion |

**Integration boundary:** Reader supplies source measurements and count to converter; converter returns a complete `PointCloud2`. The concrete C++ API and buffer ownership policy are **to be decided before coding**. Avoid requiring a second long-lived point-cloud container merely for conversion; a streaming or bounded-buffer implementation is acceptable.

## 6. Proposed conversion sequence

1. Resolve the selected file from trusted dataset metadata; reject unsafe paths.
2. Open in binary mode; reject missing, empty, or non-20-byte-aligned files.
3. Compute point count and check for `uint32` width/row-size overflow before allocation.
4. Allocate the output message with the **verified 16-byte stride**.
5. Read each 20-byte source record, respecting source byte order.
6. Copy XYZ numeric values unchanged; validate finite coordinates.
7. Validate that intensity and ring are finite, integral, and within `UINT8` range **before casting**; reject invalid records rather than silently truncate.
8. Write intensity and ring as `UINT8`, set both padding bytes to zero.
9. Populate acquisition timestamp and frame identifier; validate message metadata and buffer length.
10. Return the completed message or an explicit error. Do not publish partial frames.

No coordinate rotation, estimated point time, or deskewing is performed.

## 7. Failure handling

| Failure | Proposed behavior |
|---|---|
| Missing/unreadable file | Reject frame; report path and cause |
| Empty or misaligned payload | Reject frame |
| Short read | Reject frame; do not publish partial data |
| Non-finite XYZ/intensity/ring | Reject frame |
| Non-integral or out-of-range intensity/ring | Reject frame; do not silently narrow |
| Point count or row size overflow | Reject frame before allocation |
| Missing/invalid timestamp metadata | Reject frame or surface an explicit upstream metadata error |
| Layout/stride mismatch | Fail verification; do not publish |

Error types, logging format, and retry policy remain implementation decisions.

## 8. Integration and verification strategy

Verification should use a known sweep and the validated dataset, with explicit pass/fail criteria. Tests below are **planned**, not executed.

| ID | Verification | Pass criterion | Status |
|---|---|---|---|
| INT-LIDAR-01 | Input file validation | Empty, truncated, and misaligned files rejected | Pending |
| INT-LIDAR-02 | Point count | Output width equals input bytes / 20 | Pending |
| INT-LIDAR-03 | Field descriptors | Correct types and offsets 0,4,8,12,13 | Pending |
| INT-LIDAR-04 | Padding/stride | `point_step=16`, padding bytes zero, buffer size exact | Pending |
| INT-LIDAR-05 | XYZ preservation | Every emitted XYZ equals decoded source FLOAT32 | Pending |
| INT-LIDAR-06 | Intensity/ring preservation | Every emitted UINT8 equals original numeric value | Pending |
| INT-LIDAR-07 | Timestamp | ROS timestamp equals metadata microseconds converted exactly | Pending |
| INT-LIDAR-08 | Negative tests | Invalid values, short reads, overflow handled without partial publication | Pending |
| INT-LIDAR-09 | ROS subscriber compatibility | Field layout correctly decoded by a test subscriber | Pending |
| INT-LIDAR-10 | RViz2 compatibility | Cloud displays with correct frame; intensity handling inspected | Pending |
| INT-LIDAR-11 | Performance comparison | Measure conversion time, peak memory, and latency against 20-byte baseline | Pending |

### 8.1 Evidence to retain

- Test command, code revision, ROS 2 version, dataset path/scene/sweep identifier.
- Test inputs and expected results; actual results with pass/fail status.
- Captured `PointCloud2` field metadata and byte-level layout checks.
- Measured timings and memory, clearly distinguished from calculated payload savings.

## 9. Memory and performance expectations

| Layout | Bytes/point | Calculated reduction vs source |
|---|---:|---:|
| Source/reference | 20 | 0% |
| Proposed padded output | 16 | 20% |

At **136,627,168** measured points, calculated payloads are **2,732,543,360 bytes** (20-byte source) and **2,186,034,688 bytes** (16-byte output). This does **not** establish a 20% reduction in end-to-end latency or process RAM. Source files remain 20-byte records; conversion costs, middleware copies, and downstream compatibility must be measured on the target platform.

## 10. Entry and exit criteria

**Entry:** Source format and datatype ranges documented; one known-good sweep available; ROS 2 Humble build environment available; layout and error-handling contracts reviewed.

**Exit for reader-to-converter milestone:** INT-LIDAR-01 through INT-LIDAR-08 pass with retained results, no unexplained data loss, and code builds reproducibly.

**Later ROS integration exit:** INT-LIDAR-09 and INT-LIDAR-10 pass. Performance claims require INT-LIDAR-11 results.

## 11. Open decisions

- Final reader/converter C++ API and ownership of the output buffer.
- Whether explicit padding is represented as a named reserved `PointField` or handled through manually defined layout metadata.
- Handling of unsupported future sensors with intensity/ring outside nuScenes ranges.
- ROS 2 subscriber/RViz2 compatibility with `UINT8` intensity and ring.
- Buffer reuse, queue policy, and deployment measurements on Jetson hardware.

## 12. Related documents and references

- `doc/nuscenes_analysis/01_lidar.md` (dataset analysis and local evidence).
- `doc/nuscenes_analysis/07_ros2_interfaces.md` (ROS interface overview).
- `doc/architecture/02_lidar_adapter_architecture.md` (when created).
- `doc/integration/01_integration_strategy.md` (when created).
- [ROS 2 Humble PointCloud2Modifier API](https://docs.ros.org/en/ros2_packages/humble/api/sensor_msgs/generated/classsensor__msgs_1_1PointCloud2Modifier.html).
- [ROS 2 Humble PointCloud2 message](https://docs.ros.org/en/humble/p/sensor_msgs/msg/PointCloud2.html).

**Document control:** Update implementation and verification status only when code and test evidence exist. This document does not claim ISO 26262 certification, ASIL classification, or ASPICE assessment compliance.

