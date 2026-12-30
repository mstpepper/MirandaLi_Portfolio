#include "main.h"

#include <optional>
#include <type_traits>

#include "distanceReset.hpp"
#include "pros/adi.hpp"
#define DIGITAL_SENSOR_PORT_F 'F'
#define DIGITAL_SENSOR_PORT_A 'A'
#define DIGITAL_SENSOR_PORT_C 'C'
#define DIGITAL_SENSOR_PORT_D 'D'
#define DIGITAL_SENSOR_PORT_B 'B'
#define DIGITAL_SENSOR_PORT_G 'G'
#define DIGITAL_SENSOR_PORT_H 'H'

// ez::tracking_wheel horrizontal_tracking_wheel(17, 2);

// Arvin approves of the following code

#define OPTICAL_PORT 2
pros::MotorGroup intake3({-8});
pros::MotorGroup intake2({-7});
pros::MotorGroup intake({6});
pros::Optical optical_sensor(OPTICAL_PORT);
pros::ADIDigitalOut mid_descore(DIGITAL_SENSOR_PORT_D);
pros::ADIDigitalOut tounge(DIGITAL_SENSOR_PORT_G);
ez::Piston wing(DIGITAL_SENSOR_PORT_A);
ez::Piston wing_2(DIGITAL_SENSOR_PORT_B);
ez::Piston ball_lock(DIGITAL_SENSOR_PORT_H);

pros::c::optical_rgb_s_t rgb_value;
// ez::tracking_wheel horiz_tracker(8, 2.0, 4.0);  // This tracking wheel is perpendicular to the drive wheels
// ez::tracking_wheel vert_tracker(-9, 2.0, 4.0);  // This tracking wheel is parallel to the drive wheels
#include <fstream>
#include <iostream>
using namespace std;

/////
// For installation, upgrading, documentations, and tutorials, check out our website!
// https://ez-robotics.github.io/EZ-Template/
/////

// Chassis constructor
ez::Drive chassis(
    // These are your drive motors, the first motor is used for sensing!
    {-18, 17, -20},  // Left Chassis Ports (negative port will reverse it!)
    {11, -12, 13},   // Right Chassis Ports (negative port will reverse it!)

    15,    // IMU Port
    3.25,  // Wheel Diameter (Remember, 4" wheels without screw holes are actually 4.125!)
    450);  // Wheel RPM

bool intake_started = false;

void set_intake(int speed) {
  /*// Small threshold: treat near-zero velocity as not moving
  const double vel_epsilon = 3.0;

  // Read velocity once
  const double vel = intake.get_actual_velocity();

  // Update started flag
  if (speed > 50) {
    intake_started = true;
  } else if (speed == 0) {
    intake_started = false;
  }

  // If reverse or stop, obey command (no anti-jam)
  if (speed <= 0) {
    intake.move(speed);
    return;
  }

  // Command forward
  intake.move(speed);

  // If we just started moving and velocity is below epsilon,
  // briefly wait to allow spin-up before declaring a jam.
  // This avoids anti-jam triggering on normal startup.
  if (intake_started && vel <= vel_epsilon) {
    pros::delay(80);  // short spin-up window
    const double vel2 = intake.get_actual_velocity();

    // Only anti-jam if still effectively not moving after the debounce
    if (vel2 <= vel_epsilon) {
      intake.move(-127);
      pros::delay(100);

      intake.move(0);
      pros::delay(60);

      // Resume forward
      intake.move(speed);
    }
  }*/

  intake.move(speed);

  /*if (speed < 0)
  {
    intake.move(speed);
    return;
  }


  int direction = 1;
  intake.move(speed * direction);
  pros::delay(100);

  int amt_jam = 0;
  for (int i = 0; i < 100; ++i) {
    if (direction == 1) {
      if (intake.get_power() <= 0)
        amt_jam++;
      else
        amt_jam = 0;
    } else {
      if (intake.get_power() >= 0)
        amt_jam++;
      else
        amt_jam = 0;
    }

    if (amt_jam >= 50) {
      // it is jammed, reverse intake and set to reverse
      direction = -1;
      intake.move(direction * speed);
      amt_jam = 0;
      i = 0;
    }

    pros::delay(1);
  }*/
}

void set_intake2(int speed) {
  // Normal forward command
  intake2.move(speed);
}

