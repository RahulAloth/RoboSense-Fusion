cmake_minimum_required(VERSION 3.8)
project(robosense_lidar)

# C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler warnings
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Dependencies
find_package(ament_cmake REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(rclcpp REQUIRED)

# --------------------------------------------------
# LiDAR Reader Library
# --------------------------------------------------

add_library(robosense_lidar_reader SHARED
  src/nuscenes_lidar_reader.cpp
  src/lidar_publisher.cpp
)

target_include_directories(robosense_lidar_reader PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include/${PROJECT_NAME}>
)

# --------------------------------------------------
# PointCloud2 Converter Library
# --------------------------------------------------

add_library(robosense_pointcloud2_converter SHARED
  src/pointcloud2_converter.cpp
)

target_include_directories(robosense_pointcloud2_converter PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include/${PROJECT_NAME}>
)

target_link_libraries(robosense_pointcloud2_converter PUBLIC
  ${sensor_msgs_TARGETS}
)
target_link_libraries(robosense_lidar_reader PUBLIC
  rclcpp::rclcpp
  ${sensor_msgs_TARGETS}
)

# --------------------------------------------------
# Installation
# --------------------------------------------------

install(
  DIRECTORY include/
  DESTINATION include/${PROJECT_NAME}
)

install(
  TARGETS
    robosense_lidar_reader
    robosense_pointcloud2_converter
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

ament_export_targets(export_${PROJECT_NAME} HAS_LIBRARY_TARGET)
ament_export_dependencies(rclcpp sensor_msgs)

# --------------------------------------------------
# Testing
# --------------------------------------------------

if(BUILD_TESTING)

  find_package(ament_cmake_gtest REQUIRED)
  find_package(ament_lint_auto REQUIRED)

  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)

  ament_lint_auto_find_test_dependencies()

  # nuScenes LiDAR Reader GoogleTest
  ament_add_gtest(test_nuscenes_lidar_reader
    test/test_nuscenes_lidar_reader.cpp
  )

  target_link_libraries(test_nuscenes_lidar_reader
    robosense_lidar_reader
  )

  # PointCloud2 Converter GoogleTest
  ament_add_gtest(test_pointcloud2_converter
    test/test_pointcloud2_converter.cpp
  )

  target_link_libraries(test_pointcloud2_converter
    robosense_pointcloud2_converter
  )

  # LiDAR Publisher GoogleTest
  ament_add_gtest(test_lidar_publisher
    test/test_lidar_publisher.cpp
  )

  target_link_libraries(test_lidar_publisher
    robosense_lidar_reader
  )

endif()

# --------------------------------------------------
# LiDAR Application
# --------------------------------------------------

add_executable(robosense_lidar_node
  src/lidar_main.cpp
)

target_link_libraries(robosense_lidar_node PRIVATE
  robosense_lidar_reader
  robosense_pointcloud2_converter
  rclcpp::rclcpp
)

install(
  TARGETS robosense_lidar_node
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()
