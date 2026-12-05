#pragma once

#include "lemlib/api.hpp"
#include "pros/imu.hpp"
#include "pros/misc.hpp"
#include "pros/motor_group.hpp"
#include "pros/motors.hpp"

// =====================================================================
//  PORTS  —  CHANGE THESE TO MATCH YOUR ROBOT
//  Negative port number = motor is reversed.
//  Drive motor order on each side: {11W, 11W, 5.5W}
// =====================================================================
//  If a whole drive side runs backwards, flip the sign on all three of its ports.
namespace ports {
inline constexpr int LEFT_DRIVE_A = 11;   // left front, 11W
inline constexpr int LEFT_DRIVE_B = 12;   // left middle, 11W
inline constexpr int LEFT_DRIVE_C = 14;   // left back, 5.5W

inline constexpr int RIGHT_DRIVE_A = -20; // right front, 11W (reversed: mirrored side)
inline constexpr int RIGHT_DRIVE_B = -19; // right middle, 11W
inline constexpr int RIGHT_DRIVE_C = -18; // right back, 5.5W

inline constexpr int LIFT_LEFT = 1;       // 11W, red
inline constexpr int LIFT_RIGHT = -2;     // 11W, red — reversed so the two sides spin opposite

inline constexpr int CLAW = 16;           // 5.5W ratchet claw
inline constexpr int TOGGLE = 21;         // toggle mech: NOTHING PLUGGED IN YET (port 21 is free);
                                          // set this when the toggle mech is added

inline constexpr int IMU = 17;            // inertial sensor
}  // namespace ports

// ---------------- Devices ----------------
extern pros::Controller controller;

extern pros::MotorGroup leftDrive;
extern pros::MotorGroup rightDrive;
extern pros::MotorGroup lift;
extern pros::Motor claw;
extern pros::Motor toggleMech;
extern pros::Imu imu;

// ---------------- LemLib ----------------
extern lemlib::Chassis chassis;

// ---------------- Positions (motor degrees) — tune on the robot ----------------
// Read live values off the brain screen while moving each mech by hand.
namespace liftPos {
inline constexpr double DOWN = 0;
inline constexpr double MID = 300;
inline constexpr double TOP = 600;   // (not HIGH: PROS already defines HIGH)
}  // namespace liftPos

namespace clawPos {
inline constexpr double OPEN = 0;
inline constexpr double CLOSED = 120;
}  // namespace clawPos

namespace togglePos {
inline constexpr double IN = 0;
inline constexpr double OUT = 180;
}  // namespace togglePos

// ---------------- Mechanism helpers (use in driver + auton) ----------------
void setupDevices();  // call once in initialize()

void liftTo(double degrees);
void clawOpen();
void clawClose();
void clawToggle();
void toggleMechOut();
void toggleMechIn();
void toggleMechToggle();
