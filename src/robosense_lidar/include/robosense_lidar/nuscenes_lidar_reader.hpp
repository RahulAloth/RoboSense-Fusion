#ifndef ROBOSENSE_LIDAR_NUSCENES_LIDAR_READER_HPP
#define ROBOSENSE_LIDAR_NUSCENES_LIDAR_READER_HPP

#include "robosense_lidar/lidar_point.hpp"
#include <string>
#include <vector>

namespace robosense_lidar
{

class NuscenesLidarReader
{
public:
  // Reads one nuScenes LiDAR .bin/.pcd.bin file.
  // Each input point: five little-endian float32 values (x,y,z,intensity,ring).
  // Throws std::runtime_error on invalid data or I/O failure.
  static std::vector<robosense::LidarPoint> read(const std::string & file_path);
};

} // namespace robosense_lidar
#endif // ROBOSENSE_LIDAR_NUSCENES_LIDAR_READER_HPP
