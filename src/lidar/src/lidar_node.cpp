#include "geometry_msgs/TransformStamped.h"
#include "nav_msgs/OccupancyGrid.h"
#include "ros/ros.h"
#include "sensor_msgs/LaserScan.h"
#include "tf2/utils.h"
#include "tf2_ros/transform_listener.h"
#include <cmath>
#include <vector>

const double RESOLUTION = 0.05;
const int WIDTH = 400;
const int HEIGHT = 400;
const double ORIGIN_X = -10.0;
const double ORIGIN_Y = -10.0;
const std::string MAP_FRAME = "odom";

std::vector<int8_t> map_grid(WIDTH *HEIGHT, -1);
ros::Publisher map_pub;
tf2_ros::Buffer *tf_buffer_ptr = nullptr;

bool worldToGrid(double wx, double wy, int &gx, int &gy) {
  gx = static_cast<int>((wx - ORIGIN_X) / RESOLUTION);
  gy = static_cast<int>((wy - ORIGIN_Y) / RESOLUTION);
  return (gx >= 0 && gx < WIDTH && gy >= 0 && gy < HEIGHT);
}

void traceRay(int x0, int y0, int x1, int y1, bool hit_obstacle) {
  int dx = std::abs(x1 - x0);
  int dy = std::abs(y1 - y0);
  int sx = (x0 < x1) ? 1 : -1;
  int sy = (y0 < y1) ? 1 : -1;
  int err = dx - dy;

  while (true) {
    if (x0 >= 0 && x0 < WIDTH && y0 >= 0 && y0 < HEIGHT) {
      if (x0 == x1 && y0 == y1) {
        if (hit_obstacle) {
          map_grid[y0 * WIDTH + x0] = 100;
        }
        break;
      }
      map_grid[y0 * WIDTH + x0] = 0;
    } else {
      break;
    }

    int e2 = 2 * err;
    if (e2 > -dy) {
      err -= dy;
      x0 += sx;
    }
    if (e2 < dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void scanCallback(const sensor_msgs::LaserScan::ConstPtr &scan) {
  geometry_msgs::TransformStamped tf_stamped;
  try {
    tf_stamped =
        tf_buffer_ptr->lookupTransform(MAP_FRAME, scan->header.frame_id,
                                       scan->header.stamp, ros::Duration(0.2));
  } catch (const tf2::TransformException &ex) {
    ROS_WARN_THROTTLE(2.0, "Waiting for TF transform: %s", ex.what());
    return;
  }

  double robot_x = tf_stamped.transform.translation.x;
  double robot_y = tf_stamped.transform.translation.y;
  double robot_yaw = tf2::getYaw(tf_stamped.transform.rotation);

  int rx_grid, ry_grid;
  if (!worldToGrid(robot_x, robot_y, rx_grid, ry_grid)) {
    ROS_WARN_THROTTLE(2.0, "Robot is outside map bounds!");
    return;
  }

  double angle = scan->angle_min;
  for (size_t i = 0; i < scan->ranges.size();
       ++i, angle += scan->angle_increment) {
    float r = scan->ranges[i];

    if (std::isfinite(r) && r > scan->range_min && r < scan->range_max) {
      double world_angle = robot_yaw + angle;
      double hit_x = robot_x + r * std::cos(world_angle);
      double hit_y = robot_y + r * std::sin(world_angle);

      int hx_grid, hy_grid;
      worldToGrid(hit_x, hit_y, hx_grid, hy_grid);

      traceRay(rx_grid, ry_grid, hx_grid, hy_grid, true);
    }
  }

  nav_msgs::OccupancyGrid grid_msg;
  grid_msg.header.stamp = scan->header.stamp;
  grid_msg.header.frame_id = MAP_FRAME;
  grid_msg.info.resolution = RESOLUTION;
  grid_msg.info.width = WIDTH;
  grid_msg.info.height = HEIGHT;
  grid_msg.info.origin.position.x = ORIGIN_X;
  grid_msg.info.origin.position.y = ORIGIN_Y;
  grid_msg.info.origin.orientation.w = 1.0;
  grid_msg.data = map_grid;

  map_pub.publish(grid_msg);
}

int main(int argc, char **argv) {
  ros::init(argc, argv, "lidar_mapper");
  ros::NodeHandle n;

  map_pub = n.advertise<nav_msgs::OccupancyGrid>("/map", 1);

  tf2_ros::Buffer tf_buffer;
  tf2_ros::TransformListener tf_listener(tf_buffer);
  tf_buffer_ptr = &tf_buffer;

  ros::Subscriber scan_sub = n.subscribe("/scan", 1, scanCallback);

  ros::spin();
  return 0;
}
