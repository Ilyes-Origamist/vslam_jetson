cmake_minimum_required(VERSION 3.8)
project(stereo_pointcloud)

# Standard compiler flags
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 1. FIND DEPENDENCIES
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(image_transport REQUIRED)
find_package(pcl_ros REQUIRED)
find_package(pcl_conversions REQUIRED)
find_package(realsense2_camera REQUIRED)
find_package(realsense2_camera_msgs REQUIRED)
find_package(diagnostic_updater REQUIRED)
find_package(pluginlib REQUIRED)
# PCL itself usually needs to be found if you are using PCL types directly
find_package(PCL REQUIRED)
find_package(realsense2 REQUIRED)
find_package(OpenCV REQUIRED)

# 2. DEFINE EXECUTABLES
add_executable(bbox_pointcloud_node src/bbox_pointcloud.cpp)

# 3. LINK DEPENDENCIES
ament_target_dependencies(bbox_pointcloud_node
  rclcpp
  rclcpp_components
  sensor_msgs
  std_msgs
  nav_msgs
  geometry_msgs
  tf2
  tf2_ros
  cv_bridge
  image_transport
  pcl_ros
  pcl_conversions
  realsense2_camera
  realsense2_camera_msgs
  diagnostic_updater
  pluginlib
)

# If you use raw PCL types (e.g. pcl::PointCloud), link PCL specifically
target_link_libraries(bbox_pointcloud_node ${PCL_LIBRARIES})
target_include_directories(bbox_pointcloud_node PRIVATE ${PCL_INCLUDE_DIRS} ${OpenCV_INCLUDE_DIRS})
target_link_libraries(bbox_pointcloud_node realsense2::realsense2 ${OpenCV_LIBRARIES})

# 4. INSTALLATION
# Install the C++ executable
install(TARGETS
  bbox_pointcloud_node
  DESTINATION lib/${PROJECT_NAME}
)

# Install Python scripts
install(PROGRAMS
  src/tf_broadcaster.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME tf_broadcaster
)

# Install launch and config files
install(DIRECTORY
  launch
  config
  DESTINATION share/${PROJECT_NAME}
)

# 5. TESTING & PACKAGING
if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()