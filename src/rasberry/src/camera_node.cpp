#include <cv_bridge/cv_bridge.h>
#include <image_transport/image_transport.h>
#include <opencv2/highgui/highgui.hpp>
#include <ros/ros.h>

int main(int argc, char **argv) {
  // 1. Initialize the ROS node
  ros::init(argc, argv, "camera_node");
  ros::NodeHandle nh;

  // 2. Set up the image_transport publisher
  image_transport::ImageTransport it(nh);
  image_transport::Publisher pub = it.advertise("camera/image_raw", 1);

  // 3. Open the default camera (/dev/video0)
  cv::VideoCapture cap(0);
  if (!cap.isOpened()) {
    ROS_ERROR("Could not open video device.");
    return -1;
  }

  cv::Mat frame;
  sensor_msgs::ImagePtr msg;
  ros::Rate loop_rate(30); // Run at 30 Hz

  ROS_INFO("Camera node started. Publishing to /camera/image_raw...");

  while (nh.ok()) {
    // 4. Capture a frame from the camera
    cap >> frame;

    if (!frame.empty()) {
      // 5. Convert OpenCV Mat to ROS Image message
      std_msgs::Header header;
      header.stamp = ros::Time::now();
      header.frame_id = "camera_link";

      msg = cv_bridge::CvImage(header, "bgr8", frame).toImageMsg();

      // 6. Publish the message
      pub.publish(msg);
    } else {
      ROS_WARN("Captured empty frame.");
    }

    ros::spinOnce();
    loop_rate.sleep();
  }

  // Release the camera when shutting down
  cap.release();
  return 0;
}
