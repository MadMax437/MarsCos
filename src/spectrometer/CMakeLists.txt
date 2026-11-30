cmake_minimum_required(VERSION 3.10)
project(spectrometer)

find_package(catkin REQUIRED COMPONENTS roscpp std_msgs)

catkin_package()

include_directories(${catkin_INCLUDE_DIRS})

add_executable(spectrometer_publisher src/spectrometer.cpp)
target_link_libraries(spectrometer_publisher ${catkin_LIBRARIES})
