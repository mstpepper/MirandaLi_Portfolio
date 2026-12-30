#pragma once

// The control math behind move_to_pose(), a port of LemLib's moveToPose() onto EZ-Template's coordinates.
// It has no PROS or EZ-Template code in it, so it can be tested off the robot.  See move_to_pose.hpp for how to use it.
//
// Coordinates are EZ-Template's: x and y in inches, theta in degrees, 0 = straight up the y axis, clockwise positive.
//
// How it differs from EZ-Template's own boomerang (pid_odom_set with a theta):
//  - Once the robot is within close_distance of the target, the angular controller drives to the target heading,
//    and the motion is not done until that heading has settled.  EZ only ever points the robot at a spot, so the
//    heading it finishes at is whatever direction it arrived from.
//  - The carrot is never capped; it sits lead * distance behind the target.
//  - Turning keeps its full share when the motors saturate: the drive output gives way, not the turn.
//  - Drive speed is capped on tight curves so the robot does not slide (drift).
//  - It never drives backwards before it is close, so a big heading error at the start turns it in place.
//  - Settings::turn (cw / ccw / longest) decides which way the first turn of the move goes, like turn_behavior does
//    for pid_odom_set(): the turn to face the path, or the turn to the final heading if the move starts within
//    close_distance.  The robot makes that turn on the spot.  After it, every turn is the shortest one, so the final
//    heading never costs an extra spin.
//
// How it differs from LemLib's moveToPose():
//  - Integral works the EZ way (only within start_i of the target, reset when the error changes sign), since the
//    constants come from EZ.  LemLib's windup range does the same job.
//  - D is skipped on the pass where the robot gets close, where the error jumps from the carrot to the target.
//  - With early_exit_range set, a chained move can end as it crosses the early-exit line before it is close, as
//    long as it is within close_distance of the target's centre line.  LemLib only ends it once close.
//  - The velocity exit doesn't count a robot that hasn't moved yet until velocity_time has gone by, so spinning up
//    from rest is never "stopped".  A robot blocked from the start ends after twice velocity_time.
//  - A big exit time of 0 turns that exit off, like EZ-Template's exit conditions.
//  - Inside close_distance the speed cap is never raised above max_speed (LemLib raises it to at least 60).
//  - Odom runs in EZ's task, not this loop.  A pass that sees the same pose as the last one (odom hasn't updated
//    yet) repeats the last output (up to twice in a row), and the next pass spreads its movement over all the
//    passes it covers, so D doesn't jump.  If the pose is exactly the same pass after pass, the robot is still, and
//    the output is worked out every third pass; the exit timers still count every pass.
//
// Accuracy limit, shared with LemLib: a tank drive can't move sideways, so inside close_distance only the error
// along the robot's heading counts as lateral error.  A robot beside the target at the right heading settles
// there.  Output::dist is the real distance to the target; check it.
//
// Angular D works on the change in error, like LemLib.  In tools/boomerang_sim.cpp that was faster on every leg
// and closer on 7 of 9 than D on turn rate (EZ's way).  With the default close_distance the reverse back-off leg
// ends further to the side (4.6 in vs 3.8 in, off to the side either way), because before close D on error also
// reacts to the robot moving past the carrot.  That leg now runs with a close_distance of 4 instead
// (src/autons.cpp), which ends 0.6 in away.

#include <algorithm>
#include <cmath>

namespace boom {

struct Pose {
  double x = 0, y = 0, theta = 0;
};

// Which way the first turn of a move goes.  See the notes at the top
enum class Turn { SHORTEST, CW, CCW, LONGEST };

struct Settings {
  // Drive (lateral) PID, error in inches.  D works on the change in error, like LemLib.
  double lat_kp = 0, lat_ki = 0, lat_kd = 0, lat_start_i = 0;
  // Angular PID, error in degrees.  D works on the change in error, like LemLib.
  double ang_kp = 0, ang_ki = 0, ang_kd = 0, ang_start_i = 0;

  double lead = 0.6;             // Carrot distance behind the target, as a fraction of the distance to the target
  double max_speed = 127;        // Out of 127
  double min_speed = 0;          // Above 0, the robot keeps at least this speed and the motion ends as it crosses the target line (for chaining)
  double early_exit_range = 0;   // With min_speed, end the motion this many inches before the target line
  double close_distance = 7.5;   // Within this many inches, settle onto the target and its heading
  double drift = 2;              // LemLib's horizontalDrift.  Higher allows more speed on curves; 0 turns the curve speed cap off
  double slew = 10;              // Before close, the drive output changes by at most this much per 10 ms pass, like LemLib's lateral slew.  0 = off
  bool forwards = true;
  bool absolute_heading = false; // false: finish at the target theta by the shortest turn.  true: the target theta is
                                 // the exact angle to finish at (EZ's raw turns), not wrapped.  Settings::turn is ignored
  Turn turn = Turn::SHORTEST;    // Which way the first turn of the move goes

