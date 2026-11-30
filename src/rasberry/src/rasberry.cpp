#include <ros/ros.h>
#include <std_msgs/String.h>

ros::Publisher dev_pub;
ros::Publisher esp_pub;

void sensorCallback(const std_msgs::String::ConstPtr& msg) {
  ROS_INFO("Rasberry -> Dev: '%s'", msg->data.c_str());
  dev_pub.publish(*msg);
}

void cmdCallback(const std_msgs::String::ConstPtr& msg) {
  ROS_INFO("Rasberry -> ESP: '%s'", msg->data.c_str());
  esp_pub.publish(*msg);
}

int main(int argc, char** argv) {
  ros::init(argc, argv, "rasberry");
  ros::NodeHandle nh;

  dev_pub = nh.advertise<std_msgs::String>("rasberry_node", 10);
  esp_pub = nh.advertise<std_msgs::String>("to_esp", 10);

  ros::Subscriber esp_sub = nh.subscribe("esp_node", 10, sensorCallback);
  ros::Subscriber lidar_sub = nh.subscribe("sensors_lidar", 10, sensorCallback);
  ros::Subscriber cmd_sub = nh.subscribe("pseudo_node", 10, cmdCallback);

  ROS_INFO("Rasberry relay node online.");
  ros::spin();
  return 0;
}
