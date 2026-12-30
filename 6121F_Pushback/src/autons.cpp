#include "autons.hpp"

#include "distanceReset.hpp"
#include "main.h"

/////
// For installation, upgrading, documentations, and tutorials, check out our website!
// https://ez-robotics.github.io/EZ-Template/
/////

///
// Constants
///
void default_constants() {
  // adam's constants
  // chassis.pid_heading_constants_set(2, 0, 50);
  // chassis.pid_drive_constants_set(7, 0.02, 30);
  // chassis.pid_turn_constants_set(7.1, 0.025, 68.5, 0);
  // chassis.pid_swing_constants_set(4.5, 0, 67);

  /* States constants for snacky
  chassis.pid_drive_constants_set(12.10, 0.0, 45.00);  // Fwd/rev constants, used for odom and non odom motions
  chassis.pid_heading_constants_set(9.0, 0.0, 20.0);   // Holds the robot straight while going forward without odom
  chassis.pid_turn_constants_set(3.0, 0.0, 20.0);
  */

  // P, I, D, and Start I
  // Worlds constants
  chassis.pid_drive_constants_set(8.7, 0.0, 35);       // Fwd/rev constants, used for odom and non odom motions
  chassis.pid_heading_constants_set(11.0, 0.0, 25.0);  // Holds the robot straight while going forward without odom
  chassis.pid_turn_constants_set(8.0, 0.0, 67.0);      // Turn in place constants

  chassis.pid_swing_constants_set(6.0, 0.0, 65.0);           // Swing constants
  chassis.pid_odom_angular_constants_set(6.5, 0.0, 52.5);    // Angular control for odom motions
  chassis.pid_odom_boomerang_constants_set(5.8, 0.0, 32.5);  // Angular control for boomerang motions

  //   // P, I, D, and Start I
  // chassis.pid_drive_constants_set(20.0, 0.0, 100.0);         // Fwd/rev constants, used for odom and non odom motions
  // chassis.pid_heading_constants_set(11.0, 0.0, 20.0);        // Holds the robot straight while going forward without odom
  // chassis.pid_turn_constants_set(3.0, 0.05, 20.0, 15.0);     // Turn in place constants
  // chassis.pid_swing_constants_set(6.0, 0.0, 65.0);           // Swing constants
  // chassis.pid_odom_angular_constants_set(6.5, 0.0, 52.5);    // Angular control for odom motions
  // chassis.pid_odom_boomerang_constants_set(5.8, 0.0, 32.5);  // Angular control for boomerang motions
  // // . . .

  // Exit conditions
  // chassis.pid_turn_exit_condition_set(90_ms, 3_deg, 250_ms, 7_deg, 500_ms, 500_ms);
  // chassis.pid_swing_exit_condition_set(90_ms, 3_deg, 250_ms, 7_deg, 500_ms, 500_ms);
  // chassis.pid_drive_exit_condition_set(90_ms, 1_in, 250_ms, 3_in, 500_ms, 500_ms);

  chassis.pid_turn_exit_condition_set(80_ms, 3_deg, 250_ms, 7_deg, 500_ms, 500_ms);
  chassis.pid_swing_exit_condition_set(80_ms, 3_deg, 250_ms, 7_deg, 500_ms, 500_ms);
  chassis.pid_drive_exit_condition_set(80_ms, 1_in, 250_ms, 3_in, 500_ms, 500_ms);

  chassis.pid_odom_turn_exit_condition_set(80_ms, 3_deg, 250_ms, 7_deg, 500_ms, 750_ms);
  chassis.pid_odom_drive_exit_condition_set(80_ms, 1_in, 250_ms, 3_in, 500_ms, 750_ms);
  // chassis.pid_turn_chain_constant_set(3_deg);
  // chassis.pid_swing_chain_constant_set(5_deg);
  // chassis.pid_drive_chain_constant_set(3_in);
  chassis.pid_drive_chain_constant_set(3_in);  // This sets forwards and backwards constants
  chassis.pid_drive_chain_forward_constant_set(3_in);
  chassis.pid_drive_chain_backward_constant_set(3_in);

  // Slew constants
  chassis.slew_turn_constants_set(3_deg, 70);
  chassis.slew_drive_constants_set(3_in, 70);
  chassis.slew_swing_constants_set(3_in, 80);

  // ODOM Stuff, Commented out for now
  // The amount that turns are prioritized over driving in odom motions
  // The amount that turns are prioritized over driving in odom motions
  // - if you have tracking wheels, you can run this higher.  1.0 is the max
  chassis.odom_turn_bias_set(0.9);

  chassis.odom_look_ahead_set(7_in);           // This is how far ahead in the path the robot looks at
  chassis.odom_boomerang_distance_set(16_in);  // This sets the maximum distance away from target that the carrot point can be
  chassis.odom_boomerang_dlead_set(0.625);     // This handles how aggressive the end of boomerang motions are

  chassis.pid_angle_behavior_set(ez::shortest);  // Changes the default behavior for turning, this defaults it to the shortest path there
}

// Useless?

void null_constants() {
  chassis.pid_heading_constants_set(0, 0, 0);
  chassis.pid_drive_constants_set(7, 0.02, 30);
  chassis.pid_turn_constants_set(7.1, 0.025, 68.5, 0);
  chassis.pid_swing_constants_set(4.5, 0, 67);

  chassis.pid_turn_exit_condition_set(80_ms, 1_deg, 150_ms, 3_deg, 500_ms, 2000_ms);
  chassis.pid_swing_exit_condition_set(80_ms, 1_deg, 150_ms, 3_deg, 250_ms, 250_ms);
  chassis.pid_drive_exit_condition_set(80_ms, 0.5_in, 150_ms, 1_in, 250_ms, 250_ms);

  chassis.pid_turn_chain_constant_set(3_deg);
  chassis.pid_swing_chain_constant_set(5_deg);
  chassis.pid_drive_chain_constant_set(2_in);

  chassis.slew_drive_constants_set(7_in, 80);
}