void set_intake3(int speed) {
  // Normal forward command
  intake3.move(speed);
}

void set_lift(bool value) {
  // lift.set_value(value);
}

/*void setState(State state){
  switch(state){
    case SCORING:
      triple1.set_value(false);
      triple2.set_value(false);
      break;
    case BALL_LOCK:
      triple1.set_value(true);
      triple2.set_value(false);
      break;
      case MID_GOAL:
        triple1.set_value(true);
        triple2.set_value(true);
        break;
  }
}*/

void set_mid_score(bool value) {
  // mid_score.set_value(value);
}

void set_mid_descore(bool value) {
  mid_descore.set_value(value);
}

void set_ball_lock(bool value) {
  ball_lock.set(value);
}

void set_tounge(bool value) {
  tounge.set_value(value);
}

void set_wing(bool value) {
  wing.set(value);
}

void set_wing_2(bool value) {
  wing_2.set(value);
}

/**
 * Drive for a certain amount of time at a set speed.
 *  * \param speed
 *        Drive speed
 * \param length
 *        Delay length in milliseconds
 */
void drive_for(double speed, double length) {
  chassis.drive_set(speed, speed);
  pros::delay(length);
  chassis.drive_set(0, 0);
}

void drive_forward() {
  set_tounge(true);
  chassis.pid_drive_set(70_in, DRIVE_SPEED * 0.7);
}

void swing_test() {
  chassis.pid_swing_set(ez::LEFT_SWING, -140_deg + 180_deg, 127);
  chassis.pid_wait();
  chassis.pid_drive_set(12_in, DRIVE_SPEED * 0.8, true);
  pros::delay(500);

  set_intake(127);
  set_tounge(false);
  // pid versionƒ
  chassis.pid_turn_set(right ? 180_deg + 180_deg : -180_deg, TURN_SPEED);
  pros::delay(600);
  set_wing(false);
  chassis.pid_drive_set(-32.5_in, DRIVE_SPEED * 0.6, true);
  chassis.pid_wait_quick_chain();
}

/**
 * Runs initialization code. This occurs as soon as the program is started.
 *
 * All other competition modes are blocked by initialize; it is recommended
 * to keep execution time for this mode under a few seconds.
 */
void initialize() {
  // Print our branding over your terminal :D
  ez::ez_template_print();

  pros::delay(500);  // Stop the user from doing anything while legacy ports configure

  // Look at your horizontal tracking wheel and decide if it's in front of the midline of your robot or behind it
  //  - change `back` to `front` if the tracking wheel is in front of the midline
  //  - ignore this if you aren't using a horizontal tracker
  // chassis.odom_tracker_back_set(&horiz_tracker);
  // Look at your vertical tracking wheel and decide if it's to the left or right of the center of the robot
  //  - change `left` to `right` if the tracking wheel is to the right of the centerline
  //  - ignore this if you aren't using a vertical tracker
  // chassis.odom_tracker_left_set(&vert_tracker);

  // Configure your chassis controls
  chassis.opcontrol_curve_buttons_toggle(true);   // Enables modifying the controller curve with buttons on the joysticks
  chassis.opcontrol_drive_activebrake_set(0.0);   // Sets the active brake kP. We recommend ~2.  0 will disable.
  chassis.opcontrol_curve_default_set(0.0, 0.0);  // Defaults for curve. If using tank, only the first parameter is used. (Comment this line out if you have an SD card!)

  // Set the drive to your own constants from autons.cpp!
  default_constants();

  // These are already defaulted to these buttons, but you can change the left/right curve buttons here!
  // chassis.opcontrol_curve_buttons_left_set(pros::E_CONTROLLER_DIGITAL_LEFT, pros::E_CONTROLLER_DIGITAL_RIGHT);  // If using tank, only the left side is used.
  // chassis.opcontrol_curve_buttons_right_set(pros::E_CONTROLLER_DIGITAL_Y, pros::E_CONTROLLER_DIGITAL_A);

  // Autonomous Selector using LLEMU
  ez::as::auton_selector.autons_add({
      Auton("Angled longgoal RIGHT wing", [] { angled_longgoal(false, true); }),
      Auton("FOURBALL longgoal RIGHT wing", [] { angled_longgoal_RIGHT_FOURBALL_NEW(); }),
      
      Auton("two goal right", [] { long_low_middle(true); }),
      
      Auton("New SAWP", new_sawp),      
      Auton("Two Goal Left JTAP Inverse", Two_Goal_JTAP_Inverse),
      
      
      
      Auton("Angled longgoal LEFT wing", [] { angled_longgoal_left(false, true); }),
      Auton("two goal left INVERSE", [] { two_goal_left_inverse(); }),
      Auton("FOUR BALL LEFT NEW", [] { angled_longgoal_LEFT_FOURBALL_NEW(); }),
      
      Auton("Skills", [] { skills(); }),
      Auton("two goal left (OLD)", [] { two_goal(false); }),
      Auton("Angled 4 ball NO MATCHLOAD", [] { angled_4ball_NO_MATCHLOAD(false, true); }),
      Auton("park skills", park_skills),
      Auton("PID Turn Example", [] { turn_example(); }),
      Auton("PID Drive Example", [] { drive_example(); }),
      Auton("sad auto", move_2_in),
  });

  // Initialize chassis and auton selector
  chassis.initialize();
  ez::as::initialize();
  master.rumble(chassis.drive_imu_calibrated() ? "." : "---");
}

