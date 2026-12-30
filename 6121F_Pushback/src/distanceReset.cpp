#include <type_traits>

#include "main.h"
#include "pros/adi.hpp"

// TODO: Change to actual ports
#define DIST_LEFT_PORT 67
#define DIST_BACK_PORT 67

// Distance sensors for resets
pros::Distance distLeft(DIST_LEFT_PORT);
pros::Distance distBack(DIST_BACK_PORT);

// VEX V5 (VRC) field dimensions (square 12' x 12')
// Use meters from official docs (~3.65 m) or convert 12 ft precisely (~3657.6 mm).
const double FIELD_WIDTH_MM = 3650.0;   // conservative from VEX docs
const double FIELD_LENGTH_MM = 3650.0;  // same as width, square field

// Wall positions in global field frame (origin at back-left corner)
const double FIELD_LEFT_WALL_X = 0.0;  // left wall
const double FIELD_BACK_WALL_Y = 0.0;  // back wall
const double FIELD_RIGHT_WALL_X = FIELD_WIDTH_MM;
const double FIELD_FRONT_WALL_Y = FIELD_LENGTH_MM;

// Offsets from robot center to sensors (mm, robot coordinates)
// Positive magnitude toward the wall the sensor measures
const double LEFT_SENSOR_X_OFFSET = 130.175;  // toward left side (−X from center)
const double BACK_SENSOR_Y_OFFSET = 104.775;  // toward back side (−Y from center)

// Convert degrees from IMU to radians
inline double degToRad(double d) { return d * M_PI / 180.0; }

// Reset X using LEFT distance sensor against LEFT wall (wall normal along −X)
void distResetLeftWall() {
  if (!USE_DIST_SENSORS)
    return;
  
  std::int32_t d = distLeft.get();  // mm
  if (d <= 0 || d == 9999) return;  // ignore bad reading

  const double h = degToRad(chassis.drive_imu_get());

  // Projection onto field X for a −X wall normal
  const double sensorToWallX = -d * std::cos(h);

  // Robot center X = left wall X + wall→sensor X + sensor offset to center
  const double robotX = FIELD_LEFT_WALL_X + sensorToWallX + LEFT_SENSOR_X_OFFSET;

  // Update our odom position
  chassis.odom_pose_set(pose{robotX, chassis.odom_y_get(), chassis.odom_theta_get()});
}

// Reset Y using BACK distance sensor against BACK wall (wall normal along −Y)
void distResetBackWall() {
  if (!USE_DIST_SENSORS)
    return;

  std::int32_t d = distBack.get();  // mm
  if (d <= 0 || d == 9999) return;

  const double h = degToRad(chassis.drive_imu_get());

  // Projection onto field Y for a −Y wall normal:
  const double sensorToWallY = -d * std::cos(h);

  // Robot center Y = back wall Y + wall→sensor Y + sensor offset to center
  const double robotY = FIELD_BACK_WALL_Y + sensorToWallY + BACK_SENSOR_Y_OFFSET;

  chassis.odom_pose_set(pose{chassis.odom_x_get(), robotY, chassis.odom_theta_get()});
}

void distReset() {
  distResetLeftWall();
  distResetBackWall();
}
