cmake_minimum_required(VERSION 3.10)
project(esp)

find_package(catkin REQUIRED COMPONENTS roscpp std_msgs)

catkin_package()

include_directories(${catkin_INCLUDE_DIRS})

add_executable(esp src/esp.cpp)
target_link_libraries(esp ${catkin_LIBRARIES})
