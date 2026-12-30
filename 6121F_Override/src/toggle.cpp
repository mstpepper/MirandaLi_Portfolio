#include "main.h"
#include "toggle.hpp"

Toggle::Toggle(int port) : motor(port) {}

void Toggle::initialize() {
  motor.set_brake_mode(MOTOR_BRAKE_COAST);  // coast so it never holds the ratchet against the cascade
}

void Toggle::spin(int speed) {
  this->speed = speed;
}

void Toggle::stop() {
  speed = 0;
}

void Toggle::update(int assistMillivolts) {
  int s = speed;
  motor.move(-s);
  if (s > 0) {
    motor.move(-s);
  } else {
    motor.move_voltage(std::clamp(assistMillivolts, 0, 12000));
  }
}
