#include <algorithm>
#include <cmath>
#include <geometry_msgs/Twist.h>
#include <iomanip>
#include <iostream>
#include <ros/ros.h>
#include <string>
#include <vector>

const double WHEEL_DIAMETER = 0.065; // whell diamter (m)
const double WHEEL_BASE = 0.160;     // distance between left an d right wheels
const double TARGET_RPM = 60.0;      // desired rmp

struct WaypointStep {
  double distance;
  double angle_deg;
};

void printCmdVel(double linear, double angular) {
  std::cout << std::fixed << std::setprecision(2) << "<" << linear << ","
            << angular << ">" << std::endl;
}

std::string toLower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return s;
}

int main(int argc, char **argv) {
  ros::init(argc, argv, "queued_cmd_vel_controller");
  ros::NodeHandle nh;

  ros::Publisher pub = nh.advertise<geometry_msgs::Twist>("/cmd_vel", 10);

  const double wheel_circumference = M_PI * WHEEL_DIAMETER;
  const double LINEAR_SPEED = (TARGET_RPM / 60.0) * wheel_circumference;
  const double ANGULAR_SPEED = (2.0 * LINEAR_SPEED) / WHEEL_BASE;

  ros::Rate rate(10); // 10 Hz loop rate
  geometry_msgs::Twist twist;
  std::vector<WaypointStep> path_queue;

  std::cout << "--- Queued C++ Robot Controller ---\n";
  std::cout << std::fixed << std::setprecision(3);
  std::cout << "Calculated Linear Speed:  " << LINEAR_SPEED << " m/s\n";
  std::cout << "Calculated Angular Speed: " << ANGULAR_SPEED << " rad/s\n";
  std::cout << "Enter your waypoints. Type 'stop' at any prompt to execute the "
               "path.\n\n";

  std::string input;
  double distance = 0.0;
  double angle_deg = 0.0;

  while (ros::ok()) {
    // 1. Ask for distance
    std::cout << "[Step " << path_queue.size() + 1
              << "] How far do you want to go (meters)? ";
    std::getline(std::cin, input);
    if (toLower(input) == "stop")
      break;

    try {
      distance = std::stod(input);
    } catch (...) {
      std::cout << "Invalid input. Please enter a valid number or 'stop'.\n\n";
      continue;
    }

    std::cout << "[Step " << path_queue.size() + 1
              << "] What angle do you want to turn (degrees)? ";
    std::getline(std::cin, input);
    if (toLower(input) == "stop")
      break;

    try {
      angle_deg = std::stod(input);
    } catch (...) {
      std::cout << "Invalid input. Please enter a valid number or 'stop'.\n\n";
      continue;
    }

    path_queue.push_back({distance, angle_deg});
    std::cout << "-> Queued Step " << path_queue.size() << " (" << distance
              << "m, " << angle_deg << " deg)\n\n";
  }

  if (path_queue.empty()) {
    std::cout << "\nNo steps queued. Exiting.\n";
    return 0;
  }

  std::cout << "\n--- Executing " << path_queue.size() << " Queued Steps ---\n";

  for (size_t i = 0; i < path_queue.size() && ros::ok(); ++i) {
    double step_dist = path_queue[i].distance;
    double step_angle = path_queue[i].angle_deg;

    std::cout << "\nExecuting Step " << i + 1 << ": Turn " << step_angle
              << " deg, Move " << step_dist << " m\n";

    // 1. Execute Turn
    if (step_angle != 0.0) {
      double angle_rad = std::abs(step_angle) * M_PI / 180.0;
      double turn_duration = angle_rad / ANGULAR_SPEED;

      twist.linear.x = 0.0;
      twist.angular.z = (step_angle > 0) ? ANGULAR_SPEED : -ANGULAR_SPEED;

      double start_time = ros::Time::now().toSec();
      while ((ros::Time::now().toSec() - start_time) < turn_duration &&
             ros::ok()) {
        pub.publish(twist);
        printCmdVel(twist.linear.x, twist.angular.z);
        ros::spinOnce();
        rate.sleep();
      }

      twist.angular.z = 0.0;
      pub.publish(twist);
      printCmdVel(twist.linear.x, twist.angular.z);
      ros::Duration(0.5).sleep();
    }

    if (step_dist != 0.0) {
      double move_duration = std::abs(step_dist) / LINEAR_SPEED;

      twist.linear.x = (step_dist > 0) ? LINEAR_SPEED : -LINEAR_SPEED;
      twist.angular.z = 0.0;

      double start_time = ros::Time::now().toSec();
      while ((ros::Time::now().toSec() - start_time) < move_duration &&
             ros::ok()) {
        pub.publish(twist);
        printCmdVel(twist.linear.x, twist.angular.z);
        ros::spinOnce();
        rate.sleep();
      }
    }

    twist.linear.x = 0.0;
    twist.angular.z = 0.0;
    pub.publish(twist);
    printCmdVel(twist.linear.x, twist.angular.z);
    ros::Duration(0.5).sleep();
  }

  twist.linear.x = 0.0;
  twist.angular.z = 0.0;
  pub.publish(twist);
  std::cout << "\nAll steps complete. Final state: ";
  printCmdVel(twist.linear.x, twist.angular.z);

  return 0;
}
