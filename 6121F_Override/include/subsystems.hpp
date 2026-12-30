#pragma once

#include "EZ-Template/api.hpp"
#include "api.h"
#include "cascade.hpp"
#include "claw.hpp"
#include "distance_reset.hpp"
#include "toggle.hpp"

extern Drive chassis;

const bool CASCADE_ENABLED = true;

// Your motors, sensors, etc. should go here.  Below are examples
inline pros::Motor clawMotor(15);  // Ratchet claw. TODO: set the real port (negative reverses it)
inline pros::MotorGroup cascade_motors( { 2, -6 } );
inline Cascade cascade{};
inline Claw claw{};
inline Toggle toggle(7);  // all toggle motor control goes through this, see toggle.hpp

// Distance sensor for resetting odom off the walls, see distance_reset.hpp.  Port 0 = not on the robot.
// Mounts go from the tracking center (the point odom reports) to the sensor's face:
//   {port, {right, forward, facing}}  inches, left and behind are negative.
// TODO: the left mount's -1 is an estimate.  Put the robot at DIST_CHECK_POSE (autons.cpp), run the "Distance reset test"
// auton, and add the number it shows to the -1.  Any error left in it goes straight into odom.
inline DistanceReset dist_reset({{
    {0, {0, 0, 0}},    // FRONT: not on the robot
    {0, {0, -2, 180}},  // BACK: 2 in behind the center.  TODO: set the port, resets are skipped while it's 0
    {3, {-3.5, 0, -90}},  // LEFT
    {0, {0, 0, 90}},   // RIGHT: not on the robot
}});
// inline pros::adi::DigitalIn limit_switch('A');


