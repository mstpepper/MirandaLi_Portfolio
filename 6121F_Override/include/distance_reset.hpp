#pragma once

// Resets odom's x and/or y from up to four distance sensors, by measuring to the field walls.
//
// How a reset works:
//  1. Waits for the robot to stop (under max_speed and max_turn_rate, up to settle_timeout_ms; it gives up on the
//     reset if it doesn't), then takes a few readings from each sensor asked for (3 by default, 40 ms apart).
//  2. Matches sensors to walls.  Name a sensor and it uses the wall that sensor faces; name a wall and it uses the sensor
//     facing it.  Both go by the heading alone.  reset_all() works the walls out from where odom thinks the robot is.
//     A west/east wall fixes x, a south/north wall fixes y.
//  3. Throws out a sensor whose readings can't be trusted (each check prints why): unplugged or sees nothing,
//     too far away, more than max_incidence off square with the wall, aimed near a corner, low confidence,
//     readings that jump around, or a reading too far from what odom expects (max_correction:
//     that is usually a pin, robot, loader or goal in front of the wall, not odom drift).
//  4. If two sensors fix the same axis (front and back both on x walls, say), it averages them, weighting the
//     closer one more.  If they disagree, it keeps the one nearer to odom.
//  5. Moves odom's x and y.  Heading is never touched: the IMU is better at that than any wall.
//
// Use it with the robot stopped, after a pid_wait().  It works at any heading as long as the beam is within
// max_incidence of square with a wall, so you don't need to square up first.
//
//   chassis.pid_turn_set(180_deg, TURN_SPEED);
//   chassis.pid_wait();
//   dist_reset.reset_right();                     // the right sensor, off whatever wall it's facing
//   dist_reset.reset_back();                      // the back one.  Also reset_left() and reset_front()
//   dist_reset.reset({DistanceReset::RIGHT, DistanceReset::BACK});  // both at once, about 0.13 s quicker than two calls
//   dist_reset.reset(WEST_WALL);                  // or name the wall, and it uses whichever sensor faces it
//   dist_reset.reset_all();                       // every sensor on the robot that has a clean look at a wall
//
// You don't need all four sensors.  Give the ones that aren't on the robot port 0 in subsystems.hpp.
//
// Coordinates: the resets work on the field (see wall_reset_math.hpp: inches from the bottom-left corner, 0 deg =
// facing the far wall).  An auton that sets odom to field coordinates needs nothing else.  An auton that starts at
// odom (0, 0, 0), like skills(), says where that is on the field first: start_set() if it's known exactly, or
// start_calibrate() with a rough guess.  Its odom targets keep working exactly as they are.
//
// Anchoring: after start_calibrate(), an axis the sensors couldn't see at the start is only a guess.  The first good
// wall reading on that axis later in the run moves the start instead of odom ("anchors" it), on the grounds that odom
// is still close then and the start guess is the bigger error.  Every reading after that corrects odom.  So put the
// first reset on each axis early, before odom has had time to drift.  Readings that set the start are held to
// start_max_correction instead of max_correction, since the guess can be further off than odom drifts.
// Naming a sensor or a wall drops even that limit: the wall isn't in doubt, so the first reading on each axis sets the
// start however far off the guess was.  Only the start's heading has to be right.  It also means that first reading
// has to have nothing in front of the wall.  (reset_all() and start_calibrate() keep the limit.)
// Odom axis flips (odom_x_flip() and friends) aren't handled: don't use them with this.

#include <array>
#include <initializer_list>
#include <string>

#include "api.h"
#include "wall_reset_math.hpp"

// The field walls as seen from the audience: west = left, east = right, south = the audience's side, north = far
inline constexpr wallreset::Wall WEST_WALL = wallreset::Wall::WEST;
inline constexpr wallreset::Wall EAST_WALL = wallreset::Wall::EAST;
inline constexpr wallreset::Wall SOUTH_WALL = wallreset::Wall::SOUTH;
inline constexpr wallreset::Wall NORTH_WALL = wallreset::Wall::NORTH;

// Settings for one reset.  Pass changes like {.max_correction = 10} or o.max_correction = 10.
struct DistanceResetOptions {
  int samples = 3;              // readings per sensor; the median is used, so one glitch can't move odom
  // Between readings.  VEX doesn't publish the sensor's update rate; teams report about 40 ms of lag, so readings
  // closer together than that may just repeat the last one.
  int sample_ms = 40;
  double max_speed = 1.0;       // in/s.  Readings wait until odom says the robot is slower than this...
  double max_turn_rate = 5;     // deg/s  ...and turning slower than this
  int settle_timeout_ms = 500;  // ...for at most this long.  Still moving after it: no reset
  // in.  A reading further than this from what odom expects is rejected.  With a reset every loader lap, real drift
  // between resets stays well under this.  A pin against the wall reads about 3 in short, right at this limit: drop
  // it to 2.5 if the dry run shows one getting through.
  double max_correction = 3;
  // in.  The same, for a reading that sets the start: start_calibrate(), and the first reading on an axis the start
  // couldn't see.  Looser, since the start is only a guess
  double start_max_correction = 6;
  double max_incidence = 20;    // deg off square with the wall.  Past this the beam's cone reads short
  // in.  The sensor is good to about 5% past 8 in: 1.5 in at 30 in, but 3 in at 60, more than the drift it would fix.
  // Raise it for one reset ({.max_range = 45}) at a spot where no wall is closer.
  double max_range = 50;
  int min_confidence = 30;      // 0-63.  The sensor only reports confidence past 200 mm (8 in)
  double max_spread = 1.0;      // in.  Readings that move more than this mean the robot isn't stopped
  double min_edge = 15;         // in.  The beam has to land at least this far along the wall from a corner, clear of
                                // the corner loaders and the other wall
  bool apply = true;            // false: measure and print, but leave odom alone
  bool print = true;            // print what each sensor saw, and what changed, to the terminal
};