/**
 * Runs while the robot is in the disabled state of Field Management System or
 * the VEX Competition Switch, following either autonomous or opcontrol. When
 * the robot is enabled, this task will exit.
 */
void disabled() {
  // . . .
}

/**
 * Runs after initialize(), and before autonomous when connected to the Field
 * Management System or the VEX Competition Switch. This is intended for
 * competition-specific initialization routines, such as an autonomous selector
 * on the LCD.
 *
 * This task will exit when the robot is enabled and autonomous or opcontrol
 * starts.
 */
void competition_initialize() {
  // . . .
}

/**
 * Runs the user autonomous code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the autonomous
 * mode. Alternatively, this function may be called in initialize or opcontrol
 * for non-competition testing purposes.
 *
 * If the robot is disabled or communications is lost, the autonomous task
 * will be stopped. Re-enabling the robot will restart the task, not re-start it
 * from where it left off.
 */
void autonomous() {
  chassis.pid_targets_reset();                // Resets PID targets to 0
  chassis.drive_imu_reset();                  // Reset gyro position to 0
  chassis.drive_sensor_reset();               // Reset drive sensors to 0
  chassis.drive_brake_set(MOTOR_BRAKE_HOLD);  // Set motors to hold.  This helps autonomous consistency

  /*
  Odometry and Pure Pursuit are not magic

  It is possible to get perfectly consistent results without tracking wheels,
  but it is also possible to have extremely inconsistent results without tracking wheels.
  When you don't use tracking wheels, you need to:
   - avoid wheel slip
   - avoid wheelies
   - avoid throwing momentum around (super harsh turns, like in the example below)
  You can do cool curved motions, but you have to give your robot the best chance
  to be consistent
  */

  ez::as::auton_selector.selected_auton_call();  // Calls selected auton from autonomous selector
}

/**
 * Simplifies printing tracker values to the brain screen
 */
void screen_print_tracker(ez::tracking_wheel* tracker, std::string name, int line) {
  std::string tracker_value = "", tracker_width = "";
  // Check if the tracker exists
  if (tracker != nullptr) {
    tracker_value = name + " tracker: " + util::to_string_with_precision(tracker->get());             // Make text for the tracker value
    tracker_width = "  width: " + util::to_string_with_precision(tracker->distance_to_center_get());  // Make text for the distance to center
  }
  ez::screen_print(tracker_value + tracker_width, line);  // Print final tracker text
}

/**
 * Ez screen task
 * Adding new pages here will let you view them during user control or autonomous
 * and will help you debug problems you're having
 */
