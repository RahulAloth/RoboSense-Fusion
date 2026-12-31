# 03. LiDAR Publisher Implementation

## 1. Purpose and scope

The LiDAR Publisher is the ROS 2-facing component of the `robosense_lidar` package. It publishes `sensor_msgs::msg::PointCloud2` messages for downstream ROS 2 consumers. The implementation is currently verified through component-level Google Tests; end-to-end dataset-to-visualization testing is pending.

This chapter records the implementation and verification evidence available as of 30 December 2026. Where the actual C++ source has not been supplied, implementation details are explicitly marked for source review rather than assumed.

## 2. Position in the LiDAR pipeline

```text
nuScenes binary sweep
        |
        v
nuScenes LiDAR Reader
        |
        v
std::vector<LidarPoint>
        |
        v
PointCloud2 Converter
        |
        v
sensor_msgs::msg::PointCloud2
        |
        v
LiDAR Publisher (ROS 2)
        |
        v
/points  ->  downstream subscribers / future RViz verification
```

The reader and converter are separately tested components. This diagram describes the intended pipeline; the complete connected execution has not yet been demonstrated by the reported tests.

## 3. Source organization

| File | Responsibility |
|---|---|
| `include/robosense_lidar/lidar_publisher.hpp` | Publisher public declaration |
| `src/lidar_publisher.cpp` | Publisher implementation |
| `test/test_lidar_publisher.cpp` | Publisher Google Tests |
| `CMakeLists.txt` | Library target, ROS 2 dependencies, test registration and installation |

## 4. Build integration

The current `CMakeLists.txt` includes the publisher in the shared library named `robosense_lidar_reader`:

```cmake
add_library(robosense_lidar_reader SHARED
  src/nuscenes_lidar_reader.cpp
  src/lidar_publisher.cpp
)

target_link_libraries(robosense_lidar_reader PUBLIC
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
)
```

The package uses **ISO C++17**:

```cmake
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
```

The publisher test is registered with `ament_cmake_gtest`:

```cmake
ament_add_gtest(test_lidar_publisher
  test/test_lidar_publisher.cpp
)

target_link_libraries(test_lidar_publisher
  robosense_lidar_reader
)
```

The package declares `rclcpp` and `sensor_msgs` as CMake dependencies. Confirm the corresponding build, execution and test dependencies in `package.xml` whenever the manifest changes.

**Design note:** Although the publisher is currently compiled into the reader library, its responsibility is ROS 2 message publication rather than dataset decoding. A separate library may be considered later; no refactor is required for this verified milestone.

## 5. Confirmed publisher behavior

The supplied test execution demonstrates the following interfaces and behaviors:

- **Node initialization and topic verification:** `LidarPublisherTest.NodeInitializationAndTopicVerification` passed. The runtime log reported initialization on `/points`.
- **Const-reference publication:** `LidarPublisherTest.PublishConstRefMessage` passed.
- **Unique-pointer publication:** `LidarPublisherTest.PublishUniquePtrMessage` passed.
- **Null unique-pointer handling:** `LidarPublisherTest.IgnoreNullUniquePtr` passed. The runtime log reported `Ignoring null point cloud`.

These test names and logs establish what was exercised, not every implementation detail. In particular, review `lidar_publisher.hpp` and `.cpp` before documenting exact constructor parameters, QoS policy, frame ID handling, timestamps, intra-process settings, or ownership/copy guarantees.

### 5.1 Message ownership considerations

Two publication forms are covered by tests: a const-reference message and a `std::unique_ptr` message. They provide distinct API shapes, but the available evidence does **not** establish a zero-copy data path or a particular ROS middleware transport behavior. Any performance claim must be measured separately.

### 5.2 Topic

The observed topic in the publisher test log is:

```text
/points
```

Confirm whether the topic is fixed or configurable by inspecting the implementation before describing it as a package-wide contract.

## 6. Verification procedure

From the workspace root:

```bash
cd ~/RoboSense-Fusion
source /opt/ros/humble/setup.bash

colcon build --packages-select robosense_lidar
source install/setup.bash
colcon test --packages-select robosense_lidar
colcon test-result --verbose
```

For dependency checking against the manifest:

```bash
rosdep check --from-paths src --ignore-src
```

The command is documented for reproducibility; a successful `rosdep check` result was not included in the supplied evidence.

## 7. Recorded results

### 7.1 Publisher Google Tests

| Test | Reported result |
|---|---|
| `NodeInitializationAndTopicVerification` | PASS |
| `PublishConstRefMessage` | PASS |
| `PublishUniquePtrMessage` | PASS |
| `IgnoreNullUniquePtr` | PASS |

The publisher suite reported **4 passed, 0 failed**.

### 7.2 Package-level test run

The final user-reported commands completed successfully:

```text
colcon build --packages-select robosense_lidar
Summary: 1 package finished

colcon test --packages-select robosense_lidar
Summary: 1 package finished

colcon test-result --verbose
Summary: 45 tests, 0 errors, 0 failures, 10 skipped
```

Thus **35 reported test entries were not skipped**, with zero errors and zero failures. This package-level total includes more than the four publisher cases. The ten skipped entries require classification from the detailed report; they must not be counted as passed checks.

An earlier lint failure occurred because generated `build/` and `install/` files were scanned inside the source package. After correcting the linting scope, the final test summary reported no failures. The earlier `cppcheck` run indicated that version 2.7 was not executed because of a performance guard; do not claim a completed static-analysis check without confirming its execution.

## 8. Verification status and limitations

| Item | Status | Evidence or limitation |
|---|---|---|
| Publisher library compilation | PASS | `robosense_lidar` package build completed |
| Node initialization / `/points` topic test | PASS | Publisher Google Test and runtime log |
| Const-reference publication test | PASS | Publisher Google Test |
| Unique-pointer publication test | PASS | Publisher Google Test |
| Null-pointer handling test | PASS | Publisher Google Test and warning log |
| Package test execution | PASS with skips | 45 entries; 0 errors; 0 failures; 10 skipped |
| End-to-end reader-to-subscriber integration | NOT YET VERIFIED | No connected pipeline test result supplied |
| RViz visualization | NOT YET VERIFIED | No visualization result supplied |
| Live LiDAR sensor input | NOT YET VERIFIED | Current evidence concerns the nuScenes-based components |
| Throughput, latency, memory-copy behavior | NOT YET VERIFIED | No benchmark result supplied |

## 9. Next implementation and integration activities

1. Keep this component implementation chapter aligned with `lidar_publisher.hpp` and `lidar_publisher.cpp`.
2. Record the package-wide evidence in `doc/verification/02_lidar_verification_results.md`.
3. Later connect the reader, converter and publisher in a single executable or launchable flow, then verify topic data with a ROS 2 subscriber and RViz.
4. Classify skipped tests and retain the distinction between component verification and end-to-end integration.

## 10. Related documents

- `doc/implementation/01_lidar_binary_reader.md`
- `doc/implementation/02_pointcloud2_converter.md`
- `doc/verification/01_verification_strategy.md`
- `doc/verification/02_lidar_verification_results.md`
- `doc/integration/02_lidar_integration_plan.md`

---

**Evidence basis:** User-provided `CMakeLists.txt`, publisher Google Test output, and final `colcon` build/test summary dated 30 December 2026. Exact C++ implementation internals should be cross-checked against the repository before expanding this chapter.
