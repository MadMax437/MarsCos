#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <geometry_msgs/Twist.h>
#include <ros/ros.h>
#include <termios.h>
#include <unistd.h>

int serial_fd = -1;

bool openSerialPort(const char *portName) {
  serial_fd = open(portName, O_RDWR | O_NOCTTY | O_SYNC);
  if (serial_fd < 0) {
    ROS_ERROR("Failed to open serial port %s: %s", portName, strerror(errno));
    return false;
  }

  struct termios tty;
  memset(&tty, 0, sizeof(tty));
  if (tcgetattr(serial_fd, &tty) != 0) {
    ROS_ERROR("Error from tcgetattr: %s", strerror(errno));
    return false;
  }

  cfsetospeed(&tty, B115200);
  cfsetispeed(&tty, B115200);

  tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8;
  tty.c_cflag |= (CLOCAL | CREAD);
  tty.c_cflag &= ~(PARENB | PARODD | CSTOPB | CRTSCTS);
  tty.c_iflag = 0;
  tty.c_oflag = 0;
  tty.c_lflag = 0;

  if (tcsetattr(serial_fd, TCSANOW, &tty) != 0) {
    ROS_ERROR("Error from tcsetattr: %s", strerror(errno));
    return false;
  }

  ROS_INFO("Connected to ESP32-C3 on %s at 115200 baud", portName);
  return true;
}
void cmdVelCallback(const geometry_msgs::Twist::ConstPtr &msg) {
  if (serial_fd < 0)
    return;

  char buffer[64];
  int len = snprintf(buffer, sizeof(buffer), "<%.2f,%.2f>\n", msg->linear.x,
                     msg->angular.z);

  if (len > 0) {
    write(serial_fd, buffer, len);
  }
}
int main(int argc, char **argv) {
  ros::init(argc, argv, "esp32_bridge_node");
  ros::NodeHandle nh;

  if (!openSerialPort("/dev/ttyACM0")) {
    return 1;
  }

  ros::Subscriber sub = nh.subscribe("/cmd_vel", 10, cmdVelCallback);

  ros::spin();

  write(serial_fd, "<0.00,0.00>\n", 12);
  close(serial_fd);
  return 0;
}
