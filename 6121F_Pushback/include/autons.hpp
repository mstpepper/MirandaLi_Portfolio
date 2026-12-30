#pragma once

#include "EZ-Template/drive/drive.hpp"

extern Drive chassis;

void default_constants();
void null_constants();
void skills();
void longgoal(bool right, bool elims, bool wing);
void kevins_fabulous_goaling_goal(bool right);
void test_intake();
void move_2_in();
void long_and_middle_goal(bool right);
void left_soloawp();
void four_ball_swing(bool right);
void two_goal(bool wing);
void right_soloawp();
void swing_example();
void jacksons_needy_auton();
void right_7_ball_wing();
void timedDriveTest();
void move_forward();
void angled_4ball_NO_MATCHLOAD(bool elims, bool wing);
void four_ball(bool right);
void long_low_middle(bool right);
void left_four_ball();
void skills2();
void right_four_ball_matchload();
void left_longgoal(bool right, bool elims, bool wing);
void park_skills();
void faiz();
void angled_longgoal(bool elims, bool wing);
void angled_longgoal_left(bool elims, bool wing);
void longgoal_new_wing(bool right, bool elims, bool wing);
void odom_longgoal(bool right, bool elims, bool wing);
void odom_move_test();
void measure_offsets();
void new_sawp();
void driveforward();
void turn_test();
void turn_tune();
void drive_example();
void turn_example();
void two_goal_left_inverse();
void angled_longgoal_RIGHT_FOURBALL_NEW();
void angled_longgoal_LEFT_FOURBALL_NEW();
void Two_Goal_JTAP_Inverse();


// These are out of 127
const int DRIVE_SPEED = 127;
const int TURN_SPEED = 90;
const int SWING_SPEED = 127;