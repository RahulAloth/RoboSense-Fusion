#include <chrono>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"

#include "robosense_lidar/lidar_publisher.hpp"
#include "robosense_lidar/nuscenes_lidar_reader.hpp"
#include "robosense_lidar/pointcloud2_converter.hpp"

namespace
{

// Loads one sweep, then republishes it at 'publish_rate' until shutdown.
int run(const std::shared_ptr<robosense_lidar::LidarPublisher> & node)
{
  const auto file_path =
    node->declare_parameter<std::string>("file_path", "");
  const auto frame_id =
    node->declare_parameter<std::string>("frame_id", "lidar_link");
  const double publish_rate =
    node->declare_parameter<double>("publish_rate", 1.0);

  if (file_path.empty()) {
    RCLCPP_ERROR(node->get_logger(), "Parameter 'file_path' is empty.");
    return EXIT_FAILURE;
  }

  if (frame_id.empty()) {
    RCLCPP_ERROR(node->get_logger(), "Parameter 'frame_id' is empty.");
    return EXIT_FAILURE;
  }

  // The bounds keep the period representable and reject NaN and infinity.
  if (!std::isfinite(publish_rate) || publish_rate < 0.001 || publish_rate > 1000.0) {
    RCLCPP_ERROR(
      node->get_logger(),
      "publish_rate must be between 0.001 and 1000 Hz.");
    return EXIT_FAILURE;
  }

  const auto points =
    robosense_lidar::NuscenesLidarReader::read(file_path);

  RCLCPP_INFO(node->get_logger(), "Loaded %zu LiDAR points", points.size());

  robosense_lidar::PointCloud2Converter converter;
  auto cloud = converter.convert(points, frame_id, node->now());

  const auto period = std::chrono::duration_cast<std::chrono::nanoseconds>(
    std::chrono::duration<double>(1.0 / publish_rate));

  // Only the stamp changes between publications.
  const auto timer = node->create_wall_timer(
    period, [&node, &cloud]() {
      cloud.header.stamp = node->now();
      node->publish(cloud);
    });

  rclcpp::spin(node);
  return EXIT_SUCCESS;
}

}  // namespace

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);

  int exit_code = EXIT_FAILURE;

  try {
    exit_code = run(std::make_shared<robosense_lidar::LidarPublisher>());
  } catch (const std::exception & e) {
    RCLCPP_ERROR(
      rclcpp::get_logger("lidar_publisher"),
      "LiDAR application failed: %s", e.what());
  }

  rclcpp::shutdown();
  return exit_code;
}