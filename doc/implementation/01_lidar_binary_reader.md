# 01. nuScenes LiDAR Binary Reader

## 1. Objective and status

Implement a reusable **ISO C++17** reader for one nuScenes `LIDAR_TOP` binary frame. The reader remains independent of ROS 2, decodes and validates the source data, and returns a compact internal point cloud.

**Status (29 December 2026):** Reader implementation completed. Standalone compilation, synthetic checks, and one real nuScenes sweep were previously verified. The reader tests have since been migrated to GoogleTest and included in a package test run reporting **34 tests, 0 errors, 0 failures, 7 skipped** across the package. Full reader dataset regression and independent numerical comparison remain pending.

## 2. Scope and architecture

Data flow:

1. nuScenes `.pcd.bin` frame on disk.
2. `robosense_lidar::NuscenesLidarReader::read(file_path)`.
3. Decode each 20-byte input record.
4. Validate and convert fields.
5. Return `std::vector<robosense::LidarPoint>` (16 bytes per point).

The reader does **not** publish ROS messages, interpret timestamps/calibration, aggregate sweeps, or process the point cloud. Those responsibilities belong to other components.

### Source layout

```text
src/robosense_lidar/
├── include/robosense_lidar/
│   ├── lidar_point.hpp
│   └── nuscenes_lidar_reader.hpp
├── src/nuscenes_lidar_reader.cpp
├── test/
│   ├── test_nuscenes_lidar_reader.cpp
│   ├── test_pointcloud2_converter.cpp
│   └── README.md
├── CMakeLists.txt
└── package.xml
```

## 3. Internal point representation

The shared data model is defined in `lidar_point.hpp`, under namespace `robosense`:

```cpp
struct LidarPoint
{
  float x{0.0F};
  float y{0.0F};
  float z{0.0F};
  std::uint8_t intensity{0U};
  std::uint8_t ring{0U};
  std::uint8_t reserved[2]{};
};
```

Compile-time assertions check `sizeof(LidarPoint) == 16`, `offsetof(intensity) == 12`, and `offsetof(ring) == 13`. The reserved bytes default to zero. The point model is separate from the dataset reader so future sensor adapters can reuse it.

| Field | Offset (bytes) | Size (bytes) |
| --- | ---: | ---: |
| `x` | 0 | 4 |
| `y` | 4 | 4 |
| `z` | 8 | 4 |
| `intensity` | 12 | 1 |
| `ring` | 13 | 1 |
| `reserved` | 14 | 2 |
| **Total** | | **16** |

## 4. Input format and decoding

Each nuScenes LiDAR record contains five consecutive **little-endian IEEE 754 float32** values:

`x, y, z, intensity, ring` (5 × 4 = **20 bytes per point**).

`decodeFloat32LE()` reconstructs the 32-bit value from four bytes using shifts and `std::memcpy`, without assuming that the host byte order matches the file. Helpers and constants in the `.cpp` anonymous namespace have translation-unit-local linkage.

### Conversion policy

- **XYZ:** Preserve decoded floats; reject NaN and infinity.
- **Intensity:** Require a finite value in `[0, 255]`; round to nearest integer, with halfway values rounded away from zero; store as `uint8_t`.
- **Ring:** Require a finite integral value in `[0, 255]`; store as `uint8_t`.
- **Reserved:** Initialize both bytes to zero.

**Precision trade-off:** Converting intensity from float32 to uint8 loses fractional precision. This is a deliberate representation decision, not lossless reproduction of the input.

### Input and error handling

The reader throws `std::runtime_error` for an inaccessible or empty file, file size not divisible by 20, short read, excessively large point count, or invalid point values. It reserves vector capacity from the number of records and reads records sequentially.

## 5. C++ and build decisions

- Use ISO C++17: `CMAKE_CXX_STANDARD 17`, `CMAKE_CXX_STANDARD_REQUIRED ON`, `CMAKE_CXX_EXTENSIONS OFF`.
- Keep the reader free of `rclcpp` and `sensor_msgs` dependencies.
- Build the reader as shared library `robosense_lidar_reader`.
- Install public headers and libraries via package CMake.
- Use `ament_uncrustify` for formatting.
- **Current test integration:** `ament_cmake_gtest` and `ament_add_gtest(test_nuscenes_lidar_reader ...)`, linked against `robosense_lidar_reader`. This replaces the earlier standalone `add_executable()` / `add_test()` registration for the package test.

The ROS 2 package also contains a separate `PointCloud2` converter library. `rclcpp` remains declared in `package.xml` for the planned publisher, but is not required by the reader implementation.

## 6. Build and verification procedure

From the workspace root:

```bash
cd ~/RoboSense-Fusion
source /opt/ros/humble/setup.bash
colcon build --packages-select robosense_lidar --cmake-args -DBUILD_TESTING=ON
colcon test --packages-select robosense_lidar
colcon test-result --verbose
```

