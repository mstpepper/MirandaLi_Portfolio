#pragma once

#include "EZ-Template/api.hpp"
#include "api.h"
#include "PD.hpp"

#include <atomic>

// Highest target allowed. TODO: measure it - raise the lift by hand to just below the hard stop and use that "pos",
// so the lift never reaches the stop. Until then only the hard stop check below protects the chain.
const float CASCADE_MAX = 9999999;
inline float CASCADE_MIN = -100;  // set at startup in Cascade::initialize(); inline so every file shares one copy

// Degrees the target moves per opcontrol loop while a button is held. Tune for driver feel.
const float CASCADE_SPEED = 127;

// Gravity feedforward (millivolts): added to the PD output whenever the lift is off the bottom, so the PD
// only has to move the lift, not hold it up. Set it to the voltage that just holds the lift still.
// PLACEHOLDER - tune on the robot: raise the lift, let go, and watch "Casc target / pos" on the odom page
//   (line 7). Pos settles below target -> new KG = KG + 50 * (target - pos). Above it -> same formula (it comes out lower).
//   If the lift drifts up on its own, KG is too high.
const float CASCADE_KG = 1500;

const float CASCADE_SETTLE_ERROR = 10;  // degrees
const int CASCADE_SETTLE_LOOPS = 5;     // consecutive 10ms loops within settle error

const float CASCADE_STALL_VELOCITY = 5;  // RPM, below this counts as "not moving"
// Backup for when CASCADE_KG is off: the lift can come to rest a little short of the target and never get
// inside CASCADE_SETTLE_ERROR. Once it has sat still this long it is as close as it will get, so waits end.
const int CASCADE_STOPPED_LOOPS = 15;    // consecutive 10ms loops (150ms) not moving
const int CASCADE_WAIT_TIMEOUT_MS = 2000;    // default safety timeout for waitUntilTarget()
// Time limits for scoreAt(), so a lift that doesn't quite settle can't hold up the run. It moves on early if the lift gets there first.
const int CASCADE_LOWER_TIMEOUT_MS = 600;    // lowering the pin onto the stack. Raise it if the claw lets go while the pin is still too high
const int CASCADE_CLEAR_TIMEOUT_MS = 200;    // lifting the open claw off. Raise it if backing away drags the pin

// Hard stop check: pushing up hard but barely climbing means the lift hit the top (or is jammed), so it gives up and
// holds just below there. Uses distance climbed, not velocity, because a skipping chain lets the motors jerk forward.
const float CASCADE_JAM_VOLTAGE = 6000;   // millivolts, only counts while pushing up at least this hard
const float CASCADE_JAM_MIN_CLIMB = 25;   // degrees it has to climb in each window. Raise if the chain still snaps, lower if it quits early
const int CASCADE_JAM_LOOPS = 15;         // window length in 10ms loops (150ms)
const float CASCADE_JAM_BACKOFF = 30;     // degrees below the stop to hold at, so it does not keep pressing on it

// Auton scoring heights (motor degrees) where the claw lets go of the pin, indexed by
// which pin in the goal's stack is being scored (ONE = empty goal, TWO = one pin already there...).
// Each level is one pin + cup taller (~6.5 in), so the gaps between these should come out about equal.
// PLACEHOLDERS - tune on the robot: drive the lift to each stack by hand and read "pos" off line 7 of the brain's blank odom page.
const float CASCADE_SCORE_HEIGHTS[] = {
    0,     // ONE
    550,   // TWO
    900,   // THREE
    1300,  // FOUR
    2000,  // FIVE
    2800, // SIX
};
// Degrees above the release height the lift carries the pin at on the way in, so it can
// drop down onto the stack. Has to lift the pin's bottom over the pin already on the stack (~3.25 in).
const float CASCADE_SCORE_CLEARANCE = 600;
const int CASCADE_RELEASE_DELAY_MS = 150;  // time for the clamp to open before the robot backs away
// Degrees the lift rises after the claw lets go, so the open claw is clear of the stack when the robot backs away.
// PLACEHOLDER - tune on the robot: just enough that backing away does not drag the pin that was scored.
const float CASCADE_RELEASE_LIFT = 100;

// Bottom handling: the startup tare isn't always the true bottom
const float CASCADE_BOTTOM_ZONE = -100;          // degrees, below this with target at the bottom the lift just rests on the hard stop
const float CASCADE_BOTTOM_REZERO_ERROR = 2;   // degrees below zero before the bottom is re-learned
const int CASCADE_BOTTOM_STALL_LOOPS = 10;     // consecutive 10ms loops (100ms) at rest before re-zeroing

class Cascade {
    private:
        int settledLoops = 0;
        int stoppedLoops = 0;
        int bottomStallLoops = 0;
        int jamLoops = 0;         // loops into the current hard stop window
        float jamStartPos = 0;    // where the lift was when that window started
        std::atomic<bool> hitTop{false};  // gave up going up; cleared by the next setTarget()
        pros::Task* updateTask = nullptr;

        std::atomic<bool> driverControl{false};

        // Set by setTarget(), picked up by the cascade task, which then decides liftCommanded itself
        std::atomic<bool> newCommand{false};
        // Only touched by the cascade task. True after the lift is told to go up, until it gets there or stops
        // moving. The toggle motor only helps while this is set, so pushing the lift down while it holds
        // position never makes the toggle motor fight back.
        bool liftCommanded = false;

        PD armPD{100, 50};

        public:
            enum LiftHeight {
                ONE,
                TWO,
                THREE,
                FOUR,
                FIVE,
                SIX,
                ONE_ALLIANCE
            };

            float target = 0;
            float targetVoltage = 0;

            void initialize();
            void shutdown();
            void opcontrol(pros::Controller& controller);
            void setTarget(float t);
            void addToTarget(float i);
            void waitUntilTarget(int timeout = CASCADE_WAIT_TIMEOUT_MS);
            void prepareScore(LiftHeight h);
            void scoreAt(LiftHeight h);
            void startAuton();

            float getTarget() const;
            float getAverageMotorPosition();
            bool atTarget() const;
            float getLiftHeight(LiftHeight height) const;
            void applyOutput(float output, float error);
            bool jammedGoingUp(float currentPos);
};
