#include <chrono>
#include <ros/ros.h>
#include <std_msgs/String.h>

int main(int argc, char **argv) {
  ros::init(argc, argv, "rover_publisher");
  ros::NodeHandle nh;

  ros::Publisher pub = nh.advertise<std_msgs::String>("rover_status", 10);

  // Create a 1-second timer that runs the inline code block on every tick
  ros::Timer timer =
      nh.createTimer(ros::Duration(1.0), [&](const ros::TimerEvent &) {
        std_msgs::String msg;
        msg.data = "Rover online and ready!";

        ROS_INFO("Rover Publisher sending: '%s'", msg.data.c_str());
        pub.publish(msg);
      });

  // Hand control over to ROS to trigger the timer automatically
  ros::spin();

  return 0;
}
