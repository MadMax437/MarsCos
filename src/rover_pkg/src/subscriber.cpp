#include <ros/ros.h>
#include <std_msgs/String.h>

ros::Publisher dev_pub;

void callback(const std_msgs::String::ConstPtr &msg) {
  ROS_INFO("Rover Subscriber heard: '%s'", msg->data.c_str());
  dev_pub.publish(*msg);
}

int main(int argc, char **argv) {
  ros::init(argc, argv, "rover_subscriber");
  ros::NodeHandle nh;
  dev_pub = nh.advertise<std_msgs::String>("/dev_computer/rover_status", 10);
  ros::Subscriber sub = nh.subscribe("rover_status", 10, callback);
  ros::spin();
  return 0;
}
