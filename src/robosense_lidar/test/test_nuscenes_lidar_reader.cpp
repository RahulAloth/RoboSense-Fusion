#include "robosense_lidar/nuscenes_lidar_reader.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>

namespace
{

void writeFloatLE(std::ofstream & out, float value)
{
  std::uint32_t bits{};
  static_assert(sizeof(bits) == sizeof(value), "Requires 32-bit float");
  std::memcpy(&bits, &value, sizeof(bits));
  for (unsigned shift = 0U; shift < 32U; shift += 8U) {
    const char byte = static_cast<char>((bits >> shift) & 0xffU);
    out.write(&byte, 1);
  }
}

void writePoint(
  const std::string & file, float x, float y, float z, float intensity, float ring)
{
  std::ofstream out(file, std::ios::binary | std::ios::trunc);
  if (!out) {
    throw std::runtime_error("Cannot open test file: " + file);
  }
  for (float value : std::array<float, 5>{x, y, z, intensity, ring}) {
    writeFloatLE(out, value);
  }
  if (!out) {
    throw std::runtime_error("Cannot write test file: " + file);
  }
}

class NuscenesLidarReaderTest : public ::testing::Test
{
protected:
  void SetUp() override
  {
    // Use a per-test unique filename. mkstemp creates the file securely.
    char pattern[] = "/tmp/robosense_reader_XXXXXX";
    const int fd = mkstemp(pattern);
    if (fd == -1) {
      throw std::runtime_error("Cannot create temporary test file");
    }
    // Close the descriptor before reopening the path with ofstream.
    if (closeFile(fd) != 0) {
      std::remove(pattern);
      throw std::runtime_error("Cannot close temporary test file");
    }
    file_ = pattern;
  }

  void TearDown() override
  {
    if (!file_.empty()) {
      std::remove(file_.c_str());
    }
  }

  const std::string & file() const {return file_;}

private:
  static int closeFile(int fd);
  std::string file_;
};

}  // namespace

#include <unistd.h>

namespace
{
int NuscenesLidarReaderTest::closeFile(int fd)
{
  return ::close(fd);
}

TEST_F(NuscenesLidarReaderTest, ValidPointAndRounding)
{
  writePoint(file(), 1.25F, -2.5F, 3.75F, 127.6F, 4.0F);
  const auto points = robosense_lidar::NuscenesLidarReader::read(file());
  ASSERT_EQ(points.size(), 1U);
  EXPECT_FLOAT_EQ(points[0].x, 1.25F);
  EXPECT_FLOAT_EQ(points[0].y, -2.5F);
  EXPECT_FLOAT_EQ(points[0].z, 3.75F);
  EXPECT_EQ(points[0].intensity, 128U);
  EXPECT_EQ(points[0].ring, 4U);
  EXPECT_EQ(points[0].reserved[0], 0U);
  EXPECT_EQ(points[0].reserved[1], 0U);
}

TEST_F(NuscenesLidarReaderTest, RejectsFractionalRing)
{
  writePoint(file(), 0.0F, 0.0F, 0.0F, 100.0F, 4.5F);
  EXPECT_THROW(robosense_lidar::NuscenesLidarReader::read(file()), std::runtime_error);
}

TEST_F(NuscenesLidarReaderTest, RejectsOutOfRangeIntensity)
{
  writePoint(file(), 0.0F, 0.0F, 0.0F, 256.0F, 4.0F);
  EXPECT_THROW(robosense_lidar::NuscenesLidarReader::read(file()), std::runtime_error);
}

TEST_F(NuscenesLidarReaderTest, RejectsMalformedFileSize)
{
  std::ofstream out(file(), std::ios::binary | std::ios::trunc);
  ASSERT_TRUE(out.is_open());
  out << "bad";
  out.close();
  ASSERT_TRUE(out.good());
  EXPECT_THROW(robosense_lidar::NuscenesLidarReader::read(file()), std::runtime_error);
}

TEST(NuscenesLidarReaderIntegrationTest, ReadsRealSweepWhenProvided)
{
  const char * path = std::getenv("ROBOSENSE_NUSCENES_SWEEP");
  if (path == nullptr || path[0] == '\0') {
    GTEST_SKIP() << "Set ROBOSENSE_NUSCENES_SWEEP to a real .pcd.bin file";
  }
  const auto points = robosense_lidar::NuscenesLidarReader::read(path);
  EXPECT_FALSE(points.empty());
}

}  // namespace
