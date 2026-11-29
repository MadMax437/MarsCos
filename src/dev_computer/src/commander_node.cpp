#include <ros/ros.h>
#include <std_msgs/String.h>

void callback(const std_msgs::String::ConstPtr &msg) {
  ROS_INFO("Dev Node heard: '%s'", msg->data.c_str());
}

int main(int argc, char **argv) {
  ros::init(argc, argv, "dev_computer_node");
  ros::NodeHandle nh;
  ros::Subscriber sub =
      nh.subscribe("/dev_computer/rover_status", 10, callback);
  ros::spin();
  return 0;
}
