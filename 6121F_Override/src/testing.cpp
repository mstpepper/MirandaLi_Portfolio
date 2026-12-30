#include "main.h"
#include <chrono>
#include <thread>

using namespace std::this_thread; // sleep_for, sleep_until
using namespace std::chrono; // nanoseconds, system_clock, seconds

// !!!ALWAYS START TESTS ON A SLOWER SPEED (<32)!!!
// unless you want to risk an exploding drivetrain
// test at max speed after confirming drivetrain works to find its max capabilities!
int SPEED = 64;

// straight line 2 tiles; test if motors spin evenly at speed, start at edge of tile to assess accuracy
void straight() {
    chassis.pid_drive_set(48, SPEED);
    chassis.pid_wait();
}

// robot moves in a square several times; tests turning and straight line accuracy
void square() {
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < 4; i++) {
            chassis.pid_drive_set(20, SPEED);
            chassis.pid_wait();
            chassis.pid_turn_set(90, SPEED);
            chassis.pid_wait();
        }
    }
}

// moves the robot forward at top speed for 20 seconds
// fix a scale behind the robot to test drive train pulling power
// similarly fix a scale in front of the robot to test pushing power
void forward() {
    chassis.drive_set(127, SPEED);
    sleep_for(20s);
    chassis.drive_set(0, 0);
}

// rotates the robot a small angle many times in a full circle; if there's an inaccuracy it'll stack up and we can catch it
void rotate() {
    for (int i = 0; i < 36; i++) {
        chassis.pid_turn_set(10, SPEED);
        chassis.pid_wait();
    }
}