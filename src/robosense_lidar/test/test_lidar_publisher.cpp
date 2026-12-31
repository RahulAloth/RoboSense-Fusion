#include <gtest/gtest.h>

#include <chrono>
#include <memory>
#include <string>
#include <utility>

#include "rclcpp/rclcpp.hpp"
#include "robosense_lidar/lidar_publisher.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"

using namespace std::chrono_literals;

class LidarPublisherTest : public ::testing::Test
{
protected:
  void SetUp() override
  {
    rclcpp::init(0, nullptr);
    node_ = std::make_shared<robosense_lidar::LidarPublisher>(rclcpp::NodeOptions());
    test_node_ = std::make_shared<rclcpp::Node>("test_subscriber_node");
  }

  void TearDown() override
  {
    node_.reset();
    test_node_.reset();
    rclcpp::shutdown();
  }

  // Helper to spin executors until a condition is met or timeout expires
  template<typename Predicate>
  bool spinUntil(Predicate predicate, std::chrono::milliseconds timeout = 2000ms)
  {
    rclcpp::executors::SingleThreadedExecutor executor;
    executor.add_node(node_);
    executor.add_node(test_node_);

    const auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < timeout) {
      if (predicate()) {
        return true;
      }
      executor.spin_some(10ms);
    }
    return predicate();
  }

  std::shared_ptr<robosense_lidar::LidarPublisher> node_;
  std::shared_ptr<rclcpp::Node> test_node_;
};

// 1. Verify Node Name, Topic Advertisement, and Message Type
TEST_F(LidarPublisherTest, NodeInitializationAndTopicVerification)
{
  EXPECT_EQ(std::string(node_->get_name()), "lidar_publisher");

  const auto topics = test_node_->get_topic_names_and_types();
  const auto it = topics.find("/points");

  ASSERT_NE(it, topics.end()) << "Expected topic '/points' was not advertised";
  ASSERT_EQ(it->second.size(), 1u);
  EXPECT_EQ(it->second[0], "sensor_msgs/msg/PointCloud2");
  EXPECT_EQ(test_node_->count_publishers("/points"), 1u);
}

// 2. Verify Publishing via Const Reference
TEST_F(LidarPublisherTest, PublishConstRefMessage)
{
  sensor_msgs::msg::PointCloud2::SharedPtr received_msg;

  auto sub = test_node_->create_subscription<sensor_msgs::msg::PointCloud2>(
    "/points", rclcpp::SensorDataQoS(),
    [&received_msg](sensor_msgs::msg::PointCloud2::SharedPtr msg) {
      received_msg = msg;
    });

  // Wait for DDS discovery between publisher and subscriber
  ASSERT_TRUE(spinUntil([&]() {return sub->get_publisher_count() == 1u;}))
    << "Subscriber failed to match with publisher";

  sensor_msgs::msg::PointCloud2 cloud;
  cloud.header.frame_id = "rslidar";
  cloud.width = 100;
  cloud.height = 1;

  node_->publish(cloud);

  ASSERT_TRUE(spinUntil([&]() {return received_msg != nullptr;}))
    << "Did not receive PointCloud2 message";

  EXPECT_EQ(received_msg->header.frame_id, "rslidar");
  EXPECT_EQ(received_msg->width, 100u);
  EXPECT_EQ(received_msg->height, 1u);
}

// 3. Verify Publishing via UniquePtr (Zero-Copy Path)
TEST_F(LidarPublisherTest, PublishUniquePtrMessage)
{
  sensor_msgs::msg::PointCloud2::SharedPtr received_msg;

  auto sub = test_node_->create_subscription<sensor_msgs::msg::PointCloud2>(
    "/points", rclcpp::SensorDataQoS(),
    [&received_msg](sensor_msgs::msg::PointCloud2::SharedPtr msg) {
      received_msg = msg;
    });

  ASSERT_TRUE(spinUntil([&]() {return sub->get_publisher_count() == 1u;}));

  auto cloud = std::make_unique<sensor_msgs::msg::PointCloud2>();
  cloud->header.frame_id = "rslidar_unique";
  cloud->width = 250;

  node_->publish(std::move(cloud));

  ASSERT_TRUE(spinUntil([&]() {return received_msg != nullptr;}));

  EXPECT_EQ(received_msg->header.frame_id, "rslidar_unique");
  EXPECT_EQ(received_msg->width, 250u);
}

// 4. Verify Null UniquePtr is Safely Ignored
TEST_F(LidarPublisherTest, IgnoreNullUniquePtr)
{
  bool message_received = false;

  auto sub = test_node_->create_subscription<sensor_msgs::msg::PointCloud2>(
    "/points", rclcpp::SensorDataQoS(),
    [&message_received](sensor_msgs::msg::PointCloud2::SharedPtr) {
      message_received = true;
    });

  ASSERT_TRUE(spinUntil([&]() {return sub->get_publisher_count() == 1u;}));

  sensor_msgs::msg::PointCloud2::UniquePtr null_cloud = nullptr;
  EXPECT_NO_THROW(node_->publish(std::move(null_cloud)));

  // Spin briefly to ensure nothing was published
  EXPECT_FALSE(spinUntil([&]() {return message_received;}, 200ms));
}

int main(int argc, char ** argv)
{
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
