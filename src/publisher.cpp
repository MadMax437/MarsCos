#include <ros/ros.h>
#include <std_msgs/String.h>

class RoverPublisher {
public:
  RoverPublisher() {
    publisher_ = nh_.advertise<std_msgs::String>("rover_status", 10);
    timer_ = nh_.createTimer(ros::Duration(1.0), &RoverPublisher::publishStatus,
                             this);
  }

private:
  void publishStatus(const ros::TimerEvent &) {
    std_msgs::String message;
    message.data = "Mars Rover Online";
    publisher_.publish(message);
    ROS_INFO("Published: '%s'", message.data.c_str());
  }

  ros::NodeHandle nh_;
  ros::Publisher publisher_;
  ros::Timer timer_;
};

int main(int argc, char *argv[]) {
  ros::init(argc, argv, "rover_publisher");
  RoverPublisher node;
  ros::spin();
  return 0;
}
