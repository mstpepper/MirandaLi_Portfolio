#include "main.h"

void prepare_score(Cascade::LiftHeight level) {
  cascade.prepareScore(level);
}

void score(Cascade::LiftHeight level) {
  cascade.scoreAt(level);
}

// Blocking: call with the robot already at the loader point ({58.5, -4.1} facing 180) and the claw open,
// the way right_three_pin() ends. Grabs the pin, backs 20 in out and faces 0.
void matchload() {
  claw.setClamp(false);
  chassis.pid_drive_set(5_in, DRIVE_SPEED);
  chassis.pid_wait();
  pros::delay(250);  // grab time; lower toward CLAW_GRAB_DELAY_MS (150) if pins still grab reliably
  leave_loader();
}

void leave_loader() {
  chassis.pid_drive_set(-10_in, DRIVE_SPEED);
  chassis.pid_wait_until(-2_in);
  cascade.setTarget(800);
  chassis.pid_wait_until(-6_in);
}

// Non-blocking: sends the lift back to the bottom. Call it once the claw is clear of the goal.
void lower_lift() {
  cascade.setTarget(CASCADE_MIN);
}

// Blocking: with the open claw over a pin on the ground, makes sure the lift is down, then grabs it
void pickup() {
  lower_lift();
  cascade.waitUntilTarget();

  claw.setClamp(false);
  pros::delay(CLAW_GRAB_DELAY_MS);
}

void back_intake() {

}

// Toggle motor runs backward to power the toggles (forward goes to the cascade through the ratchet)
void flip_toggle() {
  toggle.spin(127);
  pros::delay(385);
  toggle.stop();
}

void cascade_test_macro() {
  if (master.get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {
    cascade_motors.move(127);
  }
  else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_L2)) {
    cascade_motors.move(-127);
  }
  else
  {
    cascade_motors.move(0);
  }
}