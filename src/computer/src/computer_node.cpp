#include <cv_bridge/cv_bridge.h>
#include <geometry_msgs/Twist.h>
#include <image_transport/image_transport.h>
#include <ros/ros.h>
#include <sensor_msgs/image_encodings.h>

#include "../include/imgui/imgui.h"
#include "../include/imgui/imgui_impl_glfw.h"
#include "../include/imgui/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include "../include/stb_image.h"
#include <cstdlib>

#include <string>

#include "../include/imgui_terminal/terminal.h"
#include <memory>
#include <unistd.h>
#include <vector>

// Helper struct to receive a ROS image topic and bind it to an OpenGL texture
struct CameraFeed {
  image_transport::Subscriber sub;
  GLuint texture_id = 0;
  int width = 0;
  int height = 0;
  cv::Mat latest_frame;
  bool new_frame = false;

  void init(image_transport::ImageTransport &it, const std::string &topic) {
    glGenTextures(1, &texture_id);
    glBindTexture(GL_TEXTURE_2D, texture_id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);

    sub = it.subscribe(topic, 1, &CameraFeed::callback, this);
  }

  void callback(const sensor_msgs::ImageConstPtr &msg) {
    try {
      cv_bridge::CvImageConstPtr cv_ptr =
          cv_bridge::toCvShare(msg, sensor_msgs::image_encodings::RGB8);
      latest_frame = cv_ptr->image.clone();
      new_frame = true;
    } catch (cv_bridge::Exception &e) {
      ROS_ERROR("cv_bridge exception: %s", e.what());
    }
  }

  void draw() {
    if (new_frame && !latest_frame.empty()) {
      width = latest_frame.cols;
      height = latest_frame.rows;

      glBindTexture(GL_TEXTURE_2D, texture_id);
      glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB,
                   GL_UNSIGNED_BYTE, latest_frame.data);
      glBindTexture(GL_TEXTURE_2D, 0);
      new_frame = false;
    }

    if (width > 0 && height > 0) {
      // Scale image to fit inside the ImGui window while keeping aspect ratio
      ImVec2 avail = ImGui::GetContentRegionAvail();
      float aspect = (float)width / (float)height;
      float draw_w = avail.x;
      float draw_h = draw_w / aspect;
      if (draw_h > avail.y && avail.y > 0) {
        draw_h = avail.y;
        draw_w = draw_h * aspect;
      }
      ImGui::Image((ImTextureID)(intptr_t)texture_id, ImVec2(draw_w, draw_h));
    } else {
      ImGui::Text("Waiting for frames on %s...", sub.getTopic().c_str());
    }
  }

  void cleanup() {
    if (texture_id != 0) {
      glDeleteTextures(1, &texture_id);
      texture_id = 0;
    }
  }
};

GLuint LoadBackgroundTexture(const std::string &filepath) {
  int width, height, channels;
  // Force 4 channels (RGBA) so alignment is always cleanly 4-byte aligned
  unsigned char *data =
      stbi_load(filepath.c_str(), &width, &height, &channels, 4);
  if (!data) {
    ROS_WARN("Could not load background image from: %s", filepath.c_str());
    return 0;
  }

  GLuint tex_id = 0;
  glGenTextures(1, &tex_id);
  glBindTexture(GL_TEXTURE_2D, tex_id);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, data);
  glBindTexture(GL_TEXTURE_2D, 0);

  stbi_image_free(data);
  return tex_id;
}

