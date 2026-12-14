#include <cv_bridge/cv_bridge.h>
#include <geometry_msgs/Twist.h>
#include <image_transport/image_transport.h>
#include <ros/ros.h>
#include <sensor_msgs/image_encodings.h>
#include <std_msgs/String.h>

#include "../include/imgui/imgui.h"
#include "../include/imgui/imgui_impl_glfw.h"
#include "../include/imgui/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include "../include/stb_image.h"

#include <algorithm>
#include <cstdlib>
#include <fcntl.h>
#include <pty.h>
#include <signal.h>
#include <string>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vterm.h>

std::string latest_peak_log = "Waiting for spectrometer peak data...";

void peakLogCallback(const std_msgs::String::ConstPtr &msg) {
  latest_peak_log = msg->data;
}

struct IndependentTerminal {
  int master_fd = -1;
  pid_t child_pid = -1;
  VTerm *vt = nullptr;
  VTermScreen *vts = nullptr;
  int rows = 24;
  int cols = 80;
  bool initialized = false;
  bool is_hovered = false;

  void init(const std::string &shell_cmd) {
    if (initialized)
      return;

    std::string pkg_dir =
        std::string(std::getenv("HOME")) + "/Projects/src/computer";
    chdir(pkg_dir.c_str());

    struct winsize ws = {(unsigned short)rows, (unsigned short)cols, 0, 0};
    child_pid = forkpty(&master_fd, nullptr, nullptr, &ws);
    if (child_pid == 0) {
      setenv("TERM", "xterm-256color", 1);
      execlp("/bin/bash", "/bin/bash", "-c", shell_cmd.c_str(), nullptr);
      _exit(1);
    }
    fcntl(master_fd, F_SETFL, fcntl(master_fd, F_GETFL, 0) | O_NONBLOCK);

    vt = vterm_new(rows, cols);
    vterm_set_utf8(vt, 1);
    vts = vterm_obtain_screen(vt);
    vterm_screen_reset(vts, 1);
    initialized = true;
  }

  void draw(const char *child_id) {
    ImGui::BeginChild(child_id, ImVec2(0, 0), true,
                      ImGuiWindowFlags_NoScrollbar |
                          ImGuiWindowFlags_NoScrollWithMouse);

    ImVec2 avail = ImGui::GetContentRegionAvail();
    ImVec2 char_sz = ImGui::CalcTextSize("M");
    int new_cols = std::max(1, (int)(avail.x / char_sz.x));
    int new_rows = std::max(1, (int)(avail.y / char_sz.y));

    if (new_cols != cols || new_rows != rows) {
      cols = new_cols;
      rows = new_rows;
      vterm_set_size(vt, rows, cols);
      struct winsize ws = {(unsigned short)rows, (unsigned short)cols, 0, 0};
      ioctl(master_fd, TIOCSWINSZ, &ws);
    }

    char buf[4096];
    ssize_t n;
    while ((n = read(master_fd, buf, sizeof(buf))) > 0) {
      vterm_input_write(vt, buf, n);
    }

    is_hovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);
    if (is_hovered) {
      ImGui::SetWindowFocus();
    } else if (ImGui::IsWindowFocused(ImGuiHoveredFlags_RootAndChildWindows)) {
      ImGui::SetWindowFocus(nullptr);
    }

