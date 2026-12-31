#ifndef ROBOSENSE_LIDAR_POINTCLOUD2_CONVERTER_HPP
#define ROBOSENSE_LIDAR_POINTCLOUD2_CONVERTER_HPP

#include <string>
#include <vector>

#include "builtin_interfaces/msg/time.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"

#include "robosense_lidar/lidar_point.hpp"

namespace robosense_lidar
{

class PointCloud2Converter
{
public:
  // Convert LiDAR points into a new PointCloud2 message.
  sensor_msgs::msg::PointCloud2 convert(
    const std::vector<robosense::LidarPoint> & points,
    const std::string & frame_id,
    const builtin_interfaces::msg::Time & stamp);

private:
  // Convert LiDAR points into an existing PointCloud2 message.
  // Reuses the message's data buffer where possible.
  // If conversion throws, the output message may be partially modified.
  void convertInto(
    const std::vector<robosense::LidarPoint> & points,
    const std::string & frame_id,
    const builtin_interfaces::msg::Time & stamp,
    sensor_msgs::msg::PointCloud2 & cloud);
};

} // namespace robosense_lidar

#endif // ROBOSENSE_LIDAR_POINTCLOUD2_CONVERTER_HPP
