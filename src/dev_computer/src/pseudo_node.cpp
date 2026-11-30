#include <chrono>
#include <ros/ros.h>
#include <std_msgs/String.h>

int main(int argc, char **argv) {
  ros::init(argc, argv, "pseudo_node");
  ros::NodeHandle nh;

  ros::Publisher pub = nh.advertise<std_msgs::String>("pseudo_node", 10);

  // Create a 1-second timer that runs the inline code block on every tick
  ros::Timer timer =
      nh.createTimer(ros::Duration(1.0), [&](const ros::TimerEvent &) {
        std_msgs::String msg;
        msg.data = "Motor Data";

        ROS_INFO("pseudo: '%s'", msg.data.c_str());
        pub.publish(msg);
      });

  // Hand control over to ROS to trigger the timer automatically
  ros::spin();

  return 0;
}
