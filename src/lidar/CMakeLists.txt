cmake_minimum_required(VERSION 3.0.2)
project(lidar_mapper)

add_compile_options(-std=c++14)

find_package(
  catkin REQUIRED
  COMPONENTS roscpp
             sensor_msgs
             nav_msgs
             geometry_msgs
             tf2
             tf2_ros
             tf2_geometry_msgs)

catkin_package(
  CATKIN_DEPENDS
  roscpp
  sensor_msgs
  nav_msgs
  geometry_msgs
  tf2
  tf2_ros
  tf2_geometry_msgs)

include_directories(${catkin_INCLUDE_DIRS})

add_executable(lidar_mapper_node src/lidar_node.cpp)
target_link_libraries(lidar_mapper_node ${catkin_LIBRARIES})
