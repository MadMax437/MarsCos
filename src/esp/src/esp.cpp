#include <ros/ros.h>
#include <sstream>
#include <std_msgs/String.h>

void encodersCallback(const std_msgs::String::ConstPtr &msg) {
  ROS_INFO("%s", msg->data.c_str());
}
void imuCallback(const std_msgs::String::ConstPtr &msg) {
  ROS_INFO("%s", msg->data.c_str());
}

int main(int argc, char **argv) {
  ros::init(argc, argv, "esp");
  ros::NodeHandle n;
  ros::Subscriber encoders_sub =
      n.subscribe("encoders", 1000, encodersCallback);
  ros::Subscriber imu_sub = n.subscribe("imu", 1000, imuCallback);

  ros::Publisher esp_motors_pub =
      n.advertise<std_msgs::String>("esp_motors", 1000);
  ros::Rate loop_rate(10);

  int count = 0;
  while (ros::ok()) {
    std_msgs::String msg;

    std::stringstream ss;
    ss << "drivers ready" << count;
    msg.data = ss.str();

    ROS_INFO("%s", msg.data.c_str());

    esp_motors_pub.publish(msg);

    ros::spinOnce();
    loop_rate.sleep();
    ++count;
  }

  ros::spin();
  return 0;
}