void ez_screen_task() {
  while (true) {
    // Only run this when not connected to a competition switch
    if (!pros::competition::is_connected()) {
      // Blank page for odom debugging
      if (chassis.odom_enabled() && !chassis.pid_tuner_enabled()) {
        // If we're on the first blank page...
        if (ez::as::page_blank_is_on(0)) {
          // Display X, Y, and Theta
          ez::screen_print("x: " + util::to_string_with_precision(chassis.odom_x_get()) +
                               "\ny: " + util::to_string_with_precision(chassis.odom_y_get()) +
                               "\na: " + util::to_string_with_precision(chassis.odom_theta_get()),
                           1);  // Don't override the top Page line

          // Display all trackers that are being used
          screen_print_tracker(chassis.odom_tracker_left, "l", 4);
          screen_print_tracker(chassis.odom_tracker_right, "r", 5);
          screen_print_tracker(chassis.odom_tracker_back, "b", 6);
          screen_print_tracker(chassis.odom_tracker_front, "f", 7);
        }
      }
    }

    // Remove all blank pages when connected to a comp switch
    else {
      if (ez::as::page_blank_amount() > 0)
        ez::as::page_blank_remove_all();
    }

    pros::delay(ez::util::DELAY_TIME);
  }
}
pros::Task ezScreenTask(ez_screen_task);

/**
 * Runs the operator control code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the operator
 * control mode.
 *
 * If no competition control is connected, this function will run immediately
 * following initialize().
 *
 * If the robot is disabled or communications is lost, the
 * operator control task will be stopped. Re-enabling the robot will restart the
 * task, not resume it from where it left off.
 */
// void opcontrol() {
//   // This is preference to what you like to drive on
//   pros::motor_brake_mode_e_t driver_preference_brake = MOTOR_BRAKE_COAST;
//   chassis.drive_brake_set(driver_preference_brake);

//   bool lift_State = false;
//   bool is_Button_Pressed = false;

//   bool toungeState = false;
//   bool toungeButtonPressed = false;

//   bool wingState = false;
//   bool wingButtonPressed = false;
//   bool intake_jammed = false;
//   bool r1PressedLast = false;
//   while (true) {
//     // PID Tuner
//     // After you find values that you're happy with, you'll have to set them in auton.cpp
//     if (true) {
//       // Enable / Disable PID Tuner
//       //  When enabled:
//       //  * use A and Y to increment / decrement the constants
//       //  * use the arrow keys to navigate the constants
//       if (master.get_digital_new_press(DIGITAL_X)) {
//         chassis.pid_tuner_toggle();
//       }
//       // Trigger the selected autonomous routine
//       if (master.get_digital(DIGITAL_B) && master.get_digital(DIGITAL_UP)) {
//         autonomous();
//       }

//       chassis.pid_tuner_iterate();  // Allow PID Tuner to iterate
//     }

//     // bool toggle_Button = master.get_digital(pros::E_CONTROLLER_DIGITAL_UP);

//     // if (toggle_Button && !is_Button_Pressed) {
//     //   lift_State = !lift_State;
//     //   set_lift(lift_State);
//     //   is_Button_Pressed = true;
//     // } else if (!toggle_Button) {
//     //   is_Button_Pressed = false;
//     // }

//     bool toggleButton2 = master.get_digital(pros::E_CONTROLLER_DIGITAL_A) || master.get_digital(pros::E_CONTROLLER_DIGITAL_B);

//     if (toggleButton2 && !toungeButtonPressed) {
//       toungeState = !toungeState;
//       tounge.set_value(toungeState);
//       toungeButtonPressed = true;
//     } else if (!toggleButton2) {
//       toungeButtonPressed = false;
//     }

//     if (master.get_digital(pros::E_CONTROLLER_DIGITAL_X)) {
//       // distReset();
//     }

//     // bool toggle_Button3 = master.get_digital(pros::E_CONTROLLER_DIGITAL_L2);

//     // if (toggle_Button3 && !wingButtonPressed) {
//     //   wingState = !wingState;
//     //   wing.set_value(wingState);
//     //   wingButtonPressed = true;
//     // } else if (!toggle_Button3) {
//     //   wingButtonPressed = false;
//     // }
//     if (master.get_digital(pros::E_CONTROLLER_DIGITAL_L2)) {
//       set_wing(false);
//     } else {
//       set_wing(true);
//     }

