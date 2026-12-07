#include <geometry_msgs/Twist.h>
#include <ros/ros.h>

#include "../include/imgui/imgui.h"
#include "../include/imgui/imgui_impl_glfw.h"
#include "../include/imgui/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

int main(int argc, char **argv) {
  ros::init(argc, argv, "computer_node");
  ros::NodeHandle nh;
  ros::Publisher cmd_pub = nh.advertise<geometry_msgs::Twist>("/cmd_vel", 10);

  if (!glfwInit()) {
    ROS_ERROR("Failed to initialize GLFW!");
    return 1;
  }
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window =
      glfwCreateWindow(900, 600, "Rocker-Bogie Control", NULL, NULL);
  if (!window) {
    ROS_ERROR("Failed to create GLFW window!");
    glfwTerminate();
    return 1;
  }
  glfwMakeContextCurrent(window);
  glfwSwapInterval(1); // Enable V-Sync (~60 Hz loop)

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui::StyleColorsDark();
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init("#version 330");

  float maxSpeed = 0.8f;
  float mouseSens = 0.02f;
  bool mouseSteering = false;
  bool mKeyWasDown = false;
  double lastMouseX = 0.0;

  while (!glfwWindowShouldClose(window) && ros::ok()) {
    glfwPollEvents();

    bool mKeyDown = (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS);
    if (mKeyDown && !mKeyWasDown) {
      mouseSteering = !mouseSteering;
      glfwSetInputMode(window, GLFW_CURSOR,
                       mouseSteering ? GLFW_CURSOR_DISABLED
                                     : GLFW_CURSOR_NORMAL);
      glfwGetCursorPos(window, &lastMouseX, nullptr);
    }
    mKeyWasDown = mKeyDown;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS && mouseSteering) {
      mouseSteering = false;
      glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }

    float linear = 0.0f;
    float angular = 0.0f;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
      linear += maxSpeed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
      linear -= maxSpeed;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
      angular += 1.0f; // ROS +angular.z = Left
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
      angular -= 1.0f; // ROS -angular.z = Right

    if (mouseSteering) {
      double curMouseX = 0.0;
      glfwGetCursorPos(window, &curMouseX, nullptr);
      double deltaX = curMouseX - lastMouseX;
      lastMouseX = curMouseX;

      angular -= (float)(deltaX * mouseSens);
    }

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
      linear = 0.0f;
      angular = 0.0f;
    }

    if (linear > 1.0f)
      linear = 1.0f;
    if (linear < -1.0f)
      linear = -1.0f;
    if (angular > 1.0f)
      angular = 1.0f;
    if (angular < -1.0f)
      angular = -1.0f;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2(30, 30), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(420, 340), ImGuiCond_FirstUseEver);
    ImGui::Begin("Rocker-Bogie Telemetry & Control");

    ImGui::Text("Controls: W/S = Drive | A/D = Steer | M = Toggle Mouse Lock");
    ImGui::Separator();

    ImGui::SliderFloat("Max Linear Speed", &maxSpeed, 0.1f, 1.0f);
    ImGui::SliderFloat("Mouse Sensitivity", &mouseSens, 0.005f, 0.10f);

    if (ImGui::Checkbox("Mouse Steering Lock (M)", &mouseSteering)) {
      glfwSetInputMode(window, GLFW_CURSOR,
                       mouseSteering ? GLFW_CURSOR_DISABLED
                                     : GLFW_CURSOR_NORMAL);
      glfwGetCursorPos(window, &lastMouseX, nullptr);
    }

    ImGui::Separator();

    ImGui::Text("Linear Velocity (X): %+.2f", linear);
    ImGui::ProgressBar((linear + 1.0f) * 0.5f, ImVec2(-1.0f, 0.0f));

    ImGui::Text("Angular Steering (Z): %+.2f", angular);
    ImGui::ProgressBar((angular + 1.0f) * 0.5f, ImVec2(-1.0f, 0.0f));

    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.1f, 0.1f, 1.0f));
    if (ImGui::Button("EMERGENCY STOP (SPACE)", ImVec2(-1.0f, 45.0f))) {
      linear = 0.0f;
      angular = 0.0f;
    }
    ImGui::PopStyleColor();

    ImGui::End();

    geometry_msgs::Twist msg;
    msg.linear.x = linear;
    msg.angular.z = angular;
    cmd_pub.publish(msg);

    ImGui::Render();
    int display_w, display_h;
    glfwGetFramebufferSize(window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);
    glClearColor(0.10f, 0.12f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glfwSwapBuffers(window);
    ros::spinOnce();
  }

  geometry_msgs::Twist stop_msg;
  cmd_pub.publish(stop_msg);

  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
  glfwDestroyWindow(window);
  glfwTerminate();

  return 0;
}
