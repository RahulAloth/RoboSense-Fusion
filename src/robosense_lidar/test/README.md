# RoboSense-Fusion: LiDAR Reader Tests

## 1. Purpose

This directory contains tests for the `robosense_lidar` package. The current test verifies that `NuscenesLidarReader` decodes a nuScenes LiDAR binary frame into the platform's 16-byte `robosense::LidarPoint` representation and rejects selected invalid inputs.

The reader is tested independently of ROS 2. This is a standalone C++ test executable, not yet a CTest, GoogleTest, or `colcon test` target.

## 2. Files

| File | Purpose |
| --- | --- |
| `test_nuscenes_lidar_reader.cpp` | Standalone test and optional single-frame reader check |
| `../src/nuscenes_lidar_reader.cpp` | Reader implementation under test |
| `../include/robosense_lidar/nuscenes_lidar_reader.hpp` | Reader API |
| `../include/robosense_lidar/lidar_point.hpp` | Internal point representation and layout assertions |

## 3. Prerequisites

- A C++17-compatible `g++` compiler.
- The project source tree shown above.
- No ROS 2 runtime is required for this standalone test.

Run all commands from the **RoboSense-Fusion workspace root**:

```bash
cd ~/RoboSense-Fusion
```

## 4. Build

```bash
g++ -std=c++17 -Wall -Wextra -Werror \
  -Isrc/robosense_lidar/include \
  src/robosense_lidar/src/nuscenes_lidar_reader.cpp \
  src/robosense_lidar/test/test_nuscenes_lidar_reader.cpp \
  -o /tmp/test_nuscenes_lidar_reader
```

The compiler options select C++17, enable additional warnings, and treat warnings as errors. The executable is written to `/tmp` rather than the source tree.

## 5. Run synthetic unit tests

```bash
/tmp/test_nuscenes_lidar_reader
```

Expected output:

```text
PASS: valid point, rounding, reserved bytes, invalid ring/intensity, malformed size
```

The test creates temporary synthetic input files under `/tmp` and checks:

| Test case | Expected result |
| --- | --- |
| Valid five-channel point | Correct XYZ values and one output point |
| Fractional intensity `127.6` | Rounded to `128` |
| Integral ring `4` | Stored as `4` |
| Reserved bytes | Both zero |
| Fractional ring `4.5` | Reader throws `std::runtime_error` |
| Out-of-range intensity `256` | Reader throws `std::runtime_error` |
| Malformed file length | Reader throws `std::runtime_error` |

**Pass criterion:** The executable exits successfully and prints the expected `PASS` line. A compilation failure, assertion failure, or uncaught exception is a failure.

## 6. Test a real nuScenes frame

After synthetic tests pass, run the same executable with the absolute path to an actual nuScenes LiDAR binary frame:

```bash
/tmp/test_nuscenes_lidar_reader ~/RoboSense-Fusion/data/nuscenes/sweeps/LIDAR_TOP/n015-2018-11-21-19-38-26+0800__LIDAR_TOP__1542801003047938.pcd.bin

```

Expected success format:

```text
PASS: read 34720 points from /home/rahul/RoboSense-Fusion/data/nuscenes/sweeps/LIDAR_TOP/n015-2018-11-21-19-38-26+0800__LIDAR_TOP__1542801003047938.pcd.bin

```

Result: PASS

The reader successfully decoded all 34,720 points without reporting errors. However, this test does not independently verify the numerical accuracy of each decoded value against a reference implementation.

Full-dataset validation remains pending.

## 7. Data format and conversion assumptions

- Input point: five little-endian 32-bit floats (`x`, `y`, `z`, `intensity`, `ring`), totaling **20 bytes**.
- Output point: three 32-bit floats, two 8-bit fields, and two reserved bytes, totaling **16 bytes**.
- XYZ coordinates must contain finite values.
- Intensity must be finite and in `[0, 255]`; fractional values are rounded to the nearest integer, with halfway values rounded away from zero.
- Ring must be finite, integral, and in `[0, 255]`.
- Empty files, invalid lengths, and read failures are rejected.

**Known limitation:** Converting intensity to `uint8_t` is lossy for fractional input values. The current tests do not prove that these rules are appropriate for every real nuScenes frame.

## 8. Test status

| Activity | Status | Evidence |
| --- | --- | --- |
| Standalone C++17 build | PASS | Locally compiled with `-Wall -Wextra -Werror` |
| Synthetic unit tests | PASS | All implemented test cases passed|
| Single real nuScenes frame | PASS | Successfully decoded 34,720 points |
| Full nuScenes dataset regression | PENDING | Not executed |
| ROS 2 / `colcon` integration | PENDING | Not configured |

## 9. Follow-up

1. Run the reader on a real validated nuScenes frame.
2. Investigate any rejected intensity/ring values before changing conversion rules.
3. Record the actual test environment, frame path, point count, and outcome in `doc/validation/lidar_reader_validation.md`.
4. Integrate the test into CMake/CTest when the ROS 2 package build is configured.
