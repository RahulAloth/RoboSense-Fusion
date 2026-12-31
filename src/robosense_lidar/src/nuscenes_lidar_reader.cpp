#include "robosense_lidar/nuscenes_lidar_reader.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace robosense_lidar
{
namespace
{
constexpr std::size_t kBytesPerPoint = 5U * 4U;

float decodeFloat32LE(const unsigned char * bytes)
{
  const std::uint32_t bits = static_cast<std::uint32_t>(bytes[0]) |
    (static_cast<std::uint32_t>(bytes[1]) << 8U) |
    (static_cast<std::uint32_t>(bytes[2]) << 16U) |
    (static_cast<std::uint32_t>(bytes[3]) << 24U);
  static_assert(sizeof(float) == sizeof(bits), "Requires 32-bit float");
  float value{};
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

std::uint8_t toByte(
  float value, bool require_integer,
  const char * field, std::uint64_t point_index)
{
  if (!std::isfinite(value) || value < 0.0F || value > 255.0F ||
    (require_integer && std::trunc(value) != value))
  {
    throw std::runtime_error(
            std::string("Invalid ") + field +
            " at point " + std::to_string(point_index));
  }
  // Intensity: round to nearest integer (halfway cases away from zero).
  // Ring: validated as integral above, so rounding has no effect.
  return static_cast<std::uint8_t>(std::round(value));
}
} // namespace

std::vector<robosense::LidarPoint> NuscenesLidarReader::read(
  const std::string & file_path)
{
  std::ifstream input(file_path, std::ios::binary | std::ios::ate);
  if (!input) {
    throw std::runtime_error("Cannot open LiDAR file: " + file_path);
  }
  const std::streampos end = input.tellg();
  if (end <= 0) {
    throw std::runtime_error("Empty or unreadable LiDAR file: " + file_path);
  }
  const auto byte_count = static_cast<std::uint64_t>(end);
  if (byte_count % kBytesPerPoint != 0U) {
    throw std::runtime_error("LiDAR file size is not a multiple of 20 bytes: " + file_path);
  }
  const auto point_count = byte_count / kBytesPerPoint;
  std::vector<robosense::LidarPoint> points;
  if (point_count > points.max_size()) {
    throw std::runtime_error("LiDAR file too large: " + file_path);
  }
  points.reserve(static_cast<std::size_t>(point_count));
  input.seekg(0, std::ios::beg);
  std::array<unsigned char, kBytesPerPoint> record{};
  for (std::uint64_t i = 0; i < point_count; ++i) {
    if (!input.read(
        reinterpret_cast<char *>(record.data()),
        static_cast<std::streamsize>(record.size())))
    {
      throw std::runtime_error("Truncated LiDAR file: " + file_path);
    }
    robosense::LidarPoint point{};
    // nuScenes (x right, y forward, z up) -> x forward, y left, z up.
    point.x = decodeFloat32LE(record.data() + 4);
    point.y = -decodeFloat32LE(record.data());
    point.z = decodeFloat32LE(record.data() + 8);
    if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z)) {
      throw std::runtime_error("Invalid XYZ at point " + std::to_string(i));
    }
    point.intensity = toByte(decodeFloat32LE(record.data() + 12), false, "intensity", i);
    point.ring = toByte(decodeFloat32LE(record.data() + 16), true, "ring", i);
    points.push_back(point);
  }
  return points;
}
} // namespace robosense_lidar