void SetupImGuiStyle() {
  ImGui::StyleColorsDark();
  ImGuiStyle &style = ImGui::GetStyle();

  style.WindowRounding = 8.0f;
  style.ChildRounding = 6.0f;
  style.FrameRounding = 5.0f;
  style.PopupRounding = 6.0f;
  style.ScrollbarRounding = 6.0f;
  style.GrabRounding = 5.0f;
  style.TabRounding = 5.0f;

  style.WindowBorderSize = 1.5f;
  style.FrameBorderSize = 1.0f;
  style.PopupBorderSize = 1.0f;

  style.WindowPadding = ImVec2(12.0f, 12.0f);
  style.FramePadding = ImVec2(8.0f, 5.0f);
  style.ItemSpacing = ImVec2(8.0f, 6.0f);

  ImVec4 *colors = style.Colors;

  const ImVec4 bgDark = ImVec4(0.06f, 0.08f, 0.11f, 0.72f);
  const ImVec4 bgElement = ImVec4(0.10f, 0.13f, 0.18f, 0.80f);
  const ImVec4 blueOutline = ImVec4(0.18f, 0.55f, 0.98f, 0.85f);
  const ImVec4 blueDim = ImVec4(0.14f, 0.42f, 0.78f, 0.55f);
  const ImVec4 blueHover = ImVec4(0.24f, 0.62f, 1.00f, 0.90f);
  const ImVec4 blueActive = ImVec4(0.12f, 0.45f, 0.85f, 1.00f);

  colors[ImGuiCol_Text] = ImVec4(0.92f, 0.95f, 0.99f, 1.00f);
  colors[ImGuiCol_TextDisabled] = ImVec4(0.45f, 0.52f, 0.62f, 1.00f);
  colors[ImGuiCol_WindowBg] = bgDark;
  colors[ImGuiCol_ChildBg] = ImVec4(0.05f, 0.07f, 0.10f, 0.45f);
  colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.09f, 0.13f, 0.88f);
  colors[ImGuiCol_Border] = blueOutline;
  colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
  colors[ImGuiCol_FrameBg] = bgElement;
  colors[ImGuiCol_FrameBgHovered] = ImVec4(0.14f, 0.20f, 0.28f, 0.90f);
  colors[ImGuiCol_FrameBgActive] = ImVec4(0.16f, 0.25f, 0.36f, 1.00f);
  colors[ImGuiCol_TitleBg] = ImVec4(0.05f, 0.07f, 0.10f, 0.85f);
  colors[ImGuiCol_TitleBgActive] = ImVec4(0.08f, 0.14f, 0.22f, 0.92f);
  colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.05f, 0.07f, 0.10f, 0.60f);
  colors[ImGuiCol_Button] = blueDim;
  colors[ImGuiCol_ButtonHovered] = blueHover;
  colors[ImGuiCol_ButtonActive] = blueActive;
  colors[ImGuiCol_Header] = blueDim;
  colors[ImGuiCol_HeaderHovered] = blueHover;
  colors[ImGuiCol_HeaderActive] = blueActive;
  colors[ImGuiCol_CheckMark] = blueHover;
  colors[ImGuiCol_SliderGrab] = blueOutline;
  colors[ImGuiCol_SliderGrabActive] = blueHover;
  colors[ImGuiCol_Tab] = ImVec4(0.08f, 0.12f, 0.18f, 0.85f);
  colors[ImGuiCol_TabHovered] = blueHover;
  colors[ImGuiCol_TabSelected] = blueActive;
  colors[ImGuiCol_Separator] = blueDim;
  colors[ImGuiCol_SeparatorHovered] = blueHover;
  colors[ImGuiCol_ResizeGrip] = blueDim;
  colors[ImGuiCol_ResizeGripHovered] = blueHover;
  colors[ImGuiCol_ResizeGripActive] = blueActive;
}

