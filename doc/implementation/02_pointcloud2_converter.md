# 02. PointCloud2 Converter

## 1. Purpose and current status

This chapter describes the ISO C++17 conversion stage from `std::vector<robosense::LidarPoint>` to ROS 2 Humble `sensor_msgs::msg::PointCloud2` in RoboSense-Fusion. The converter does not read files or publish ROS messages.

**Current Status:** Converter implemented and its public `convert()` interface covered by GoogleTest. The user reported a successful package build followed by `colcon test-result --verbose` showing **34 tests, 0 errors, 0 failures, 7 skipped**. This is a **package-wide** result, not 34 converter tests. Reasons for all skipped tests have not been reviewed. Reader-to-converter integration and ROS publication remain pending.

## 2. Architecture and responsibilities

```text
nuScenes .pcd.bin
    -> NuscenesLidarReader
    -> std::vector<robosense::LidarPoint>
    -> PointCloud2Converter
    -> sensor_msgs::msg::PointCloud2
    -> [future LiDAR publisher]
```

The reader owns nuScenes-specific parsing and validation. The converter owns ROS message layout and serialization. The publisher will own ROS node, topic and QoS behavior. This boundary supports replacing the dataset reader with a physical sensor adapter later.

### Implementation files

- `include/robosense_lidar/lidar_point.hpp`
- `include/robosense_lidar/pointcloud2_converter.hpp`
- `src/pointcloud2_converter.cpp`
- `test/test_pointcloud2_converter.cpp`
- `CMakeLists.txt` and `package.xml`

## 3. Converter interface

- **Public:** `PointCloud2Converter::convert(points, frame_id, stamp)` returns a `sensor_msgs::msg::PointCloud2`.
- **Private:** `convertInto(points, frame_id, stamp, cloud)` populates an existing message and is invoked by the public method. It is **not** directly accessible to the current unit tests.
- Both functions are **non-static member functions** and require a converter instance.

The GoogleTest suite uses a `TEST_F` fixture containing a `PointCloud2Converter` instance. The earlier attempt to call these methods statically failed compilation. A subsequent test calling private `convertInto()` also failed compilation; the private-method test was removed without changing the production API.

## 4. Serialized output contract

For each input point, the converter writes **16 bytes** to `PointCloud2::data`:

| Field | Offset | ROS datatype | Size |
| --- | ---: | --- | ---: |
| `x` | 0 | `FLOAT32` | 4 bytes |
| `y` | 4 | `FLOAT32` | 4 bytes |
| `z` | 8 | `FLOAT32` | 4 bytes |
| `intensity` | 12 | `UINT8` | 1 byte |
| `ring` | 13 | `UINT8` | 1 byte |
| Padding | 14–15 | Not exposed as fields | 2 bytes |

The field entries each have `count = 1`. The implementation explicitly writes XYZ in little-endian byte order, copies intensity and ring as bytes, and sets the final two padding bytes to zero.

### Message metadata

- `header.frame_id` and `header.stamp`: supplied by caller.
- `height = 1`.
- `width = points.size()` after size-limit validation.
- `point_step = 16`.
- `row_step = width * 16`.
- `data.size() = row_step`.
- `is_bigendian = false`.
- `is_dense = true` for successful conversion.

An empty input produces `height = 1`, `width = 0`, `row_step = 0`, and an empty data buffer.

### Validation and failure behavior

Before populating the message, the converter checks whether point count would overflow the 32-bit `row_step` limit and throws `std::length_error` if so. During conversion, any non-finite XYZ coordinate triggers `std::runtime_error` identifying the point index. As documented in the source, if `convertInto()` throws, the partially updated output message should be discarded. No guarantee of transactional output is made.

### Memory and copying

`convert()` creates a `PointCloud2` and delegates to `convertInto()`. `convertInto()` resizes the message data buffer, then serializes each input point into that buffer. The source comments describe reuse of the buffer when sufficient capacity exists. This is **not a zero-copy conversion**: the input `LidarPoint` vector and output serialized byte vector are distinct. No allocation-count or performance benchmark has been reported.

## 5. Build integration

The converter is built as shared library `robosense_pointcloud2_converter`, linked to ROS `sensor_msgs` targets. The package is configured for ISO C++17 (`CMAKE_CXX_STANDARD 17`, `CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`) on ROS 2 Humble.

The converter test is registered using `ament_cmake_gtest` and `ament_add_gtest(test_pointcloud2_converter ...)`, linking the test target against `robosense_pointcloud2_converter`. `package.xml` includes `<test_depend>ament_cmake_gtest</test_depend>`.

From the workspace root:

```bash
cd ~/RoboSense-Fusion
source /opt/ros/humble/setup.bash
colcon build --packages-select robosense_lidar --cmake-args -DBUILD_TESTING=ON
colcon test --packages-select robosense_lidar
colcon test-result --verbose
```

## 6. Unit test coverage

The **seven retained converter GoogleTests** exercise the public `convert()` method:

| GoogleTest case | Verified behavior |
| --- | --- |
| `EmptyInput` | Zero-width message, row step and empty data |
| `SinglePoint` | XYZ, intensity, ring, padding, frame and timestamp |
| `MultiplePoints` | Point order and serialized values |
| `FieldMetadata` | Five field names, offsets, datatypes and counts |
| `BufferLayout` | Dimensions, step sizes, total byte count, endian and dense flags |
| `BoundaryValues` | Zero, signed zero, finite float extremes and byte limits |
| `RejectsNonFiniteCoordinates` | Runtime error for NaN and positive/negative infinity in XYZ |

The removed `ConvertIntoReusesOutput` test attempted to call a private method. **Buffer reuse behavior is not covered by these seven tests.** The large-input `row_step` overflow guard is also not directly exercised.

## 7. Reported verification evidence

Most recent user-provided output:

```text
Summary: 34 tests, 0 errors, 0 failures, 7 skipped
```

**Interpretation:** The package-wide test run completed with no errors or failures; seven tests were skipped. This provides positive evidence for the registered tests that executed, but the skipped cases must be inspected before claiming complete coverage. Individual per-test XML results have not been included in this chapter.

Historical issues now superseded by the latest report:

1. Non-static methods were initially called as static methods in the converter tests; fixed using a GoogleTest fixture and object calls.
2. A test tried to call private `convertInto()`; the test was removed, preserving encapsulation.
3. An earlier Uncrustify formatting divergence caused a failing test report. The latest package-wide report has zero failures; the earlier failure is no longer the current result.

Store detailed logs, skipped-case reasons and evidence in `doc/verification/02_lidar_verification_results.md`. This chapter records the implementation and summarizes verification status without duplicating the evidence register.

## 8. Limitations and next work

1. Inspect the seven skipped tests and record their reasons.
2. Confirm individual GoogleTest case outcomes from the generated test report.
3. Add a reader-to-converter integration test using a real nuScenes sweep, verifying point count, ordering, numeric values and metadata.
4. Decide whether buffer-reuse behavior needs a public API or separate performance-oriented test; do not expose a private method merely for testing.
5. Consider a controlled overflow-limit test without allocating an impractically large point cloud.
6. After integration verification, implement and test the separate ROS 2 LiDAR publisher (`doc/implementation/03_lidar_publisher.md`).

**Verification boundary:** Unit tests do not yet establish correct ROS topic publication, sensor timing/calibration, end-to-end real-data behavior, or performance on embedded hardware.
