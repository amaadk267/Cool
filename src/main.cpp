#include "main.h"
#include "autons.hpp"
#include "robot_config.hpp"

// =====================================================================
//  CONTROLS
//   Left stick Y  / Right stick Y : tank drive
//   R1 : lift up (hold the button)      R2 : lift down
//   L1 : ratchet claw clockwise         L2 : ratchet claw counter-clockwise
//   Let go and the lift / claw HOLD where they are.
//   B  : toggle mech
// =====================================================================

void initialize() {
    pros::lcd::initialize();
    setupDevices();
    chassis.calibrate();  // calibrates IMU — keep the robot still (~2s)
    autonSelectorInit();

    // Show robot position on the brain screen (useful for building autons)
    pros::Task screenTask([] {
        while (true) {
            lemlib::Pose p = chassis.getPose();
            pros::lcd::print(3, "X: %.1f  Y: %.1f  H: %.1f", p.x, p.y, p.theta);
            pros::lcd::print(4, "Lift: %.0f  Claw: %.0f  Toggle: %.0f", lift.get_position(),
                             claw.get_position(), toggleMech.get_position());
            pros::delay(50);
        }
    });
}

void disabled() {}
void competition_initialize() {}

void autonomous() { runSelectedAuton(); }

void opcontrol() {
    leftDrive.set_brake_mode_all(pros::E_MOTOR_BRAKE_COAST);
    rightDrive.set_brake_mode_all(pros::E_MOTOR_BRAKE_COAST);

    // Lift and claw hold their position when no button is pressed.
    lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
    claw.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);

    while (true) {
        // ---- Drive ----
        int left = controller.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y);
        int right = controller.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_Y);
        chassis.tank(left, right);

        // ---- Lift: R1 up, R2 down, hold otherwise ----
        if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_R1)) {
            lift.move(127);
        } else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_R2)) {
            lift.move(-127);
        } else {
            lift.brake();
        }

        // ---- Ratchet claw: L1 clockwise, L2 counter-clockwise, hold otherwise ----
        // (V5 motors: positive = clockwise looking at the shaft. If it's backwards,
        //  flip the sign of ports::CLAW.)
        if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_L1)) {
            claw.move(127);
        } else if (controller.get_digital(pros::E_CONTROLLER_DIGITAL_L2)) {
            claw.move(-127);
        } else {
            claw.brake();
        }

        // ---- Toggle mech ----
        if (controller.get_digital_new_press(pros::E_CONTROLLER_DIGITAL_B)) toggleMechToggle();

        pros::delay(10);
    }
}