//     if (master.get_digital(pros::E_CONTROLLER_DIGITAL_DOWN)) {
//       set_mid_score(true);
//       set_intake(100);
//       set_intake2(100);
//     } else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {
//       set_mid_score(false);
//       set_intake2(-127);
//       set_intake(-127);
//     } else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_R1)) {
//       set_wing(true);
//       const auto vel = intake2.get_actual_velocity();
//       const auto vel2 = intake.get_actual_velocity();
//       if (vel > 0 && vel < 5) {
//         set_intake2(0);
//         set_intake(0);
//       }
//       if (vel2 > 0 && vel2 < 5) {
//         set_intake2(0);
//         set_intake(0);
//       }
//       else{
//         set_intake2(127);
//         set_intake(127);
//       }
//     } else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_R2)) {
//       set_wing(false);
//       set_intake2(127);
//       set_intake(127);
//     } else {
//       set_mid_score(false);
//       set_intake2(0);
//       set_intake(0);
//     }

//     chassis.opcontrol_curve_default_set(2.5);  // Curves the drive based on joystick input
//     chassis.opcontrol_tank();                  // Tank control
//     // chassis.opcontrol_arcade_standard(ez::SPLIT);  // Standard split arcade
//     // chassis.opcontrol_arcade_standard(ez::SINGLE);  // Standard single arcade
//     // chassis.opcontrol_arcade_flipped(ez::SPLIT);    // Flipped split arcade
//     // chassis.opcontrol_arcade_flipped(ez::SINGLE);   // Flipped single arcade

//     // pros::lcd::set_text(1, "Pos X " + std::to_string(chassis.odom_x_get()));
//     // pros::lcd::set_text(2, "Pos Y " + std::to_string(chassis.odom_y_get()));

//     /*double heatAverageLeft = 0;
//     double heatAverageRight = 0;

//     for (pros::Motor motor : chassis.left_motors) {
//       heatAverageLeft += motor.get_temperature();
//     }

//     for (pros::Motor motor : chassis.right_motors) {
//       heatAverageRight += motor.get_temperature();
//     }

//     heatAverageLeft /= chassis.left_motors.size();

//     pros::lcd::set_text(0, "Motor temp left: " + std::to_string(heatAverageLeft));

//     heatAverageRight /= chassis.right_motors.size();
//     pros::lcd::set_text(1, "Motor temp right: " + std::to_string(heatAverageRight));*/

//     pros::delay(ez::util::DELAY_TIME);  // This is used for timer calculations!  Keep this ez::util::DELAY_TIME
//   }

enum class MidGoalState { IDLE,
                          REWINDING,
                          SCORING };
MidGoalState midGoalState = MidGoalState::IDLE;
uint32_t rewindStartTime = 0;

void score_mid_goal_auto(float scoringIntakeSpeed, float middleIntakeSpeed) {
  // Score mid goal
  set_intake(-127);
  set_intake2(-127);
  set_intake3(-127);
  pros::delay(150);
  set_ball_lock(true);
  set_intake3(middleIntakeSpeed);
  set_intake(127);
  set_intake2(scoringIntakeSpeed);
}

void score_mid_goal_tick() {
  switch (midGoalState) {
    case MidGoalState::IDLE:
      // Start rewind
      set_intake(-127);
      set_intake2(-127);
      set_intake3(-127);
      set_wing(false);
      rewindStartTime = pros::millis();
      midGoalState = MidGoalState::REWINDING;
      break;

    case MidGoalState::REWINDING:
      if (pros::millis() - rewindStartTime >= 150) {
        // Rewind done, switch to scoring
        set_intake(127);
        set_intake2(-127);
        set_intake3(127);
        midGoalState = MidGoalState::SCORING;
      }
      break;

    case MidGoalState::SCORING:
      // Just keep scoring intakes running
      set_intake(127);
      set_intake2(-127);
      set_intake3(127);
      break;
  }
}

