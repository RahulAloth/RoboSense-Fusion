#include "robosense_lidar/pointcloud2_converter.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>

#include "sensor_msgs/msg/point_field.hpp"

namespace robosense_lidar
{
namespace
{

// x, y, z (float32), intensity, ring (uint8), 2 padding bytes, time (float32)
constexpr std::uint32_t kPointStep = 20U;

// Endian-independent; GCC/Clang usually merge this into one 32-bit store.
inline void writeFloat32LE(std::uint8_t * destination, float value) noexcept
{
  static_assert(sizeof(float) == sizeof(std::uint32_t), "Requires 32-bit float");

  std::uint32_t bits{};
  std::memcpy(&bits, &value, sizeof(bits));

  destination[0] = static_cast<std::uint8_t>(bits);
  destination[1] = static_cast<std::uint8_t>(bits >> 8U);
  destination[2] = static_cast<std::uint8_t>(bits >> 16U);
  destination[3] = static_cast<std::uint8_t>(bits >> 24U);
}

sensor_msgs::msg::PointField makeField(
  const char * name, std::uint32_t offset, std::uint8_t datatype)
{
  sensor_msgs::msg::PointField field{};
  field.name = name;
  field.offset = offset;
  field.datatype = datatype;
  field.count = 1U;
  return field;
}

}  // namespace

// Reuses cloud's buffers across calls. If this throws, discard cloud's contents.
void PointCloud2Converter::convertInto(
  const std::vector<robosense::LidarPoint> & points,
  const std::string & frame_id,
  const builtin_interfaces::msg::Time & stamp,
  sensor_msgs::msg::PointCloud2 & cloud)
{
  using sensor_msgs::msg::PointField;

  const std::size_t count = points.size();
  if (count > std::numeric_limits<std::uint32_t>::max() / kPointStep) {
    throw std::length_error("PointCloud2 exceeds row_step limit");
  }

  cloud.header.frame_id = frame_id;
  cloud.header.stamp = stamp;
  cloud.height = 1U;
  cloud.width = static_cast<std::uint32_t>(count);

  cloud.fields = {
    makeField("x", 0U, PointField::FLOAT32),
    makeField("y", 4U, PointField::FLOAT32),
    makeField("z", 8U, PointField::FLOAT32),
    makeField("intensity", 12U, PointField::UINT8),
    makeField("ring", 13U, PointField::UINT8),
    makeField("time", 16U, PointField::FLOAT32)
  };

  cloud.is_bigendian = false;
  cloud.point_step = kPointStep;
  cloud.row_step = cloud.width * kPointStep;
  cloud.is_dense = true;

  // No allocation or zero-fill when the size does not grow.
  cloud.data.resize(cloud.row_step);

  std::uint8_t * destination = cloud.data.data();

  for (std::size_t i = 0; i < count; ++i, destination += kPointStep) {
    const auto & point = points[i];

    if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z)) {
      throw std::runtime_error("Invalid XYZ at point " + std::to_string(i));
    }

    writeFloat32LE(destination, point.x);
    writeFloat32LE(destination + 4U, point.y);
    writeFloat32LE(destination + 8U, point.z);
    destination[12] = point.intensity;
    destination[13] = point.ring;
    destination[14] = 0U;
    destination[15] = 0U;
    // nuScenes .bin has no per-point time.
    writeFloat32LE(destination + 16U, 0.0F);
  }
}

sensor_msgs::msg::PointCloud2 PointCloud2Converter::convert(
  const std::vector<robosense::LidarPoint> & points,
  const std::string & frame_id,
  const builtin_interfaces::msg::Time & stamp)
{
  sensor_msgs::msg::PointCloud2 cloud{};
  convertInto(points, frame_id, stamp, cloud);
  return cloud;
}

}  // namespace robosense_lidar