#ifndef ROBOSENSE_LIDAR_LIDAR_POINT_HPP
#define ROBOSENSE_LIDAR_LIDAR_POINT_HPP

#include <cstdint>
#include <cstddef>

namespace robosense
{

struct LidarPoint
{
  float x{0.0F};
  float y{0.0F};
  float z{0.0F};

  std::uint8_t intensity{0U};
  std::uint8_t ring{0U};

  std::uint8_t reserved[2]{};
};

static_assert(sizeof(LidarPoint) == 16);
static_assert(offsetof(LidarPoint, intensity) == 12);
static_assert(offsetof(LidarPoint, ring) == 13);

} // namespace robosense
#endif // ROBOSENSE_LIDAR_LIDAR_POINT_HPP
