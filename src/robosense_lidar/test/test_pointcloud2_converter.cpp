#include "robosense_lidar/pointcloud2_converter.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "sensor_msgs/msg/point_field.hpp"

namespace robosense_lidar
{
namespace
{

using robosense::LidarPoint;
using sensor_msgs::msg::PointCloud2;
using sensor_msgs::msg::PointField;
class PointCloud2ConverterTest : public ::testing::Test
{
protected:
  PointCloud2Converter converter;
};

constexpr std::size_t kPointStep = 16U;

float readFloat32LE(const std::vector<std::uint8_t> & data, std::size_t offset)
{
  const std::uint32_t bits =
    static_cast<std::uint32_t>(data.at(offset)) |
    (static_cast<std::uint32_t>(data.at(offset + 1U)) << 8U) |
    (static_cast<std::uint32_t>(data.at(offset + 2U)) << 16U) |
    (static_cast<std::uint32_t>(data.at(offset + 3U)) << 24U);
  float value{};
  static_assert(sizeof(value) == sizeof(bits), "Requires 32-bit float");
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

LidarPoint makePoint(float x, float y, float z, std::uint8_t intensity, std::uint8_t ring)
{
  LidarPoint point{};
  point.x = x;
  point.y = y;
  point.z = z;
  point.intensity = intensity;
  point.ring = ring;
  return point;
}

builtin_interfaces::msg::Time makeStamp()
{
  builtin_interfaces::msg::Time stamp{};
  stamp.sec = 123;
  stamp.nanosec = 456U;
  return stamp;
}

void expectPoint(const PointCloud2 & cloud, std::size_t index, const LidarPoint & expected)
{
  const std::size_t offset = index * kPointStep;
  ASSERT_GE(cloud.data.size(), offset + kPointStep);
  EXPECT_FLOAT_EQ(readFloat32LE(cloud.data, offset), expected.x);
  EXPECT_FLOAT_EQ(readFloat32LE(cloud.data, offset + 4U), expected.y);
  EXPECT_FLOAT_EQ(readFloat32LE(cloud.data, offset + 8U), expected.z);
  EXPECT_EQ(cloud.data.at(offset + 12U), expected.intensity);
  EXPECT_EQ(cloud.data.at(offset + 13U), expected.ring);
  EXPECT_EQ(cloud.data.at(offset + 14U), 0U);
  EXPECT_EQ(cloud.data.at(offset + 15U), 0U);
}

TEST_F(PointCloud2ConverterTest, EmptyInput)
{
  const std::vector<LidarPoint> points{};
  const auto cloud = converter.convert(points, "lidar", makeStamp());
  EXPECT_EQ(cloud.height, 1U);
  EXPECT_EQ(cloud.width, 0U);
  EXPECT_EQ(cloud.point_step, 16U);
  EXPECT_EQ(cloud.row_step, 0U);
  EXPECT_TRUE(cloud.data.empty());
  EXPECT_TRUE(cloud.is_dense);
}

TEST_F(PointCloud2ConverterTest, SinglePoint)
{
  const LidarPoint point = makePoint(1.25F, -2.5F, 3.75F, 128U, 7U);
  const std::vector<LidarPoint> points{point};
  const auto cloud = converter.convert(points, "lidar_top", makeStamp());
  EXPECT_EQ(cloud.width, 1U);
  EXPECT_EQ(cloud.height, 1U);
  EXPECT_EQ(cloud.header.frame_id, "lidar_top");
  EXPECT_EQ(cloud.header.stamp.sec, 123);
  EXPECT_EQ(cloud.header.stamp.nanosec, 456U);
  expectPoint(cloud, 0U, point);
}

TEST_F(PointCloud2ConverterTest, MultiplePoints)
{
  const std::vector<LidarPoint> points{
    makePoint(1.0F, 2.0F, 3.0F, 10U, 1U),
    makePoint(-4.0F, 5.0F, -6.0F, 20U, 2U),
    makePoint(7.5F, -8.5F, 9.5F, 30U, 3U)
  };
  const auto cloud = converter.convert(points, "lidar", makeStamp());
  ASSERT_EQ(cloud.width, points.size());
  for (std::size_t i = 0; i < points.size(); ++i) {
    expectPoint(cloud, i, points[i]);
  }
}

TEST_F(PointCloud2ConverterTest, FieldMetadata)
{
  const std::vector<LidarPoint> points{makePoint(1.0F, 2.0F, 3.0F, 10U, 1U)};
  const auto cloud = converter.convert(points, "lidar", makeStamp());
  ASSERT_EQ(cloud.fields.size(), 5U);
  const std::vector<std::string> names{"x", "y", "z", "intensity", "ring"};
  const std::vector<std::uint32_t> offsets{0U, 4U, 8U, 12U, 13U};
  const std::vector<std::uint8_t> datatypes{
    PointField::FLOAT32, PointField::FLOAT32, PointField::FLOAT32,
    PointField::UINT8, PointField::UINT8
  };
  for (std::size_t i = 0; i < cloud.fields.size(); ++i) {
    EXPECT_EQ(cloud.fields[i].name, names[i]);
    EXPECT_EQ(cloud.fields[i].offset, offsets[i]);
    EXPECT_EQ(cloud.fields[i].datatype, datatypes[i]);
    EXPECT_EQ(cloud.fields[i].count, 1U);
  }
}

TEST_F(PointCloud2ConverterTest, BufferLayout)
{
  const std::vector<LidarPoint> points{
    makePoint(1.0F, 2.0F, 3.0F, 10U, 1U),
    makePoint(4.0F, 5.0F, 6.0F, 20U, 2U)
  };
  const auto cloud = converter.convert(points, "lidar", makeStamp());
  EXPECT_EQ(cloud.height, 1U);
  EXPECT_EQ(cloud.width, 2U);
  EXPECT_EQ(cloud.point_step, 16U);
  EXPECT_EQ(cloud.row_step, 32U);
  EXPECT_EQ(cloud.data.size(), 32U);
  EXPECT_FALSE(cloud.is_bigendian);
  EXPECT_TRUE(cloud.is_dense);
  expectPoint(cloud, 0U, points[0]);
  expectPoint(cloud, 1U, points[1]);
}

TEST_F(PointCloud2ConverterTest, BoundaryValues)
{
  const std::vector<LidarPoint> points{
    makePoint(0.0F, -0.0F, 0.0F, 0U, 0U),
    makePoint(
      std::numeric_limits<float>::max(),
      std::numeric_limits<float>::lowest(),
      std::numeric_limits<float>::min(), 255U, 255U)
  };
  const auto cloud = converter.convert(points, "lidar", makeStamp());
  ASSERT_EQ(cloud.width, 2U);
  expectPoint(cloud, 0U, points[0]);
  expectPoint(cloud, 1U, points[1]);
}

TEST_F(PointCloud2ConverterTest, RejectsNonFiniteCoordinates)
{
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float inf = std::numeric_limits<float>::infinity();
  const std::vector<LidarPoint> invalid_points{
    makePoint(nan, 0.0F, 0.0F, 0U, 0U),
    makePoint(0.0F, inf, 0.0F, 0U, 0U),
    makePoint(0.0F, 0.0F, -inf, 0U, 0U)
  };
  for (const auto & point : invalid_points) {
    const std::vector<LidarPoint> points{point};
    EXPECT_THROW(
      converter.convert(points, "lidar", makeStamp()),
      std::runtime_error);
  }
}

} // namespace
} // namespace robosense_lidar