void opcontrol() {
  chassis.drive_brake_set(MOTOR_BRAKE_COAST);

  bool intake_jammed = false;
  bool r1_last = false;

  bool toungeState = false;
  bool toungeButtonPressed = false;

  bool midState = false;
  bool midButtonPressed = false;

  bool midDescoreState = false;
  bool midDescoreButtonPressed = false;

  auto holdingRTwo = false;
  auto holdingLTwo = false;

  std::optional<pros::controller_digital_e_t> lastPressedWingButton = std::nullopt;

  // autonomous();

  while (true) {
    pros::lcd::set_text(0, "Motor temp left: " + std::to_string(chassis.odom_theta_get()));

    // ---------------- DRIVE ----------------
    chassis.opcontrol_curve_default_set(2.5);
    chassis.opcontrol_tank();
    // chassis.opcontrol_arcade_standard(ez::SPLIT);
    // intake.set_brake_mode(MOTOR_BRAKE_HOLD);
    // intake2.set_brake_mode(MOTOR_BRAKE_HOLD);
    // intake3.set_brake_mode(MOTOR_BRAKE_HOLD);

    // ---------------- PID TUNER ----------------
    if (master.get_digital_new_press(DIGITAL_X)) {
      chassis.pid_tuner_toggle();
    }

    chassis.pid_tuner_iterate();

    if (master.get_digital(DIGITAL_B) && master.get_digital(DIGITAL_UP)) {
      autonomous();
    }

    // ---------------- TOUNGE TOGGLE ----------------
    bool toggleButton = master.get_digital(pros::E_CONTROLLER_DIGITAL_A) ||
                        master.get_digital(pros::E_CONTROLLER_DIGITAL_B);

    if (toggleButton && !toungeButtonPressed) {
      toungeState = !toungeState;
      set_tounge(toungeState);
      toungeButtonPressed = true;
    } else if (!toggleButton) {
      toungeButtonPressed = false;
    }

    // ---------------- MID SCORE TOGGLE ----------------
    /*bool midButton = master.get_digital(pros::E_CONTROLLER_DIGITAL_DOWN);

    if (midButton && !midButtonPressed) {
      midState = !midState;
      set_mid_score(midState);
      midButtonPressed = true;
    } else if (!midButton) {
      midButtonPressed = false;
    }*/

    // ---------------- WINGS ----------------
    bool l2 = master.get_digital(pros::E_CONTROLLER_DIGITAL_L2);
    bool r2 = master.get_digital(pros::E_CONTROLLER_DIGITAL_R2);

    bool l2_new = master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_L2);
    bool r2_new = master.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_R2);

    // Most recent press takes priority
    if (l2_new) {
      lastPressedWingButton = pros::E_CONTROLLER_DIGITAL_L2;
    } else if (r2_new) {
      lastPressedWingButton = pros::E_CONTROLLER_DIGITAL_R2;
    }

    // If the active button was released, clear it
    if (lastPressedWingButton.has_value() &&
        lastPressedWingButton.value() == pros::E_CONTROLLER_DIGITAL_L2 && !l2) {
      lastPressedWingButton = std::nullopt;
    } else if (lastPressedWingButton.has_value() &&
               lastPressedWingButton.value() == pros::E_CONTROLLER_DIGITAL_R2 && !r2) {
      lastPressedWingButton = std::nullopt;
    }

    // Only the active wing goes down, the other stays up
    bool wing1_down = lastPressedWingButton.has_value() &&
                      lastPressedWingButton.value() == pros::E_CONTROLLER_DIGITAL_L2;
    bool wing2_down = lastPressedWingButton.has_value() &&
                      lastPressedWingButton.value() == pros::E_CONTROLLER_DIGITAL_R2;

    if (!master.get_digital(pros::E_CONTROLLER_DIGITAL_RIGHT)) {
      set_wing(!wing1_down);    // false = down
      set_wing_2(!wing2_down);  // false = down
    }

    if (master.get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {
      set_ball_lock(true);
      set_intake(127);
      set_intake2(127);
      set_intake3(127);
    }

    else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_R1)) {
      set_ball_lock(false);
      set_intake(127);
      set_intake2(127);
      set_intake3(127);
    }

    else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_RIGHT)) {
      score_mid_goal_tick();
      set_ball_lock(true);
      set_wing(true);
      set_wing_2(true);
    }

    else if (master.get_digital(pros::E_CONTROLLER_DIGITAL_DOWN)) {
      set_intake(-127);
      set_intake2(-127);
      set_intake3(-127);
    }

    else {
      set_ball_lock(false);
      set_intake(0);
      set_intake2(0);

      /*double desiredIntake2Speed = 60;
      double actualIntake2Speed = intake2.get_actual_velocity();
      bool isJammed = (abs(actualIntake2Speed) < 30);

      if (isJammed) {
        set_intake2(0);
        pros::delay(10);
      } else {
        set_intake2(desiredIntake2Speed);
      }*/

      set_intake3(0);
      midGoalState = MidGoalState::IDLE;
    }
    pros::delay(ez::util::DELAY_TIME);
  }
}
