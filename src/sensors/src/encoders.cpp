#include <cmath>
#include <cstdio>
#include <nav_msgs/Odometry.h>
#include <ros/ros.h>
#include <std_msgs/String.h>
#include <tf/transform_broadcaster.h>

// --- Physical Rover Constants (Measure & adjust for your rover!) ---
const double WHEEL_RADIUS = 0.05; // 5 cm wheel radius (meters)
const double TRACK_WIDTH =
    0.30; // 30 cm distance between left & right wheels (meters)
const double TICKS_PER_REV = 600.0; // Encoder pulses per full wheel revolution
const double METERS_PER_TICK = (2.0 * M_PI * WHEEL_RADIUS) / TICKS_PER_REV;

// --- Encoder Tracking Variables ---
long left_ticks = 0, right_ticks = 0;
long prev_left_ticks = 0, prev_right_ticks = 0;
bool first_reading = true;

// Callback reads cumulative ticks from your "sensors_encoders" topic (format:
// "left,right")
void encoderCallback(const std_msgs::String::ConstPtr &msg) {
  long l = 0, r = 0;
  if (std::sscanf(msg->data.c_str(), "%ld,%ld", &l, &r) == 2) {
    left_ticks = l;
    right_ticks = r;
    if (first_reading) {
      prev_left_ticks = left_ticks;
      prev_right_ticks = right_ticks;
      first_reading = false;
    }
  }
}

int main(int argc, char **argv) {
  ros::init(argc, argv, "odometry_publisher");
  ros::NodeHandle n;

  ros::Publisher odom_pub = n.advertise<nav_msgs::Odometry>("/odom", 50);
  ros::Subscriber enc_sub =
      n.subscribe("sensors_encoders", 50, encoderCallback);
  tf::TransformBroadcaster odom_broadcaster;

  double x = 0.0;
  double y = 0.0;
  double th = 0.0;

  ros::Time current_time = ros::Time::now();
  ros::Time last_time = ros::Time::now();

  ros::Rate r(20.0); // 20 Hz update rate for move_base
  while (n.ok()) {
    ros::spinOnce(); // Triggers encoderCallback() if new ticks arrived
    current_time = ros::Time::now();
    double dt = (current_time - last_time).toSec();

    if (dt > 0.0 && !first_reading) {
      // 1. Calculate change in encoder ticks since last loop
      long d_left_ticks = left_ticks - prev_left_ticks;
      long d_right_ticks = right_ticks - prev_right_ticks;
      prev_left_ticks = left_ticks;
      prev_right_ticks = right_ticks;

      // 2. Convert ticks into physical distance (meters) each wheel traveled
      double d_left = d_left_ticks * METERS_PER_TICK;
      double d_right = d_right_ticks * METERS_PER_TICK;

      // 3. Differential-drive kinematics (center distance & angle change)
      double d_center = (d_left + d_right) / 2.0;
      double delta_th = (d_right - d_left) / TRACK_WIDTH;

      // 4. Project movement onto global X/Y coordinates (using midpoint heading
      // for accuracy)
      double delta_x = d_center * std::cos(th + delta_th / 2.0);
      double delta_y = d_center * std::sin(th + delta_th / 2.0);

      x += delta_x;
      y += delta_y;
      th += delta_th;

      // 5. Calculate current velocities for move_base's local planner
      double vx = d_center / dt;
      double vy = 0.0; // Wheeled rovers do not slide sideways
      double vth = delta_th / dt;

      geometry_msgs::Quaternion odom_quat = tf::createQuaternionMsgFromYaw(th);

      // 6. Publish TF transform: odom -> base_link
      geometry_msgs::TransformStamped odom_trans;
      odom_trans.header.stamp = current_time;
      odom_trans.header.frame_id = "odom";
      odom_trans.child_frame_id = "base_link";
      odom_trans.transform.translation.x = x;
      odom_trans.transform.translation.y = y;
      odom_trans.transform.translation.z = 0.0;
      odom_trans.transform.rotation = odom_quat;
      odom_broadcaster.sendTransform(odom_trans);

      // 7. Publish /odom message
      nav_msgs::Odometry odom;
      odom.header.stamp = current_time;
      odom.header.frame_id = "odom";
      odom.pose.pose.position.x = x;
      odom.pose.pose.position.y = y;
      odom.pose.pose.position.z = 0.0;
      odom.pose.pose.orientation = odom_quat;

      odom.child_frame_id = "base_link";
      odom.twist.twist.linear.x = vx;
      odom.twist.twist.linear.y = vy;
      odom.twist.twist.angular.z = vth;
      odom_pub.publish(odom);
    }

    last_time = current_time;
    r.sleep();
  }
  return 0;
}
