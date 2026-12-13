cmake_minimum_required(VERSION 3.0.2)
project(rasberry)

# 1. Add cv_bridge, image_transport, sensor_msgs, and std_msgs to your existing
#   dependencies
find_package(catkin REQUIRED COMPONENTS roscpp geometry_msgs cv_bridge
                                        image_transport sensor_msgs std_msgs)

# 1. Locate OpenCV on your system
find_package(OpenCV REQUIRED)

catkin_package()

# 1. Include both Catkin and OpenCV header directories
include_directories(${catkin_INCLUDE_DIRS} ${OpenCV_INCLUDE_DIRS})

# Your existing node (unchanged)
add_executable(esp_node src/esp_node.cpp)
target_link_libraries(esp_node ${catkin_LIBRARIES})

# 1. Declare and link your new camera node
add_executable(camera_node src/camera_node.cpp)
target_link_libraries(camera_node ${catkin_LIBRARIES} ${OpenCV_LIBRARIES})

add_executable(spec_node src/spec_node.cpp)
target_link_libraries(spec_node ${catkin_LIBRARIES} ${OpenCV_LIBRARIES})
