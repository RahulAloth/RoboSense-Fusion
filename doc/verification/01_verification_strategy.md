# 01. Verification Strategy

## 1. Purpose

Define how RoboSense-Fusion verifies its C++ components and their integration, with reproducible procedures, traceable evidence, and explicit limitations. Verification asks whether an implementation satisfies its defined interfaces and requirements; validation of fitness for real-world use is documented separately under `doc/validation/`.

**Revision: 29 December 2026.** This is an updated strategy draft based on the current reader and PointCloud2 converter implementation. Review against any earlier version of this file before replacing it.

## 2. Scope and verification levels

| Level | Scope | Method | Current position |
| --- | --- | --- | --- |
| Source/build | ISO C++17, package dependencies, compilation | Compiler, CMake, `colcon build` | Build reported successful |
| Static/style checks | Formatting and enabled linters | `ament_lint_auto`, `ament_uncrustify`, package tests | Latest package result has no failures |
| Component unit tests | nuScenes reader and PointCloud2 converter | GoogleTest with synthetic inputs | Implemented; package-wide result reported |
| Component integration | Reader output into converter | GoogleTest using controlled and real sweep inputs | Pending |
| ROS interface integration | Publisher, topic, headers, QoS, subscribers | ROS 2 integration tests and inspection | Pending |
| Dataset regression | Multiple/all selected nuScenes sweeps | Batch execution, result logging and independent comparisons | Pending |
| Target-platform verification | Deployment/performance on sensor-connected or embedded target | Build, functional and performance checks | Pending |

## 3. Test environment and build configuration

- Development environment: Ubuntu 22.04, ROS 2 Humble.
- Language: ISO C++17 (`CMAKE_CXX_STANDARD 17`, `CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`).
- Package: `robosense_lidar`.
- Libraries: `robosense_lidar_reader` and `robosense_pointcloud2_converter`.
- Test framework: GoogleTest, integrated through `ament_cmake_gtest` and `ament_add_gtest()`.
- Execution/reporting: `colcon test` and `colcon test-result --verbose`.
- Linting: existing `ament_lint_auto` configuration and enabled checks.

Do not treat successful compilation, formatting, unit testing, integration testing, and validation as interchangeable evidence.

## 4. Unit-test strategy

### 4.1 nuScenes LiDAR reader

Target: `test/test_nuscenes_lidar_reader.cpp`, linked to `robosense_lidar_reader`.

Test independent parsing behavior with synthetic binary records, including:

1. Correct XYZ decoding, intensity rounding, ring and zero-initialized reserved bytes.
2. Rejection of fractional ring values.
3. Rejection of out-of-range intensity.
4. Rejection of malformed input size.
5. Optional reading of a real sweep when `ROBOSENSE_NUSCENES_SWEEP` is set.

The optional sweep test is not a substitute for independent numerical reference comparison or full dataset regression.

### 4.2 PointCloud2 converter

Target: `test/test_pointcloud2_converter.cpp`, linked to `robosense_pointcloud2_converter`.

Seven retained GoogleTest cases verify the **public** `convert()` interface:

1. Empty input.
2. Single-point data and header.
3. Multiple-point ordering and values.
4. Field metadata and offsets.
5. Serialized buffer layout, steps, dimensions and flags.
6. Supported finite numeric boundaries.
7. Rejection of non-finite XYZ coordinates.

The converter's private `convertInto()` method is not called directly by unit tests. Buffer reuse and large-count overflow are not directly covered by the retained seven cases.

## 5. Integration-test strategy

The next milestone verifies the complete in-process path:

```text
nuScenes .pcd.bin -> NuscenesLidarReader -> vector<LidarPoint>
                  -> PointCloud2Converter -> PointCloud2 message
```

Check point count, ordering, selected/all point values as feasible, header propagation, field metadata, row/point steps, padding and error propagation. Use both a controlled fixture and at least one real nuScenes sweep. Record the source file and expected outcomes. The separate ROS publisher milestone will verify topic publication, message reception and QoS behavior.

## 6. Reproducible execution

Run from the workspace root:

```bash
cd ~/RoboSense-Fusion
source /opt/ros/humble/setup.bash
colcon build --packages-select robosense_lidar --cmake-args -DBUILD_TESTING=ON
colcon test --packages-select robosense_lidar
colcon test-result --verbose
```

For the optional reader sweep case, set an actual local path before the test command:

```bash
export ROBOSENSE_NUSCENES_SWEEP="$HOME/RoboSense-Fusion/data/nuscenes/sweeps/LIDAR_TOP/n015-2018-11-21-19-38-26+0800__LIDAR_TOP__1542801003047938.pcd.bin"
colcon test --packages-select robosense_lidar
colcon test-result --verbose
```

To check formatting without modifying files:

```bash
ament_uncrustify src/robosense_lidar/
```

To apply formatting in place:

```bash
ament_uncrustify --reformat src/robosense_lidar/
```

Review changes before committing them.

## 7. Evidence recording and pass criteria

For each verification run, record:

- Date, environment, source revision/commit when available.
- Exact command and test inputs, including dataset file path and environment variables.
- Build status and warnings/errors.
- Test names, pass/fail/skip counts, and individual skip reasons.
- Logs or XML result locations and deviations from expected outcomes.
- Requirement/interface being checked and any known coverage gaps.

**Pass criteria:** The selected executable tests complete with no failures/errors and their expected assertions are met. Skipped tests are reported separately, never counted as passes. A package-wide summary does not prove every component-specific test was executed; inspect per-test results when making component claims.

Store consolidated run evidence in `doc/verification/02_lidar_verification_results.md`. Keep repeatable test instructions in `src/robosense_lidar/test/README.md`. Keep implementation explanations in `doc/implementation/` and real-world validation evidence in `doc/validation/`.

## 8. Current baseline (user-reported)

```text
colcon test-result --verbose
Summary: 34 tests, 0 errors, 0 failures, 7 skipped
```

This is a **package-wide** result after GoogleTest integration. It supports a zero-failure report for the executed checks, not a claim that all 34 tests passed. The seven skipped tests have not yet been individually classified. Historical reader standalone testing successfully decoded one real nuScenes sweep with 34,720 points; this does not establish the current optional GoogleTest sweep result.

## 9. Open verification actions

1. Identify all seven skipped cases and their reasons.
2. Preserve detailed individual test results and source revision.
3. Implement reader-to-converter integration tests.
4. Run broader nuScenes regression and independent numerical comparisons.
5. Add ROS 2 publisher integration tests after publisher implementation.
6. Revisit the verification matrix as requirements and sensor adapters evolve.
