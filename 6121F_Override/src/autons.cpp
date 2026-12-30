#include "main.h"

/////
// For installation, upgrading, documentations, and tutorials, check out our website!
// https://ez-robotics.github.io/EZ-Template/
/////

///
// Constants
///
void default_constants() {
  // P, I, D, and Start I
  chassis.pid_drive_constants_set(10.5, 0.0, 40.5);         // Fwd/rev constants, used for odom and non odom motions
  chassis.pid_heading_constants_set(11.0, 0.0, 20.0);        // Holds the robot straight while going forward without odom
  chassis.pid_turn_constants_set(3.0, 0.0, 20.0);     // Turn in place constants
  chassis.pid_swing_constants_set(4.0, 0.0, 16.0);           // Swing constants
  chassis.pid_odom_angular_constants_set(4.5, 0.0, 60);      // Angular control for odom motions
  // chassis.pid_odom_boomerang_constants_set(3, 0.0, 30);   // Angular control for boomerang motions
  chassis.pid_odom_boomerang_constants_set(1.5, 0.0, 9);

  // Last year's Push Back constants, for reference
  // chassis.pid_drive_constants_set(8.7, 0.0, 35.0);
  // chassis.pid_heading_constants_set(11.0, 0.0, 25.0);
  // chassis.pid_turn_constants_set(8.0, 0.0, 67.0);

  // Exit conditions
  chassis.pid_turn_exit_condition_set(90_ms, 3_deg, 250_ms, 7_deg, 500_ms, 500_ms);
  chassis.pid_swing_exit_condition_set(90_ms, 3_deg, 250_ms, 7_deg, 500_ms, 500_ms);
  chassis.pid_drive_exit_condition_set(90_ms, 1_in, 250_ms, 3_in, 500_ms, 500_ms);
  chassis.pid_odom_turn_exit_condition_set(90_ms, 3_deg, 250_ms, 7_deg, 500_ms, 750_ms);
  chassis.pid_odom_drive_exit_condition_set(90_ms, 1_in, 250_ms, 3_in, 500_ms, 750_ms);
  chassis.pid_turn_chain_constant_set(3_deg);
  chassis.pid_swing_chain_constant_set(5_deg);
  chassis.pid_drive_chain_constant_set(3_in);

  // Slew constants
  chassis.slew_turn_constants_set(3_deg, 70);
  chassis.slew_drive_constants_set(3_in, 70);
  chassis.slew_swing_constants_set(3_in, 80);

  // The amount that turns are prioritized over driving in odom motions
  // - if you have tracking wheels, you can run this higher.  1.0 is the max
  chassis.odom_turn_bias_set(0.7);

  chassis.odom_look_ahead_set(10_in);            // This is how far ahead in the path the robot looks at
  chassis.odom_boomerang_distance_set(25_in);  // This sets the maximum distance away from target that the carrot point can be
  chassis.odom_boomerang_dlead_set(0.625);    // This handles how aggressive the end of boomerang motions are

  move_to_pose_defaults.drift = 7;  // Curve speed cap for move_to_pose(). Higher is faster on curves, lower it if the robot slides

  chassis.pid_angle_behavior_set(ez::shortest);  // Changes the default behavior for turning, this defaults it to the shortest path there
}

