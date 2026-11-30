#include <ros/ros.h>
#include <std_msgs/String.h>

int main(int argc, char **argv) {
  ros::init(argc, argv, "rasberry");
  ros::NodeHandle nh;

  auto dev_pub = nh.advertise<std_msgs::String>("rasberry_node", 10);

  auto esp_pub = nh.advertise<std_msgs::String>("to_esp", 10);

  auto img_pub = nh.advertise<std_msgs::String>("rimage_node", 10);

  auto sensor_callback = [&](const std_msgs::String::ConstPtr &msg) {
    ROS_INFO("Rasberry -> Dev: '%s'", msg->data.c_str());
    dev_pub.publish(*msg);
  };

  auto cmd_callback = [&](const std_msgs::String::ConstPtr &msg) {
    ROS_INFO("Rasberry -> ESP: '%s'", msg->data.c_str());
    esp_pub.publish(*msg);
  };

  auto img_callback = [&](const std_msgs::String::ConstPtr &msg) {
    ROS_INFO("rimg->dev '%s'", msg->data.c_str());
    img_pub.publish(*msg);
  };

  ros::Subscriber esp_sub =
      nh.subscribe<std_msgs::String>("esp_node", 10, sensor_callback);
  ros::Subscriber lidar_sub =
      nh.subscribe<std_msgs::String>("sensors_lidar", 10, sensor_callback);

  ros::Subscriber cmd_sub =
      nh.subscribe<std_msgs::String>("pseudo_node", 10, cmd_callback);

  ros::Subscriber img_sub = nh.subscribe<std_msgs::String>(
      "spectrometer_publisher", 10, img_callback);
  ros::spin();
  return 0;
}