  // Exit conditions.  The motion ends when the robot is close, and both drive and heading have settled.
  // A big time of 0 turns that big exit off, like EZ-Template
  int lat_small_time = 90;  double lat_small_error = 1;   // ms, in
  int lat_big_time = 250;   double lat_big_error = 3;
  int ang_small_time = 90;  double ang_small_error = 3;   // ms, deg
  int ang_big_time = 250;   double ang_big_error = 7;
  int velocity_time = 500;  // The robot has stopped moving and turning for this long.  0 turns it off
  int timeout = 0;          // ms, 0 for none
};

// OVER_CURRENT is never returned by Controller::step(): move_to_pose.cpp checks EZ's mA timeout on the motors itself
enum class Exit { RUNNING, SETTLED, CROSSED, STOPPED, TIMEOUT, OVER_CURRENT };

struct Output {
  double left = 0, right = 0;  // Out of 127
  double lat_error = 0, ang_error = 0;
  double dist = 0;             // Straight-line distance to the target, in.  Can be bigger than lat_error once close
  bool close = false;
  Exit exit = Exit::RUNNING;
};

inline double wrap180(double a) {
  a = std::fmod(a + 180.0, 360.0);
  if (a < 0) a += 360.0;
  return a - 180.0;
}
inline double to_rad(double deg) { return deg * M_PI / 180.0; }
inline double to_deg(double rad) { return rad * 180.0 / M_PI; }
// Bearing from a to b, EZ convention
inline double bearing(double ax, double ay, double bx, double by) { return to_deg(std::atan2(bx - ax, by - ay)); }
// Whether one 10 ms pass moved less than 0.01 in and turned less than 0.05 deg (under 1 in/s and 5 deg/s).
// The controller's velocity exit counts "stopped" with this.
inline bool is_still(double move_in, double turn_deg) { return std::fabs(move_in) < 0.01 && std::fabs(turn_deg) < 0.05; }
inline double sgn(double v) { return (v > 0) - (v < 0); }

// Where the robot is relative to the target: along the travel heading wanted at the end (negative = still short of
// the target) and sideways from the line through the target in that direction
inline void line_offsets(const Pose& robot, const Pose& t, bool forwards, double& along, double& side) {
  const double h = to_rad(forwards ? t.theta : t.theta + 180.0);
  const double dx = robot.x - t.x, dy = robot.y - t.y;
  along = dx * std::sin(h) + dy * std::cos(h);
  side = dx * std::cos(h) - dy * std::sin(h);
}

// Whether a chained move may end as it crosses the early-exit line.  Once close, always (like LemLib).  Before
// close only with early_exit_range set, and only near the target's centre line, so crossing the line well off to
// the side of the target doesn't count.
inline bool chain_exit_allowed(bool close, double side, double early_exit_range, double close_distance) {
  return close || (early_exit_range > 0 && std::fabs(side) < close_distance);
}

// A turn taken the way asked, like EZ-Template's cw / ccw / longest.  `shortest` is the shortest turn (-180 to 180,
// clockwise positive); the result is the same turn the other way round when the way asked needs it.
inline double turn_the_way_asked(double shortest, Turn turn) {
  switch (turn) {
    case Turn::CW: return shortest < 0 ? shortest + 360.0 : shortest;
    case Turn::CCW: return shortest > 0 ? shortest - 360.0 : shortest;
    case Turn::LONGEST: return shortest > 0 ? shortest - 360.0 : shortest < 0 ? shortest + 360.0 : 0.0;
    default: return shortest;
  }
}

// EZ-Template's integral: only builds up within start_i of the target, and resets when the error changes sign
inline void integrate(double& integral, double err, double prev_err, double ki, double start_i, int passes) {
  if (ki == 0) return;
  if (std::fabs(err) < start_i) integral += err * passes;
  if (sgn(err) != sgn(prev_err)) integral = 0;
}

class Controller {
 public:
  // start_speed is how fast the robot is already driving in the travel direction, out of 127 (negative if it is
  // moving the other way).  The slew starts from it, so a chained move doesn't brake first.  If the move starts
  // within close_distance, the speed cap there starts from it too (or 60, whichever is higher), so a robot handed
  // over at speed isn't braked to 60.  Otherwise that cap comes from the drive output on the pass it gets close.
  void start(const Pose& robot, const Pose& target, const Settings& settings, int dt_ms, double start_speed = 0) {
    s = settings;
    t = target;
    dt = dt_ms;
    last = robot;
    max_speed = s.max_speed;
    close = false;
    prev_lat_out = start_speed;
    prev_same_side = false;  // like LemLib: a chained move that starts past its early-exit line settles on the target
    d_skip = true;
    first = true;
    long_turn = false;
    moved = false;
    prev_lat_err = prev_ang_err = 0;
    lat_int = ang_int = 0;
    elapsed = 0;
    stale_passes = 0;
    have_out = false;
    lat_small = lat_big = ang_small = ang_big = still = 0;
    lat_settled = false;
  }