    if (is_hovered) {
      ImGuiIO &io = ImGui::GetIO();
      for (int i = 0; i < io.InputQueueCharacters.Size; i++) {
        vterm_keyboard_unichar(vt, io.InputQueueCharacters[i], VTERM_MOD_NONE);
      }
      if (ImGui::IsKeyPressed(ImGuiKey_Enter))
        vterm_keyboard_key(vt, VTERM_KEY_ENTER, VTERM_MOD_NONE);
      if (ImGui::IsKeyPressed(ImGuiKey_Backspace))
        vterm_keyboard_key(vt, VTERM_KEY_BACKSPACE, VTERM_MOD_NONE);
      if (ImGui::IsKeyPressed(ImGuiKey_Tab))
        vterm_keyboard_key(vt, VTERM_KEY_TAB, VTERM_MOD_NONE);
      if (ImGui::IsKeyPressed(ImGuiKey_Escape))
        vterm_keyboard_key(vt, VTERM_KEY_ESCAPE, VTERM_MOD_NONE);
      if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))
        vterm_keyboard_key(vt, VTERM_KEY_UP, VTERM_MOD_NONE);
      if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
        vterm_keyboard_key(vt, VTERM_KEY_DOWN, VTERM_MOD_NONE);
      if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow))
        vterm_keyboard_key(vt, VTERM_KEY_LEFT, VTERM_MOD_NONE);
      if (ImGui::IsKeyPressed(ImGuiKey_RightArrow))
        vterm_keyboard_key(vt, VTERM_KEY_RIGHT, VTERM_MOD_NONE);
      if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_C)) {
        vterm_keyboard_unichar(vt, 'c', VTERM_MOD_CTRL);
      }

      char out[256];
      size_t out_len;
      while ((out_len = vterm_output_read(vt, out, sizeof(out))) > 0) {
        write(master_fd, out, out_len);
      }
    }

    ImDrawList *draw_list = ImGui::GetWindowDrawList();
    ImVec2 origin = ImGui::GetCursorScreenPos();

    for (int r = 0; r < rows; r++) {
      for (int c = 0; c < cols; c++) {
        VTermScreenCell cell;
        vterm_screen_get_cell(vts, {r, c}, &cell);
        vterm_screen_convert_color_to_rgb(vts, &cell.bg);
        vterm_screen_convert_color_to_rgb(vts, &cell.fg);

        ImVec2 p_min(origin.x + c * char_sz.x, origin.y + r * char_sz.y);
        ImVec2 p_max(p_min.x + char_sz.x, p_min.y + char_sz.y);

        draw_list->AddRectFilled(p_min, p_max,
                                 IM_COL32(cell.bg.rgb.red, cell.bg.rgb.green,
                                          cell.bg.rgb.blue, 210));

        if (cell.chars[0] != 0 && cell.chars[0] < 128) {
          char text[2] = {(char)cell.chars[0], '\0'};
          draw_list->AddText(p_min,
                             IM_COL32(cell.fg.rgb.red, cell.fg.rgb.green,
                                      cell.fg.rgb.blue, 255),
                             text);
        }
      }
    }

    VTermPos cursor_pos;
    vterm_state_get_cursorpos(vterm_obtain_state(vt), &cursor_pos);
    ImVec2 c_min(origin.x + cursor_pos.col * char_sz.x,
                 origin.y + cursor_pos.row * char_sz.y);
    ImVec2 c_max(c_min.x + char_sz.x, c_min.y + char_sz.y);
    draw_list->AddRectFilled(c_min, c_max, IM_COL32(46, 140, 250, 160));

    ImGui::Dummy(ImVec2(cols * char_sz.x, rows * char_sz.y));
    ImGui::EndChild();
  }

  void shutdown() {
    if (!initialized)
      return;
    if (vt) {
      vterm_free(vt);
      vt = nullptr;
    }
    if (master_fd != -1) {
      close(master_fd);
      master_fd = -1;
    }
    if (child_pid > 0) {
      kill(child_pid, SIGHUP);
      waitpid(child_pid, nullptr, WNOHANG);
      child_pid = -1;
    }
    initialized = false;
    is_hovered = false;
  }
};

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
  ros::Subscriber peak_sub =
      nh.subscribe("/spectrometer/peaks_log", 1, peakLogCallback);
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
  glfwSwapInterval(1);
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  SetupImGuiStyle();
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init("#version 330");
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

  IndependentTerminal nav_term;
  IndependentTerminal general_term;
  while (!glfwWindowShouldClose(window) && ros::ok()) {
    glfwPollEvents();
    ros::spinOnce();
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
      if (!isLatched && mouseSteering) {
        mouseSteering = false;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
      }
    }
    wasPressed = altCPressed;
    if (isLatched) {

      nav_term.shutdown();

      if (!general_term.is_hovered && !nav_term.is_hovered) {
        bool mKeyDown = (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS);
        if (mKeyDown && !mKeyWasDown) {
          mouseSteering = !mouseSteering;
          glfwSetInputMode(window, GLFW_CURSOR,
                           mouseSteering ? GLFW_CURSOR_DISABLED
                                         : GLFW_CURSOR_NORMAL);
          glfwGetCursorPos(window, &lastMouseX, nullptr);
        }
        mKeyWasDown = mKeyDown;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
          linear += maxSpeed;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
          linear -= maxSpeed;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
          angular += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
          angular -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
          linear = 0.0f;
          angular = 0.0f;
        }
      }
      if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS && mouseSteering) {
        mouseSteering = false;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
      }
      if (mouseSteering) {
        double curMouseX = 0.0;
        glfwGetCursorPos(window, &curMouseX, nullptr);
        double deltaX = curMouseX - lastMouseX;
        lastMouseX = curMouseX;
        angular -= (float)(deltaX * mouseSens);
      }
      linear = std::max(-1.0f, std::min(1.0f, linear));
      angular = std::max(-1.0f, std::min(1.0f, angular));
    } else {

      nav_term.init("source ~/Projects/devel/setup.bash && rosrun computer "
                    "pre_nav; exec bash");
      ImGui::SetNextWindowPos(ImVec2(30, 390), ImGuiCond_FirstUseEver);
      ImGui::SetNextWindowSize(ImVec2(420, 300), ImGuiCond_FirstUseEver);
      if (ImGui::Begin("Pre planned navigation")) {
        nav_term.draw("nav_term_child");
      }
      ImGui::End();
    }

    ImGui::SetNextWindowPos(ImVec2(30, 30), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(420, 340), ImGuiCond_FirstUseEver);
    ImGui::Begin("Rocker-Bogie Telemetry & Control");
    ImGui::Text("Mode (Press Alt+C): %s",
                isLatched ? "MANUAL CONTROL" : "PRE-PLANNED NAVIGATION");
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

    ImGui::SetNextWindowPos(ImVec2(470, 30), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(380, 340), ImGuiCond_FirstUseEver);
    ImGui::Begin("Genral");
    if (ImGui::BeginTabBar("Tabs")) {
      if (ImGui::BeginTabItem("Camera")) {

        main_cam.draw();
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem("Terminal")) {

        general_term.init("source ~/Projects/devel/setup.bash && exec bash");
        ImGui::SetNextWindowPos(ImVec2(870, 30), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(380, 340), ImGuiCond_FirstUseEver);
        general_term.draw("gen_term_child");
        ImGui::EndTabItem();
      }
      ImGui::EndTabBar();
    }
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(470, 390), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(780, 300), ImGuiCond_FirstUseEver);
    ImGui::Begin("Spectrometer Camera");
    if (ImGui::BeginTabBar("Tabs")) {
      if (ImGui::BeginTabItem("Camera")) {
        spec_cam.draw();
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem("Graph")) {
        spec_graph.draw();
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem("Log")) {
        ImGui::BeginChild("PeakLogRegion", ImVec2(0, 0), true);
        ImGui::TextUnformatted(latest_peak_log.c_str());
        ImGui::EndChild();
        ImGui::EndTabItem();
      }
      ImGui::EndTabBar();
    }

    ImGui::End();
    if (isLatched) {
      geometry_msgs::Twist cmd;
      cmd.linear.x = linear;
      cmd.angular.z = angular;
      cmd_pub.publish(cmd);
    }

    ImGui::Render();
    int display_w, display_h;
    glfwGetFramebufferSize(window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);
    glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(window);
  }

  nav_term.shutdown();
  general_term.shutdown();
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
