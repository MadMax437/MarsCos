#include "ros/node_handle.h"
#include "ros/ros.h"
#include "std_msgs/String.h"
#include <sstream>

int main(int argc, char **argv) {
  ros::init(argc, argv, "encoders");

  ros::NodeHandle n;

  ros::Publisher encoders_pub = n.advertise<std_msgs::String>("encoders", 1000);

  ros::Rate loop_rate(10);

  int count = 0;
  while (ros::ok()) {
    std_msgs::String msg;

    std::stringstream ss;
    ss << "Encoders online" << count;
    msg.data = ss.str();

    ROS_INFO("%s", msg.data.c_str());

    encoders_pub.publish(msg);

    ros::spinOnce();
    loop_rate.sleep();
    ++count;
  }
  return 0;
}
