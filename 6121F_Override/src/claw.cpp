#include "main.h"
#include "claw.hpp"

void Claw::setClamp(bool open) {
    clawOpen = open;
    if (open)
        clawMotor.move(-clawOpenVelocity);  // Opening always spins, whatever the Y toggle says
    else if (boolSpinForward)
        clawMotor.move(clawCloseVelocity);
    else
        clawMotor.move(0);  // Y turned the inward spin off: actually stop the motor
}

void Claw::stop() {
    clawOpen = false;
    clawMotor.move(0);
}

void Claw::finishScoring(Cascade& cascade) {
    this->setClamp(true);
    pros::delay(CASCADE_RELEASE_DELAY_MS);
}

void Claw::opcontrol(pros::Controller& controller) {
    // Y toggles the inward (closing) spin on and off. Checked first so a press takes effect this loop
    if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_Y)) {
        boolSpinForward = !boolSpinForward;
    }

    // Hold R2 to spin the claw open; let go and it spins closed again (or stops if Y turned that off)
    this->setClamp(controller.get_digital(pros::E_CONTROLLER_DIGITAL_R2));
}
