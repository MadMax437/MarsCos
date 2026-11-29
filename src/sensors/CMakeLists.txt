cmake_minimum_required(VERSION 3.10)
project(sensors)

find_package(catkin REQUIRED COMPONENTS roscpp std_msgs)

catkin_package()

include_directories(${catkin_INCLUDE_DIRS})

add_executable(sensors_drivers src/drivers.cpp)
target_link_libraries(sensors_drivers ${catkin_LIBRARIES})

add_executable(sensors_encoders src/encoders.cpp)
target_link_libraries(sensors_encoders ${catkin_LIBRARIES})

add_executable(sensors_imu src/imu.cpp)
target_link_libraries(sensors_imu ${catkin_LIBRARIES})

add_executable(sensors_lidar src/lidar.cpp)
target_link_libraries(sensors_lidar ${catkin_LIBRARIES})
