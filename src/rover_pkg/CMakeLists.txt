cmake_minimum_required(VERSION 3.10)
project(rover_pkg)

find_package(catkin REQUIRED COMPONENTS roscpp std_msgs)

catkin_package()

include_directories(${catkin_INCLUDE_DIRS})

add_executable(rover_publisher src/publisher.cpp)
target_link_libraries(rover_publisher ${catkin_LIBRARIES})

add_executable(rover_subscriber src/subscriber.cpp)
target_link_libraries(rover_subscriber ${catkin_LIBRARIES})
