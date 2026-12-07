cmake_minimum_required(VERSION 3.0.2)
project(rasberry)

find_package(catkin REQUIRED COMPONENTS roscpp geometry_msgs)

catkin_package()

include_directories(${catkin_INCLUDE_DIRS})

add_executable(esp_node src/esp_node.cpp)
target_link_libraries(esp_node ${catkin_LIBRARIES})
