# LiDAR visualization verification addendum

**Destination:** Append to `doc/verification/02_lidar_verification_results.md` after reviewing the existing document. Do not overwrite previous results.

## Observed results
| Check | Evidence | Outcome |
|---|---|---|
| Publisher discovery | `/points`, one publisher `lidar_publisher`, PointCloud2 | PASS |
| Message receipt | `ros2 topic echo /points --once` returned a cloud | PASS |
| Message layout consistency | 34,752 points, 20 bytes/point, row_step 695,040 | PASS |
| Visualization | RViz2 PointCloud2 Status OK; 34,752 points shown | PASS |
| RViz2 transform display | PointCloud2 Transform OK | PASS (display-level) |
| Global TF status | `Frame [lidar_link] does not exist` warning | OPEN |
| Publication rate stability | Observed about 0.8–1.0 Hz, intervals up to ~3 s | NOT ASSESSED against requirement |
| Saved RViz configuration | Not demonstrated | PENDING |
| Coordinate correctness and calibration | Not independently checked | PENDING |

**Scope note:** This is a manual runtime demonstration, not an automated integration test. Do not infer unit-test totals or results from shell history alone.

## Reproduction commands
```bash
ros2 topic info /points -v
ros2 topic hz /points
ros2 topic echo /points --once
rviz2
```

In RViz2: PointCloud2 topic `/points`, Best Effort, Volatile, Fixed Frame `lidar_link`, intensity coloring. Record screenshot and resolve the global TF warning in a separate task.
