#include "robosense_lidar/lidar_publisher.hpp"

#include <utility>

namespace robosense_lidar
{

LidarPublisher::LidarPublisher(const rclcpp::NodeOptions & options)
: rclcpp::Node("lidar_publisher", options)
{
  publisher_ = create_publisher<sensor_msgs::msg::PointCloud2>(
    "points", rclcpp::SensorDataQoS());

  RCLCPP_INFO(
    get_logger(), "LiDAR publisher initialized on topic '%s'",
    publisher_->get_topic_name());
}

void LidarPublisher::publish(const sensor_msgs::msg::PointCloud2 & cloud)
{
  publisher_->publish(cloud);
}

void LidarPublisher::publish(sensor_msgs::msg::PointCloud2::UniquePtr cloud)
{
  if (!cloud) {
    RCLCPP_WARN(get_logger(), "Ignoring null point cloud");
    return;
  }
  publisher_->publish(std::move(cloud));
}

}  // namespace robosense_lidar
