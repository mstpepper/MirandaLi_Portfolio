#include "main.h"

#include <atomic>

MoveToPoseParams move_to_pose_defaults;

// tools/boomerang_sim.cpp runs boom::Settings' defaults, so MoveToPoseParams' defaults have to be the same numbers
static_assert(MoveToPoseParams{}.lead == boom::Settings{}.lead && MoveToPoseParams{}.drift == boom::Settings{}.drift &&
                  MoveToPoseParams{}.close_distance == boom::Settings{}.close_distance && MoveToPoseParams{}.min_speed == boom::Settings{}.min_speed &&
                  MoveToPoseParams{}.early_exit_range == boom::Settings{}.early_exit_range && MoveToPoseParams{}.slew == boom::Settings{}.slew,
              "MoveToPoseParams and boom::Settings defaults differ: the sim would run different numbers from the robot");

namespace {

// The target with the alliance flips applied, the same way pid_odom_set() applies them
boom::Pose flipped_target(const ez::odom& move) {
  boom::Pose target = {move.target.x, move.target.y, move.target.theta};
  if (chassis.odom_x_direction_get()) target.x *= -1;
  if (chassis.odom_y_direction_get()) target.y *= -1;
  if (chassis.odom_theta_direction_get()) target.theta *= -1;
  return target;
}

boom::Pose pose_now() {
  ez::pose p = chassis.odom_pose_get();
  return boom::Pose{p.x, p.y, p.theta};
}

const char* const exit_names[] = {"running", "settled", "crossed the target line", "stopped moving", "timed out", "over current"};

// EZ-Template's mA timeout (pid_odom_drive_exit_condition_set): a drive motor over its current limit for longer
// than this means the robot is pushing on something.  pid_wait() checks it for EZ's motions; these moves don't use
// pid_wait(), so they check it here.  Call once per 10 ms pass; true once the limit has run out.
// Motors handed to a PTO aren't driving the robot, so they don't count.
struct OverCurrentTimer {
  int ms = 0;
  bool update(int mA_timeout) {
    bool over = false;
    for (auto& m : chassis.left_motors) over = over || (!chassis.pto_check(m) && m.is_over_current() == 1);  // PROS_ERR doesn't count
    for (auto& m : chassis.right_motors) over = over || (!chassis.pto_check(m) && m.is_over_current() == 1);
    ms = (mA_timeout > 0 && over) ? ms + ez::util::DELAY_TIME : 0;
    return mA_timeout > 0 && ms > mA_timeout;
  }
};

// A move's target with the alliance flips applied, and how the move's turn_behavior asks it to turn
struct Target {
  boom::Pose pose;
  boom::Turn turn = boom::Turn::SHORTEST;  // which way the first turn of the move goes (cw, ccw, longest)
  bool absolute = false;                   // raw: theta is the exact IMU angle to finish at
};

// Reads the move's turn_behavior the way pid_odom_set() does: the move's own, or pid_odom_behavior_get() if that is
// raw.  raw on both leaves theta as an absolute IMU angle.
Target resolve_target(const ez::odom& move) {
  Target out{flipped_target(move)};
  const ez::e_angle_behavior b = move.turn_behavior != ez::raw ? move.turn_behavior : chassis.pid_odom_behavior_get();
  if (b == ez::cw)
    out.turn = boom::Turn::CW;
  else if (b == ez::ccw)
    out.turn = boom::Turn::CCW;
  else if (b == ez::longest)
    out.turn = boom::Turn::LONGEST;
  else if (b == ez::raw)
    out.absolute = true;
  return out;
}

// Hold the heading asked for on the next pid_drive_set() / relative pid_odom_set(): the equivalent angle nearest the
// IMU, like EZ's odom_heading_target_resolve().  A raw target is an absolute angle that can be a full turn or more
// from where the robot faces if the move ended early (blocked, timed out, chained), and holding that would make the
// next drive spin.  After a settled move it is the same angle either way.
void hold_heading(const Target& target) {
  const double imu = chassis.drive_imu_get();
  chassis.headingPID.target_set(imu + boom::wrap180(target.pose.theta - imu));
}

// Bumped at the start of every move, so the watchdog a chained move leaves behind can tell another one has started
std::atomic<std::uint32_t> move_count{0};

// Stops the drive motors without touching EZ's drive mode, unlike chassis.drive_set().  If a motion started in the
// same instant it isn't cancelled: its task writes the motors again on its next pass.
void drive_motors_stop() {
  for (auto& m : chassis.left_motors)
    if (!chassis.pto_check(m)) m.move_voltage(0);
  for (auto& m : chassis.right_motors)
    if (!chassis.pto_check(m)) m.move_voltage(0);
}

// A chained move (min_speed, ended by crossing the target line) leaves the motors running for the next motion.  If
// no motion starts within chain_timeout ms (the auton calls pickup() or score() instead), stop the drive rather than
// let it run with nothing steering it.  Any EZ motion, or another move_to_pose, counts as the next motion.  A
// chassis.drive_set() of your own can't be seen from here: give the move before it a chain_timeout of 0.
void stop_if_nothing_follows(int chain_timeout) {
  if (chain_timeout <= 0) return;
  const std::uint32_t mine = move_count.load();
  pros::Task::create(
      [mine, chain_timeout] {
        auto taken_over = [mine] { return move_count.load() != mine || chassis.drive_mode_get() != ez::DISABLE; };
        const std::uint32_t start = pros::millis();
        while (static_cast<int>(pros::millis() - start) < chain_timeout) {
          pros::delay(ez::util::DELAY_TIME);
          if (taken_over()) return;
        }
        if (taken_over()) return;
        drive_motors_stop();
        printf("  Chained move: no motion followed within %i ms, drive stopped\n", chain_timeout);
      },
      "move_to_pose chain watchdog");
}

// Stops EZ-Template's motion task from driving, and waits out the pass it may be part-way through: that pass can
// still write the motors and the heading target after the mode changes.  The motors keep their last output.
void ez_motion_stop() {
  chassis.drive_mode_set(ez::DISABLE, false);
  pros::delay(ez::util::DELAY_TIME);
}

// The drive's left and right output right now, out of 127.  A motor that can't be read (PROS_ERR) counts as 0.
std::vector<int> drive_now() {
  std::vector<int> d = chassis.drive_get();
  for (int& v : d)
    if (std::abs(v) > 127) v = 0;
  return d;
}

// How fast the drive is being driven right now in the travel direction, out of 127 (negative = the other way)
double drive_speed_now(bool forwards) {
  const std::vector<int> d = drive_now();
  const double v = (d[0] + d[1]) / 2.0;
  return std::clamp(forwards ? v : -v, -127.0, 127.0);
}

// close_distance at or below 0 would never let a move settle
MoveToPoseParams checked(MoveToPoseParams params, const char* name) {
  if (!(params.close_distance >= 0.5)) {  // also catches NaN
    printf("%s: close_distance %.2f is too small, using 0.5 in\n", name, params.close_distance);
    params.close_distance = 0.5;
  }
  return params;
}

// The controller's settings for a move, from the constants EZ-Template already has and the move's params
boom::Settings settings_for(const ez::odom& move, const Target& target, const MoveToPoseParams& params) {
  const bool forwards = move.drive_direction != ez::rev;

  // Drive constants: forward or backward ones if they were set, otherwise the shared ones, like pid_odom_set()
  ez::PID* drive_pid = forwards ? &chassis.forward_drivePID : &chassis.backward_drivePID;
  if (chassis.fwd_rev_drivePID.constants_set_check() && !drive_pid->constants_set_check()) drive_pid = &chassis.fwd_rev_drivePID;
  const ez::PID::Constants lat = drive_pid->constants_get();
  // Angular constants: the ones in params if set, otherwise EZ's boomerang ones (pid_odom_boomerang_constants_set)
  ez::PID::Constants ang = chassis.boomerangPID.constants_get();
  if (params.ang_kp != 0) ang = {params.ang_kp, params.ang_ki, params.ang_kd, params.ang_start_i};
  const ez::PID::exit_condition_ lat_exit = chassis.xyPID.exit;
  const ez::PID::exit_condition_ ang_exit = chassis.current_a_odomPID.exit;

  boom::Settings s;
  s.lat_kp = lat.kp;
  s.lat_ki = lat.ki;
  s.lat_kd = lat.kd;
  s.lat_start_i = lat.start_i;
  s.ang_kp = ang.kp;
  s.ang_ki = ang.ki;
  s.ang_kd = ang.kd;
  s.ang_start_i = ang.start_i;
  s.lead = params.lead;
  s.max_speed = std::clamp(std::abs(move.max_xy_speed), 1, 127);
  s.min_speed = params.min_speed;
  s.early_exit_range = params.early_exit_range;
  s.close_distance = params.close_distance;
  s.drift = params.drift;
  s.slew = params.slew;
  s.forwards = forwards;
  s.lat_small_time = lat_exit.small_exit_time;
  s.lat_small_error = lat_exit.small_error;
  s.lat_big_time = lat_exit.big_exit_time;
  s.lat_big_error = lat_exit.big_error;
  s.ang_small_time = ang_exit.small_exit_time;
  s.ang_small_error = ang_exit.small_error;
  s.ang_big_time = ang_exit.big_exit_time;
  s.ang_big_error = ang_exit.big_error;
  s.velocity_time = lat_exit.velocity_exit_time;
  s.timeout = params.timeout;
  s.absolute_heading = target.absolute;
  s.turn = target.turn;
  return s;
}

// What happens when a move ends, however it ended.  EZ's motion task must already be stopped.
void end_move(const boom::Output& out, const Target& target, const boom::Settings& s, const MoveToPoseParams& params, const char* name) {
  hold_heading(target);
  if (out.exit == boom::Exit::SETTLED) {
    // Hand the robot back to EZ's drive PID, holding this spot and the heading asked for, the same as after a
    // pid_wait().  Brake mode alone doesn't hold against a push.
    chassis.pid_drive_set(0.0, static_cast<int>(s.max_speed), false, true);
  } else if (out.exit == boom::Exit::CROSSED) {
    // Chaining: leave the motors running for the next motion to take over, and stop them if none does
    stop_if_nothing_follows(params.chain_timeout);
  } else {
    // Stopped (blocked), over current or timed out: stop and flag it
    chassis.drive_set(0, 0);
    chassis.interfered = true;
  }

  const ez::pose p = chassis.odom_pose_get();
  const char* const exit_name = exit_names[static_cast<int>(out.exit)];
  if (out.exit == boom::Exit::CROSSED)
    printf("  %s %s at (%.2f, %.2f, %.2f), %.2f in from the target%s, still driving\n", name, exit_name, p.x, p.y, p.theta, out.dist, out.close ? "" : " (before close_distance)");
  else if (!out.close)
    printf("  %s %s at (%.2f, %.2f, %.2f), %.2f in from the target (before close_distance)\n", name, exit_name, p.x, p.y, p.theta, out.dist);
  else
    printf("  %s %s at (%.2f, %.2f, %.2f), %.2f in from the target (lateral error %.2f), heading error %.2f\n", name, exit_name, p.x, p.y, p.theta, out.dist, out.lat_error, out.ang_error);
  // A tank drive can't slide sideways, so it can finish beside the target at the right heading
  if (out.close && out.exit != boom::Exit::CROSSED && out.dist > s.lat_big_error)
    printf("  %s ended %.2f in from the target, off to the side.  Start it further back or more in line with the target heading.\n", name, out.dist);
}

// Runs the LemLib-style controller from wherever the robot is until the move ends.  Started within
// close_distance of the target, it goes straight to settling onto the target and its heading.
// It starts at the speed the drive is already going, so a chained move or a hand-over mid-move doesn't brake first.
// over_current carries on from the approach when move_to_pose_ez_approach() hands over.
void run_controller(const ez::odom& move, const Target& target, const MoveToPoseParams& params, const char* name, OverCurrentTimer over_current = {}) {
  const boom::Settings s = settings_for(move, target, params);
  const double start_speed = drive_speed_now(s.forwards);
  const int mA_timeout = chassis.xyPID.exit.mA_timeout;

  // Stop EZ-Template's motion task from driving.  Odom keeps running in that task.  A pass it is part-way through
  // can still write the motors once; the loop below writes them again every pass.
  chassis.drive_mode_set(ez::DISABLE, false);

  boom::Controller controller;
  controller.start(pose_now(), target.pose, s, ez::util::DELAY_TIME, start_speed);
  boom::Output out;
  std::uint32_t now = pros::millis();
  while (true) {
    out = controller.step(pose_now());
    if (out.exit == boom::Exit::RUNNING && over_current.update(mA_timeout)) out.exit = boom::Exit::OVER_CURRENT;
    if (out.exit != boom::Exit::RUNNING) break;
    chassis.drive_set(std::lround(out.left), std::lround(out.right));
    pros::Task::delay_until(&now, ez::util::DELAY_TIME);
  }

  end_move(out, target, s, params, name);
}

// Both functions need a heading to finish at.  Without one, do what pid_odom_set() would.
bool has_theta(const ez::odom& move, const char* name) {
  if (move.target.theta != ez::ANGLE_NOT_SET) return true;
  printf("%s needs a theta.  Running it as a normal pid_odom_set() instead.\n", name);
  chassis.pid_odom_set(move);
  chassis.pid_wait();
  return false;
}

// Prints the start of a move and returns its target with the alliance flips applied and the final heading resolved
Target announce(const ez::odom& move, const char* name) {
  const Target target = resolve_target(move);
  static const char* const turn_names[] = {"", ", first turn cw", ", first turn ccw", ", first turn the longest way"};
  printf("%s to (%.2f, %.2f, %.2f) %s%s", name, target.pose.x, target.pose.y, target.pose.theta, move.drive_direction == ez::rev ? "rev" : "fwd", turn_names[static_cast<int>(target.turn)]);
  if (target.absolute) printf(", finishing at IMU angle %.2f", target.pose.theta);
  printf("\n");
  return target;
}

}  // namespace

