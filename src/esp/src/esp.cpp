#include <ros/ros.h>
#include <std_msgs/String.h>

int main(int argc, char **argv) {
  ros::init(argc, argv, "esp");
  ros::NodeHandle nh;

  auto dev_pub = nh.advertise<std_msgs::String>("esp_node", 10);

  auto motor_pub = nh.advertise<std_msgs::String>("to_motor", 10);

  auto sensor_callback = [&](const std_msgs::String::ConstPtr &msg) {
    ROS_INFO("esp -> Rasberry: '%s'", msg->data.c_str());
    dev_pub.publish(*msg);
  };

  auto cmd_callback = [&](const std_msgs::String::ConstPtr &msg) {
    ROS_INFO("esp -> motor: '%s'", msg->data.c_str());
    motor_pub.publish(*msg);
  };

  ros::Subscriber encoders_sub =
      nh.subscribe<std_msgs::String>("sensors_encoders", 10, sensor_callback);
  ros::Subscriber imu_sub =
      nh.subscribe<std_msgs::String>("sensors_imu", 10, sensor_callback);

  ros::Subscriber motor_sub =
      nh.subscribe<std_msgs::String>("to_esp", 10, cmd_callback);

  ros::spin();
  return 0;
}
