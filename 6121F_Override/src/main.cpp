#include "main.h"

/////
// For installation, upgrading, documentations, and tutorials, check out our website!
// https://ez-robotics.github.io/EZ-Template/
/////

// Chassis constructor
ez::Drive chassis(
    // These are your drive motors, the first motor is used for sensing!
    
    {-12, -20, -8}, // Left Chassis Ports (negative port will reverse it!)
    {19, 11, 9},    // Right Chassis Ports (negative port will reverse it!)

    10,     // IMU Port
    2.75,  // Wheel Diameter (Remember, 4" wheels without screw holes are actually 4.125!)
    450);  // Wheel RPM = cartridge * (motor gear / wheel gear)

// Uncomment the trackers you're using here!
// - `8` and `9` are smart ports (making these negative will reverse the sensor)
//  - you should get positive values on the encoders going FORWARD and RIGHT
// - `2.75` is the wheel diameter
// - `4.0` is the distance from the center of the wheel to the center of the robot
ez::tracking_wheel horiz_tracker(1, 2, 3.97);  // This tracking wheel is perpendicular to the drive wheels
ez::tracking_wheel vert_tracker(18, 2, 0.02);  // This tracking wheel is parallel to the drive wheels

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
  // This wheel is in front, but EZ 3.2.2 needs `back` here: github.com/EZ-Robotics/EZ-Template/issues/552
  chassis.odom_tracker_back_set(&horiz_tracker);
  // Look at your vertical tracking wheel and decide if it's to the left or right of the center of the robot
  //  - change `left` to `right` if the tracking wheel is to the right of the centerline
  //  - ignore this if you aren't using a vertical tracker
  chassis.odom_tracker_left_set(&vert_tracker);

  cascade.initialize();
  cascade_motors.set_brake_mode_all(MOTOR_BRAKE_HOLD);
  toggle.initialize();

  // Configure your chassis controls
  chassis.opcontrol_curve_buttons_toggle(false);  // Off: the curve buttons (LEFT/RIGHT/Y/A) clash with reverse intake and claw
  chassis.opcontrol_drive_activebrake_set(0.0);   // Sets the active brake kP. We recommend ~2.  0 will disable.

  // Driver feel tuning - change these, rebuild, and test
  //  - curve: 0 = linear. Higher = softer near center (more fine control, but you have to push further). Try steps of 0.5, usually 0-5.
  //  - first number is the left stick (forward/back), second is the right stick (turning)
  chassis.opcontrol_curve_default_set(0.0, 0.0);
  //  - threshold: stick values (out of 127) below this are ignored. Lower = responds sooner, too low = drifts when you let go.
  chassis.opcontrol_joystick_threshold_set(5);

  // Set the drive to your own constants from autons.cpp!
  default_constants();

  // These are already defaulted to these buttons, but you can change the left/right curve buttons here!
  // chassis.opcontrol_curve_buttons_left_set(pros::E_CONTROLLER_DIGITAL_LEFT, pros::E_CONTROLLER_DIGITAL_RIGHT);  // If using tank, only the left side is used.
  // chassis.opcontrol_curve_buttons_right_set(pros::E_CONTROLLER_DIGITAL_Y, pros::E_CONTROLLER_DIGITAL_A);
  // Autonomous Selector using LLEMU
  ez::as::auton_selector.autons_add({
    {"skills", skills},
    {"Odom spin test", odom_spin_test},
    {"IMU scale test\n\nBy hand: 10 turns left, A, 10 right, A", imu_scale_test},

    {"kevins fabulous goaling goal", right_three_pin_no_wall},
    

    {"kevin's faring wallpin", kevins_faring_wallpin},

    {"PID Odom Test", pid_odom_test},
    {"Left thing", left_other_thing},
    
    {"Odom Speed Test", odom_speed_test},
    {"right three pin two goal", right_three_pin_two_goal},
    {"Left thing", left_other_thing},
    {"Distance sensor check", distance_sensor_check},
    {"Distance reset test", distance_reset_test},
    {"Odom straight test", odom_straight_test},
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
  chassis.odom_xyt_set(0_in, 0_in, 0_deg);    // Set the current position, you can start at a specific position with this
  chassis.drive_brake_set(MOTOR_BRAKE_HOLD);  // Set motors to hold.  This helps autonomous consistency
  cascade.startAuton();
  claw.stop();                                // Claw stays still until the first score opens it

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
void screen_print_tracker(ez::tracking_wheel *tracker, std::string name, int line) {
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
    // True while the odom debug page is showing, which already has the coordinates on it
    bool on_odom_page = false;

    // Only run this when not connected to a competition switch
    if (!pros::competition::is_connected()) {
      // Blank page for odom debugging
      if (chassis.odom_enabled() && !chassis.pid_tuner_enabled()) {
        // If we're on the first blank page...
        if (ez::as::page_blank_is_on(0)) {
          on_odom_page = true;
          // Display X, Y, and Theta
          ez::screen_print("x: " + util::to_string_with_precision(chassis.odom_x_get()) +
                               "\ny: " + util::to_string_with_precision(chassis.odom_y_get()) +
                               "\na: " + util::to_string_with_precision(chassis.odom_theta_get()),
                           1);  // Don't override the top Page line

          // Display all trackers that are being used
          screen_print_tracker(chassis.odom_tracker_left, "l", 4);
          screen_print_tracker(chassis.odom_tracker_right, "r", 5);
          screen_print_tracker(chassis.odom_tracker_back, "b", 6);
          // No front tracker on this robot, so line 7 shows the lift instead: where it was told to go vs where it is.
          // Use "pos" to tune CASCADE_SCORE_HEIGHTS (move the lift to each stack height and read it off),
          // and the gap between the two when holding still to tune CASCADE_KG.
          ez::screen_print("Casc target: " + util::to_string_with_precision(cascade.getTarget()) +
                               "  pos: " + util::to_string_with_precision(cascade.getAverageMotorPosition()),
                           7);
        }
      }
    }

    // Remove all blank pages when connected to a comp switch
    else if (ez::as::page_blank_amount() > 0) {
      ez::as::page_blank_remove_all();
    }

    // On every other page (auton selector included), keep the odom coordinates on the bottom line
    if (!on_odom_page && !chassis.pid_tuner_enabled()) {
      ez::screen_print("x: " + util::to_string_with_precision(chassis.odom_x_get()) +
                           "  y: " + util::to_string_with_precision(chassis.odom_y_get()) +
                           "  a: " + util::to_string_with_precision(chassis.odom_theta_get()),
                       7);
    }

    pros::delay(ez::util::DELAY_TIME);
  }
}
pros::Task ezScreenTask(ez_screen_task);

/**
 * Gives you some extras to run in your opcontrol:
 * - run your autonomous routine in opcontrol by pressing DOWN and B
 *   - to prevent this from accidentally happening at a competition, this
 *     is only enabled when you're not connected to competition control.
 * - gives you a GUI to change your PID values live by pressing X
 */
void ez_template_extras() {
  // Only run this when not connected to a competition switch
  if (!pros::competition::is_connected()) {
    // PID Tuner
    // - after you find values that you're happy with, you'll have to set them in auton.cpp

    // Enable / Disable PID Tuner
    //  When enabled:
    //  * use A and Y to increment / decrement the constants
    //  * use the arrow keys to navigate the constants
    if (master.get_digital_new_press(DIGITAL_X))
      chassis.pid_tuner_toggle();

    // Trigger the selected autonomous routine
    if (master.get_digital(DIGITAL_B) && master.get_digital(DIGITAL_DOWN)) {
      pros::motor_brake_mode_e_t preference = chassis.drive_brake_get();
      autonomous();
      chassis.drive_brake_set(preference);
    }

    // Allow PID Tuner to iterate
    chassis.pid_tuner_iterate();
  }

  // Disable PID Tuner when connected to a comp switch
  else {
    if (chassis.pid_tuner_enabled())
      chassis.pid_tuner_disable();
  }
}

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
void opcontrol() {
  // This is preference to what you like to drive on
  chassis.drive_brake_set(MOTOR_BRAKE_COAST);
  chassis.opcontrol_drive_reverse_set(true);

  claw.clawCloseVelocity = 127;
  claw.clawOpenVelocity = 127;

  while (true) {
    // Gives you some extras to make EZ-Template ezier
    ez_template_extras();

    // chassis.opcontrol_tank();  // Tank control
    // Holding A drives only the left side, so the joysticks are ignored while it's held
    chassis.opcontrol_arcade_standard(ez::SPLIT);   // Standard split arcade
    // chassis.opcontrol_arcade_standard(ez::SINGLE);  // Standard single arcade
    // chassis.opcontrol_arcade_flipped(ez::SPLIT);    // Flipped split arcade
    // chassis.opcontrol_arcade_flipped(ez::SINGLE);   // Flipped single arcade

    claw.opcontrol(master);
    cascade.opcontrol(master);

    // Toggle motor is on a ratchet: backward runs the toggles, forward helps the cascade.
    // Holding R1 runs the toggles, and lift assist can't interrupt it; let go and the cascade can use the motor again.
    toggle.spin(master.get_digital(pros::E_CONTROLLER_DIGITAL_R1) ? 75 : 0);
    toggle.update(0);
    pros::delay(ez::util::DELAY_TIME);  // This is used for timer calculations!  Keep this ez::util::DELAY_TIME
  }
}