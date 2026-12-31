#ifndef ROBOSENSE_LIDAR_LIDAR_PUBLISHER_HPP
#define ROBOSENSE_LIDAR_LIDAR_PUBLISHER_HPP

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"

namespace robosense_lidar
{

class LidarPublisher : public rclcpp::Node
{
public:
  explicit LidarPublisher(
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

  // Caller retains ownership.
  void publish(const sensor_msgs::msg::PointCloud2 & cloud);

  // Transfers ownership to ROS 2 publishing.
  void publish(sensor_msgs::msg::PointCloud2::UniquePtr cloud);

private:
  rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr publisher_;
};

}  // namespace robosense_lidar

#endif  // ROBOSENSE_LIDAR_LIDAR_PUBLISHER_HPP
