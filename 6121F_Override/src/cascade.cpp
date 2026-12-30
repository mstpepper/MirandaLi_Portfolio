#include "main.h"
#include "cascade.hpp"

void Cascade::initialize() {
  // Lift must be resting at the bottom on startup
  cascade_motors.tare_position_all();
  CASCADE_MIN = getAverageMotorPosition();
  target = 0;
  armPD.reset();

  updateTask = new pros::Task([this]() {
    while (true) {
        if (driverControl || !CASCADE_ENABLED) {
            if (!driverControl) toggle.update(0);  // flip_toggle() in autons still needs this
            pros::delay(10);
            continue;
        }
        bool commanded = newCommand.exchange(false);
        float currentPos = getAverageMotorPosition();
        float error = target - currentPos;
        if (commanded) {
            liftCommanded = error > CASCADE_SETTLE_ERROR;
            settledLoops = 0;
            stoppedLoops = 0;
        }
        if (jammedGoingUp(currentPos)) {
            hitTop = true;
            target = std::max(currentPos - CASCADE_JAM_BACKOFF, CASCADE_MIN);
            error = target - currentPos;
            liftCommanded = false;
        }
        float output = armPD.update(error, currentPos);
        this->applyOutput(output, error);
        pros::delay(10);
    }
  });
}

bool Cascade::jammedGoingUp(float currentPos) {
  if (targetVoltage < CASCADE_JAM_VOLTAGE) {
    jamLoops = 0;
    return false;
  }
  if (jamLoops == 0) jamStartPos = currentPos;
  if (++jamLoops <= CASCADE_JAM_LOOPS) return false;

  jamLoops = 0;
  return currentPos - jamStartPos < CASCADE_JAM_MIN_CLIMB;
}

float Cascade::getLiftHeight(LiftHeight height) const {
  return CASCADE_SCORE_HEIGHTS[height];
}

// Non-blocking: sends the lift to the carry height for this stack level.
void Cascade::prepareScore(LiftHeight h) {
  setTarget(getLiftHeight(h) + CASCADE_SCORE_CLEARANCE);
}

// Blocking: with the robot lined up on the goal, lowers the pin onto the stack, lets go, then lifts the claw clear.
void Cascade::scoreAt(LiftHeight h) {
  if (!CASCADE_ENABLED) {
    pros::delay(700 - CASCADE_RELEASE_DELAY_MS);  // Stands in for the lift's scoring time, so the drive into the goal can finish
    claw.setClamp(true);
    pros::delay(CASCADE_RELEASE_DELAY_MS);
    return;
  }
  float releaseHeight = getLiftHeight(h);

  // Keeps the long timeout: lowering before the pin is above the stack would push it into the side of the stack.
  if (getAverageMotorPosition() < releaseHeight + CASCADE_SCORE_CLEARANCE - CASCADE_SETTLE_ERROR) {
    prepareScore(h);
    waitUntilTarget();
  }

  setTarget(releaseHeight);
  waitUntilTarget(CASCADE_LOWER_TIMEOUT_MS);

  claw.setClamp(true);

  setTarget(releaseHeight + CASCADE_RELEASE_LIFT);
  waitUntilTarget(CASCADE_CLEAR_TIMEOUT_MS);
}

void Cascade::setTarget(float t) {
  // Every call is a new command, even to the same target, so a retry (like scoreAt() calling prepareScore()
  // again) waits for the lift and gets lift assist again
  settledLoops = 0;
  stoppedLoops = 0;
  hitTop = false;
  this->target = std::clamp(t, CASCADE_MIN, CASCADE_MAX);
  newCommand = true;
}

void Cascade::waitUntilTarget(int timeout) {
  int elapsed = 0;
  while (!atTarget() && elapsed < timeout) {
    pros::delay(10);
    elapsed += 10;
  }
}

void Cascade::addToTarget(float increment) {
  this->setTarget(target + increment);
}

void Cascade::opcontrol(pros::Controller& controller) {
  driverControl = true;

  if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_L2)) {
    cascade_motors.move(127);
  } else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {
    cascade_motors.move(-127);
  } else {
    cascade_motors.move(0);
  }

  if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_B)) {
    if(getAverageMotorPosition() < 100) {
      cascade_motors.move(127);
    }
  }
}

void Cascade::startAuton() {
  cascade_motors.move(0);
  armPD.reset(getAverageMotorPosition());
  setTarget(getAverageMotorPosition());
  driverControl = false;
}

void Cascade::applyOutput(float output, float error) {
    float currentPos = target - error;
    float velocity = (cascade_motors.get_actual_velocity(0) + cascade_motors.get_actual_velocity(1)) / 2;

    // Resting at the bottom: the hard stop holds the lift, so never push up toward
    // an encoder zero that may be sitting above the real bottom.
    bool restingAtBottom = target <= CASCADE_MIN && currentPos < CASCADE_BOTTOM_ZONE;
    if (restingAtBottom) {
        output = std::min(output, 0.0f);
    } else {
        output += CASCADE_KG;
    }

    targetVoltage = std::clamp(output, -12000.0f, 12000.0f);
    cascade_motors.move_voltage(targetVoltage);

    // Ratchet: only forward reaches the cascade (backward would fire the toggles), so help lift only, never lower.
    // Only while the lift has been told to go up and is still climbing. Once it gets there or comes to rest, the command
    // is over and the cascade motors hold it alone - so pushing it down while it holds does not bring the toggle motor back.
    if (error <= CASCADE_SETTLE_ERROR || stoppedLoops >= CASCADE_STOPPED_LOOPS) {
        liftCommanded = false;
    }
    bool lifting = liftCommanded && targetVoltage > 0;

    if (restingAtBottom && currentPos < -CASCADE_BOTTOM_REZERO_ERROR && fabs(velocity) < CASCADE_STALL_VELOCITY) {
        bottomStallLoops++;
    } else {
        bottomStallLoops = 0;
    }

    if (bottomStallLoops >= CASCADE_BOTTOM_STALL_LOOPS) {
        cascade_motors.tare_position_all();
        armPD.reset(0);
        bottomStallLoops = 0;
        error = target;
        currentPos = 0;
    }

    // Sitting still on the hard stop counts as settled even if the encoder reads a bit above zero
    bool settledAtBottom = restingAtBottom && fabs(velocity) < CASCADE_STALL_VELOCITY;

    if (fabs(error) < CASCADE_SETTLE_ERROR || settledAtBottom) {
        settledLoops++;
    } else {
        settledLoops = 0;
    }

    if (fabs(velocity) < CASCADE_STALL_VELOCITY) {
        stoppedLoops++;
    } else {
        stoppedLoops = 0;
    }
}

void Cascade::shutdown() {
  if (updateTask != nullptr) {
    updateTask->remove();
    delete updateTask;
    updateTask = nullptr;
  }
  cascade_motors.move_voltage(0);
  toggle.stop();
  toggle.update(0);
}

float Cascade::getAverageMotorPosition()
{
    return (cascade_motors.get_position(0) + cascade_motors.get_position(1)) / 2;
}

float Cascade::getTarget() const {
  return target;
}

bool Cascade::atTarget() const {
  return settledLoops >= CASCADE_SETTLE_LOOPS || stoppedLoops >= CASCADE_STOPPED_LOOPS;
}
