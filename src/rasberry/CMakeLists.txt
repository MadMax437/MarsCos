cmake_minimum_required(VERSION 3.0.2)
project(rasberry)

find_package(catkin REQUIRED COMPONENTS roscpp geometry_msgs cv_bridge
                                        image_transport sensor_msgs std_msgs)

find_package(OpenCV REQUIRED)

catkin_package()

include_directories(${catkin_INCLUDE_DIRS} ${OpenCV_INCLUDE_DIRS})

add_executable(esp_node src/esp_node.cpp)
target_link_libraries(esp_node ${catkin_LIBRARIES})

add_executable(camera_node src/camera_node.cpp)
target_link_libraries(camera_node ${catkin_LIBRARIES} ${OpenCV_LIBRARIES})

add_executable(spec_node src/spec_node.cpp)
target_link_libraries(spec_node ${catkin_LIBRARIES} ${OpenCV_LIBRARIES})