///
// Drive Example
///
void drive_example() {
  // The first parameter is target inches
  // The second parameter is max speed the robot will drive at
  // The third parameter is a boolean (true or false) for enabling/disabling a slew at the start of drive motions
  // for slew, only enable it when the drive distance is greater than the slew distance + a few inches

  chassis.pid_drive_set(48_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(90_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(48_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(48_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(270_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(48_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(0_deg, TURN_SPEED);
  chassis.pid_wait();
}

///
// Turn Example
///
void turn_example() {
  // The first parameter is the target in degrees
  // The second parameter is max speed the robot will drive at

  chassis.pid_drive_set(48_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-90_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(48_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-180_deg, TURN_SPEED);
  chassis.pid_wait();
}

void driveforward() {
  chassis.pid_drive_set(24_in, DRIVE_SPEED, true);
  chassis.pid_wait();
}

void timedDriveTest() {
  drive_for(DRIVE_SPEED * 0.4, 5000);
  pros::delay(5000);
  drive_for(-DRIVE_SPEED * 0.4, 5000);
  pros::delay(5000);
  chassis.pid_drive_set(10_in, DRIVE_SPEED * 0.7, true);
  chassis.pid_turn_set(-90_deg, TURN_SPEED);
}

void skills2() {
  set_lift(true);
  set_tounge(false);
  set_mid_score(false);
  set_intake(127);
  set_intake2(18);

  chassis.slew_drive_set(true);  // Enables global slew
  chassis.slew_drive_constants_set(5_in, 50);

  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  // Drive forward to (0, 36) forward
  chassis.pid_odom_set({{0_in, 36_in}, fwd, 110});
  chassis.pid_wait();

  // Drive back to (0, 0) forward
  chassis.pid_odom_set({{0_in, 0_in}, fwd, 110});
  chassis.pid_wait();

  // Drive forward to (0, 36) backward
  chassis.pid_odom_set({{0, 36}, rev, 110});
  chassis.pid_wait();

  // Drive back to (0, 0) backward
  chassis.pid_odom_set({{0, 0}, rev, 110});
  chassis.pid_wait();
}

void park_skills() {
  set_intake(0);
  set_intake2(50);
  pros::delay(1500);
}

void turn_tune() {
  chassis.pid_drive_set(24_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick();
  chassis.pid_turn_set(90_deg, TURN_SPEED);
  chassis.pid_wait();
  chassis.pid_turn_set(45_deg, TURN_SPEED);
  chassis.pid_wait();
  chassis.pid_drive_set(24_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick();
}

void faiz() {
  // chassis.pid_drive_set(38.5_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  // chassis.pid_turn_set(-90_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  // chassis.pid_drive_set(38.5_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  // chassis.pid_turn_set(-180_deg, TURN_SPEED);
  // chassis.pid_drive_set(38.5_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  // chassis.pid_turn_set(-270_deg, TURN_SPEED);
  // chassis.pid_drive_set(38.5_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  // chassis.pid_turn_set(-360_deg, TURN_SPEED);
  // chassis.pid_drive_set(38.5_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();

  chassis.pid_drive_set(38.5_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();
  chassis.pid_turn_set(90_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();
  set_tounge(true);
  chassis.pid_drive_set(17_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();
}

void odom_move_test() {
  chassis.pid_targets_reset();  // Resets PID targets to 0
  chassis.drive_imu_reset();    // Reset gyro position to 0
  chassis.odom_enable(true);
  chassis.drive_sensor_reset();             // Reset drive sensors to 0
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);  // Set the current position, you can start at a specific position with this
  // Drive forward to (0, 36) forward
  chassis.pid_odom_set({{0_in, 36_in}, fwd, 110});
  chassis.pid_wait();

  // Drive back to (0, 0) forward
  chassis.pid_odom_set({{0_in, 0_in}, fwd, 110});
  chassis.pid_wait();

  // Drive forward to (0, 36) backward
}
// Calculate the offsets of your tracking wheels
///
void measure_offsets() {
  // Number of times to test
  int iterations = 10;

  // Our final offsets
  double l_offset = 0.0, r_offset = 0.0, b_offset = 0.0, f_offset = 0.0;

  // Reset all trackers if they exist
  if (chassis.odom_tracker_left != nullptr) chassis.odom_tracker_left->reset();
  if (chassis.odom_tracker_right != nullptr) chassis.odom_tracker_right->reset();
  if (chassis.odom_tracker_back != nullptr) chassis.odom_tracker_back->reset();
  if (chassis.odom_tracker_front != nullptr) chassis.odom_tracker_front->reset();

  for (int i = 0; i < iterations; i++) {
    // Reset pid targets and get ready for running an auton
    chassis.pid_targets_reset();
    chassis.drive_imu_reset();
    chassis.drive_sensor_reset();
    // chassis.drive_brake_set(MOTOR_BRAKE_HOLD);
    chassis.odom_xyt_set(0_in, 0_in, 0_deg);
    double imu_start = chassis.odom_theta_get();
    double target = i % 2 == 0 ? 90 : 270;  // Switch the turn target every run from 270 to 90

    // Turn to target at half power
    chassis.pid_turn_set(target, 63, ez::raw);
    chassis.pid_wait();
    pros::delay(250);

    // Calculate delta in angle
    double t_delta = util::to_rad(fabs(util::wrap_angle(chassis.odom_theta_get() - imu_start)));

    // Calculate delta in sensor values that exist
    double l_delta = chassis.odom_tracker_left != nullptr ? chassis.odom_tracker_left->get() : 0.0;
    double r_delta = chassis.odom_tracker_right != nullptr ? chassis.odom_tracker_right->get() : 0.0;
    double b_delta = chassis.odom_tracker_back != nullptr ? chassis.odom_tracker_back->get() : 0.0;
    double f_delta = chassis.odom_tracker_front != nullptr ? chassis.odom_tracker_front->get() : 0.0;

    // Calculate the radius that the robot traveled
    l_offset += l_delta / t_delta;
    r_offset += r_delta / t_delta;
    b_offset += b_delta / t_delta;
    f_offset += f_delta / t_delta;
  }

  // Average all offsets
  l_offset /= iterations;
  r_offset /= iterations;
  b_offset /= iterations;
  f_offset /= iterations;

  // Set new offsets to trackers that exist
  if (chassis.odom_tracker_left != nullptr) chassis.odom_tracker_left->distance_to_center_set(l_offset);
  if (chassis.odom_tracker_right != nullptr) chassis.odom_tracker_right->distance_to_center_set(r_offset);
  if (chassis.odom_tracker_back != nullptr) chassis.odom_tracker_back->distance_to_center_set(b_offset);
  if (chassis.odom_tracker_front != nullptr) chassis.odom_tracker_front->distance_to_center_set(f_offset);
}

void skills() {
  // Set to defaults
  set_lift(true);
  set_tounge(false);
  set_mid_score(false);
  set_wing(true);
  set_intake(127);
  set_intake2(127);

  // chassis.pid_drive_set(-5_in, DRIVE_SPEED, true);
  // pros::delay(100);
  // chassis.pid_turn_set(10_deg, DRIVE_SPEED, true);
  // pros::delay(300);
  // chassis.pid_turn_set(-10_deg, DRIVE_SPEED, true);
  // pros::delay(300);
  // chassis.pid_turn_set(0_deg, DRIVE_SPEED, true);
  // pros::delay(300);
  // chassis.pid_drive_set(-5_in, DRIVE_SPEED, true);
  // pros::delay(100);
  // chassis.drive_set(0, -127);
  // pros::delay(900);
  // chassis.drive_set(-127, 0);
  // pros::delay(1200);
  // chassis.drive_set(0, 0);
  // pros::delay(100);
  // chassis.pid_drive_set(-5_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick();
  // pros::delay(1000000);

  chassis.pid_drive_set(30.5_in, DRIVE_SPEED * 0.7, true);
  set_tounge(true);
  chassis.pid_wait();

  chassis.pid_turn_set(-90_deg, TURN_SPEED + 10);
  chassis.pid_wait();

  chassis.pid_drive_set(18_in, DRIVE_SPEED * 0.8, true);
  chassis.pid_wait_quick();

  // match loading first match load
  // drive_for(DRIVE_SPEED * 0.1, 400);
  // drive_for(-DRIVE_SPEED * 0.1, 300);
  // drive_for(DRIVE_SPEED * 0.1, 300);

  set_intake2(0);

  chassis.pid_drive_set(-15_in, DRIVE_SPEED * 0.6, true);
  chassis.pid_wait();
  set_tounge(false);
  /*chassis.pid_wait_until(-20_in);
  set_wing(false);
  pros::delay(1400);
  set_tounge(false);
  set_wing(true);*/

  // Let motors rest
  set_intake2(0);
  set_intake(0);

  // chassis.pid_drive_set(14_in, DRIVE_SPEED, true);
  // chassis.pid_wait();

  chassis.pid_turn_set(-315_deg, TURN_SPEED);  // start movement to 2nd match loader
  chassis.pid_wait();

  chassis.pid_drive_set(18_in, DRIVE_SPEED, true);
  chassis.pid_wait();
  chassis.pid_turn_set(-270_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(54.5_in, DRIVE_SPEED * 0.7, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-225_deg, TURN_SPEED);
  chassis.pid_wait();
  chassis.pid_drive_set(16.5_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-270_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(-35_in, DRIVE_SPEED * 0.5, true);  // end movement to 2nd match loader
  pros::delay(800);

  set_wing(false);
  set_intake2(127);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  pros::delay(1300);
  set_intake2(127);
  set_intake(127);
  chassis.drive_angle_set(-270_deg);
  pros::delay(300);

  // START SECOND HALF (for everything else, divide each drive_set by 1.5625 )

  set_tounge(true);
  chassis.pid_drive_set(54_in, DRIVE_SPEED * 0.6, true);
  chassis.pid_wait_until(15_in);
  set_wing(true);
  pros::delay(1800);
  // unload second match loader

  chassis.pid_drive_set(-57_in, DRIVE_SPEED * 0.7, true);
  pros::delay(800);

  set_tounge(false);
  set_intake(127);
  set_intake2(127);
  set_wing(false);
  chassis.drive_angle_set(-270_deg);

  // score 2nd balls
  chassis.pid_drive_set(-80_in, DRIVE_SPEED * 0.5, true);  // end movement to 2nd match loader
  pros::delay(1300);
  chassis.pid_turn_set(-270_deg, TURN_SPEED);
  pros::delay(400);

  chassis.pid_drive_set(7_in, DRIVE_SPEED * 0.6, true);
  pros::delay(400);
  set_wing(true);
  chassis.pid_drive_set(-13_in, DRIVE_SPEED * 0.3, true);
  pros::delay(900);

  // Let motors rest
  set_intake(0);
  set_intake2(0);

  chassis.pid_drive_set(15_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-180_deg, TURN_SPEED);
  chassis.pid_wait();
  chassis.drive_angle_set(-180_deg);
  chassis.pid_drive_set(92_in, DRIVE_SPEED * 0.8, true);
  chassis.pid_wait();
  chassis.pid_turn_set(-270_deg, TURN_SPEED);
  chassis.pid_wait();

  // Goal check
  chassis.pid_drive_set(-32_in, DRIVE_SPEED * 0.5, true);
  pros::delay(1400);
  chassis.drive_angle_set(-270_deg);
  pros::delay(300);

  set_intake(127);
  set_intake2(127);

  set_tounge(true);
  chassis.pid_drive_set(40_in, DRIVE_SPEED * 0.6, true);
  pros::delay(2500);

  // unload third match loader

  chassis.pid_drive_set(-40_in, DRIVE_SPEED * 0.7, true);
  pros::delay(2300);
  chassis.drive_angle_set(-270_deg);
  pros::delay(500);
  set_tounge(false);
  chassis.pid_drive_set(18_in, DRIVE_SPEED * 0.7, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-495_deg, TURN_SPEED);  // start movement to 4th match loader
  chassis.pid_wait();

  set_intake2(0);
  set_intake(0);

  chassis.pid_drive_set(14_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-450_deg, TURN_SPEED);
  chassis.pid_wait_quick();

  chassis.pid_drive_set(65_in, DRIVE_SPEED * 0.7, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-405_deg, TURN_SPEED);
  chassis.pid_wait_quick();

  chassis.pid_drive_set(16.5_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-450_deg, TURN_SPEED);  // end movement to 4th match loader
  chassis.pid_wait_quick();

  chassis.pid_drive_set(-36.5_in, DRIVE_SPEED * 0.7, true);
  pros::delay(800);

  chassis.drive_angle_set(-450_deg);

  // Score
  set_wing(false);
  set_intake2(127);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  pros::delay(1400);
  set_intake2(127);
  set_intake(127);
  set_tounge(true);
  chassis.pid_turn_set(-450_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(55.5_in, DRIVE_SPEED * 0.6, true);

  chassis.pid_wait_until(10_in);
  set_wing(true);

  chassis.pid_wait();
  // unload fourth match loader
  // match loading fourth match load
  drive_for(DRIVE_SPEED * 0.1, 400);
  drive_for(-DRIVE_SPEED * 0.1, 300);
  drive_for(DRIVE_SPEED * 0.1, 300);

  chassis.pid_drive_set(-56_in, DRIVE_SPEED * 0.7, true);
  pros::delay(1200);
  chassis.drive_angle_set(-450_deg);

  // Score
  set_wing(false);
  set_intake2(127);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  pros::delay(1500);
  set_tounge(false);
  set_intake2(127);
  set_intake(127);

  chassis.pid_drive_set(7_in, DRIVE_SPEED * 0.6, true);
  pros::delay(400);
  set_wing(true);
  chassis.pid_drive_set(-13_in, DRIVE_SPEED * 0.4, true);
  pros::delay(900);

  set_intake(90);
  chassis.drive_angle_set(-450_deg);
  chassis.pid_drive_set(7_in, DRIVE_SPEED * 0.7, true);
  chassis.pid_wait_quick();
  set_wing(true);
  chassis.pid_turn_set(-45_deg, TURN_SPEED);
  chassis.pid_wait_quick();
  chassis.pid_drive_set(35_in, DRIVE_SPEED, true);
  pros::delay(1100);
  chassis.pid_swing_set(LEFT_SWING, 0_deg, TURN_SPEED);
  pros::delay(500);
  chassis.pid_drive_set(-2_in, DRIVE_SPEED, true);
  chassis.pid_wait();
  pros::delay(150);
  chassis.pid_drive_set(31_in, DRIVE_SPEED + 20, true);
  chassis.pid_wait_quick();
  chassis.pid_drive_set(3_in, DRIVE_SPEED * 0.2, true);
  chassis.pid_wait_quick();
}

void move_forward() {
  chassis.pid_drive_set(70_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();
}

void right_7_ball_wing() {
  set_intake2(0);
  set_lift(true);
  // Deploy ball lock
  set_intake(127);

  // Move forward
  chassis.pid_drive_set(18_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  // Turn toward ball
  chassis.pid_turn_set(right ? 45_deg : -45_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  chassis.pid_drive_set(22_in, 0.7 * DRIVE_SPEED, true);
  chassis.pid_wait_until(5_in);
  set_tounge(true);
  // chassis.pid_wait_quick_chain();
  pros::delay(750);

  chassis.pid_turn_set(right ? 135_deg : -135_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(600);

  // Long goal area
  chassis.pid_drive_set(40_in, DRIVE_SPEED, true);
  // chassis.pid_wait_until(37_in);
  // set_intake(-127);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
  pros::delay(700);

  // Match Loader
  set_tounge(true);
  chassis.pid_drive_set(22_in, DRIVE_SPEED * (0.8), true);
  pros::delay(1500);

  chassis.pid_drive_set(-39_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();

  // Unlock balls
  // sc*re
  set_intake2(-127);
  pros::delay(20);
  set_intake2(127);
  chassis.pid_drive_set(-6_in, DRIVE_SPEED * 0.3, true);
  pros::delay(2500);
  // chassis.pid_wait_quick_chain();

  // Lock balls
  set_intake2(0);

  chassis.pid_drive_set(27.5_in, DRIVE_SPEED, true);
  pros::delay(800);

  set_intake(127);
  set_tounge(false);
  // pid version
  chassis.pid_turn_set(45_deg, TURN_SPEED);
  pros::delay(600);
  chassis.pid_drive_set(-19_in, DRIVE_SPEED, true);
  pros::delay(800);
  chassis.pid_turn_set(90_deg, TURN_SPEED);
  pros::delay(600);
  set_lift(false);
  chassis.pid_drive_set(-39_in, DRIVE_SPEED * 0.3, true);
  chassis.pid_wait_quick_chain();
}

void test_intake() {
  set_intake(127);
  pros::delay(5000);
  set_intake(0);
}

void move_2_in() {
  // Open our wing.
  set_lift(true);

  // Turn off our scoring intake.
  set_intake2(0);

  // Drive 5 inches.
  chassis.pid_drive_set(5_in, DRIVE_SPEED, true);

  // Wait until the robot as settled.
  chassis.pid_wait();
}

void kevins_fabulous_goaling_goal(bool right) {
  set_lift(true);
  set_intake(127);

  // swerve to blocks
  // swing isn't set right...
  chassis.pid_swing_set(right ? RIGHT_SWING : LEFT_SWING, 45_deg, SWING_SPEED, 100);
  chassis.pid_wait_quick_chain();
  chassis.pid_turn_set(right ? 135_deg : -135_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  pros::delay(200);

  // go to goal
  chassis.pid_drive_set(21_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();

  set_intake(-127);
  pros::delay(300);
  chassis.pid_drive_set(-59_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();

  // go to match loader
  set_intake(127);
  chassis.pid_turn_set(180, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  set_tounge(true);
  chassis.pid_drive_set(12_in, DRIVE_SPEED, true);
  pros::delay(1000);

  // score in long
  chassis.pid_drive_set(-37_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();

  set_intake2(true);
}

void jacksons_needy_auton() {
  set_intake2(18);
  set_lift(false);
  // Turn on intake
  set_intake(127);

  // Drive to loader, turn right and deploy tounge
  chassis.pid_drive_set(36.5_in, DRIVE_SPEED, true);
  pros::delay(700);

  chassis.pid_turn_set(90_deg, TURN_SPEED + 37);
  set_tounge(true);
  pros::delay(600);

  chassis.pid_drive_set(20_in, DRIVE_SPEED * 0.6, true);
  chassis.pid_wait_quick_chain();
  drive_for(DRIVE_SPEED * 0.1, 1200);

  chassis.pid_drive_set(-39_in, DRIVE_SPEED + 27, true);
  pros::delay(900);

  set_intake2(127);
  drive_for(-DRIVE_SPEED * 0.1, 1500);
  set_intake2(0);

  chassis.pid_drive_set(27.5_in, DRIVE_SPEED, true);
  pros::delay(800);

  set_intake(127);
  set_tounge(false);
  // pid version
  chassis.pid_turn_set(45_deg, TURN_SPEED);
  pros::delay(600);
  chassis.pid_drive_set(-19_in, DRIVE_SPEED, true);
  pros::delay(800);
  chassis.pid_turn_set(90_deg, TURN_SPEED);
  pros::delay(600);
  set_lift(false);
  chassis.pid_drive_set(-39_in, DRIVE_SPEED * 0.3, true);
  chassis.pid_wait_quick_chain();
}

void turn_test() {
  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait();
}

void new_sawp() {
  // Default start state
  // Set to defaults
  set_lift(true);
  set_tounge(false);
  set_ball_lock(false);
  set_wing(true);
  set_wing_2(true);
  set_intake(127);
  set_intake2(127);
  set_intake3(127);

  // Move forward to match loader
  chassis.pid_drive_set(30.5_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  // Turn towards matchloader
  chassis.pid_turn_set(90_deg, TURN_SPEED);
  set_tounge(true);
  chassis.pid_wait();

  // Match load
  chassis.pid_drive_set(33_in, DRIVE_SPEED * (0.4));
  pros::delay(1000);

  // Drive to first long goal
  chassis.pid_drive_set(-38.5_in, DRIVE_SPEED * 0.6, true);
  pros::delay(900);

  // Sc*re on first goal
  set_intake(127);
  set_intake2(127);
  set_intake3(127);
  set_ball_lock(true);
  set_tounge(false);
  pros::delay(1000);

  // Turn middle
  chassis.pid_turn_set(183_deg, TURN_SPEED);
  chassis.pid_wait();
  set_ball_lock(false);

  // Drive to middle
  chassis.pid_drive_set(60_in, DRIVE_SPEED * 0.7, true);

  chassis.pid_wait_until(45_in);
  set_tounge(true);

  chassis.pid_wait();

  // Turn towards second mid goal
  chassis.pid_turn_set(135_deg, TURN_SPEED);
  chassis.pid_wait();

  // Drive towards second long goal
  chassis.pid_drive_set(-16.5_in, DRIVE_SPEED * 0.5, true);
  chassis.pid_wait();
  score_mid_goal_auto(-110, 127);
  pros::delay(1000);
  set_ball_lock(false);
  set_intake(127);
  set_intake2(127);
  set_intake3(127);

  chassis.pid_drive_set(52_in, DRIVE_SPEED * 0.8, true);
  chassis.pid_wait();
  set_ball_lock(false);
  set_intake(127);
  set_intake2(127);
  set_intake3(127);

  chassis.pid_turn_set(90_deg, TURN_SPEED);
  set_tounge(true);
  chassis.pid_wait();

  chassis.pid_drive_set(22_in, DRIVE_SPEED * 0.5, true);
  set_tounge(true);
  pros::delay(1000);

  chassis.pid_drive_set(-32_in, DRIVE_SPEED * 0.6, true);
  pros::delay(1000);

  set_ball_lock(true);
  set_intake2(127);
  set_intake(127);
  set_intake3(127);
}

// left
void two_goal(bool wing) {
  set_wing(true);
  set_mid_score(false);
  set_intake2(127);
  set_lift(true);
  // Deploy ball lock
  set_intake(127);

  // Move forward
  chassis.pid_drive_set(13_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  chassis.pid_wait_quick();

  // Turn toward balls
  chassis.pid_turn_set(-39_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  chassis.pid_wait_quick();

  chassis.pid_drive_set(11_in, DRIVE_SPEED, true);
  chassis.pid_wait_until(6.4_in);
  set_tounge(true);
  chassis.pid_wait_quick();

  chassis.pid_turn_set(-135_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  chassis.pid_wait_quick();

  chassis.pid_drive_set(-21.6_in, DRIVE_SPEED * 0.5, true);
  // set_mid_score(true);
  // chass;is.pid_wait_until(37_in);
  // set_intake(-127);
  pros::delay(800);

  // Score mid goal
  set_mid_score(true);
  set_wing(false);
  set_intake2(60);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  pros::delay(1500);
  set_wing(true);
  set_intake2(0);
  set_intake(127);

  chassis.pid_drive_set(50.5_in, DRIVE_SPEED, true);
  set_tounge(true);
  chassis.pid_wait_quick();
  set_mid_score(false);

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait_quick();
  set_intake2(127);

  chassis.pid_drive_set(32_in, DRIVE_SPEED * 0.7, true);
  pros::delay(1200);

  chassis.pid_drive_set(-32_in, DRIVE_SPEED * 0.7, true);
  pros::delay(1000);

  set_wing(false);
  set_intake2(127);
  set_intake(127);
  pros::delay(1300);
  set_tounge(false);

  if (wing) {
    chassis.pid_drive_set(5.6_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick();
    chassis.pid_drive_set(-32_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick();
    chassis.pid_swing_set(ez::LEFT_SWING, 90_deg, DRIVE_SPEED, 50);
    chassis.pid_wait_quick();
  }

  else {
    chassis.pid_drive_set(19_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick();
    chassis.pid_turn_set(-135_deg, TURN_SPEED);
    chassis.pid_wait_quick();
    set_mid_descore(true);
    chassis.pid_drive_set(-54_in, DRIVE_SPEED, true);
    chassis.pid_wait_until(-30_in);
    chassis.pid_speed_max_set(DRIVE_SPEED * 0.4);
    chassis.pid_wait_quick();
  }
}

void two_goal_left_inverse() {
  set_wing(true);
  set_mid_score(false);
  set_intake2(127);
  set_intake3(127);
  set_lift(true);
  // Deploy ball lock
  set_intake(127);

  // Move forward
  chassis.pid_drive_set(13_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  chassis.pid_wait();

  // Turn toward balls
  chassis.pid_turn_set(-39_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  chassis.pid_wait();

  chassis.pid_drive_set(14_in, DRIVE_SPEED, true);
  chassis.pid_wait_until(6.4_in);
  set_tounge(true);
  chassis.pid_wait();

  chassis.pid_turn_set(-135_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  chassis.pid_wait();

  chassis.pid_drive_set(-21.6_in, DRIVE_SPEED * 0.5, true);
  // set_mid_score(true);
  // chass;is.pid_wait_until(37_in);
  // set_intake(-127);
  pros::delay(500);

  chassis.pid_drive_set(-40_in, DRIVE_SPEED * 0.2, true);
  set_ball_lock(true);
  score_mid_goal_auto(-127, 127);
  pros::delay(1200);
  set_intake(127);
  set_intake2(127);
  set_intake3(127);
  set_tounge(false);

  /*chassis.pid_drive_set(13_in, DRIVE_SPEED, true);
  chassis.pid_wait();
  set_mid_descore(true);
  chassis.pid_drive_set(-19_in, DRIVE_SPEED * 0.4, true);
  pros::delay(1200);
  chassis.pid_wait();*/

  chassis.pid_drive_set(54_in, DRIVE_SPEED, true);
  set_tounge(true);
  chassis.pid_wait();
  set_ball_lock(false);

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait();
  set_intake2(127);

  chassis.pid_drive_set(22_in, DRIVE_SPEED * 0.5, true);
  pros::delay(1000);

  chassis.pid_drive_set(-32_in, DRIVE_SPEED * 0.6, true);
  pros::delay(1000);

  set_wing(false);
  set_ball_lock(true);
  set_intake2(127);
  set_intake(127);
  set_intake3(127);
  pros::delay(1300);
  set_tounge(false);

  // chassis.pid_swing_set(ez::RIGHT_SWING, 156_deg  , 127);
  // pros::delay(250);
  // chassis.pid_drive_set(12_in, DRIVE_SPEED * 0.8, true);
  // pros::delay(200);

  // set_intake(127);
  // // pid version
  // chassis.pid_turn_set(0_deg, TURN_SPEED);
  // pros::delay(600);
  // chassis.pid_drive_set(15_in, DRIVE_SPEED * 0.6, true);
  // chassis.pid_wait_quick_chain();

  chassis.pid_swing_set(ez::LEFT_SWING, -140_deg, 127);
  pros::delay(250);
  chassis.pid_drive_set(13_in, DRIVE_SPEED * 0.8, true);
  pros::delay(800);
  set_wing(false);

  set_intake(127);
  set_tounge(false);
  // pid version
  chassis.pid_turn_set(180_deg, TURN_SPEED);
  pros::delay(600);
  chassis.pid_drive_set(-25_in, DRIVE_SPEED * 0.6, true);
  chassis.pid_wait_quick_chain();
}

void long_and_middle_goal(bool right) {
  // not correct autos
  set_lift(true);
  // Deploy ball lock
  set_intake(127);

  // Move forward
  chassis.pid_drive_set(18_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  // Turn toward goal
  chassis.pid_turn_set(right ? 45_deg : -45_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  chassis.pid_drive_set(21_in, DRIVE_SPEED, true);
  // set_tounge(true);
  //  chassis.pid_wait_quick_chain();
  pros::delay(500);

  chassis.pid_drive_set(-1_in, DRIVE_SPEED, true);
  pros::delay(100);

  chassis.pid_turn_set(right ? -45_deg : 45_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  chassis.pid_drive_set(18_in, DRIVE_SPEED, true);
  // chassis.pid_wait_until(37_in);
  // set_intake(-127);
  chassis.pid_wait_quick_chain();

  set_intake(-127);
  pros::delay(2000);
  set_intake(127);

  chassis.pid_drive_set(-56_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();
  set_tounge(true);

  chassis.pid_turn_set(right ? -180_deg : 180_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  chassis.pid_drive_set(67_in, DRIVE_SPEED * 0.7, true);
  chassis.pid_wait_quick_chain();

  chassis.pid_drive_set(-40_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();

  // Unlock balls
  set_intake2(127);
  chassis.pid_drive_set(-200_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();
}

void longgoal(bool right, bool elims, bool wing) {
  set_intake2(127);
  set_wing(true);
  // Deploy ball lock
  set_intake(127);

  // Move forward
  chassis.pid_drive_set(18_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  // Turn toward ball
  chassis.pid_turn_set(right ? 45_deg : -45_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  chassis.pid_drive_set(25_in, 0.7 * DRIVE_SPEED, true);
  chassis.pid_wait_until(5_in);
  set_tounge(true);
  // chassis.pid_wait_quick_chain();
  pros::delay(750);

  chassis.pid_turn_set(right ? 135_deg : -135_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(600);

  // Long goal area
  chassis.pid_drive_set(36.5_in, DRIVE_SPEED, true);
  // chassis.pid_wait_until(37_in);
  // set_intake(-127);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
  pros::delay(700);

  // Match Loader
  set_tounge(true);
  chassis.pid_drive_set(33_in, DRIVE_SPEED * (0.6));
  pros::delay(1300);

  chassis.pid_drive_set(-38.5_in, DRIVE_SPEED * 0.65, true);
  pros::delay(900);
  // Unlock balls
  // sc*re
  set_intake2(127);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 1500);
  pros::delay(400);
  set_intake2(0);
  // chassis.pid_wait_quick_chain();

  // Lock balls

  if (!wing) {
    chassis.pid_drive_set(10_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
    chassis.pid_drive_set(-20_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
    // chassis.pid_drive_set(10_in, DRIVE_SPEED, true);
    // chassis.pid_wait_quick_chain();
  }

  // if (elims)
  // {
  //   chassis.pid_drive_set(-15_in, DRIVE_SPEED, true);
  //   chassis.pid_wait_quick_chain();
  // }
  else if (wing) {
    chassis.pid_drive_set(27.5_in, DRIVE_SPEED, true);
    pros::delay(800);

    set_intake(127);
    set_tounge(false);
    // pid version
    chassis.pid_turn_set(right ? 135_deg : -225_deg, TURN_SPEED);
    pros::delay(600);
    chassis.pid_drive_set(-21_in, DRIVE_SPEED, true);
    pros::delay(800);
    chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
    pros::delay(600);
    set_wing(false);
    chassis.pid_drive_set(-32.5_in, DRIVE_SPEED * 0.6, true);
    chassis.pid_wait_quick_chain();
  }
}

void odom_longgoal(bool right, bool elims, bool wing) {
  set_intake2(18);
  set_wing(true);
  // Deploy ball lock
  set_intake(127);

  chassis.pid_swing_set(ez::LEFT_SWING, 90_deg, 77, 34);
  pros::delay(300);
  set_tounge(true);
  chassis.pid_wait();

  chassis.pid_turn_set(right ? 135_deg : -135_deg, TURN_SPEED, false);
  // chassis.pid_wait_quick_chain();
  pros::delay(600);

  // Long goal area
  chassis.pid_odom_set(36.5_in, DRIVE_SPEED, false);
  // chassis.pid_wait_until(37_in);
  // set_intake(-127);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
  pros::delay(700);

  // Match Loader
  set_tounge(true);
  chassis.pid_odom_set(33_in, DRIVE_SPEED * (0.6));
  pros::delay(1300);

  chassis.pid_odom_set(-38.5_in, DRIVE_SPEED * 0.65, false);
  chassis.pid_wait_quick_chain();
  // Unlock balls
  // sc*re
  set_intake2(127);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 1500);
  pros::delay(400);
  set_intake2(0);
  // chassis.pid_wait_quick_chain();

  // Lock balls

  if (!wing) {
    chassis.pid_odom_set(10_in, DRIVE_SPEED);
    chassis.pid_wait_quick_chain();
    chassis.pid_odom_set(-20_in, DRIVE_SPEED);
    chassis.pid_wait_quick_chain();
    // chassis.pid_drive_set(10_in, DRIVE_SPEED, true);
    // chassis.pid_wait_quick_chain();
  }

  // if (elims)
  // {
  //   chassis.pid_drive_set(-15_in, DRIVE_SPEED, true);
  //   chassis.pid_wait_quick_chain();
  // }
  else if (wing) {
    chassis.pid_odom_set(27.5_in, DRIVE_SPEED);
    pros::delay(800);

    set_intake(127);
    set_tounge(false);
    // pid version
    chassis.pid_turn_set(right ? 135_deg : -225_deg, TURN_SPEED);
    pros::delay(600);
    chassis.pid_odom_set(-21_in, DRIVE_SPEED);
    pros::delay(800);
    chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
    pros::delay(600);
    set_wing(false);
    chassis.pid_odom_set(-32.5_in, DRIVE_SPEED * 0.6);
    chassis.pid_wait_quick_chain();
  }
}

void longgoal_new_wing(bool right, bool elims, bool wing) {
  set_intake2(18);
  set_wing(true);
  // Deploy ball lock
  set_intake(127);

  // Move forward
  chassis.pid_drive_set(18_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  // Turn toward ball
  chassis.pid_turn_set(right ? 45_deg : -45_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  chassis.pid_drive_set(25_in, 0.7 * DRIVE_SPEED, true);
  chassis.pid_wait_until(5_in);
  set_tounge(true);
  // chassis.pid_wait_quick_chain();
  pros::delay(750);

  chassis.pid_turn_set(right ? 135_deg : -135_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(600);

  // Long goal area
  chassis.pid_drive_set(36.5_in, DRIVE_SPEED, true);
  // chassis.pid_wait_until(37_in);
  // set_intake(-127);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
  pros::delay(700);

  // Match Loader
  set_tounge(true);
  chassis.pid_drive_set(33_in, DRIVE_SPEED * (0.6));
  pros::delay(1300);

  chassis.pid_drive_set(-38.5_in, DRIVE_SPEED * 0.65, true);
  pros::delay(900);
  // Unlock balls
  // sc*re
  set_intake2(127);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 1500);
  pros::delay(400);
  set_intake2(0);
  // chassis.pid_wait_quick_chain();

  // Lock balls

  if (!wing) {
    chassis.pid_drive_set(10_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
    chassis.pid_drive_set(-20_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
    // chassis.pid_drive_set(10_in, DRIVE_SPEED, true);
    // chassis.pid_wait_quick_chain();
  }

  // if (elims)
  // {
  //   chassis.pid_drive_set(-15_in, DRIVE_SPEED, true);
  //   chassis.pid_wait_quick_chain();
  // }
  else if (wing) {
    chassis.pid_swing_set(ez::LEFT_SWING, -140_deg, 127);
    pros::delay(250);
    chassis.pid_drive_set(12_in, DRIVE_SPEED * 0.8, true);
    pros::delay(500);

    set_intake(127);
    set_tounge(false);
    // pid version
    chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
    pros::delay(600);
    set_wing(false);
    chassis.pid_drive_set(-32.5_in, DRIVE_SPEED * 0.6, true);
    chassis.pid_wait_quick_chain();
  }
}

void angled_longgoal_left(bool elims, bool wing) {
  set_tounge(false);
  set_intake3(127);
  set_intake2(127);
  // Deploy ball lock
  set_intake(127);
  set_wing(true);
  set_wing_2(true);

  chassis.pid_drive_set(23.5_in, DRIVE_SPEED * 0.7);
  chassis.pid_wait_until(16.5_in);
  set_tounge(true);
  chassis.pid_speed_max_set(DRIVE_SPEED * 0.4);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(-112_deg, TURN_SPEED);
  chassis.pid_wait();

  // Long goal area
  set_tounge(true);
  chassis.pid_drive_set(35.5_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-160_deg, TURN_SPEED);
  chassis.pid_wait();

  // Match Loader
  chassis.pid_drive_set(40_in, DRIVE_SPEED * (0.8));
  drive_for(DRIVE_SPEED * 0.5, 1100);

  chassis.pid_drive_set(-31_in, DRIVE_SPEED, true);
  pros::delay(900);
  set_tounge(false);
  // Unlock balls
  // sc*re
  set_ball_lock(true);
  set_intake2(127);
  set_intake(127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 800);
  pros::delay(400);
  set_intake2(0);
  // chassis.pid_wait_quick_chain();

  // Lock balls

  if (!wing) {
    chassis.pid_drive_set(8_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
    set_intake(0);
    set_intake2(0);
    set_wing(true);
    chassis.pid_drive_set(-16_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
    // chassis.pid_drive_set(10_in, DRIVE_SPEED, true);
    // chassis.pid_wait_quick_chain();
  }

  // if (elims)
  // {
  //   chassis.pid_drive_set(-15_in, DRIVE_SPEED, true);
  //   chassis.pid_wait_quick_chain();
  // }
  else if (wing) {
    /* chassis.pid_drive_set(27.5_in, DRIVE_SPEED, true);
    pros::delay(800);

    set_intake(127);
    set_tounge(false);
    // pid version
    chassis.pid_turn_set(135_deg - 16_deg, TURN_SPEED);
    pros::delay(300);
    chassis.pid_drive_set(-21_in, DRIVE_SPEED, true);
    pros::delay(800);
    chassis.pid_turn_set(180_deg - 21_deg, TURN_SPEED);
    pros::delay(300);
    set_wing(false);
    chassis.pid_drive_set(-32.5_in, DRIVE_SPEED * 0.8, true);
    chassis.pid_wait_quick_chain(); */

    chassis.drive_angle_set(163_deg);
    set_wing(false);

    chassis.pid_swing_set(ez::LEFT_SWING, -140_deg - 16_deg, 127);
    pros::delay(250);
    chassis.pid_drive_set(15_in, DRIVE_SPEED * 0.8, true);
    pros::delay(1000);

    set_intake(127);
    set_tounge(false);
    // pid version
    chassis.pid_turn_set(163_deg, TURN_SPEED);
    pros::delay(600);
    chassis.pid_drive_set(-26_in, DRIVE_SPEED * 0.5, true);
    chassis.pid_wait_quick_chain();
  }
}

void angled_longgoal_LEFT_FOURBALL_NEW() {
  set_tounge(false);
  set_intake3(127);
  set_intake2(127);
  // Deploy ball lock
  set_intake(127);
  set_wing(true);
  set_wing_2(true);

  chassis.pid_drive_set(23.5_in, DRIVE_SPEED * 0.7);
  chassis.pid_wait_until(16.5_in);
  set_tounge(true);
  chassis.pid_speed_max_set(DRIVE_SPEED * 0.4);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(-112_deg, TURN_SPEED);
  chassis.pid_wait();

  // Long goal area
  set_tounge(true);
  chassis.pid_drive_set(35_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-163_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(-31_in, DRIVE_SPEED, true);
  pros::delay(900);
  set_tounge(false);
  // Unlock balls
  // sc*re
  set_ball_lock(true);
  set_intake2(127);
  set_intake(127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 800);
  pros::delay(400);
  set_intake2(0);

  chassis.drive_angle_set(163_deg);
  set_wing(false);

  chassis.pid_swing_set(ez::LEFT_SWING, -140_deg - 16_deg, 127);
  pros::delay(250);
  chassis.pid_drive_set(15_in, DRIVE_SPEED * 0.8, true);
  pros::delay(1000);

  set_intake(127);
  set_tounge(false);
  // pid version
  chassis.pid_turn_set(163_deg, TURN_SPEED);
  pros::delay(600);
  chassis.pid_drive_set(-26_in, DRIVE_SPEED * 0.5, true);
  chassis.pid_wait_quick_chain();
}

void angled_4ball_NO_MATCHLOAD(bool elims, bool wing) {
  set_tounge(false);
  set_intake2(127);
  set_wing(true);
  // Deploy ball lock
  set_intake(127);

  chassis.pid_drive_set(23.5_in, DRIVE_SPEED * 0.8);
  chassis.pid_wait_until(17.5_in);
  set_tounge(true);
  chassis.pid_speed_max_set(DRIVE_SPEED * 0.4);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(135_deg - 23_deg, TURN_SPEED);
  chassis.pid_wait_quick();

  // Long goal area
  set_tounge(true);
  chassis.pid_drive_set(23_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(180_deg - 14_deg, TURN_SPEED);
  chassis.pid_wait_quick();

  chassis.pid_drive_set(-31_in, DRIVE_SPEED * 0.65, true);
  pros::delay(900);
  set_tounge(false);
  // Unlock balls
  // sc*re
  set_wing(false);
  set_intake2(127);
  set_intake(127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 1400);
  pros::delay(400);
  set_intake2(0);
  // chassis.pid_wait_quick_chain();

  // Lock balls

  if (!wing) {
    chassis.pid_drive_set(8_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
    set_intake(0);
    set_intake2(0);
    set_wing(true);
    chassis.pid_drive_set(-16_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
  } else if (wing) {
    chassis.pid_swing_set(ez::LEFT_SWING, -140_deg - 16_deg, 127);
    pros::delay(250);
    chassis.pid_drive_set(9_in, DRIVE_SPEED * 0.8, true);
    pros::delay(500);

    set_intake(127);
    set_tounge(false);
    // pid version
    chassis.pid_turn_set(180_deg - 21_deg, TURN_SPEED);
    pros::delay(600);
    chassis.pid_drive_set(-26_in, DRIVE_SPEED * 0.6, true);
    chassis.pid_wait_quick_chain();
  }
}

void angled_longgoal(bool elims, bool wing) {
  set_tounge(false);
  set_intake3(127);
  set_intake2(127);
  // Deploy ball lock
  set_intake(127);
  set_wing(true);
  set_wing_2(true);

  chassis.pid_drive_set(23.5_in, DRIVE_SPEED * 0.7);
  chassis.pid_wait_until(17_in);
  set_tounge(true);
  chassis.pid_speed_max_set(DRIVE_SPEED * 0.4);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(112_deg, TURN_SPEED);
  chassis.pid_wait();

  // Long goal area
  set_tounge(true);
  chassis.pid_drive_set(32.5_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(164_deg, TURN_SPEED);
  chassis.pid_wait();

  // Match Loader
  chassis.pid_drive_set(40_in, DRIVE_SPEED * (0.5));
  pros::delay(1100);

  chassis.pid_drive_set(-31_in, DRIVE_SPEED, true);
  pros::delay(900);
  set_tounge(false);
  // Unlock balls
  // sc*re
  set_ball_lock(true);
  set_intake2(127);
  set_intake(127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 800);
  pros::delay(400);
  set_intake2(0);
  // chassis.pid_wait_quick_chain();

  // Lock balls

  if (!wing) {
    chassis.pid_drive_set(8_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
    set_intake(0);
    set_intake2(0);
    set_wing(true);
    chassis.pid_drive_set(-16_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
    // chassis.pid_drive_set(10_in, DRIVE_SPEED, true);
    // chassis.pid_wait_quick_chain();
  }

  // if (elims)
  // {
  //   chassis.pid_drive_set(-15_in, DRIVE_SPEED, true);
  //   chassis.pid_wait_quick_chain();
  // }
  else if (wing) {
    /* chassis.pid_drive_set(27.5_in, DRIVE_SPEED, true);
    pros::delay(800);

    set_intake(127);
    set_tounge(false);
    // pid version
    chassis.pid_turn_set(135_deg - 16_deg, TURN_SPEED);
    pros::delay(300);
    chassis.pid_drive_set(-21_in, DRIVE_SPEED, true);
    pros::delay(800);
    chassis.pid_turn_set(180_deg - 21_deg, TURN_SPEED);
    pros::delay(300);
    set_wing(false);
    chassis.pid_drive_set(-32.5_in, DRIVE_SPEED * 0.8, true);
    chassis.pid_wait_quick_chain(); */

    set_wing(false);

    chassis.pid_swing_set(ez::LEFT_SWING, -140_deg - 16_deg, 127);
    pros::delay(250);
    chassis.pid_drive_set(12_in, DRIVE_SPEED * 0.8, true);
    pros::delay(800);

    set_intake(127);
    set_tounge(false);
    // pid version
    chassis.pid_turn_set(180_deg - 21_deg, TURN_SPEED);
    pros::delay(600);
    chassis.pid_drive_set(-24.5_in, DRIVE_SPEED * 0.65, true);
    chassis.pid_wait_quick_chain();
  }
}

void angled_longgoal_RIGHT_FOURBALL_NEW() {
  set_tounge(false);
  set_intake3(127);
  set_intake2(127);
  // Deploy ball lock
  set_intake(127);
  set_wing(true);
  set_wing_2(true);

  chassis.pid_drive_set(23.5_in, DRIVE_SPEED * 0.7);
  chassis.pid_wait_until(17_in);
  set_tounge(true);
  chassis.pid_speed_max_set(DRIVE_SPEED * 0.4);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(112_deg, TURN_SPEED);
  chassis.pid_wait();

  // Long goal area
  set_tounge(true);
  chassis.pid_drive_set(32.5_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(164_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(-31_in, DRIVE_SPEED, true);
  pros::delay(900);
  set_tounge(false);
  // Unlock balls
  // sc*re
  set_ball_lock(true);
  set_intake2(127);
  set_intake(127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 600);
  pros::delay(400);
  set_intake2(0);

  set_wing(false);

  chassis.pid_swing_set(ez::LEFT_SWING, -140_deg - 16_deg, 127);
  pros::delay(250);
  chassis.pid_drive_set(12_in, DRIVE_SPEED * 0.8, true);
  pros::delay(800);

  set_intake(127);
  set_tounge(false);
  // pid version
  chassis.pid_turn_set(180_deg - 21_deg, TURN_SPEED);
  pros::delay(600);
  chassis.pid_drive_set(-24.5_in, DRIVE_SPEED * 0.65, true);
  chassis.pid_wait_quick_chain();
}

void left_longgoal(bool right, bool elims, bool wing) {
  set_intake2(18);
  set_wing(true);
  // Deploy ball lock
  set_intake(127);

  // Move forward
  chassis.pid_drive_set(18_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  // Turn toward ball
  chassis.pid_turn_set(-45_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  chassis.pid_drive_set(25_in, 0.7 * DRIVE_SPEED, true);
  chassis.pid_wait_until(5_in);
  set_tounge(true);
  // chassis.pid_wait_quick_chain();
  pros::delay(750);

  chassis.pid_turn_set(-135_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(600);

  // Long goal area
  chassis.pid_drive_set(36_in, DRIVE_SPEED, true);
  // chassis.pid_wait_until(37_in);
  // set_intake(-127);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(-180_deg, TURN_SPEED);
  pros::delay(700);

  // Match Loader
  set_tounge(true);
  chassis.pid_drive_set(32_in, DRIVE_SPEED * (0.4));
  pros::delay(1800);

  chassis.pid_drive_set(-39_in, DRIVE_SPEED * 0.65, true);
  pros::delay(900);
  // Unlock balls
  // sc*re
  set_intake2(127);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 2500);
  pros::delay(1000);
  set_intake2(0);
  // chassis.pid_wait_quick_chain();

  // Lock balls

  if (!wing) {
    chassis.pid_drive_set(10_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
    chassis.pid_drive_set(-20_in, DRIVE_SPEED, true);
    chassis.pid_wait_quick_chain();
    // chassis.pid_drive_set(10_in, DRIVE_SPEED, true);
    // chassis.pid_wait_quick_chain();
  }

  // if (elims)
  // {
  //   chassis.pid_drive_set(-15_in, DRIVE_SPEED, true);
  //   chassis.pid_wait_quick_chain();
  // }
  else if (wing) {
    chassis.pid_drive_set(27.5_in, DRIVE_SPEED, true);
    pros::delay(800);

    set_intake(127);
    set_tounge(false);
    // pid version
    chassis.pid_turn_set(right ? 135_deg : -225_deg, TURN_SPEED);
    pros::delay(600);
    chassis.pid_drive_set(-21_in, DRIVE_SPEED, true);
    pros::delay(800);
    chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
    pros::delay(600);
    set_wing(false);
    chassis.pid_drive_set(-32.5_in, DRIVE_SPEED * 0.6, true);
    chassis.pid_wait_quick_chain();
  }
}

void right_four_ball_matchload() {
  set_intake2(127);
  set_intake2(127);
  set_lift(true);
  set_wing(true);
  // Deploy ball lock
  set_intake(127);
  set_intake3(127);

  // Move forward
  chassis.pid_drive_set(31_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  // Turn toward ball
  chassis.pid_turn_set(90_deg, TURN_SPEED);
  set_tounge(true);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  chassis.pid_drive_set(35_in, DRIVE_SPEED * (0.6));
  pros::delay(900);
  // set_intake(0);

  chassis.pid_drive_set(-38.5_in, DRIVE_SPEED, true);
  pros::delay(1200);

  // Unlock balls
  // sc*re
  set_ball_lock(true);
  set_intake2(127);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 1200);
  set_wing(true);
  set_intake2(0);

  set_tounge(false);

  // Lock balls

  chassis.pid_swing_set(ez::LEFT_SWING, -140_deg - 90_deg, 127);
  pros::delay(250);
  chassis.pid_drive_set(13_in, DRIVE_SPEED * 0.8, true);
  pros::delay(500);

  set_intake(127);
  set_tounge(false);
  // pid version
  chassis.pid_turn_set(90_deg, TURN_SPEED);
  pros::delay(600);
  set_wing(false);
  chassis.pid_drive_set(-32.5_in, DRIVE_SPEED * 0.6, true);
  chassis.pid_wait_quick_chain();
}

void four_ball(bool right) {
  set_intake2(127);
  set_lift(true);
  set_wing(true);
  // Deploy ball lock
  set_intake(127);

  // Move forward
  chassis.pid_drive_set(18_in, DRIVE_SPEED, true);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  // Turn toward ball
  chassis.pid_turn_set(right ? 45_deg : -45_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  chassis.pid_drive_set(25_in, 0.7 * DRIVE_SPEED, true);
  chassis.pid_wait_until(5_in);
  set_tounge(true);
  // chassis.pid_wait_quick_chain();
  pros::delay(750);

  chassis.pid_turn_set(right ? 135_deg : -135_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(600);

  // Long goal area
  chassis.pid_drive_set(36.5_in, DRIVE_SPEED, true);
  // chassis.pid_wait_until(37_in);
  // set_intake(-127);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
  pros::delay(700);

  chassis.pid_drive_set(-24_in, DRIVE_SPEED * 0.65, true);
  pros::delay(700);
  // Unlock balls
  // sc*re
  set_intake2(127);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 1000);
  pros::delay(1000);
  set_intake2(0);
  // chassis.pid_wait_quick_chain();

  // Lock balls

  chassis.pid_drive_set(27.5_in, DRIVE_SPEED, true);
  pros::delay(800);

  set_intake(127);
  set_tounge(false);
  // pid version
  chassis.pid_turn_set(right ? 135_deg : -225_deg, TURN_SPEED);
  pros::delay(600);
  chassis.pid_drive_set(-23_in, DRIVE_SPEED, true);
  pros::delay(800);
  chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
  pros::delay(600);
  set_wing(false);
  chassis.pid_drive_set(-26_in, DRIVE_SPEED * 0.5, true);
  chassis.pid_wait_quick_chain();
}

void four_ball_swing(bool right) {
  set_intake2(18);
  set_lift(true);
  set_wing(true);
  // Deploy ball lock
  set_intake(127);

  chassis.pid_swing_set(ez::LEFT_SWING, 90_deg, 77, 34);
  pros::delay(300);
  set_tounge(true);
  chassis.pid_wait();

  // // Turn toward ball
  // chassis.pid_turn_set(right ? 45_deg : -45_deg, TURN_SPEED);
  // // chassis.pid_wait_quick_chain();
  // pros::delay(500);

  // chassis.pid_drive_set(25_in, 0.7 * DRIVE_SPEED, true);
  // chassis.pid_wait_until(5_in);
  // set_tounge(true);
  // // chassis.pid_wait_quick_chain();
  // pros::delay(750);

  chassis.pid_turn_set(right ? 135_deg : -135_deg, TURN_SPEED);
  // chassis.pid_wait_quick_chain();
  pros::delay(600);
  set_tounge(false);

  // Long goal area
  chassis.pid_drive_set(36_in, DRIVE_SPEED, true);
  // chassis.pid_wait_until(37_in);
  // set_intake(-127);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
  pros::delay(700);

  chassis.pid_drive_set(-24_in, DRIVE_SPEED * 0.65, true);
  pros::delay(700);
  // Unlock balls
  // sc*re
  set_intake2(127);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 600);
  pros::delay(400);
  set_intake2(0);
  // chassis.pid_wait_quick_chain();

  // Lock balls

  chassis.pid_drive_set(27.5_in, DRIVE_SPEED, true);
  pros::delay(600);

  set_intake(127);
  set_tounge(false);
  // pid version
  chassis.pid_turn_set(right ? 135_deg : -225_deg, TURN_SPEED);
  pros::delay(500);
  chassis.pid_drive_set(-22_in, DRIVE_SPEED, true);
  pros::delay(600);
  chassis.pid_turn_set(right ? 180_deg : -180_deg, TURN_SPEED);
  pros::delay(400);
  set_wing(false);
  chassis.pid_drive_set(-32.5_in, DRIVE_SPEED * 0.9, true);
  chassis.pid_wait_quick_chain();
}

void left_four_ball() {
  set_intake2(127);
  set_intake2(127);
  set_lift(true);
  set_wing(true);
  // Deploy ball lock
  set_intake(127);
  set_intake3(127);

  // Move forward
  chassis.pid_drive_set(31_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  // Turn toward ball
  chassis.pid_turn_set(-90_deg, TURN_SPEED);
  set_tounge(true);
  // chassis.pid_wait_quick_chain();
  pros::delay(500);

  chassis.pid_drive_set(35_in, DRIVE_SPEED * (0.6));
  pros::delay(900);
  // set_intake(0);

  chassis.pid_drive_set(-38.5_in, DRIVE_SPEED, true);
  pros::delay(1200);

  // Unlock balls
  // sc*re
  set_ball_lock(true);
  set_intake2(127);
  set_intake(-127);
  pros::delay(20);
  set_intake(127);
  drive_for(-DRIVE_SPEED * 0.3, 1200);
  set_wing(true);
  set_intake2(0);

  set_tounge(false);
  chassis.drive_angle_set(90_deg);
  // Lock balls

  chassis.pid_swing_set(ez::LEFT_SWING, -140_deg - 90_deg, 127);
  pros::delay(250);
  chassis.pid_drive_set(13_in, DRIVE_SPEED * 0.8, true);
  pros::delay(500);

  set_intake(127);
  set_tounge(false);
  // pid version
  chassis.pid_turn_set(90_deg, TURN_SPEED);
  pros::delay(600);
  set_wing(false);
  chassis.pid_drive_set(-32.5_in, DRIVE_SPEED * 0.6, true);
  chassis.pid_wait_quick_chain();
}

void left_odom_swing_four_ball() {
  set_wing(true);
  set_wing_2(true);
  set_intake(127);
  set_intake2(127);
  set_intake3(127);
  set_ball_lock(false);

  chassis.pid_drive_set(12_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();

  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  chassis.pid_odom_set({{{-2_in, 18_in}, fwd, 127}, 
                        {{-30_in, 0_in, 180_deg}, fwd, 127}}, true);

  chassis.pid_wait();

  set_tounge(true);

  chassis.pid_drive_set(-40_in, DRIVE_SPEED * 0.7, true);
  pros::delay(500);
  set_ball_lock(true);
  set_tounge(false);

  chassis.pid_swing_set(ez::LEFT_SWING, -140_deg, 127);
  pros::delay(250);
  chassis.pid_drive_set(13_in, DRIVE_SPEED * 0.8, true);
  pros::delay(500);
  // pid version
  chassis.pid_turn_set(90_deg, TURN_SPEED);
  pros::delay(600);
  set_wing(false);
  chassis.pid_drive_set(-32.5_in, DRIVE_SPEED * 0.6, true);
  chassis.pid_wait_quick_chain();
}

void Two_Goal_JTAP_Inverse() {
  set_wing(true);
  set_wing_2(true);
  set_intake(127);
  set_intake2(127);
  set_intake3(127);
  set_ball_lock(false);

  chassis.pid_drive_set(23.5_in, DRIVE_SPEED * 0.7);
  chassis.pid_wait_until(19_in);
  set_tounge(true);
  chassis.pid_speed_max_set(DRIVE_SPEED * 0.4);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(-112_deg, TURN_SPEED);
  chassis.pid_wait();

  // Long goal area
  set_tounge(true);
  chassis.pid_drive_set(35.5_in, DRIVE_SPEED * 0.7, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-160_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(-31_in, DRIVE_SPEED * 0.6, true);
  pros::delay(900);
  set_intake(127);
  set_intake2(127);
  set_intake3(127);
  // Unlock balls
  // sc*re
  set_ball_lock(true);
  chassis.drive_angle_set(180_deg);
  pros::delay(600);
  set_tounge(true);

  // Match load
  chassis.pid_drive_set(33_in, DRIVE_SPEED * (0.4));
  chassis.pid_wait_until(15_in);
  set_ball_lock(false);
  pros::delay(1000);

  // Score mid
  chassis.pid_drive_set(-9_in, DRIVE_SPEED * (0.7));
  chassis.pid_wait();
  chassis.pid_turn_set(225_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(-54_in, DRIVE_SPEED * 0.6);
  pros::delay(1400);
  set_tounge(false);

  score_mid_goal_auto(-127, 127);
  pros::delay(900);

  set_intake2(127);
  set_intake3(127);
  set_intake(127);

  // Descore
  chassis.pid_drive_set(10_in, DRIVE_SPEED * 0.6, true);
  chassis.pid_wait();
  set_ball_lock(false);
  chassis.pid_drive_set(-19_in, DRIVE_SPEED * 0.5, true);
  pros::delay(500);

  // Wing
  chassis.pid_drive_set(39_in, DRIVE_SPEED);
  chassis.pid_wait();
  chassis.pid_turn_set(0_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();
  set_wing_2(false);
  chassis.pid_drive_set(20_in, DRIVE_SPEED);
  chassis.pid_wait_quick_chain();
}

void long_low_middle(bool right) {
  set_lift(true);
  set_tounge(false);
  set_mid_score(false);
  set_wing(true);
  set_intake(127);
  set_intake2(127);
  set_intake3(127);

  chassis.pid_drive_set(32_in, DRIVE_SPEED * 0.8, true);
  chassis.pid_wait();

  // Turn towards matchloader
  chassis.pid_turn_set(90_deg, TURN_SPEED);
  set_tounge(true);
  chassis.pid_wait_quick();

  // Match load
  chassis.pid_drive_set(34_in, DRIVE_SPEED * (0.3));
  pros::delay(900);

  // Drive to first long goal
  chassis.pid_drive_set(-38.5_in, DRIVE_SPEED * 0.8, true);
  pros::delay(1200);

  // Sc*re on first goal

  set_intake(127);
  set_intake2(127);
  set_intake3(127);
  set_ball_lock(true);
  pros::delay(900);
  set_tounge(false);
  set_ball_lock(false);

  chassis.pid_drive_set(20_in, DRIVE_SPEED * 0.8, true);
  chassis.pid_wait();

  chassis.pid_turn_set(right ? 225_deg : -225_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(50_in, DRIVE_SPEED, true);
  chassis.pid_wait_until(30_in);
  chassis.pid_speed_max_set(DRIVE_SPEED * 0.4);
  pros::delay(800);
  set_intake2(-127);
  set_intake(-127);
  set_intake3(-127);
  pros::delay(1800);

  chassis.pid_drive_set(-34_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(right ? 90_deg : -90_deg, TURN_SPEED + 37);
  chassis.pid_wait();

  set_wing(false);
  chassis.pid_drive_set(-26.5_in, DRIVE_SPEED * 0.4, true);
  chassis.pid_wait_quick_chain();
}

void right_soloawp() {
  set_intake2(18);
  set_lift(true);
  // Turn on intake
  set_intake(127);

  chassis.pid_drive_set(-7_in, DRIVE_SPEED);
  chassis.pid_wait_quick_chain();

  chassis.pid_drive_set(46_in, DRIVE_SPEED);
  chassis.pid_wait_quick_chain();

  // Drive to loader, turn right and deploy tounge
  // chassis.pid_drive_set(36_in, DRIVE_SPEED, true);
  // pros::delay(700);

  chassis.pid_turn_set(90_deg, TURN_SPEED + 37);
  set_tounge(true);
  pros::delay(500);

  chassis.pid_drive_set(15_in, DRIVE_SPEED * 0.58, true);
  pros::delay(1000);

  chassis.pid_drive_set(-40_in, DRIVE_SPEED + 27, true);
  pros::delay(900);

  set_intake2(127);
  chassis.pid_drive_set(-13.5_in, DRIVE_SPEED, true);
  pros::delay(1000);
  set_intake2(18);

  chassis.pid_drive_set(28_in, DRIVE_SPEED, true);
  pros::delay(800);
  set_intake2(127);

  set_intake(127);
  pros::delay(200);
  set_tounge(false);
  // pid version
  chassis.pid_turn_set(227_deg, TURN_SPEED);
  set_intake2(18);
  pros::delay(600);
  chassis.pid_drive_set(43_in, DRIVE_SPEED * 0.7, true);
  chassis.pid_wait_until(32_in);
  set_tounge(true);
  pros::delay(800);
  chassis.pid_turn_set(180_deg, TURN_SPEED);
  pros::delay(600);
  set_tounge(false);

  // swing version
  //  chassis.pid_turn_set(270_deg, TURN_SPEED);
  //  pros::delay(600);

  // chassis.pid_swing_set(RIGHT_SWING, 180_deg, SWING_SPEED*.8, (34)*.8); //(67 - 10) *0.8
  // chassis.pid_wait_quick_chain();

  chassis.pid_drive_set(62_in, DRIVE_SPEED * 0.7, true);
  chassis.pid_wait_until(48_in);
  // set_tounge(true);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(136_deg, TURN_SPEED);
  pros::delay(500);

  chassis.pid_drive_set(-23_in, DRIVE_SPEED, true);
  pros::delay(700);
  set_intake2(90);
  pros::delay(500);
  /*set_mid_score(true);
  pros::delay(600);

  set_intake(-80);
  set_intake2(-80);
  pros::delay(250);
  set_intake(90);
  set_intake2(90);
  drive_for(-DRIVE_SPEED * 0.2, 1000);
  set_intake2(18);
  set_intake(127);
  set_mid_score(false);*/
  set_intake2(18);

  chassis.pid_drive_set(63_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(90_deg, TURN_SPEED + 37);
  pros::delay(600);

  chassis.pid_drive_set(-29_in, DRIVE_SPEED + 27, true);
  pros::delay(700);

  // Unlock balls
  set_intake(127);
  set_intake2(127);
  chassis.pid_drive_set(-39_in, DRIVE_SPEED * .67, true);
  pros::delay(1500);
  // Control bonus
  set_intake2(0);
  chassis.pid_drive_set(10_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();
  chassis.pid_drive_set(-40_in, DRIVE_SPEED, true);
  chassis.pid_wait_quick_chain();
}

void swing_example() {
  // The first parameter is ez::LEFT_SWING or ez::RIGHT_SWING
  // The second parameter is the target in degrees
  // The third parameter is the speed of the moving side of the drive
  // The fourth parameter is the speed of the still side of the drive, this allows for wider arcs

  chassis.pid_swing_set(ez::RIGHT_SWING, 45_deg, SWING_SPEED, 45);
  chassis.pid_wait_quick_chain();

  chassis.pid_swing_set(ez::LEFT_SWING, 0_deg, SWING_SPEED, 45);
  chassis.pid_wait();

  // chassis.pid_swing_set(ez::RIGHT_SWING, 45_deg, SWING_SPEED, 45);
  // chassis.pid_wait();

  // chassis.pid_swing_set(ez::LEFT_SWING, 0_deg, SWING_SPEED, 45);
  // chassis.pid_wait();
}

void left_soloawp() {
  set_lift(true);
  // Deploy ball lock
  set_intake(127);

  chassis.pid_drive_set(16_in, DRIVE_SPEED, true);
  chassis.pid_wait();
  chassis.pid_turn_set(-45_deg, TURN_SPEED);
  chassis.pid_wait();
  // set_tounge(true);

  // scores on center upper goal
  chassis.pid_drive_set(20_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_drive_set(-8_in, DRIVE_SPEED, true);
  chassis.pid_wait();
  // set_tounge(false);

  chassis.pid_turn_set(45_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(20_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  // Unlock balls
  set_intake2(127);
  pros::delay(3000);
  set_intake2(0);

  // Lock balls
  // Scores on center lower goal
  chassis.pid_drive_set(-19_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(90_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(56_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(-45_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(16_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  // Unlock balls
  set_intake2(-127);
  set_intake(-127);
  pros::delay(3000);
  set_intake(127);
  set_intake2(0);

  // Lock balls

  chassis.pid_drive_set(-16_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(135_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(34_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(20_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  // Unloads matchloads
  pros::delay(4000);

  chassis.pid_drive_set(-20_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  chassis.pid_turn_set(0_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_drive_set(22_in, DRIVE_SPEED, true);
  chassis.pid_wait();

  // Unlock balls
  // Score on long goal
  set_intake2(127);
  pros::delay(2000);
}