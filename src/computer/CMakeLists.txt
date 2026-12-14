cmake_minimum_required(VERSION 3.16)
project(computer)

add_compile_options(-std=c++20)
add_compile_definitions(IMGUI_USER_CONFIG="imgui_user_config.h")

find_package(catkin REQUIRED COMPONENTS roscpp rospy geometry_msgs sensor_msgs
                                        cv_bridge image_transport)

find_package(OpenCV REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(Freetype REQUIRED)
find_package(Fontconfig REQUIRED)

catkin_package(
  CATKIN_DEPENDS
  roscpp
  rospy
  geometry_msgs
  sensor_msgs
  cv_bridge
  image_transport)

include_directories(
  include
  include/imgui
  include/imgui/misc/freetype
  include/imgui_terminal
  ${FREETYPE_INCLUDE_DIRS}
  ${catkin_INCLUDE_DIRS}
  ${OpenCV_INCLUDE_DIRS})

set(IMGUI_SOURCES
    include/imgui/imgui.cpp
    include/imgui/imgui_demo.cpp
    include/imgui/imgui_draw.cpp
    include/imgui/imgui_tables.cpp
    include/imgui/imgui_widgets.cpp
    include/imgui/imgui_impl_glfw.cpp
    include/imgui/imgui_impl_opengl3.cpp
    include/imgui/misc/freetype/imgui_freetype.cpp
    include/imgui_terminal/terminal.cpp)

add_executable(computer_node src/computer_node.cpp ${IMGUI_SOURCES})

target_link_libraries(
  computer_node
  ${catkin_LIBRARIES}
  ${OpenCV_LIBRARIES}
  ${FREETYPE_LIBRARIES}
  Fontconfig::Fontconfig
  OpenGL::GL
  glfw
  dl
  util)

catkin_install_python(PROGRAMS src/spec_analysis.py DESTINATION
                      ${CATKIN_PACKAGE_BIN_DESTINATION})