void right_three_pin_boomerang() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  // Score preload: the lift rises while the robot drives to the goal
  prepare_score(Cascade::ONE);
  chassis.pid_odom_set({{{23_in, 14.5_in, 45_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  score(Cascade::ONE);

  chassis.pid_odom_set(-12_in, DRIVE_SPEED, false);
  chassis.pid_wait();

  // Clear of the goal, so the lift can come down on the way to the next pin
  lower_lift();

  chassis.pid_turn_set(135_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{23.86_in, -4.64_in, 180_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  // Pick up wall pin
  pickup();
  prepare_score(Cascade::TWO);

  chassis.pid_odom_set({{{35.16_in, 0.36_in}, rev, DRIVE_SPEED}});
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(-45_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  chassis.pid_odom_set({{{24.55_in, 10.96_in, -45_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  // Score wall pin, on top of the preload
  score(Cascade::TWO);

  chassis.pid_odom_set({{{35_in, 2.5_in, 45_deg}, rev, DRIVE_SPEED},
                        {{49.14_in, 16.64_in, 45_deg}, fwd, DRIVE_SPEED}});
  // Lower the lift once the robot has backed away to the first point
  chassis.pid_wait_until_index(0);
  lower_lift();
  chassis.pid_wait();

  // Pick up corner cup pin
  pickup();
  prepare_score(Cascade::THREE);

  chassis.pid_odom_set({{{23.6_in, 14_in, -90_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  // Score corner cup pin, third on the stack
  score(Cascade::THREE);

  chassis.pid_drive_set(-10_in, DRIVE_SPEED * 0.6);
  chassis.pid_wait();
  lower_lift();

  chassis.pid_odom_set({{{24_in, 37_in, -45_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  // Pick up last pin
  pickup();
  prepare_score(Cascade::FOUR);

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  chassis.pid_odom_set({{{24_in, 14_in, 180_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  // Score last pin, fourth on the stack
  score(Cascade::FOUR);

  chassis.pid_drive_set(-10_in, DRIVE_SPEED * 0.6);
  chassis.pid_wait_quick_chain();
  lower_lift();

  chassis.pid_odom_set({{{58.5_in, -4.1_in, 180_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();
}

// Same route and targets as right_three_pin_boomerang, but with move_to_pose() from move_to_pose.cpp, which finishes each
// move at the heading asked for, like LemLib.  move_to_pose() waits for the move itself, so there is no pid_wait().
void right_three_pin_move_to_pose() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  // Score preload: the lift rises while the robot drives to the goal
  prepare_score(Cascade::ONE);
  move_to_pose({{23_in, 14.5_in, 45_deg}, fwd, DRIVE_SPEED});

  score(Cascade::ONE);

  chassis.pid_odom_set(-12_in, DRIVE_SPEED, false);
  chassis.pid_wait();

  // Clear of the goal, so the lift can come down on the way to the next pin
  lower_lift();

  chassis.pid_turn_set(135_deg, TURN_SPEED);
  chassis.pid_wait();

  move_to_pose({{23.86_in, -4.64_in, 180_deg}, fwd, DRIVE_SPEED});

  // Pick up wall pin
  pickup();
  prepare_score(Cascade::TWO);

  chassis.pid_odom_set({{{35.16_in, 0.36_in}, rev, DRIVE_SPEED}});
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(-45_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  move_to_pose({{24.55_in, 10.96_in, -45_deg}, fwd, DRIVE_SPEED});

  // Score wall pin, on top of the preload
  score(Cascade::TWO);

  // Back away from the goal.  This leg backs round a tight curve, and with the default close_distance (7.5 in) it
  // starts settling too early: in the sim it stops about 9 in from the goal, not 13.  With 4 in it gets to the point
  MoveToPoseParams back_off = move_to_pose_defaults;
  back_off.close_distance = 4;
  move_to_pose({{35_in, 2.5_in, 45_deg}, rev, DRIVE_SPEED}, back_off);
  // Lower the lift once the robot has backed away
  lower_lift();
  move_to_pose({{49.14_in, 16.64_in, 45_deg}, fwd, DRIVE_SPEED});

  // Pick up corner cup pin
  pickup();
  prepare_score(Cascade::THREE);

  move_to_pose({{23.6_in, 14_in, -90_deg}, fwd, DRIVE_SPEED});

  // Score corner cup pin, third on the stack
  score(Cascade::THREE);

  chassis.pid_drive_set(-10_in, DRIVE_SPEED * 0.6);
  chassis.pid_wait();
  lower_lift();

  move_to_pose({{24_in, 37_in, -45_deg}, fwd, DRIVE_SPEED});

  // Pick up last pin
  pickup();
  prepare_score(Cascade::FOUR);

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  move_to_pose({{24_in, 14_in, 180_deg}, fwd, DRIVE_SPEED});

  // Score last pin, fourth on the stack
  score(Cascade::FOUR);

  chassis.pid_drive_set(-10_in, DRIVE_SPEED * 0.6);
  chassis.pid_wait_quick_chain();
  lower_lift();

  move_to_pose({{58.5_in, -4.1_in, 180_deg}, fwd, DRIVE_SPEED});
}

// Same route and targets as right_three_pin_boomerang, but with no boomerang.
// Each curved move is a pure pursuit path through an approach point, so the robot arrives close to the
// heading it needs. At pins and the loader a turn then sets the exact heading.
// There is no turn at the goal: the aligner lets the robot score from any angle.
// The robot cuts each corner by about one look-ahead, so it arrives turned a little short of the last segment.
// Arriving turned too far one way? Move that move's approach point the opposite way.
void right_three_pin() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  // Score preload: the lift rises while the robot drives to the goal
  prepare_score(Cascade::ONE);
  chassis.pid_odom_set({{{13.1_in, 1.8_in}, fwd, DRIVE_SPEED},
                        {{23_in, 14.5_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  score(Cascade::ONE);

  chassis.pid_odom_set(-12_in, DRIVE_SPEED, false);
  chassis.pid_wait();

  // Clear of the goal, so the lift can come down on the way to the next pin
  lower_lift();

  // Wall pin. The goal sits on the pin's 180 line, so there is no room for an approach point north of the pin.
  // Drive to a point on that line just south of the goal, square up, then go straight in.
  chassis.pid_turn_set(118_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{23.86_in, 1_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{23.86_in, -4.64_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  // Pick up wall pin
  pickup();
  prepare_score(Cascade::TWO);

  chassis.pid_odom_set({{{35.16_in, 0.36_in}, rev, DRIVE_SPEED}});
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(-45_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  // Straight up the -45 line to the goal
  chassis.pid_odom_set({{{24.55_in, 10.96_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  // Score wall pin, on top of the preload
  score(Cascade::TWO);

  chassis.pid_odom_set({{{35_in, 2.5_in}, rev, DRIVE_SPEED}});
  chassis.pid_wait();
  lower_lift();

  // Corner cup pin. It is straight up the 45 line from here.
  chassis.pid_turn_set(45_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{49.14_in, 16.64_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  chassis.pid_turn_set(45_deg, TURN_SPEED);
  chassis.pid_wait();

  // Pick up corner cup pin
  pickup();
  prepare_score(Cascade::THREE);

  // Back to the goal. Turn around, then the approach point 12 in out keeps the last foot running along -90.
  chassis.pid_turn_set(-100_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{35.6_in, 14_in}, fwd, DRIVE_SPEED},
                        {{23.6_in, 14_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  // Score corner cup pin, third on the stack
  score(Cascade::THREE);

  chassis.pid_drive_set(-10_in, DRIVE_SPEED * 0.6);
  chassis.pid_wait();
  lower_lift();

  // Last pin. Drive north to the approach point, then curve left onto the pin close to -45.
  // The approach point is 2 in east of the pin's -45 line to make up for the cut corner.
  chassis.pid_turn_set(0_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{34.5_in, 28.5_in}, fwd, DRIVE_SPEED},
                        {{24_in, 37_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  chassis.pid_turn_set(-45_deg, TURN_SPEED);
  chassis.pid_wait();

  // Pick up last pin
  pickup();
  prepare_score(Cascade::FOUR);

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  // Straight down the 180 line to the goal
  chassis.pid_odom_set({{{24_in, 14_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  // Score last pin, fourth on the stack
  score(Cascade::FOUR);

  chassis.pid_drive_set(-10_in, DRIVE_SPEED * 0.6);
  chassis.pid_wait();
  lower_lift();

  // Loader. Cross to the approach point 16 in out on the loader's line, then run down the line close to 180.
  // The approach point is not moved east to make up for the cut corner, because the wall is on that side.
  chassis.pid_turn_set(110_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{58.5_in, 12_in}, fwd, DRIVE_SPEED},
                        {{58.5_in, -4.1_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait();
}

void left_other_thing() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);
  chassis.pid_odom_set(1.4_in, DRIVE_SPEED);
  chassis.pid_wait();
  claw.stop();
  flip_toggle();
  flip_toggle();
  pros::delay(100);

  // Score preload: the lift rises while the robot drives to the goal
  prepare_score(Cascade::ONE);

  chassis.pid_odom_set(13_in, DRIVE_SPEED);
  chassis.pid_wait();

  chassis.pid_turn_set(-90_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  chassis.pid_drive_set(13_in, DRIVE_SPEED*0.5);
  chassis.pid_wait_quick_chain();

  score(Cascade::ONE);

  chassis.pid_odom_set(-14_in, DRIVE_SPEED);
  chassis.pid_wait();
  claw.setClamp(false);

  lower_lift();
  

  /* chassis.pid_odom_set({{{-21.5_in, -11_in}, fwd, DRIVE_SPEED},
                        {{-22_in, -13_in, 180_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  chassis.pid_odom_set(5_in, DRIVE_SPEED, false);
  chassis.pid_wait();

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait();*/
}

// right_three_pin without the wall pin: preload, the last pin (east of the goal), the corner cup pin, then the loader.
// The last pin comes first so the robot never drives through the gap between the goal and the wall.
// Same moves as right_four_pin. No turn at the goal: the aligner lets the robot score from any angle.
// planner start: 9, 70.2, 90

void skills2(){
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);
  chassis.pid_odom_set(1.4_in, DRIVE_SPEED);
  chassis.pid_wait();
  claw.stop();  // Claw stays still until score(ONE) opens it
  flip_toggle();
  flip_toggle();
  pros::delay(100);

  // Score preload: the lift rises while the robot drives to the goal
  prepare_score(Cascade::ONE);

  chassis.pid_odom_set(13_in, DRIVE_SPEED);
  chassis.pid_wait();

  chassis.pid_turn_set(90_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  chassis.pid_drive_set(13_in, DRIVE_SPEED*0.5);
  chassis.pid_wait_quick_chain();

  score(Cascade::ONE);

  chassis.pid_odom_set(-20_in, DRIVE_SPEED);
  chassis.pid_wait();

  chassis.pid_turn_set(0_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  chassis.pid_odom_set(25_in, DRIVE_SPEED);
  chassis.pid_wait();


}
void right_three_pin_no_wall() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);
  lower_lift();
  claw.stop();
  flip_toggle();
  flip_toggle();
  pros::delay(100);

  // Score preload: the lift rises while the robot drives to the goal
  prepare_score(Cascade::ONE);

  chassis.pid_odom_set(11_in, DRIVE_SPEED);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(90_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  chassis.pid_drive_set(15_in, DRIVE_SPEED);
  pros::delay(400);

  score(Cascade::ONE);

  // Back off to a fixed point, so where the robot stopped against the goal doesn't carry into the next move
  chassis.pid_odom_ptp_set({{-2.7_in, 25.5_in}, rev, DRIVE_SPEED});
  chassis.pid_wait();
  claw.setClamp(false);

  lower_lift();

  // Full speed at the pin, then cap at 40 once the robot is level with {4.9, 18.3}.
  // Uses ptp, not pid_odom_set: pure pursuit only aims 10 in ahead (so it never gets to full speed)
  // and resets the max speed at every path point.
  chassis.pid_odom_ptp_set({{19_in, 39.3_in}, fwd, DRIVE_SPEED});
  chassis.pid_wait_until_point({4.9_in, 18.3_in});
  chassis.pid_speed_max_set(40);
  claw.setClamp(true);
  chassis.pid_wait_until_point({15_in, 31.3_in});
  claw.setClamp(false);
  pros::delay(200);
  prepare_score(Cascade::TWO);

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait_until(140_deg);

  chassis.pid_odom_set({
      {{20_in, 37.9_in}, fwd, (int) (DRIVE_SPEED)},
      {{20_in, 30.9_in}, fwd, (int) (DRIVE_SPEED)},
      {{20_in, 24.4_in}, fwd, (int) (DRIVE_SPEED)},
  });
  pros::delay(500);

  score(Cascade::TWO);

  // Back off to a fixed point, so where the robot stopped against the goal doesn't carry into the next move
  chassis.pid_odom_ptp_set({{20_in, 31.4_in}, rev, DRIVE_SPEED});
  chassis.pid_wait_quick_chain();
  lower_lift();

  chassis.pid_turn_set({40.6_in, 17.6_in}, fwd, TURN_SPEED);
  chassis.pid_wait();

  // Full speed, then cap at 45 once the robot is level with {25.9, 23.5}
  chassis.pid_odom_ptp_set({{40.6_in, 17.6_in}, fwd, DRIVE_SPEED});
  chassis.pid_wait_until_point({25.9_in, 23.5_in});
  chassis.pid_speed_max_set(45);
  claw.setClamp(true);
  chassis.pid_wait_until_point({32.9_in, 19.5_in});
  claw.setClamp(false);
  chassis.pid_wait_quick_chain();

  prepare_score(Cascade::THREE);
  
  chassis.pid_turn_set(270_deg, TURN_SPEED);
  chassis.pid_wait_until(230_deg);
  
  chassis.pid_odom_ptp_set({{27.7_in, 16_in}, fwd, (int) (DRIVE_SPEED)});
  pros::delay(1000);

  score(Cascade::THREE);
}


void right_three_pin_two_goal() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  cascade.setTarget(200);

  chassis.pid_odom_set(1.75_in, DRIVE_SPEED);
  chassis.pid_wait();
  claw.setClamp(false);
  flip_toggle();
  flip_toggle();

  // Score preload: the lift rises while the robot drives to the goal
  prepare_score(Cascade::ONE);

  // Straight up x = 0, an 8 in radius arc to the right (center 8, 12), then 12 in flat along y = 20.
  // The flat part is longer than the 7 in look-ahead, so it ends facing 90 deg. No angle on the last point = no boomerang.
  chassis.pid_odom_set({
    {{0_in, 7_in}, fwd, DRIVE_SPEED},
    {{0_in, 12_in}, fwd, DRIVE_SPEED},
    {{0.3_in, 14.1_in}, fwd, DRIVE_SPEED},
    {{1.1_in, 16_in}, fwd, DRIVE_SPEED},
    {{2.3_in, 17.7_in}, fwd, DRIVE_SPEED},
    {{4_in, 18.9_in}, fwd, DRIVE_SPEED},
    {{5.9_in, 19.7_in}, fwd, DRIVE_SPEED},
    {{8_in, 20_in}, fwd, DRIVE_SPEED},
    {{11_in, 20_in}, fwd, DRIVE_SPEED},
    {{14_in, 20_in}, fwd, DRIVE_SPEED},
    {{17_in, 20_in}, fwd, DRIVE_SPEED},
    {{20_in, 20_in}, fwd, DRIVE_SPEED}});
    chassis.pid_wait_quick_chain();

  chassis.pid_drive_set(5_in, DRIVE_SPEED);
  pros::delay(100);

  score(Cascade::ONE);


  chassis.pid_odom_set(-17_in, DRIVE_SPEED);
  chassis.pid_wait();

  lower_lift();

  chassis.pid_turn_set({19_in, 27_in}, fwd, TURN_SPEED);
  chassis.pid_wait();

  //chassis.pid_odom_set(30_in, DRIVE_SPEED);
  // One continuous move: full speed to {19, 27}, then 90 for the last 7 in onto the pin. Clamps at the middle point.
  chassis.pid_odom_set({{{19_in, 27_in}, fwd, DRIVE_SPEED},
                        {{20.7_in, 28.1_in}, fwd, 90},
                        {{24.9_in, 30.8_in}, fwd, 90}});
  chassis.pid_wait_until_index(1);
  claw.setClamp(false);
  chassis.pid_wait();

  prepare_score(Cascade::ONE);

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{20.5_in, 7.2_in}, fwd, (int) (DRIVE_SPEED*0.9)}});
  chassis.pid_wait_quick_chain();

  score(Cascade::ONE);

  chassis.pid_odom_set(-6.25_in, DRIVE_SPEED);
  chassis.pid_wait_quick_chain();
  lower_lift();

  // Corner cup pin. Face it, then drive straight through it.
  // The target is 3 in past the pin along the approach line.
  chassis.pid_turn_set(128_deg, TURN_SPEED);
  chassis.pid_wait();

  // One continuous move: full speed to {41, 7.5}, then 90 for the last 13 in onto the pin. Clamps at the middle point.
  chassis.pid_odom_set({{{41_in, 7.5_in}, fwd, DRIVE_SPEED},
                        {{45.3_in, 6.2_in}, fwd, 90},
                        {{53.5_in, 3.9_in}, fwd, 90}});
  chassis.pid_wait_until_index(1);
  claw.setClamp(false);
  chassis.pid_wait();
  prepare_score(Cascade::THREE);
  chassis.pid_turn_set(0_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  
  chassis.pid_odom_set({{{39.5_in, 26_in}, fwd, (int) (DRIVE_SPEED*0.9)}});
  // chassis.pid_drive_set(18_in, DRIVE_SPEED, false);
  chassis.pid_wait_quick_chain();

  score(Cascade::THREE);
  chassis.pid_odom_set(-10_in, DRIVE_SPEED, false);
  chassis.pid_wait();

  lower_lift();
}

// right_three_pin without the wall pin (preload + two pins).
// Order: preload, the pin east of the goal, the corner cup pin, then the loader.
// Every motion is a turn or a drive at a point with no angle, so nothing here uses boomerang.
// planner start: 9, 70.2, 90
void right_four_pin() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  // Score preload. The goal is only 13 deg off a straight line from the start, so no boomerang:
  // go through an approach point, then straight in.
  // The robot cuts the corner by about one look-ahead, so the approach point sits 2 in outside the 45 deg line.
  // Arriving turned too far right? Move the approach point +x / -y, about 2.5 deg per inch.
  prepare_score(Cascade::ONE);
  chassis.pid_odom_set({{{13.1_in, 1.8_in}, fwd, DRIVE_SPEED},
                        {{23_in, 14.5_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  score(Cascade::ONE);

  // Back straight off the goal
  chassis.pid_odom_set(-12_in, DRIVE_SPEED, false);
  chassis.pid_wait();

  // Clear of the goal, so the lift can come down on the way to the next pin
  lower_lift();

  // First pin. It is on the far side of the goal, and a straight line to it passes 6 in from the goal,
  // so go around the north side through a go-around point.
  // Turn first so the robot does not creep toward the goal while it swings around.
  // Clipping the goal? Move the go-around point to a smaller x.
  chassis.pid_turn_set(-35_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{6_in, 18_in}, fwd, DRIVE_SPEED},
                        {{24_in, 37_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  pickup();
  prepare_score(Cascade::TWO);

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait();

  // Score first pin. Straight down the 180 line, no angle needed
  chassis.pid_odom_set({{{24_in, 14_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  score(Cascade::TWO);

  chassis.pid_drive_set(-10_in, DRIVE_SPEED * 0.6);
  chassis.pid_wait();
  lower_lift();

  // Corner cup pin. Face it, then drive straight through it.
  // The target is 3 in past the pin along the approach line.
  chassis.pid_turn_set(113_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{50.1_in, 12.8_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  pickup();
  prepare_score(Cascade::THREE);

  // Back to the goal. The robot is already about on the goal's -90 line, so turn around and drive up it.
  // The approach point 12 in out keeps the last foot running along -90.
  chassis.pid_turn_set(-90_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{35.6_in, 14_in}, fwd, DRIVE_SPEED},
                        {{23.6_in, 14_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  score(Cascade::THREE);

  chassis.pid_drive_set(-10_in, DRIVE_SPEED * 0.6);
  chassis.pid_wait();
  lower_lift();

  // Loader. Keep backing straight down the same line until level with the loader, square up, drive straight in.
  chassis.pid_odom_set({{{58.5_in, 14_in}, rev, DRIVE_SPEED}});
  chassis.pid_wait();

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait();

  chassis.pid_odom_set({{{58.5_in, -4.1_in}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();
}

// Preload and the left wall pin in the alliance goal, right wall pin in the neutral goal.
// planner start: 70.2, 8, 0
void kevins_faring_wallpin() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  // toggle
  claw.stop();
  flip_toggle();
  flip_toggle();
  pros::delay(100);
  // preload in alliance
  prepare_score(Cascade::ONE);
  chassis.pid_odom_set(11_in, DRIVE_SPEED);
  chassis.pid_wait_quick_chain();

  chassis.pid_turn_set(-90_deg, TURN_SPEED);
  chassis.pid_wait_quick_chain();

  chassis.pid_drive_set(15_in, DRIVE_SPEED);
  pros::delay(400);
  score(Cascade::ONE);
  // left wallpin
  chassis.pid_odom_set({{-10_in, 15_in}, rev, DRIVE_SPEED});
  chassis.pid_wait();
  claw.setClamp(false);
  lower_lift();
  chassis.pid_turn_set({-19.4_in, 0.4_in}, fwd, TURN_SPEED);
  chassis.pid_wait();
  chassis.pid_odom_set({{-19.4_in, 0.4_in}, fwd, DRIVE_SPEED});
  chassis.pid_wait();
  pickup();
  // score in alliance
  chassis.pid_odom_set({{-10_in, 15_in}, rev, DRIVE_SPEED});
  chassis.pid_wait();
  prepare_score(Cascade::TWO);
  chassis.pid_turn_set(-90_deg, TURN_SPEED);
  chassis.pid_wait();
  chassis.pid_odom_set({{-22_in, 15_in}, fwd, DRIVE_SPEED});
  pros::delay(600);
  score(Cascade::TWO);
  // right wallpin
  chassis.pid_odom_set({{10_in, 15_in}, rev, DRIVE_SPEED});
  chassis.pid_wait();
  claw.setClamp(false);
  lower_lift();
  chassis.pid_turn_set({19.4_in, 0.4_in}, fwd, TURN_SPEED);
  chassis.pid_wait();
  chassis.pid_odom_set({{19.4_in, 0.4_in}, fwd, DRIVE_SPEED});
  chassis.pid_wait();
  pickup();
  // score in neutral
  chassis.pid_odom_set({{10_in, 15_in}, rev, DRIVE_SPEED});
  chassis.pid_wait();
  prepare_score(Cascade::TWO);
  chassis.pid_turn_set(90_deg, TURN_SPEED);
  chassis.pid_wait();
  chassis.pid_odom_set({{22_in, 15_in}, fwd, DRIVE_SPEED});
  pros::delay(600);
  score(Cascade::TWO);
}

// planner start: 16, 70.2, 90
// Drives down the loader's line until the loader stops the robot, grabs the pin, then backs out.
// Call it near {54, 16 to 20} while still turning toward 180: it steers onto the line by itself.
static void load_pin() {
  claw.setClamp(false);
  chassis.odom_look_ahead_set(6_in);
  chassis.pid_odom_set({
      {{54_in, 12_in}, fwd, (int)(DRIVE_SPEED*0.7)},
      {{54_in, -4_in}, fwd, (int)(DRIVE_SPEED*0.7)},
  });
  pros::delay(820);
  chassis.odom_look_ahead_set(10_in);

  dist_reset.reset_left({.min_edge = -100});

  leave_loader();
}

void skills() {
  const std::uint32_t start = pros::millis();

  chassis.pid_swing_behavior_set(ez::ccw);

  dist_reset.start_set({8, 65.3, 90});

  right_three_pin_no_wall();

  dist_reset.reset_back();
  dist_reset.reset_left();

  chassis.pid_odom_ptp_set({{54_in, 15.5_in}, rev, (int)(DRIVE_SPEED*0.7)});
  chassis.pid_wait_until_point({31_in, 15.9_in});
  lower_lift();
  chassis.pid_wait_until_point({43_in, 15.7_in});
  chassis.pid_swing_set(ez::LEFT_SWING, 180_deg, DRIVE_SPEED*0.6);
  chassis.pid_wait_until(205_deg);
  load_pin();

  prepare_score(Cascade::FOUR);
  chassis.pid_turn_set(270_deg, TURN_SPEED);
  chassis.pid_wait_until(255_deg);
  chassis.pid_odom_set({{27_in, 16_in}, fwd, (int)(DRIVE_SPEED*0.7)});
  pros::delay(950);

  score(Cascade::FOUR);
  dist_reset.reset_back();
  dist_reset.reset_left();

  chassis.pid_odom_ptp_set({{54_in, 15.5_in}, rev, (int)(DRIVE_SPEED*0.7)});
  chassis.pid_wait_until_point({31_in, 16.7_in});
  lower_lift();
  chassis.pid_wait_until_point({43_in, 15.7_in});
  chassis.pid_swing_set(ez::LEFT_SWING, 180_deg, DRIVE_SPEED*0.6);
  chassis.pid_wait_until(205_deg);
  load_pin();

  for (int i = Cascade::ONE; i <= Cascade::FIVE; i++) {
    Cascade::LiftHeight level = static_cast<Cascade::LiftHeight>(i);

    prepare_score(level);

    chassis.pid_swing_set(ez::LEFT_SWING, -0_deg, DRIVE_SPEED*0.6);
    chassis.pid_wait_until(30_deg);

    chassis.odom_look_ahead_set(6_in);
    chassis.pid_odom_set({
        {{43.5_in, 20_in}, fwd, (int)(DRIVE_SPEED*0.7)},
        {{43.5_in, 36_in}, fwd, (int)(DRIVE_SPEED*0.7)},
    });
    pros::delay(650);
    chassis.odom_look_ahead_set(10_in);

    score(level);
    dist_reset.reset_back();

    chassis.pid_odom_set(-3_in, DRIVE_SPEED);
    chassis.pid_wait_until(-2_in);
    lower_lift();

    chassis.pid_swing_set(ez::LEFT_SWING, 180_deg, DRIVE_SPEED*0.6);
    chassis.pid_wait_until(200_deg);
    load_pin();
  }

  chassis.pid_odom_ptp_set({{54_in, 58_in}, rev, DRIVE_SPEED});
  chassis.pid_wait_until_point({54_in, 54_in});
  chassis.pid_turn_set(270_deg, TURN_SPEED);
  chassis.pid_wait();
  chassis.pid_drive_set(-12_in, DRIVE_SPEED*0.6);
  pros::delay(450);

  // Heading and x reset: the back is flat on the audience wall, 65.3 in from the start, with the center 8 in off it
  chassis.odom_theta_set(270_deg);
  chassis.odom_x_set(57.3_in);

  flip_toggle();
  flip_toggle();

  chassis.pid_odom_set({
      {{36_in, 51.5_in}, fwd, DRIVE_SPEED},
      {{20_in, 50.5_in}, fwd, DRIVE_SPEED},
      {{-4.9_in, 62.2_in}, fwd, DRIVE_SPEED},
  });
  chassis.pid_wait_until_index(1);
  prepare_score(Cascade::THREE);
  pros::delay(900);
  score(Cascade::THREE);

  chassis.pid_odom_ptp_set({{7.7_in, 51_in}, rev, DRIVE_SPEED});
  chassis.pid_wait_until_point({4_in, 56_in});
  lower_lift();
  chassis.pid_wait_until_point({7.7_in, 53_in});
  chassis.pid_turn_set(0_deg, TURN_SPEED);
  chassis.pid_wait_until(350_deg);
  chassis.pid_odom_ptp_set({{7.7_in, 74.6_in}, fwd, (int)(DRIVE_SPEED*0.85)});
  chassis.pid_wait_until_point({7.7_in, 68.6_in});
  chassis.pid_turn_set(270_deg, TURN_SPEED);
  chassis.pid_wait_until(285_deg);

  chassis.odom_look_ahead_set(6_in);
  chassis.pid_odom_set({
      {{-14.7_in, 74.6_in}, fwd, (int)(DRIVE_SPEED*0.7)},
      {{-28.5_in, 85.8_in}, fwd, 60},
  });
  chassis.pid_wait_until_index(0);
  claw.setClamp(true);
  chassis.pid_wait_until_point({-21.5_in, 80.1_in});
  claw.setClamp(false);
  pros::delay(200);
  chassis.odom_look_ahead_set(10_in);
  prepare_score(Cascade::FOUR);

  chassis.pid_turn_set({-4.9_in, 62.2_in}, fwd, TURN_SPEED, ez::cw);
  chassis.pid_wait_until(116_deg);
  chassis.pid_odom_ptp_set({{-4.9_in, 62.2_in}, fwd, (int)(DRIVE_SPEED)});
  pros::delay(850);
  score(Cascade::FOUR);

  chassis.pid_drive_set(-9_in, DRIVE_SPEED);
  chassis.pid_wait_until(-2_in);
  lower_lift();
  chassis.pid_wait_until(-8_in);

  // If we are over time just chill here
  if (pros::millis() - start > 55500) return;

  chassis.pid_turn_set({-52_in, 109.3_in}, fwd, TURN_SPEED, ez::cw);
  chassis.pid_wait_until(295_deg);
  chassis.pid_odom_ptp_set({{-52_in, 109.3_in}, fwd, DRIVE_SPEED});
  claw.setClamp(true);
  chassis.pid_wait_until_point({-40.7_in, 98_in});
  chassis.pid_speed_max_set(60);
  chassis.pid_wait_until_point({-45.6_in, 102.9_in});
  claw.setClamp(false);
  pros::delay(200);

  chassis.pid_turn_set({-4.9_in, 62.2_in}, fwd, TURN_SPEED, ez::ccw);
  chassis.pid_wait_until(155_deg);
  chassis.pid_odom_ptp_set({{-4.9_in, 62.2_in}, fwd, DRIVE_SPEED});
  prepare_score(Cascade::FIVE);
  chassis.pid_wait_until_point({-20.5_in, 77.8_in});
  chassis.pid_speed_max_set((int)(DRIVE_SPEED));
  chassis.pid_wait_until_point({-13.4_in, 70.7_in});
  pros::delay(250);
  score(Cascade::FIVE);
  chassis.pid_drive_set(-4_in, DRIVE_SPEED);
  chassis.pid_wait();
}

/*void sawp() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  flip_toggle();

  chassis.odom_boomerang_dlead_set(0.4);
  chassis.pid_odom_set({{{-20_in, 13_in, -90_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  score();

  chassis.odom_boomerang_dlead_set(0.65);
  chassis.pid_odom_set({{{-9_in, 13_in, -135_deg}, rev, DRIVE_SPEED},
                        {{-23_in, -9_in, 180_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  pickup();

  chassis.pid_odom_set({{{-9_in, 13_in, -90_deg}, rev, DRIVE_SPEED},
                        {{-20_in, 13_in, -90_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  score();

  chassis.pid_odom_set({{{-9_in, 10_in, 45_deg}, rev, DRIVE_SPEED},
                        {{23.8_in, 17.6_in, 180_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  // Pick up pin from intake
  chassis.pid_drive_set(-10_in, DRIVE_SPEED * 0.5);
  chassis.pid_wait();

  chassis.pid_odom_set({{{-45_in, 34_in, -45_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  score();

  chassis.pid_odom_set({{{-35_in, 16.5_in, 45_deg}, rev, DRIVE_SPEED},
                        {{-23.3_in, 36_in, 0_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();

  pickup();

  chassis.pid_odom_set({{{-46.6_in, 36.9_in, -90_deg}, fwd, DRIVE_SPEED}});
  chassis.pid_wait();
}

void do_nothing() {
  chassis.pid_drive_set(5_in, DRIVE_SPEED * 0.5);
  chassis.pid_wait();
}

void cascade_test() {
  // Raise, pause, then lower back to the bottom
  cascade.setTarget(500);
  cascade.waitUntilTarget();
  pros::delay(1000);

  cascade.setTarget(0);
  cascade.waitUntilTarget();
}

// Scoring height tuner. The robot does not drive: park it at a goal by hand, then use the controller.
// Run it from driver control with B + Down (it reads the controller, and has no time limit that way).
//   A / Y       next / previous stack level, the lift goes to that level's release height
//   L2 / L1     hold to jog the height up / down
//   Up / Down   nudge the height 5 degrees
//   R2          open / close the claw
//   X           test: grab, carry the pin in above the stack, lower to the release height, let go
//   B           finish and lower the lift
// The controller shows the level, its height and where the lift really is.
// Heights changed here are not saved: copy them into CASCADE_SCORE_HEIGHTS in cascade.hpp.
// They are also printed to the terminal each time, ready to paste.
void score_height_tuner() {
  const int LEVELS = 4;
  const float JOG_PER_LOOP = 2;  // degrees per 10ms loop while L2 / L1 is held
  const float NUDGE = 5;         // degrees per Up / Down press

  float heights[LEVELS];
  for (int i = 0; i < LEVELS; i++) heights[i] = CASCADE_SCORE_HEIGHTS[i];
  int level = 0;

  // B + Down started this, so wait for them to be let go, then throw away any presses so far
  while (master.get_digital(DIGITAL_B) || master.get_digital(DIGITAL_DOWN)) pros::delay(10);
  for (auto button : {DIGITAL_A, DIGITAL_Y, DIGITAL_B, DIGITAL_X, DIGITAL_R2, DIGITAL_UP, DIGITAL_DOWN})
    master.get_digital_new_press(button);

  auto print_heights = [&]() {
    printf("CASCADE_SCORE_HEIGHTS: %.0f, %.0f, %.0f, %.0f\n", heights[0], heights[1], heights[2], heights[3]);
  };

  int loops = 0;
  while (true) {
    if (master.get_digital_new_press(DIGITAL_B)) break;

    // Pick the level
    if (master.get_digital_new_press(DIGITAL_A) && level < LEVELS - 1) {
      level++;
      print_heights();
    }
    if (master.get_digital_new_press(DIGITAL_Y) && level > 0) {
      level--;
      print_heights();
    }

    // Adjust this level's height
    if (master.get_digital(DIGITAL_L2)) heights[level] += JOG_PER_LOOP;
    if (master.get_digital(DIGITAL_L1)) heights[level] -= JOG_PER_LOOP;
    if (master.get_digital_new_press(DIGITAL_UP)) heights[level] += NUDGE;
    if (master.get_digital_new_press(DIGITAL_DOWN)) heights[level] -= NUDGE;
    if (heights[level] < CASCADE_MIN) heights[level] = CASCADE_MIN;

    cascade.setTarget(heights[level]);

    if (master.get_digital_new_press(DIGITAL_R2)) claw.setClamp(!claw.isOpen());

    // Test this level the same way score() does it, but with the height being tuned
    if (master.get_digital_new_press(DIGITAL_X)) {
      claw.setClamp(false);
      pros::delay(CLAW_GRAB_DELAY_MS);

      cascade.setTarget(heights[level] + CASCADE_SCORE_CLEARANCE);
      cascade.waitUntilTarget();
      pros::delay(500);  // Time to see the carry height

      cascade.setTarget(heights[level]);
      cascade.waitUntilTarget();
      claw.finishScoring(cascade);

      // Lift clear like score() does, pause so it can be checked, then go back to the release height
      cascade.setTarget(heights[level] + CASCADE_RELEASE_LIFT);
      cascade.waitUntilTarget();
      pros::delay(1000);
      print_heights();
    }

    // The controller only takes one line about every 50ms, so send one line at a time
    if (loops % 6 == 0) {
      int line = (loops / 6) % 3;
      if (line == 0) master.print(0, 0, "Level %d of %d   ", level + 1, LEVELS);
      if (line == 1) master.print(1, 0, "Height: %.0f     ", heights[level]);
      if (line == 2) master.print(2, 0, "Lift at: %.0f    ", cascade.getAverageMotorPosition());
    }
    loops++;

    pros::delay(10);
  }

  print_heights();
  master.clear();
  lower_lift();
}*/
///
// Odom and drive PID tests
///

// Prints where odom thinks the robot is, to the terminal and the controller, then pauses so it can be measured
void print_odom(const char* label) {
  pros::delay(500);
  printf("%s: x %.2f  y %.2f  a %.2f\n", label, chassis.odom_x_get(), chassis.odom_y_get(), chassis.odom_theta_get());
  master.print(0, 0, "x%.2f y%.2f     ", chassis.odom_x_get(), chassis.odom_y_get());
  pros::delay(60);  // The controller drops lines sent closer together than about 50 ms
  master.print(1, 0, "a%.2f        ", chassis.odom_theta_get());
  pros::delay(500);
}

// Drives 24 in forward and back, twice. To tune: press X for the PID tuner, change kP / kD, run this again.
// error is target minus what the drive motors measured: + is short of the target.
void drive_pid_test() {
  for (int i = 0; i < 4; i++) {
    const double target = i % 2 == 0 ? 24 : -24;
    const double start = (chassis.drive_sensor_left() + chassis.drive_sensor_right()) / 2;

    chassis.pid_drive_set(target, DRIVE_SPEED);
    chassis.pid_wait();
    pros::delay(500);  // Let it finish settling after the exit condition

    const double driven = (chassis.drive_sensor_left() + chassis.drive_sensor_right()) / 2 - start;
    const double error = target > 0 ? target - driven : driven - target;
    printf("kP %.1f kD %.1f  %.0f in: error %.2f\n", chassis.pid_drive_constants_get().kp,
           chassis.pid_drive_constants_get().kd, target, error);
    master.print(0, 0, "%.0f in: err %.2f   ", target, error);
    pros::delay(500);
  }
}

void pid_swing_test() {
  chassis.odom_xyt_set(0_in, 0_in, 180_deg);
  chassis.pid_swing_constants_set(4.0, 0.0, 16.0);
  chassis.pid_swing_behavior_set(ez::ccw);
  chassis.pid_swing_set(ez::LEFT_SWING, -0_deg, DRIVE_SPEED*0.9);
  pros::delay(10000);
}
void pid_odom_test() {
  chassis.odom_xyt_set(0_in, 0_in, 180_deg);
  chassis.pid_odom_set({{24_in, 24_in, 90_deg}, fwd, DRIVE_SPEED}); // boomerang
  // chassis.pid_odom_pp_set({{{0_in, 24_in, 0_deg}, fwd, DRIVE_SPEED}, {{12_in, 36_in, 90_deg}, fwd, DRIVE_SPEED}, {{24_in, 24_in, 270_deg}, fwd, DRIVE_SPEED}}); // boomerang chain
  // chassis.pid_odom_pp_set({{{0_in, 24_in}, fwd, DRIVE_SPEED}, {{12_in, 36_in}, fwd, DRIVE_SPEED}, {{24_in, 24_in}, fwd, DRIVE_SPEED}}); // pure pursuit
  chassis.pid_wait();
  print_odom("straight");
}

// Drives forward 48 in with odom. Measure it: the robot and odom should both say y = 48, x = 0.
void odom_straight_test() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  chassis.pid_odom_set({{0_in, 48_in}, fwd, DRIVE_SPEED / 2});
  chassis.pid_wait();
  print_odom("straight");
}

// Spins in place two full turns and back, slowly, stopping every half turn. Takes about 20 seconds.
// At the end the controller shows the side and distance each tracker needs in main.cpp for x and y to stay still in a turn:
// H is horiz_tracker (front or back), V is vert_tracker (left or right).
// slid is how far the robot moved while spinning (taken out of H and V). +- is how much the half turns disagreed: under
// 0.5 is good, over 1 means run it again.
// H showing the other side from the one that's set can also mean the tracker's port sign is backwards. Push the robot to
// its right by hand, facing 0: if x goes up, change the side. If x goes down, flip the port's sign instead.
// (EZ 3.2.2 needs a horizontal tracker that counts up to the left: github.com/EZ-Robotics/EZ-Template/issues/552)
void odom_spin_test() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  // EZ's offsets have a sign: + for front and right, - for back and left
  ez::tracking_wheel* horiz_wheel = chassis.odom_tracker_back != nullptr ? chassis.odom_tracker_back : chassis.odom_tracker_front;
  ez::tracking_wheel* vert_wheel = chassis.odom_tracker_left != nullptr ? chassis.odom_tracker_left : chassis.odom_tracker_right;

  // Where odom says the robot is at each stop, plus the sin and cos - 1 of its heading there
  const int STOPS = 9;
  const double targets[STOPS] = {0, 180, 360, 540, 720, 540, 360, 180, 0};
  double x[STOPS] = {}, y[STOPS] = {}, s[STOPS] = {}, c[STOPS] = {}, slid = 0;
  for (int i = 1; i < STOPS; i++) {
    chassis.pid_turn_set(targets[i], TURN_SPEED * 0.4, ez::raw);  // Slow, so the wheels slip less
    chassis.pid_wait();
    print_odom("spin");

    const double a = chassis.odom_theta_get() * M_PI / 180.0;
    x[i] = chassis.odom_x_get(), y[i] = chassis.odom_y_get(), s[i] = std::sin(a), c[i] = std::cos(a) - 1;
  }

  // With a wrong offset, odom tracks a point that's off the turning center by the size of the error. Half a turn swings
  // that point to the other side of the center, so how far it moved gives the error. Comparing each half turn stop with
  // the average of the full turn stops before and after it takes out the sliding.
  const int HALVES = STOPS / 2;
  double ahead[HALVES], right[HALVES], ahead_avg = 0, right_avg = 0, spread = 0;
  for (int h = 0; h < HALVES; h++) {
    const int i = h * 2 + 1;
    const double dx = x[i] - (x[i - 1] + x[i + 1]) / 2, dy = y[i] - (y[i - 1] + y[i + 1]) / 2;
    const double ds = s[i] - (s[i - 1] + s[i + 1]) / 2, dc = c[i] - (c[i - 1] + c[i + 1]) / 2;
    ahead[h] = (dx * ds + dy * dc) / (ds * ds + dc * dc);
    right[h] = (dx * dc - dy * ds) / (ds * ds + dc * dc);
    ahead_avg += ahead[h] / HALVES;
    right_avg += right[h] / HALVES;
  }
  for (int h = 0; h < HALVES; h++) {
    printf("half turn %d: horiz %.2f, vert %.2f\n", h + 1, horiz_wheel->distance_to_center_get() - ahead[h],
           vert_wheel->distance_to_center_get() + right[h]);
    spread = std::max(spread, std::hypot(ahead[h] - ahead_avg, right[h] - right_avg));
  }
  // How far the turning center itself moved, with the part caused by the wrong offsets taken out
  for (int i = 1; i < STOPS; i++)
    slid = std::max(slid, std::hypot(x[i] - ahead_avg * s[i] - right_avg * c[i], y[i] - ahead_avg * c[i] + right_avg * s[i]));

  const double horiz = horiz_wheel->distance_to_center_get() - ahead_avg, vert = vert_wheel->distance_to_center_get() + right_avg;
  const char* horiz_side = horiz < 0 ? "back" : "front";
  const char* vert_side = vert > 0 ? "right" : "left";
  printf("spin: horiz_tracker should be %s %.2f, vert_tracker should be %s %.2f. Slid %.2f in, +- %.2f\n", horiz_side,
         std::fabs(horiz), vert_side, std::fabs(vert), slid, spread);
  pros::delay(60);
  master.print(0, 0, "H %s %.2f      ", horiz_side, std::fabs(horiz));
  pros::delay(60);
  master.print(1, 0, "V %s %.2f      ", vert_side, std::fabs(vert));
  pros::delay(60);
  master.print(2, 0, "slid %.1f +-%.1f   ", slid, spread);
}

// One half of the IMU scale test. Shows what to do and the live IMU reading, and returns the reading when A is pressed.
// The controller only shows the first 15 characters of a line and drops lines sent closer together than about 50 ms.
static double imu_scale_reading(const char* instruction) {
  pros::delay(60);
  master.print(0, 0, "%-15s", instruction);
  master.get_digital_new_press(DIGITAL_A);  // Forget any press from before
  for (int i = 0; !master.get_digital_new_press(DIGITAL_A); i++) {
    if (i % 10 == 5) master.print(1, 0, "imu %-11.1f", chassis.drive_imu_get());
    pros::delay(10);
  }
  return chassis.drive_imu_get();
}

// Measures the IMU scale. The robot doesn't move itself: line it up with a tile edge and start this. Turn it left
// (counterclockwise) 10 full times by hand, line it up with the same edge and press A, then do the same to the right.
// The controller then shows the number for chassis.drive_imu_scaler_set() in default_constants(). Do it 2 or 3 times and
// use the average. Run "Odom spin test" again after changing the scale.
// "L/R don't match" means the two directions disagree, so it isn't the scale: the IMU is drifting or it wasn't lined up.
void imu_scale_test() {
  const double old_scaler = chassis.drive_imu_scaler_get();
  chassis.drive_mode_set(ez::DISABLE);
  chassis.drive_brake_set(MOTOR_BRAKE_COAST);  // So it can be turned by hand
  chassis.drive_imu_scaler_set(1.0);           // Measure the IMU without any scale
  chassis.drive_imu_reset();

  // More than 45 degrees off is a wrong number of turns or the wrong way, not the IMU
  auto ten_turns = [](double turned) { return std::fabs(turned - 3600.0) < 45.0; };
  master.clear();
  const double left_end = imu_scale_reading("Left 10x, A");
  const double left = -left_end;
  double right = 0;
  if (ten_turns(left)) right = imu_scale_reading("Right 10x, A") - left_end;

  chassis.drive_imu_scaler_set(old_scaler);  // The new scale is only used once it's in default_constants()
  chassis.drive_imu_reset();

  const double scale = 7200.0 / (left + right);
  const bool turns_ok = ten_turns(left) && ten_turns(right);
  const bool match = std::fabs(left - right) < 5.0;  // Lining it up by eye is only good to a couple of degrees
  printf("imu scale: left %.2f, right %.2f\n", left, right);
  if (turns_ok && match) printf("chassis.drive_imu_scaler_set(%.5f);\n", scale);

  pros::delay(60);
  if (!turns_ok)
    master.print(0, 0, "%-15s", "Not 10 turns");
  else if (!match)
    master.print(0, 0, "%-15s", "L/R don't match");
  else
    master.print(0, 0, "scale %-9.5f", scale);
  pros::delay(60);
  master.print(1, 0, "L %-13.1f", left);
  pros::delay(60);
  master.print(2, 0, "R %-13.1f", right);
}

// 24 in square, clockwise, back to the start. Tape the start: odom near 0 but the robot off the tape means odom is wrong.
void odom_square_test() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  chassis.pid_odom_set({{0_in, 24_in}, fwd, DRIVE_SPEED / 2});
  chassis.pid_wait();
  print_odom("corner (0, 24)");

  chassis.pid_turn_set(90_deg, TURN_SPEED);
  chassis.pid_wait();
  chassis.pid_odom_set({{24_in, 24_in}, fwd, DRIVE_SPEED / 2});
  chassis.pid_wait();
  print_odom("corner (24, 24)");

  chassis.pid_turn_set(180_deg, TURN_SPEED);
  chassis.pid_wait();
  chassis.pid_odom_set({{24_in, 0_in}, fwd, DRIVE_SPEED / 2});
  chassis.pid_wait();
  print_odom("corner (24, 0)");

  chassis.pid_turn_set(270_deg, TURN_SPEED);
  chassis.pid_wait();
  chassis.pid_odom_set({{0_in, 0_in}, fwd, DRIVE_SPEED / 2});
  chassis.pid_wait();

  chassis.pid_turn_set(0_deg, TURN_SPEED);
  chassis.pid_wait();
  print_odom("back at start");
}

// Curves forward to (24, 24) facing 90, then backs up to the start facing 0. move_to_pose() waits for the move itself.
// Each stop should be close in x and y and within about 3 degrees of its heading. Tape the start to check the return.
void move_to_pose_test() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  move_to_pose({{24_in, 24_in, 90_deg}, fwd, DRIVE_SPEED});
  print_odom("pose (24, 24, 90)");

  move_to_pose({{0_in, 0_in, 0_deg}, rev, DRIVE_SPEED});
  print_odom("pose (0, 0, 0)");
}

// 24 in square, clockwise, back to the start, with only PID drives and turns (odom doesn't steer it).
// Tape the start: the gap at the end is the drive and turn error. The odom readout is only there to compare.
void drive_square_test() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  for (double heading : {90.0, 180.0, 270.0, 0.0}) {
    chassis.pid_drive_set(48_in, DRIVE_SPEED);
    chassis.pid_wait();

    chassis.pid_turn_set(heading, TURN_SPEED);
    chassis.pid_wait();
  }
  print_odom("drive square");
}

// Odom speed test: shows how fast each kind of motion really drives with the current drive PID.
// Needs a clear straight line about 4.5 ft long in front of the robot. The robot drives 48 in out and back three ways:
//   1. pid_drive_set: the plain drive PID. Its error starts at the full 48 in, so this is the "real top speed" baseline.
//   2. pid_odom_set pure pursuit: the drive PID's error is only the look-ahead (about 7 in) for the whole move.
//   3. pid_odom_set boomerang (has an end angle): the error is the distance to the carrot, about (1 - dlead) of what's left.
// Each move prints a CSV log (ms, pid error, pid out, speed) to the PROS terminal, then a summary line.
// "pid out" is the drive PID's raw output before EZ clamps it to 127. If it sits well under 127 while the robot cruises,
// the PID is what's holding the robot back. Compare the odom speeds to the pid_drive_set baseline, not to 100%:
// 100% is the wheels' free speed, which a loaded robot never quite reaches.
namespace {
const double kTopSpeed = 2.75 * M_PI * 450.0 / 60.0;  // in/s, free speed of 2.75 in wheels at 450 rpm (about 64.8)

struct SpeedStats {
  const char* name = "";
  double peak_speed = 0.0;   // in/s
  double out_at_peak = 0.0;  // |pid out| when the robot was fastest
  double peak_out = 0.0;     // largest |pid out| in the move
  uint32_t ms = 0;
};

volatile bool speed_logging = false;
SpeedStats speed_stats;

void speed_log_loop() {
  while (true) {
    while (!speed_logging) pros::delay(5);

    ez::pose last = chassis.odom_pose_get();
    uint32_t start = pros::millis();
    uint32_t last_ms = start;
    double speed = 0.0;
    int tick = 0;
    while (speed_logging) {
      pros::delay(10);
      uint32_t now_ms = pros::millis();
      ez::pose now = chassis.odom_pose_get();
      double dt = (now_ms - last_ms) / 1000.0;
      if (dt <= 0) continue;
      speed = 0.7 * speed + 0.3 * (ez::util::distance_to_point(now, last) / dt);  // Smooth it, 10 ms odom deltas are noisy
      last = now;
      last_ms = now_ms;

      // pid_drive_set runs on leftPID, odom motions run on xyPID
      auto& pid = chassis.drive_mode_get() == ez::DRIVE ? chassis.leftPID : chassis.xyPID;
      double out = fabs(pid.output);
      if (speed > speed_stats.peak_speed) {
        speed_stats.peak_speed = speed;
        speed_stats.out_at_peak = out;
      }
      if (out > speed_stats.peak_out) speed_stats.peak_out = out;

      if (tick++ % 2 == 0)  // Every 20 ms, so the terminal keeps up
        printf("%lu,%.2f,%.1f,%.1f,%.0f\n", (unsigned long)(now_ms - start), pid.error, pid.output, speed,
               100.0 * speed / kTopSpeed);
    }
  }
}

SpeedStats speed_test_move(const char* name, void (*start_move)()) {
  speed_stats = SpeedStats();
  speed_stats.name = name;
  printf("\n== %s ==\nms,pid_error,pid_out,speed_in_per_s,pct_of_free_speed\n", name);

  uint32_t t0 = pros::millis();
  start_move();
  speed_logging = true;
  chassis.pid_wait();
  speed_logging = false;
  pros::delay(20);  // Let the logger see the flag before reading the stats
  speed_stats.ms = pros::millis() - t0;

  SpeedStats s = speed_stats;
  printf("%-9s top %5.1f in/s (%3.0f%%)  pid out at top %5.1f  max pid out %6.1f  %4lu ms\n", s.name, s.peak_speed,
         100.0 * s.peak_speed / kTopSpeed, s.out_at_peak, s.peak_out, (unsigned long)s.ms);
  master.print(0, 0, "%-9s %3.0f%%     ", s.name, 100.0 * s.peak_speed / kTopSpeed);
  pros::delay(700);  // Let the robot settle before the next move
  return s;
}
}  // namespace

void odom_speed_test() {
  static pros::Task* logger = nullptr;
  if (logger == nullptr) logger = new pros::Task(speed_log_loop);

  chassis.odom_xyt_set(0_in, 0_in, 0_deg);

  // What the cap should be: at full speed the robot moves kTopSpeed * 0.01 in per 10 ms, and the D term
  // subtracts kD times that. So pure pursuit cruises at about kP * look_ahead / (127 + kD * that) of top speed.
  ez::PID::Constants c = chassis.pid_drive_constants_get();
  double look_ahead = chassis.odom_look_ahead_get();
  double predicted = fmin(100.0, 100.0 * c.kp * look_ahead / (127.0 + c.kd * kTopSpeed * 0.01));
  printf("\n#### Odom speed test: kP %.2f  kD %.2f  look-ahead %.1f in  dlead %.3f\n", c.kp, c.kd, look_ahead,
         chassis.odom_boomerang_dlead_get());
  printf("#### Predicted pure pursuit cruise: about %.0f%% of free speed (%.1f in/s)\n", predicted,
         predicted / 100.0 * kTopSpeed);

  SpeedStats results[6];
  results[0] = speed_test_move("drive fwd", [] { chassis.pid_drive_set(42_in, DRIVE_SPEED); });
  results[1] = speed_test_move("drive rev", [] { chassis.pid_drive_set(-42_in, DRIVE_SPEED); });
  results[2] = speed_test_move("pp fwd", [] { chassis.pid_odom_set(42_in, DRIVE_SPEED); });
  results[3] = speed_test_move("pp rev", [] { chassis.pid_odom_set(-42_in, DRIVE_SPEED); });
  results[4] = speed_test_move("boom fwd", [] {
    chassis.odom_xyt_set(0_in, 0_in, 0_deg);  // Re-zero so the end angle points straight down the line
    chassis.pid_odom_set({{0_in, 48_in, 0_deg}, fwd, DRIVE_SPEED});
  });
  results[5] = speed_test_move("boom rev", [] { chassis.pid_odom_set({{0_in, 0_in, 0_deg}, rev, DRIVE_SPEED}); });

  printf("\n#### Summary (kP %.2f kD %.2f look-ahead %.1f, predicted pp %.0f%%)\n", c.kp, c.kd, look_ahead, predicted);
  printf("move       top in/s  %%free  out@top  max out  time ms\n");
  for (const SpeedStats& s : results)
    printf("%-9s  %8.1f  %5.0f  %7.1f  %7.1f  %7lu\n", s.name, s.peak_speed, 100.0 * s.peak_speed / kTopSpeed,
           s.out_at_peak, s.peak_out, (unsigned long)s.ms);

  // Controller: top speed % for each kind, forward / reverse
  auto pct = [](const SpeedStats& s) { return 100.0 * s.peak_speed / kTopSpeed; };
  master.print(0, 0, "drive %3.0f/%3.0f%%    ", pct(results[0]), pct(results[1]));
  pros::delay(60);
  master.print(1, 0, "pp    %3.0f/%3.0f%%    ", pct(results[2]), pct(results[3]));
  pros::delay(60);
  master.print(2, 0, "boom  %3.0f/%3.0f%%    ", pct(results[4]), pct(results[5]));
}

///
// Distance sensor set-up
///

// Where the robot sits for distance_sensor_check(), measured on the field: inches from the bottom-left corner
// (audience side) to the tracking center, heading clockwise from facing the far wall.  Within a few inches of the walls
// works best, the sensors are most accurate close up.  At 270 the left sensor faces the audience wall.
// 12 in from the audience wall is about where skills() does its resets, so the sensor reads the same ~11 in here.
// 30 in from the left wall keeps the beam on bare wall, between the loader and the wall pins.
const wallreset::Pose DIST_CHECK_POSE = {30, 12, 270};

// Put the robot at DIST_CHECK_POSE and run this.  Every second it prints what each sensor reads against what it
// should read from there (terminal and controller).  A sensor whose x/y number isn't close to 0 has its mount in
// subsystems.hpp off by about that much along its beam: fix forward/right until it reads ~0.  Turn the robot by hand
// (keep the tracking center on the spot) to check the readings stay right off square too.
void distance_sensor_check() {
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);
  dist_reset.start_set(DIST_CHECK_POSE);
  const char* names = "FBLR";
  for (int k = 0; k < 60; k++) {
    printf("--- distance check %d\n", k);
    // max_correction is opened right up so a badly measured mount still shows its error rather than being rejected
    DistanceReset::Report r = dist_reset.check({.max_correction = 100});
    for (int line = 0; line < 2; line++) {
      char text[2][10];
      for (int j = 0; j < 2; j++) {
        int i = line * 2 + j;
        const DistanceReset::Reading& s = r.sensors[i];
        if (std::isnan(s.reading))
          snprintf(text[j], sizeof text[j], "%c --    ", names[i]);
        else
          snprintf(text[j], sizeof text[j], "%c%c%+5.1f", names[i], wallreset::corrects_x(s.wall) ? 'x' : 'y', s.correction);
      }
      master.print(line, 0, "%s %s   ", text[0], text[1]);
      pros::delay(60);  // The controller drops lines sent closer together than about 50 ms
    }
    pros::delay(800);
  }
}

// Tests the left sensor's resets on the move.  Start at DIST_CHECK_POSE, and take the cup and
// yellow pin near that corner (23, 23) off the field: the robot turns through that spot.
//  1. Mount: compares the reading with the measured pose.  Off by more than 0.75 in, it shows what to add to the left
//     mount's right value in subsystems.hpp and stops there.
//  2. Fake drift: shifts odom 2 in sideways, resets, and checks that odom comes back.
//  3. Laps: drives 8 in forward, turns away and back, backs up to the start and resets, 4 times.  Shows how far each reset moved odom.
// At the end the tracking center should still be 12 in from the audience wall: check it with a tape measure.
void distance_reset_test() {
  const double MOUNT_LIMIT = 0.75, FAKE_DRIFT = 2.0;  // together under max_correction (3), or the reset gets rejected
  const int LAPS = 4;
  // Odom starts at 0 facing the left wall, so odom x is the distance off the audience wall, measured from the start
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);
  dist_reset.start_set(DIST_CHECK_POSE);
  master.clear();
  pros::delay(60);  // The controller drops lines sent closer together than about 50 ms

  printf("\n#### Distance reset test\n");
  DistanceReset::Reading left = dist_reset.check({.samples = 10, .max_correction = 100}).sensors[DistanceReset::LEFT];
  if (std::isnan(left.reading)) {
    printf("FAIL: no reading, %s\n", left.why.c_str());
    master.print(0, 0, "No reading");
    return;
  }
  if (std::fabs(left.correction) > MOUNT_LIMIT) {
    printf("STOP: add %+.2f to the left mount's right value in subsystems.hpp, then run this again\n", left.correction);
    master.print(0, 0, "right: %+.2f", left.correction);
    return;
  }
  printf("1. mount: off by %+.2f in, OK\n", left.correction);
  master.print(0, 0, "mount %+.2f ok", left.correction);
  pros::delay(60);

  chassis.odom_xy_set(FAKE_DRIFT, 0);
  bool fixed = dist_reset.reset_left().y_fixed;
  double leftover = chassis.odom_x_get();
  bool pass = fixed && std::fabs(leftover) < 1.0;
  printf("2. fake drift: %.1f in before the reset, %+.2f after, %s\n", FAKE_DRIFT, leftover, pass ? "OK" : "FAIL");
  master.print(1, 0, "reset %+.2f %s", leftover, pass ? "ok" : "FAIL");
  if (!pass) return;

  double total = 0;
  int missed = 0;
  for (int lap = 1; lap <= LAPS; lap++) {
    chassis.pid_odom_set({{0_in, 8_in}, fwd, DRIVE_SPEED});
    chassis.pid_wait();
    chassis.pid_turn_set(90_deg, TURN_SPEED);
    chassis.pid_wait();
    chassis.pid_turn_set(0_deg, TURN_SPEED);
    chassis.pid_wait();
    chassis.pid_odom_set({{0_in, 0_in}, rev, DRIVE_SPEED});
    chassis.pid_wait();
    chassis.pid_turn_set(0_deg, TURN_SPEED);  // The odom move can finish a little off square
    chassis.pid_wait();

    DistanceReset::Report r = dist_reset.reset_left();
    if (r.y_fixed) {
      total += r.dy;
      printf("3. lap %d: odom moved %+.2f in\n", lap, r.dy);
      master.print(2, 0, "lap %d %+.2f    ", lap, r.dy);
    } else {
      missed++;
      printf("3. lap %d: no reset, %s\n", lap, r.sensors[DistanceReset::LEFT].why.c_str());
      master.print(2, 0, "lap %d no reset ", lap);
    }
    pros::delay(500);
  }
  printf("#### Done: %d of %d resets used, %+.2f in corrected in total.  Tape measure: %.1f in to the audience wall?\n",
         LAPS - missed, LAPS, total, DIST_CHECK_POSE.y + chassis.odom_x_get());
}
