cmake_minimum_required(VERSION 3.10)
project(rasberry)

find_package(catkin REQUIRED COMPONENTS roscpp std_msgs)

catkin_package()

include_directories(${catkin_INCLUDE_DIRS})

add_executable(rasberry src/rasberry.cpp)
target_link_libraries(rasberry ${catkin_LIBRARIES})