class DistanceReset {
 public:
  enum Side { FRONT = 0, BACK = 1, LEFT = 2, RIGHT = 3 };
  static constexpr int SENSORS = 4;

  struct SensorConfig {
    int port;  // 0: this sensor isn't on the robot
    wallreset::Mount mount;
  };

  using Options = DistanceResetOptions;

  // What one sensor saw
  struct Reading {
    bool used = false;                         // went into the reset
    wallreset::Wall wall = wallreset::Wall::NONE;
    double reading = NAN;                      // in, median
    double expected = NAN;                     // in, what odom says it should have read
    double incidence = NAN;                    // deg off square with the wall
    double correction = 0;                     // in, along x for west/east walls, y for south/north
    int confidence = 0;
    std::string why;                           // why it wasn't used
  };

  struct Report {
    std::array<Reading, SENSORS> sensors;
    bool x_fixed = false, y_fixed = false;
    double dx = 0, dy = 0;                     // in, how far the robot moved on the field
    bool any() const { return x_fixed || y_fixed; }
  };

  // Ports and mounts in FRONT, BACK, LEFT, RIGHT order.  field_size is the inside of the walls, in inches.
  explicit DistanceReset(const std::array<SensorConfig, SENSORS>& config, double field_size = 140.41);

  // With one sensor, off whatever wall it's facing
  Report reset_front(Options o = {}) { return reset(FRONT, o); }
  Report reset_back(Options o = {}) { return reset(BACK, o); }
  Report reset_left(Options o = {}) { return reset(LEFT, o); }
  Report reset_right(Options o = {}) { return reset(RIGHT, o); }

  // Off the walls you name (WEST_WALL, EAST_WALL, SOUTH_WALL, NORTH_WALL)
  Report reset(wallreset::Wall wall, Options o = {});
  Report reset(std::initializer_list<wallreset::Wall> walls, Options o = {});

  // With several sensors at once: the ones you name, or every one on the robot
  Report reset(Side side, Options o = {});
  Report reset(std::initializer_list<Side> sides, Options o = {});
  Report reset_all(Options o = {});

  // true: every reset only measures and prints, and leaves odom alone, whatever its own apply says.  The start still
  // gets set (that doesn't move odom), so the corrections it prints are the ones a real run would make.
  void dry_run_set(bool on) { dry_run = on; }

  // Measures with every sensor and prints it, without touching odom.  For setting up the mounts.
  Report check(Options o = {});

  // Where odom's (0, 0, 0) is on the field, exactly.  Default {0, 0, 0}: odom is already in field coordinates.
  void start_set(wallreset::Pose field_pose);
  wallreset::Pose start_get() const { return origin; }

  // Makes the robot's current spot odom (0, 0), keeping the heading.  Use this instead of chassis.odom_xy_set(0, 0)
  // partway through an auton: it moves the start to match, so later resets still know where the walls are.
  void odom_xy_zero();

  // Call at the very start of an auton, with odom at (0, 0, 0) and the robot where the auton starts.  guess is
  // that spot on the field, to within start_max_correction and with the exact heading.  Measures with the given sensors
  // and moves the start to match, leaving odom at (0, 0, 0).  An axis no sensor could see is anchored by the
  // first reset that does see it (see the top of this file).
  Report start_calibrate(wallreset::Pose guess, std::initializer_list<Side> sides = {FRONT, BACK, LEFT, RIGHT}, Options o = {});

  // Odom's current pose, on the field
  wallreset::Pose field_pose() const;

 private:
  using Use = std::array<bool, SENSORS>;
  // How the sensors in use find their wall: the one their heading points them at, or the one odom's position says they hit
  enum class WallBy { HEADING, ODOM };
  Report run(Use use, WallBy by, std::initializer_list<wallreset::Wall> walls, Options o);
  Report measure(Use use, WallBy by, std::initializer_list<wallreset::Wall> walls, const Options& o);
  bool installed(int i) const { return config[i].port > 0; }
  void apply_correction(double dx, double dy);
  bool wait_until_stopped(const Options& o, double& speed, double& turn_rate);

  std::array<pros::Distance, SENSORS> sensors;
  std::array<SensorConfig, SENSORS> config;
  double size;
  wallreset::Pose origin{};
  bool x_anchored = true, y_anchored = true;  // false: that axis of origin is still a guess
  bool dry_run = false;
};
