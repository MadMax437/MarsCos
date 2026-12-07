cmake_minimum_required(VERSION 3.0.2)
project(computer)

find_package(catkin REQUIRED COMPONENTS roscpp geometry_msgs)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)

catkin_package()

set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include/imgui)

include_directories(${catkin_INCLUDE_DIRS} ${IMGUI_DIR})

add_executable(
  computer_node
  src/computer_node.cpp
  ${IMGUI_DIR}/imgui.cpp
  ${IMGUI_DIR}/imgui_draw.cpp
  ${IMGUI_DIR}/imgui_tables.cpp
  ${IMGUI_DIR}/imgui_widgets.cpp
  ${IMGUI_DIR}/imgui_impl_glfw.cpp
  ${IMGUI_DIR}/imgui_impl_opengl3.cpp)

target_link_libraries(computer_node ${catkin_LIBRARIES} glfw OpenGL::GL
                      ${CMAKE_DL_LIBS})