The reader's **current GoogleTest** file is `test/test_nuscenes_lidar_reader.cpp`. Its synthetic test cases cover:

1. Valid point decoding, XYZ values, intensity rounding, ring and zeroed reserved bytes.
2. Rejection of fractional ring values.
3. Rejection of out-of-range intensity.
4. Rejection of malformed file size.
5. Optional real-sweep reading when `ROBOSENSE_NUSCENES_SWEEP` is set; otherwise this case skips.

GoogleTest fixtures create and remove per-test temporary files. No standalone `main()` is needed in this test file when using `ament_add_gtest()`.

### Historical standalone verification

The earlier reader executable was compiled directly with `g++ -std=c++17 -Wall -Wextra -Werror`. It was also run against one real sweep:

```bash
/tmp/test_nuscenes_lidar_reader ~/RoboSense-Fusion/data/nuscenes/sweeps/LIDAR_TOP/n015-2018-11-21-19-38-26+0800__LIDAR_TOP__1542801003047938.pcd.bin
```

Observed output:

```text
PASS: read 34720 points from /home/rahul/RoboSense-Fusion/data/nuscenes/sweeps/LIDAR_TOP/n015-2018-11-21-19-38-26+0800__LIDAR_TOP__1542801003047938.pcd.bin
```

This establishes acceptance and decoding of **34,720 points** in one sweep, not an independent point-by-point comparison. The command above refers to the **old standalone executable**, not the new GoogleTest executable.

### Optional real-sweep GoogleTest

To enable the optional case in the new test executable, set the environment variable before running the package tests:

```bash
export ROBOSENSE_NUSCENES_SWEEP="$HOME/RoboSense-Fusion/data/nuscenes/sweeps/LIDAR_TOP/n015-2018-11-21-19-38-26+0800__LIDAR_TOP__1542801003047938.pcd.bin"
colcon test --packages-select robosense_lidar
colcon test-result --verbose
```

This is a **procedure to run**, not a newly reported successful real-sweep GoogleTest result.

### Most recent package test summary (user-reported)

```text
Summary: 34 tests, 0 errors, 0 failures, 7 skipped
```

This summary covers the **whole `robosense_lidar` package**, including converter and lint checks, not 34 reader-only test cases. The seven skips have not been individually identified; the optional real-sweep test is one possible source of a skip when its environment variable is absent. Do not report skipped tests as passed.

## 7. Issues encountered and resolutions

1. **CMake source-cache mismatch:** An earlier build from `~/RoboSense-Fusion/src/` created artifacts at the wrong workspace level. The generated `build/robosense_lidar` directory was removed and the package rebuilt from the workspace root.
2. **Uncrustify differences:** Earlier source/header/test formatting divergences were corrected and subsequent package test results reported zero failures.
3. **Test framework migration:** The original reader test used `assert()` and a manual `main()`. The current package test uses GoogleTest (`TEST_F`, `ASSERT_EQ`, `EXPECT_*`, `EXPECT_THROW`) and `ament_cmake_gtest` integration. Production reader behavior was not changed as part of this migration.

## 8. Verification status and limitations

| Check | Status | Evidence / limitation |
| --- | --- | --- |
| ISO C++17 standalone compilation | PASS (historical) | Direct `g++` compilation completed |
| Synthetic reader test | PASS (historical); migrated to GoogleTest | Original checks passed; latest package run has zero failures |
| One real nuScenes sweep | PASS (historical standalone) | 34,720 points read; no independent numerical comparison |
| `colcon build` | PASS (user-reported) | Build completed before latest test run |
| `colcon test` | PASS with skips | Package-wide: 34 total, 0 errors, 0 failures, 7 skipped |
| GoogleTest real-sweep case | NOT CONFIRMED | Requires environment variable and explicit result review |
| Full dataset reader regression | PENDING | Not run with this C++ reader |
| Independent numeric reference comparison | PENDING | Not performed |
| PointCloud2 converter | IMPLEMENTED; unit tests added | Separate Chapter 02; do not conflate reader and converter verification |
| ROS 2 LiDAR publisher | PENDING | Separate milestone |

Earlier validation of nuScenes binary files is not equivalent to running every frame through the C++ reader and its conversion policy.

## 9. Next work

1. Identify and record reasons for the seven skipped package tests in `doc/verification/02_lidar_verification_results.md`.
2. Update `src/robosense_lidar/test/README.md` to describe the GoogleTest commands and optional real-sweep environment variable, replacing obsolete standalone-only instructions.
3. Run a reader regression across validated nuScenes frames and investigate rejected values.
4. Record independent numerical comparison evidence when available.
5. Proceed to reader-to-PointCloud2 integration testing; document it under `doc/integration/02_nuscenes_lidar_pointcloud2.md`.
6. Continue with the separate ROS 2 publisher milestone when integration verification is complete.