  Output step(const Pose& robot) {
    elapsed += dt;

    // Odom updates in another task.  If it hasn't updated since the last pass, repeat the last output and count this
    // pass towards the next real one.  After two repeats the pose is taken as it is (the robot really is still).
    if (have_out && stale_passes < 2 && robot.x == last.x && robot.y == last.y && robot.theta == last.theta) {
      stale_passes++;
      Output o = prev_out;
      if (s.timeout != 0 && elapsed >= s.timeout) o.exit = Exit::TIMEOUT;
      return o;
    }
    const int passes = stale_passes + 1;  // how many passes this pose's movement covers
    stale_passes = 0;

    Output o;
    const double dir = s.forwards ? 1.0 : -1.0;

    // Heading the robot travels in, and the travel heading wanted at the end.  Going backwards they are the
    // robot's heading turned around, so the rest of the maths is the same both ways.
    const double travel = s.forwards ? robot.theta : robot.theta + 180.0;
    const double target_travel = s.forwards ? t.theta : t.theta + 180.0;

    const double dist = std::hypot(t.x - robot.x, t.y - robot.y);
    bool just_closed = false;
    if (dist < s.close_distance && !close) {
      close = true;
      just_closed = true;
      d_skip = true;  // the errors jump from the carrot to the target here; don't let D or I see that as movement
      lat_int = ang_int = 0;
      lat_small = lat_big = ang_small = ang_big = 0;  // time spent near the carrot doesn't count towards settling on the target
      max_speed = std::max(std::fabs(prev_lat_out), 60.0);
      max_speed = std::min(max_speed, s.max_speed);
    }

    // Carrot point
    double cx = t.x - std::sin(to_rad(target_travel)) * s.lead * dist;
    double cy = t.y - std::cos(to_rad(target_travel)) * s.lead * dist;
    if (close) { cx = t.x; cy = t.y; }

    // Chaining: end the motion when the robot crosses the line through the target, square to the target heading
    if (s.min_speed != 0) {
      double along, side;
      line_offsets(robot, t, s.forwards, along, side);
      const bool same_side = along < -s.early_exit_range;  // still short of the line
      if (!same_side && prev_same_side && chain_exit_allowed(close, side, s.early_exit_range, s.close_distance)) {
        o.exit = Exit::CROSSED;
        o.dist = dist;
        o.close = close;
        return o;
      }
      prev_same_side = same_side;
    }

    // Errors
    const double to_carrot = bearing(robot.x, robot.y, cx, cy);
    const double carrot_err = wrap180(to_carrot - travel);
    double ang_err = !close ? carrot_err : s.absolute_heading ? target_travel - travel : wrap180(target_travel - travel);

    // cw / ccw / longest: the first turn of the move goes the way asked, even when that is the long way round.  A
    // long turn is followed from pass to pass until it is back within half a turn, where it is the shortest turn
    // again.  If the robot gets close part-way through, the turn is to a new heading and the shortest way is used.
    if (first && s.turn != Turn::SHORTEST && !s.absolute_heading) {
      ang_err = turn_the_way_asked(ang_err, s.turn);
      long_turn = std::fabs(ang_err) > 180.0;
    } else if (long_turn && !just_closed) {
      ang_err = prev_ang_err + wrap180(ang_err - prev_ang_err);
      long_turn = std::fabs(ang_err) > 180.0;
    } else {
      long_turn = false;
    }
    first = false;
    double lat_err = std::hypot(cx - robot.x, cy - robot.y);
    if (close)
      lat_err *= std::cos(to_rad(carrot_err));  // lets it back up if it overshoots
    else
      lat_err *= std::cos(to_rad(carrot_err)) >= 0 ? 1.0 : -1.0;

    // Robot movement per pass, for the stopped check
    const double dx = robot.x - last.x, dy = robot.y - last.y;
    const double fwd_move = (dx * std::sin(to_rad(travel)) + dy * std::cos(to_rad(travel))) / passes;  // in the travel direction
    const double turn_move = wrap180(robot.theta - last.theta) / passes;
    last = robot;

    // PID.  D is the change in error per pass.
    const double lat_d = d_skip ? 0.0 : (lat_err - prev_lat_err) / passes;
    const double ang_d = d_skip ? 0.0 : wrap180(ang_err - prev_ang_err) / passes;
    if (!d_skip) {
      integrate(lat_int, lat_err, prev_lat_err, s.lat_ki, s.lat_start_i, passes);
      integrate(ang_int, ang_err, prev_ang_err, s.ang_ki, s.ang_start_i, passes);
    }
    d_skip = false;
    prev_lat_err = lat_err;
    prev_ang_err = ang_err;
    double lat_out = lat_err * s.lat_kp + lat_int * s.lat_ki + lat_d * s.lat_kd;
    double ang_out = ang_err * s.ang_kp + ang_int * s.ang_ki + ang_d * s.ang_kd;

    ang_out = std::clamp(ang_out, -max_speed, max_speed);
    lat_out = std::clamp(lat_out, -max_speed, max_speed);

    // Slew: before close, limit how fast the drive output can change, like LemLib
    if (!close && s.slew > 0) lat_out = std::clamp(lat_out, prev_lat_out - s.slew * passes, prev_lat_out + s.slew * passes);

    // Curve speed cap, from the radius of the arc that takes the robot to the carrot
    if (s.drift > 0) {
      const double d = std::hypot(cx - robot.x, cy - robot.y);
      const double curvature = d > 1e-6 ? 2.0 * std::fabs(std::sin(to_rad(carrot_err))) / d : 0.0;
      if (curvature > 1e-9) {
        const double max_slip = std::sqrt(s.drift * (1.0 / curvature) * 9.8);
        lat_out = std::clamp(lat_out, -max_slip, max_slip);
      }
    }

    // Turning first: what doesn't fit comes off the drive output
    const double overturn = std::fabs(ang_out) + std::fabs(lat_out) - max_speed;
    if (overturn > 0) lat_out -= lat_out > 0 ? overturn : -overturn;

    // Never drive away from the target before the robot is close
    if (!close) lat_out = std::max(lat_out, 0.0);

    // Minimum speed, only while already driving towards the target (a 0 here means turn in place), like LemLib
    if (s.min_speed != 0 && lat_out > 0 && lat_out < std::fabs(s.min_speed)) lat_out = std::fabs(s.min_speed);

    // Turning the long way round is done on the spot: the robot faces away from where it is going for most of it
    if (long_turn) lat_out = 0.0;

    prev_lat_out = lat_out;

    double drive = lat_out * dir;
    double left = drive + ang_out;
    double right = drive - ang_out;
    const double ratio = std::max(std::fabs(left), std::fabs(right)) / max_speed;
    if (ratio > 1) { left /= ratio; right /= ratio; }

    // Exit conditions
    const int span = just_closed ? dt : dt * passes;  // stale passes from before close don't count towards settling
    lat_small = std::fabs(lat_err) < s.lat_small_error ? lat_small + span : 0;
    lat_big = std::fabs(lat_err) < s.lat_big_error ? lat_big + span : 0;
    ang_small = std::fabs(ang_err) < s.ang_small_error ? ang_small + span : 0;
    ang_big = std::fabs(ang_err) < s.ang_big_error ? ang_big + span : 0;
    if (close && (lat_small > s.lat_small_time || (s.lat_big_time != 0 && lat_big > s.lat_big_time))) lat_settled = true;
    const bool ang_settled = ang_small > s.ang_small_time || (s.ang_big_time != 0 && ang_big > s.ang_big_time);
    // Spinning up from rest isn't "stopped".  Start counting once the robot has moved, or, if it never moves
    // (blocked from the start), once velocity_time has gone by.
    const bool is_still_now = is_still(fwd_move, turn_move);
    if (!is_still_now) moved = true;
    still = is_still_now && (moved || elapsed > s.velocity_time) ? still + span : 0;

    o.left = left;
    o.right = right;
    o.lat_error = lat_err;
    o.ang_error = ang_err;
    o.dist = dist;
    o.close = close;
    if (close && lat_settled && ang_settled)
      o.exit = Exit::SETTLED;
    else if (s.velocity_time != 0 && still > s.velocity_time)
      o.exit = Exit::STOPPED;
    else if (s.timeout != 0 && elapsed >= s.timeout)
      o.exit = Exit::TIMEOUT;
    prev_out = o;
    have_out = true;
    return o;
  }

 private:
  Settings s;
  Pose t, last;
  Output prev_out;
  int dt = 10;
  double max_speed = 127, prev_lat_out = 0, prev_lat_err = 0, prev_ang_err = 0, lat_int = 0, ang_int = 0;
  bool close = false, prev_same_side = false, lat_settled = false, d_skip = true, have_out = false;
  bool first = true, long_turn = false, moved = false;
  int elapsed = 0, stale_passes = 0, lat_small = 0, lat_big = 0, ang_small = 0, ang_big = 0, still = 0;
};

}  // namespace boom
