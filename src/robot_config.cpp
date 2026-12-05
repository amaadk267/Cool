#include "robot_config.hpp"

// =====================================================================
//  DRIVETRAIN
//  11W motors: blue 600 RPM.  5.5W motor: 200 RPM, geared 3:1 to match.
//  Wheels: 2.75" omnis, 36:48 gearing -> 600 * 36/48 = 450 RPM at the wheel.
// =====================================================================
constexpr pros::MotorGears GEARS_11W = pros::MotorGears::blue;
constexpr pros::MotorGears GEARS_55W = pros::MotorGears::green;

constexpr float TRACK_WIDTH = 11.5;  // inches, center of left wheels to center of right — MEASURE THIS
constexpr float WHEEL_RPM = 450;
constexpr float WHEEL_SIZE = lemlib::Omniwheel::NEW_275;

pros::Controller controller(pros::E_CONTROLLER_MASTER);

pros::MotorGroup leftDrive({ports::LEFT_DRIVE_A, ports::LEFT_DRIVE_B, ports::LEFT_DRIVE_C}, GEARS_11W);
pros::MotorGroup rightDrive({ports::RIGHT_DRIVE_A, ports::RIGHT_DRIVE_B, ports::RIGHT_DRIVE_C}, GEARS_11W);

pros::MotorGroup lift({ports::LIFT_LEFT, ports::LIFT_RIGHT}, pros::MotorGears::red);
pros::Motor claw(ports::CLAW, GEARS_55W);
pros::Motor toggleMech(ports::TOGGLE, GEARS_55W);

pros::Imu imu(ports::IMU);

// ---------------- LemLib setup ----------------
lemlib::Drivetrain drivetrain(&leftDrive, &rightDrive, TRACK_WIDTH, WHEEL_SIZE, WHEEL_RPM,
                              2 /* horizontal drift: 2 for all omnis, 8 with traction wheels */);

// No tracking wheels: LemLib uses the drive motor encoders + IMU.
lemlib::OdomSensors sensors(nullptr, nullptr, nullptr, nullptr, &imu);

// Driving straight PID — tune kP first, then kD
lemlib::ControllerSettings linearController(10,   // kP
                                            0,    // kI
                                            3,    // kD
                                            3,    // anti-windup
                                            1,    // small error range (in)
                                            100,  // small error timeout (ms)
                                            3,    // large error range (in)
                                            500,  // large error timeout (ms)
                                            20    // max acceleration (slew)
);

// Turning PID
lemlib::ControllerSettings angularController(2,    // kP
                                             0,    // kI
                                             10,   // kD
                                             3,    // anti-windup
                                             1,    // small error range (deg)
                                             100,  // small error timeout (ms)
                                             3,    // large error range (deg)
                                             500,  // large error timeout (ms)
                                             0     // max acceleration (slew)
);

lemlib::ExpoDriveCurve throttleCurve(3, 10, 1.019);
lemlib::ExpoDriveCurve steerCurve(3, 10, 1.019);

lemlib::Chassis chassis(drivetrain, linearController, angularController, sensors, &throttleCurve,
                        &steerCurve);

// ---------------- Setup ----------------
void setupDevices() {
    // Third motor in each drive group is the 5.5W — give it its own gearing
    // so LemLib reads its encoder correctly.
    leftDrive.set_gearing(GEARS_55W, 2);
    rightDrive.set_gearing(GEARS_55W, 2);

    leftDrive.set_brake_mode_all(pros::E_MOTOR_BRAKE_COAST);
    rightDrive.set_brake_mode_all(pros::E_MOTOR_BRAKE_COAST);

    lift.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
    claw.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
    toggleMech.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);

    // Start every program with: lift DOWN, claw OPEN, toggle mech IN.
    lift.tare_position_all();
    claw.tare_position();
    toggleMech.tare_position();
}

// ---------------- Mechanism helpers ----------------
void liftTo(double degrees) { lift.move_absolute(degrees, 100); }  // red max = 100 RPM

static bool clawClosed = false;
void clawOpen() { claw.move_absolute(clawPos::OPEN, 200); clawClosed = false; }
void clawClose() { claw.move_absolute(clawPos::CLOSED, 200); clawClosed = true; }
void clawToggle() { clawClosed ? clawOpen() : clawClose(); }

static bool toggleOut = false;
void toggleMechOut() { toggleMech.move_absolute(togglePos::OUT, 200); toggleOut = true; }
void toggleMechIn() { toggleMech.move_absolute(togglePos::IN, 200); toggleOut = false; }
void toggleMechToggle() { toggleOut ? toggleMechIn() : toggleMechOut(); }
