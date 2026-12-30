#pragma once

#include "cascade.hpp"
#include "EZ-Template/api.hpp"
#include "api.h"

// Time for the clamp to close on a pin before the lift starts raising it
const int CLAW_GRAB_DELAY_MS = 150;

class Claw {
    public:
        void finishScoring(Cascade& cascade);
        // true spins the claw outward (open), false spins it inward (closed)
        void setClamp(bool open);
        // Leaves the claw motor off (no inward spin) until the next setClamp() call
        void stop();
        bool isOpen() const { return clawOpen; }
        void opcontrol(pros::Controller& controller);
        int clawCloseVelocity = 127;
        int clawOpenVelocity = 127;

    private:
        bool clawOpen = false;
        bool boolSpinForward = true;  // Y toggles the inward (closing) spin on and off
};
