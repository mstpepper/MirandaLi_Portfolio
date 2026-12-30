#pragma once

#include "EZ-Template/api.hpp"
#include "boomerang_controller.hpp"

// move_to_pose(): a boomerang move that finishes at the heading you ask for, like LemLib's moveToPose().
// EZ-Template's own boomerang (pid_odom_set with a theta) only bends the path; it never steers to the final heading.
//
// It takes the same move as pid_odom_set, and blocks until the robot gets there, so there is no pid_wait():
//
//   move_to_pose({{23_in, 14.5_in, 45_deg}, fwd, DRIVE_SPEED});
//   move_to_pose({{35_in, 2.5_in, 45_deg}, rev, DRIVE_SPEED});
//
// It uses the constants you already have:
//  - drive PID: pid_drive_constants_set() (or the forward/backward ones)
//  - angular PID: pid_odom_boomerang_constants_set(), unless MoveToPoseParams sets ang_kp
//  - exits: pid_odom_drive_exit_condition_set() (including its mA timeout) and pid_odom_turn_exit_condition_set().
//    A big exit time of 0 turns that exit off, like for EZ's motions.  A robot that never moves ends after twice
//    the velocity time (the first one covers spinning up from rest)
//  - alliance flips: odom_x_flip(), odom_y_flip(), odom_theta_flip()
// Everything else is in MoveToPoseParams.  Change move_to_pose_defaults in default_constants(), or pass params for one move.
//
// Afterwards the heading hold for the next pid_drive_set() / relative pid_odom_set() is the angle asked for (the
// equivalent angle nearest the robot, so a move that ended early never leaves the next drive a full turn to make).  A move
// that settles hands the robot back to EZ's drive PID holding that spot, like after a pid_wait().
//
// Accuracy: a tank drive can't slide sideways, so once inside close_distance it only corrects error along its
// heading.  A robot that gets close while off to the side settles beside the target at the right heading (LemLib
// does the same).  The log prints the real distance from the target and warns when it ended more than
// lat_big_error away.
//
// move_to_pose_ez_approach() is the same move, but EZ-Template's own boomerang (pid_odom_set) drives the approach, then
// LemLib's ending takes over once the robot is within close_distance: drive at the target, steer to its heading,
// finish when both have settled.  It keeps EZ's curve and speed on the way in.  Because EZ arrives at that point
// not yet lined up and a tank drive can't slide sideways, it can finish an inch or two further from the spot than
// move_to_pose() does; the heading is just as good.  Takes the same move and params, and also blocks.  If the robot
// stops moving (blocked) or the timeout runs out before it gets within close_distance, the move ends there.  The
// same exits as move_to_pose() watch the approach.
//
//   move_to_pose_ez_approach({{23_in, 14.5_in, 45_deg}, fwd, DRIVE_SPEED});
//
// Both need a theta.  A move without one runs as a normal pid_odom_set() + pid_wait().
//
// turn_behavior works like it does for pid_odom_set(): cw, ccw or longest decide which way the first turn of the
// move goes, the one that faces the robot along its path (or, if the move starts within close_distance, the turn to
// the final heading).  The robot makes that turn on the spot, even when it is nearly a full turn, then drives.  Every
// turn after it, the final heading included, is the shortest one.  shortest is the default.  raw uses
// pid_odom_behavior_get(), and if that is raw too, theta is the exact IMU angle to finish at.
// With move_to_pose_ez_approach() EZ makes the first turn itself.
//
// Both start at the speed the drive is already going, so chaining from a min_speed move, or from a
// pid_wait_quick_chain() drive in the same direction, doesn't brake first.  After a turn, or a drive the other way,
// there is no speed to carry over.

struct MoveToPoseParams {
  // lead and slew only matter for move_to_pose(): move_to_pose_ez_approach() uses EZ's dlead and look-ahead for the approach, and its
  // ending starts inside close_distance, where there is no carrot and no slew.  drift caps both endings
  double lead = 0.6;              // How far behind the target the carrot sits, as a fraction of the distance (0 = drive straight at it)
  double drift = 2;               // Speed cap on curves.  Higher is faster on curves.  LemLib suggests 2 for omni wheels, 8 for traction.  0 = no cap
  double close_distance = 7.5;    // Inches.  Inside this the robot settles onto the target and its heading.  At least 0.5.
                                  // Smaller ends off to the side less often (a tank can't slide), but leaves less room to line up
  double min_speed = 0;           // Above 0: keep at least this speed and return as soon as the robot crosses the target line (for chaining).
                                  // A move that starts already past that line settles on the target instead, like LemLib
  double early_exit_range = 0;    // With min_speed: return this many inches before the target line, even if not yet within close_distance
                                  // (but only within close_distance of the target's centre line)
  int chain_timeout = 50;         // With min_speed: the motors keep running after the move for the next motion to take over.  If no motion
                                  // starts within this many ms, the drive is stopped.  LemLib stops it straight away; waiting a little
                                  // avoids a brake jolt before the next motion's first pass.  0 = leave it running.  Only EZ motions
                                  // and move_to_pose count as the next motion: before a chassis.drive_set() of your own, use 0
  int timeout = 5000;             // ms for the whole move, 0 for none.  The velocity and mA exits still stop it if the robot is stuck
  double slew = 10;               // Before close, the drive output rises (or drops) by at most this much per 10 ms, like LemLib.  0 = off

  // Angular PID for move_to_pose() and move_to_pose_ez_approach()'s ending, error in degrees.  Leave ang_kp at 0 to use pid_odom_boomerang_constants_set().
  // EZ's boomerang mixes turning in with odom_turn_bias, and this one gives turning priority, so the best constants
  // here can differ from EZ's boomerang ones.
  double ang_kp = 0, ang_ki = 0, ang_kd = 0, ang_start_i = 0;
};

extern MoveToPoseParams move_to_pose_defaults;

void move_to_pose(ez::united_odom move, MoveToPoseParams params = move_to_pose_defaults);
void move_to_pose(ez::odom move, MoveToPoseParams params = move_to_pose_defaults);

void move_to_pose_ez_approach(ez::united_odom move, MoveToPoseParams params = move_to_pose_defaults);
void move_to_pose_ez_approach(ez::odom move, MoveToPoseParams params = move_to_pose_defaults);
