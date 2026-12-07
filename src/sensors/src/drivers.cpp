#include <ros/ros.h>
#include <std_msgs/String.h>

void callback(const std_msgs::String::ConstPtr &msg) {
  ROS_INFO("%s", msg->data.c_str());
}

int main(int argc, char **argv) {
  ros::init(argc, argv, "sensors_drivers");
  ros::NodeHandle n;
  ros::Subscriber sub = n.subscribe("esp_motors", 10, callback);

  ros::spin();
  return 0;
}
