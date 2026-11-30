cmake_minimum_required(VERSION 3.10)
project(sensors)

find_package(
  catkin REQUIRED
  COMPONENTS roscpp
             std_msgs
             sensor_msgs
             nav_msgs
             geometry_msgs
             tf
             tf2
             tf2_ros)

catkin_package()

include_directories(${catkin_INCLUDE_DIRS})

# 1. Wheel Encoders & Odometry Node
add_executable(sensors_encoders src/encoders.cpp)
target_link_libraries(sensors_encoders ${catkin_LIBRARIES})

# 1. Motor Drivers / Velocity Node
add_executable(sensors_drivers src/drivers.cpp)
target_link_libraries(sensors_drivers ${catkin_LIBRARIES})

# 1. 9-Axis IMU Node
add_executable(sensors_imu src/imu.cpp)
target_link_libraries(sensors_imu ${catkin_LIBRARIES})

# 1. 2D LiDAR Node
add_executable(sensors_lidar src/lidar.cpp)
target_link_libraries(sensors_lidar ${catkin_LIBRARIES})