int main(int argc, char **argv) {
  ros::init(argc, argv, "computer_node");
  ros::NodeHandle nh;
  image_transport::ImageTransport it(nh);
  ros::Publisher cmd_pub = nh.advertise<geometry_msgs::Twist>("/cmd_vel", 10);

  if (!glfwInit()) {
    ROS_ERROR("Failed to initialize GLFW!");
    return 1;
  }
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window =
      glfwCreateWindow(1280, 720, "Rocker-Bogie Control", NULL, NULL);
  if (!window) {
    ROS_ERROR("Failed to create GLFW window!");
    glfwTerminate();
    return 1;
  }
  glfwMakeContextCurrent(window);
  glfwSwapInterval(1); // Enable V-Sync (~60 Hz loop)

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  SetupImGuiStyle();
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init("#version 330");

  // Initialize camera feeds & Python spectrometer graph feed
  CameraFeed main_cam;
  main_cam.init(it, "/camera/image_raw");

  CameraFeed spec_cam;
  spec_cam.init(it, "/spectrometer/image_raw");

  CameraFeed spec_graph;
  spec_graph.init(it, "/spectrometer/graph");

  std::string home_dir = std::getenv("HOME");
  GLuint bg_texture = LoadBackgroundTexture(
      home_dir + "/Projects/src/computer/mars_background.jpg");

  float maxSpeed = 0.8f;
  float mouseSens = 0.02f;
  bool mouseSteering = false;
  bool mKeyWasDown = false;
  double lastMouseX = 0.0;
  bool isLatched = false;
  bool wasPressed = false;

  Terminal latched_term;
  bool latched_term_init = false;
  char latched_label[32] = "navigation_init";

  while (!glfwWindowShouldClose(window) && ros::ok()) {
    glfwPollEvents();
    ros::spinOnce(); // Process incoming ROS image callbacks

    // Start ONE ImGui frame for the whole loop iteration
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    if (bg_texture != 0) {
      ImGuiViewport *viewport = ImGui::GetMainViewport();
      ImGui::GetBackgroundDrawList()->AddImage(
          (ImTextureID)(intptr_t)bg_texture, viewport->Pos,
          ImVec2(viewport->Pos.x + viewport->Size.x,
                 viewport->Pos.y + viewport->Size.y));
    }

    float linear = 0.0f;
    float angular = 0.0f;

    bool altDown = (glfwGetKey(window, GLFW_KEY_LEFT_ALT) == GLFW_PRESS) ||
                   (glfwGetKey(window, GLFW_KEY_RIGHT_ALT) == GLFW_PRESS);
    bool altCPressed =
        altDown && (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS);

    if (altCPressed && !wasPressed) {
      isLatched = !isLatched;

      // Unlock cursor if leaving manual control while mouse steering is active
      if (!isLatched && mouseSteering) {
        mouseSteering = false;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
      }
    }
    wasPressed = altCPressed;

    if (isLatched) {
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
    } else {
      // 1. Initialize the terminal once
      if (!latched_term_init) {
        std::string pkg_dir =
            std::string(std::getenv("HOME")) + "/Projects/src/computer";
        chdir(pkg_dir.c_str());
        latched_term.init(80, 24, nullptr);
        latched_term.init(80, 24, nullptr);
        latched_term_init = true;
      }

      // 2. Combine your custom label with a fixed ImGui ID
      char nav_title[64];
      snprintf(nav_title, sizeof(nav_title),
               "Pre planned navigation - %s###nav_term", latched_label);

      // 3. Draw Auto Nav window with the embedded terminal inside
      ImGui::SetNextWindowSize(ImVec2(700, 420), ImGuiCond_FirstUseEver);
      if (ImGui::Begin(nav_title)) {
        ImGui::SetNextItemWidth(160.0f);
        ImGui::InputText("Rename##nav", latched_label, sizeof(latched_label));
        ImGui::Separator();

        latched_term.draw_canvas();
      }
      ImGui::End();
    }

    // --- Telemetry & Control Window ---
    ImGui::SetNextWindowPos(ImVec2(30, 30), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(420, 340), ImGuiCond_FirstUseEver);
    ImGui::Begin("Rocker-Bogie Telemetry & Control");

    ImGui::Text("Mode (Press C): %s",
                isLatched ? "MANUAL CONTROL" : "PRE PLANNED NAVIGATION");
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
      isLatched = true; // Force manual override on E-Stop
    }
    ImGui::PopStyleColor();

    ImGui::End();

    // --- Main Camera Window ---
    ImGui::SetNextWindowPos(ImVec2(470, 30), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(380, 300), ImGuiCond_FirstUseEver);
    ImGui::Begin("Genral");

    if (ImGui::BeginTabBar("tabs")) {
      if (ImGui::BeginTabItem("Camera")) {
        main_cam.draw();
        ImGui::EndTabItem();
      }
    }
    ImGui::EndTabBar();
    ImGui::End();

    // --- Spectrometer Camera Window ---
    ImGui::Begin("Spectrometer Camera");

    if (ImGui::BeginTabBar("Tabs")) {
      if (ImGui::BeginTabItem("Camera")) {
        spec_cam.draw();
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem("resultant graph")) {
        spec_graph.draw();
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem("recordings")) {
        ImGui::EndTabItem();
      }
    }
    ImGui::EndTabBar();
    ImGui::End();

    // Publish /cmd_vel only when manual control is active
    if (isLatched) {
      geometry_msgs::Twist msg;
      msg.linear.x = linear;
      msg.angular.z = angular;
      cmd_pub.publish(msg);
    }

    // Render ImGui & swap OpenGL buffers
    ImGui::Render();
    int display_w, display_h;
    glfwGetFramebufferSize(window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);
    glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glfwSwapBuffers(window);
  }

  // Clean up OpenGL textures, ImGui, and GLFW once at program exit
  main_cam.cleanup();
  spec_cam.cleanup();
  spec_graph.cleanup();
  if (bg_texture != 0) {
    glDeleteTextures(1, &bg_texture);
  }

  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();

  glfwDestroyWindow(window);
  glfwTerminate();

  return 0;
}
