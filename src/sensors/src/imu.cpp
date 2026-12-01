#include <cmath>
#include <cstdio>
#include <ros/ros.h>
#include <sensor_msgs/Imu.h>
#include <std_msgs/String.h>
#include <tf2/LinearMath/Quaternion.h>

// Gyroscope (rad/s)
double x_g = 0.0;
double y_g = 0.0;
double z_g = 0.0;

// Accelerometer (m/s^2)
double x_a = 0.0;
double y_a = 0.0;
double z_a = 0.0;

// Magnetometer (uT or Tesla)
double x_m = 0.0;
double y_m = 0.0;
double z_m = 0.0;

bool first_imu_reading = true;

void imuCallback(const std_msgs::String::ConstPtr &msg) {
  double gx = 0.0, gy = 0.0, gz = 0.0;
  double ax = 0.0, ay = 0.0, az = 0.0;
  double mx = 0.0, my = 0.0, mz = 0.0;

  if (std::sscanf(msg->data.c_str(), "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf", &gx,
                  &gy, &gz, &ax, &ay, &az, &mx, &my, &mz) == 9) {
    x_g = gx;
    y_g = gy;
    z_g = gz;

    x_a = ax;
    y_a = ay;
    z_a = az;

    x_m = mx;
    y_m = my;
    z_m = mz;

    first_imu_reading = false;
  }
}

int main(int argc, char **argv) {
  ros::init(argc, argv, "imu_publisher");
  ros::NodeHandle n;

  ros::Publisher imu_pub = n.advertise<sensor_msgs::Imu>("/imu/data", 50);
  ros::Subscriber imu_sub = n.subscribe("sensors_imu", 50, imuCallback);

  double roll = 0.0;
  double pitch = 0.0;
  double yaw = 0.0;

  ros::Time current_time = ros::Time::now();
  ros::Time last_time = ros::Time::now();

  ros::Rate r(50.0); // 50 Hz update rate for IMU
  while (n.ok()) {
    ros::spinOnce();
    current_time = ros::Time::now();
    double dt = (current_time - last_time).toSec();

    if (dt > 0.0 && !first_imu_reading) {
      // 1. Estimate roll & pitch from accelerometer gravity vector
      double accel_roll = std::atan2(y_a, z_a);
      double accel_pitch = std::atan2(-x_a, std::sqrt(y_a * y_a + z_a * z_a));

      // 2. Complementary filter: 98% gyroscope integration + 2% accelerometer
      roll = 0.98 * (roll + x_g * dt) + 0.02 * accel_roll;
      pitch = 0.98 * (pitch + y_g * dt) + 0.02 * accel_pitch;

      // 3. Tilt-compensated magnetometer heading + gyro yaw fusion
      double mag_x = x_m * std::cos(pitch) + z_m * std::sin(pitch);
      double mag_y = x_m * std::sin(roll) * std::sin(pitch) +
                     y_m * std::cos(roll) -
                     z_m * std::sin(roll) * std::cos(pitch);
      double mag_yaw = std::atan2(-mag_y, mag_x);
      yaw = 0.98 * (yaw + z_g * dt) + 0.02 * mag_yaw;

      // 4. Convert Roll, Pitch, Yaw into a 3D Quaternion
      tf2::Quaternion q;
      q.setRPY(roll, pitch, yaw);
      q.normalize();

      // 5. Build and publish sensor_msgs/Imu on /imu/data
      sensor_msgs::Imu imu_msg;
      imu_msg.header.stamp = current_time;
      imu_msg.header.frame_id = "base_link";

      imu_msg.orientation.x = q.x();
      imu_msg.orientation.y = q.y();
      imu_msg.orientation.z = q.z();
      imu_msg.orientation.w = q.w();

      imu_msg.angular_velocity.x = x_g;
      imu_msg.angular_velocity.y = y_g;
      imu_msg.angular_velocity.z = z_g;

      imu_msg.linear_acceleration.x = x_a;
      imu_msg.linear_acceleration.y = y_a;
      imu_msg.linear_acceleration.z = z_a;

      // Diagonal covariance values (tells ROS how much to trust each axis)
      imu_msg.orientation_covariance[0] = 0.01;
      imu_msg.orientation_covariance[4] = 0.01;
      imu_msg.orientation_covariance[8] = 0.02;

      imu_msg.angular_velocity_covariance[0] = 0.005;
      imu_msg.angular_velocity_covariance[4] = 0.005;
      imu_msg.angular_velocity_covariance[8] = 0.005;

      imu_msg.linear_acceleration_covariance[0] = 0.05;
      imu_msg.linear_acceleration_covariance[4] = 0.05;
      imu_msg.linear_acceleration_covariance[8] = 0.05;

      imu_pub.publish(imu_msg);
    }

    last_time = current_time;
    r.sleep();
  }
  return 0;
}
