#pragma once

#include "api.h"

#include <atomic>

// Toggle motor (port 7). It is on a ratchet: backward runs the toggles, forward goes through the ratchet
// and helps lift the cascade. Only the cascade writes to the motor (in update()), so the toggles and
// lift assist can never fight over it. spin()/stop() just ask for the toggles, from any task.
class Toggle {
    public:
        explicit Toggle(int port);

        void initialize();

        // Ask for the toggles to run at speed 1-127 (0 stops them). Toggles always win over lift assist.
        void spin(int speed = 127);
        void stop();

        // Called by the cascade every loop: runs the toggles if asked for, otherwise lift assist
        // (forward only, since backward would fire the toggles).
        void update(int assistMillivolts);

    private:
        pros::Motor motor;
        std::atomic<int> speed{0};
};
