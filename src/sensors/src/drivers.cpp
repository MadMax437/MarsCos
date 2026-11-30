#include <ros/ros.h>
#include <std_msgs/String.h>

void callback(const std_msgs::String::ConstPtr &msg) {
  ROS_INFO("Drivers heard: '%s'", msg->data.c_str());
}

int main(int argc, char **argv) {
  ros::init(argc, argv, "sensors_drivers");
  ros::NodeHandle nh;
  ros::Subscriber sub = nh.subscribe("to_motor", 10, callback);

  ROS_INFO("sensors_drivers node is online and listening to /to_motor...");
  ros::spin();
  return 0;
}
