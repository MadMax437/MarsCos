#include <ros/ros.h>
#include <std_msgs/String.h>

void rasberryCallback(const std_msgs::String::ConstPtr &msg) {
  ROS_INFO("Dev Node heard from rasberry: '%s'", msg->data.c_str());
}

void secondCallback(const std_msgs::String::ConstPtr &msg) {
  ROS_INFO("Dev Node heard from second topic: '%s'", msg->data.c_str());
}

int main(int argc, char **argv) {
  ros::init(argc, argv, "dev_computer_node");
  ros::NodeHandle nh;

  ros::Subscriber sub1 = nh.subscribe("rasberry_node", 10, rasberryCallback);
  ros::Subscriber sub2 = nh.subscribe("rimage_node", 10, secondCallback);

  ros::spin();
  return 0;
}
