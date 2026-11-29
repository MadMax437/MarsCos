cmake_minimum_required(VERSION 3.10)
project(dev_computer)

find_package(catkin REQUIRED COMPONENTS roscpp std_msgs)

catkin_package()

include_directories(${catkin_INCLUDE_DIRS})

add_executable(dev_computer src/commander_node.cpp)
target_link_libraries(dev_computer ${catkin_LIBRARIES})
