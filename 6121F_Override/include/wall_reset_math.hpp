#pragma once

// The geometry behind distance_reset.hpp: where a distance sensor's beam lands on the field walls, and what
// robot position a reading implies.  It has no PROS or EZ-Template code in it, so it can be tested off the robot
// (tools/distance_reset_test.cpp).
//
// Field frame: inches from the bottom-left corner as seen from the audience side, +y toward the far wall,
// heading in degrees clockwise from +y (EZ-Template's convention, and the auton planner's).  The walls' inside faces
// are at x = 0 (west), x = size (east), y = 0 (south) and y = size (north).

#include <algorithm>
#include <cmath>
#include <vector>

namespace wallreset {

struct Pose {
  double x = 0, y = 0, theta = 0;
};

// Where a distance sensor sits on the robot, measured from the tracking center (the point odom reports).
struct Mount {
  double right = 0;    // in, + = right of the tracking center, - = left
  double forward = 0;  // in, + = in front of the tracking center, - = behind.  Measure to the sensor's face
  double facing = 0;   // deg the beam points relative to the robot's front, clockwise: 0 front, 90 right, 180 back, -90 left
};

enum class Wall { NONE, WEST, EAST, SOUTH, NORTH };

inline const char* wall_name(Wall w) {
  switch (w) {
    case Wall::WEST: return "west";
    case Wall::EAST: return "east";
    case Wall::SOUTH: return "south";
    case Wall::NORTH: return "north";
    default: return "no";
  }
}

// x walls (west/east) correct x; y walls (south/north) correct y
inline bool corrects_x(Wall w) { return w == Wall::WEST || w == Wall::EAST; }

inline double to_rad(double deg) { return deg * M_PI / 180.0; }
inline double to_deg(double rad) { return rad * 180.0 / M_PI; }

// The sensor's face and beam direction (unit vector) on the field, for the robot at p
struct Ray {
  double x = 0, y = 0, dx = 0, dy = 0;
};

inline Ray sensor_ray(const Pose& p, const Mount& m) {
  double t = to_rad(p.theta), b = to_rad(p.theta + m.facing);
  // Robot forward is (sin t, cos t), robot right is (cos t, -sin t)
  return {p.x + m.right * std::cos(t) + m.forward * std::sin(t),
          p.y - m.right * std::sin(t) + m.forward * std::cos(t),
          std::sin(b), std::cos(b)};
}

// Which wall the beam reaches first if odom is right, and how cleanly.
struct Hit {
  Wall wall = Wall::NONE;
  double expected = 0;   // in, what the sensor should read
  double incidence = 0;  // deg between the beam and the wall's normal, 0 = square on
  double margin = 0;     // in along the beam from this wall to the next one.  Small = aimed into a corner
};

inline Hit cast(const Pose& p, const Mount& m, double size) {
  Ray r = sensor_ray(p, m);
  Hit best, next;
  best.expected = next.expected = INFINITY;
  auto consider = [&](Wall w, double t) {
    if (!(t >= 0)) return;  // behind the sensor (or the sensor is outside the field)
    if (t < best.expected) {
      next = best;
      best.wall = w;
      best.expected = t;
    } else if (t < next.expected) {
      next.wall = w;
      next.expected = t;
    }
  };
  const double eps = 1e-9;
  if (r.dx > eps) consider(Wall::EAST, (size - r.x) / r.dx);
  if (r.dx < -eps) consider(Wall::WEST, -r.x / r.dx);
  if (r.dy > eps) consider(Wall::NORTH, (size - r.y) / r.dy);
  if (r.dy < -eps) consider(Wall::SOUTH, -r.y / r.dy);
  if (best.wall == Wall::NONE) return {};
  best.incidence = to_deg(std::acos(std::min(1.0, std::fabs(corrects_x(best.wall) ? r.dx : r.dy))));
  best.margin = next.wall == Wall::NONE ? INFINITY : next.expected - best.expected;
  return best;
}

// The same, for one wall picked by name instead of whichever the beam reaches first.  incidence only depends on
// p.theta, and goes past 90 when the beam points away from the wall.
inline Hit cast_at(const Pose& p, const Mount& m, Wall w, double size) {
  Ray r = sensor_ray(p, m);
  double toward = 0, gap = 0;  // how squarely the beam points at the wall (cosine), and how far off the wall is
  switch (w) {
    case Wall::WEST: toward = -r.dx, gap = r.x; break;
    case Wall::EAST: toward = r.dx, gap = size - r.x; break;
    case Wall::SOUTH: toward = -r.dy, gap = r.y; break;
    case Wall::NORTH: toward = r.dy, gap = size - r.y; break;
    default: return {};
  }
  Hit h;
  h.wall = w;
  h.incidence = to_deg(std::acos(std::max(-1.0, std::min(1.0, toward))));
  h.expected = toward > 1e-9 ? gap / toward : INFINITY;
  return h;
}

// The same, for the wall the sensor is closest to square with.  Goes by p.theta alone, so odom's position being off can't
// make it pick the wrong wall.
inline Hit cast_facing(const Pose& p, const Mount& m, double size) {
  Hit best = cast_at(p, m, Wall::WEST, size);
  for (Wall w : {Wall::EAST, Wall::SOUTH, Wall::NORTH}) {
    Hit h = cast_at(p, m, w, size);
    if (h.incidence < best.incidence) best = h;
  }
  return best;
}

// The robot x (for an x wall) or y (for a y wall) that puts the beam's end on the wall, given a reading in inches.
// Only p.theta matters here.
inline double solve(const Pose& p, const Mount& m, Wall w, double reading, double size) {
  Pose at_origin{0, 0, p.theta};
  Ray r = sensor_ray(at_origin, m);  // r.x, r.y are the sensor's offset from the tracking center on the field
  switch (w) {
    case Wall::WEST: return 0 - r.x - reading * r.dx;
    case Wall::EAST: return size - r.x - reading * r.dx;
    case Wall::SOUTH: return 0 - r.y - reading * r.dy;
    case Wall::NORTH: return size - r.y - reading * r.dy;
    default: return NAN;
  }
}

// One standard deviation of a V5 Distance Sensor reading, in inches: about 15 mm up to 200 mm, about 5% past that.
// Used to weight sensors against each other when two see walls on the same axis.
inline double sigma(double reading) { return std::max(0.6, 0.05 * reading); }

// Odom's frame to the field's.  origin is where odom's (0, 0, 0) is on the field.
inline Pose to_field(const Pose& origin, const Pose& o) {
  double h = to_rad(origin.theta), c = std::cos(h), s = std::sin(h);
  return {origin.x + o.x * c + o.y * s, origin.y - o.x * s + o.y * c, origin.theta + o.theta};
}

inline Pose to_odom(const Pose& origin, const Pose& f) {
  double h = to_rad(origin.theta), c = std::cos(h), s = std::sin(h);
  double dx = f.x - origin.x, dy = f.y - origin.y;
  return {dx * c - dy * s, dx * s + dy * c, f.theta - origin.theta};
}

inline double median(std::vector<double> v) {
  if (v.empty()) return NAN;
  std::sort(v.begin(), v.end());
  size_t n = v.size();
  return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2;
}

}  // namespace wallreset
