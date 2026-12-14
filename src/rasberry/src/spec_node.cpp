#include <cv_bridge/cv_bridge.h>
#include <image_transport/image_transport.h>
#include <opencv2/highgui/highgui.hpp>
#include <ros/ros.h>

int main(int argc, char **argv) {
  ros::init(argc, argv, "spec_node");
  ros::NodeHandle nh;

  image_transport::ImageTransport it(nh);
  image_transport::Publisher pub = it.advertise("spec/image_raw", 1);

  cv::VideoCapture cap(0);
  if (!cap.isOpened()) {
    ROS_ERROR("Could not open video device.");
    return -1;
  }

  cv::Mat frame;
  sensor_msgs::ImagePtr msg;
  ros::Rate loop_rate(30);

  ROS_INFO("Camera node started. Publishing to /spec/image_raw...");

  while (nh.ok()) {
    cap >> frame;

    if (!frame.empty()) {
      std_msgs::Header header;
      header.stamp = ros::Time::now();
      header.frame_id = "spec_link";

      msg = cv_bridge::CvImage(header, "bgr8", frame).toImageMsg();

      pub.publish(msg);
    } else {
      ROS_WARN("Captured empty frame.");
    }

    ros::spinOnce();
    loop_rate.sleep();
  }

  cap.release();
  return 0;
}