/////
// move_to_pose(): LemLib-style the whole way
/////
void move_to_pose(ez::united_odom move, MoveToPoseParams params) { move_to_pose(ez::util::united_odom_to_odom(move), params); }

void move_to_pose(ez::odom move, MoveToPoseParams params) {
  move_count++;  // a chained move's watchdog leaves the drive alone once another move starts
  if (!has_theta(move, "move_to_pose()")) return;
  params = checked(params, "move_to_pose()");
  chassis.interfered = false;
  run_controller(move, announce(move, "Move to pose"), params, "Move to pose");
}

/////
// move_to_pose_ez_approach(): EZ-Template's boomerang for the approach, LemLib's ending
/////
void move_to_pose_ez_approach(ez::united_odom move, MoveToPoseParams params) { move_to_pose_ez_approach(ez::util::united_odom_to_odom(move), params); }

void move_to_pose_ez_approach(ez::odom move, MoveToPoseParams params) {
  move_count++;  // a chained move's watchdog leaves the drive alone once another move starts
  if (!has_theta(move, "move_to_pose_ez_approach()")) return;
  params = checked(params, "move_to_pose_ez_approach()");
  const char* name = "Move to pose (EZ approach)";
  const Target target = announce(move, name);

  // EZ-Template's own boomerang drives the approach.  It applies the alliance flips itself, so it gets the move as given.
  chassis.pid_odom_set(move);

  // The controller move_to_pose() runs watches the approach without driving: the same close_distance, chained early
  // exit, velocity exit and timeout decide when the approach is over, and the mA timeout is checked the same way.
  // Hand over once the robot is within close_distance.  If the move ends first (blocked, timed out, or chained with
  // early_exit_range and across the early-exit line), it ends there, the same as move_to_pose().
  const boom::Settings s = settings_for(move, target, params);
  boom::Controller watch;
  watch.start(pose_now(), target.pose, s, ez::util::DELAY_TIME);
  boom::Output out;
  OverCurrentTimer over_current;
  int elapsed = 0;
  std::uint32_t now = pros::millis();
  while (true) {
    out = watch.step(pose_now());
    elapsed += ez::util::DELAY_TIME;
    if (out.exit == boom::Exit::RUNNING && over_current.update(chassis.xyPID.exit.mA_timeout)) out.exit = boom::Exit::OVER_CURRENT;
    if (out.close || out.exit != boom::Exit::RUNNING) break;
    pros::Task::delay_until(&now, ez::util::DELAY_TIME);
  }

  if (out.exit != boom::Exit::RUNNING) {
    // Ended on the way in.  A chained move keeps the motors at what EZ was driving for the next motion to take over.
    ez_motion_stop();
    end_move(out, target, s, params, name);
    return;
  }

  // LemLib's ending: drive at the target, steer to its heading, finish when both have settled.
  // run_controller() stops EZ's motion by switching the drive mode to DISABLE.  It starts at the speed EZ was
  // driving, so the hand-over doesn't brake the robot.
  // EZ has already made the first turn the way turn_behavior asked, so the ending takes the shortest turn to the
  // final heading.  Otherwise cw / ccw / longest would turn a small heading error into a near-full spin here.
  Target ending = target;
  ending.turn = boom::Turn::SHORTEST;
  MoveToPoseParams end_params = params;
  if (params.timeout != 0) end_params.timeout = params.timeout - elapsed;
  run_controller(move, ending, end_params, name, over_current);
}
