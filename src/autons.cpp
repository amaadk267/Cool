#include <cmath>
#include "autons.hpp"
#include "main.h"
#include "robot_config.hpp"

// =====================================================================
//  AUTON SELECTOR
//  On the brain screen: LEFT / RIGHT buttons cycle routines.
// =====================================================================
struct Auton {
    const char* name;
    void (*run)();
};

static Auton autons[] = {
    {"VIDEO 108 (full)", autonVideo108},
    {"Video path, drive only", autonSkeleton},
    {"TEST: drive 24in", autonTestDrive},
    {"TEST: turn 90", autonTestTurn},
};
static constexpr int AUTON_COUNT = sizeof(autons) / sizeof(autons[0]);
static int selected = 0;

static void showSelected() { pros::lcd::print(0, "Auton: %s", autons[selected].name); }

void autonSelectorInit() {
    pros::lcd::register_btn0_cb([] {
        selected = (selected - 1 + AUTON_COUNT) % AUTON_COUNT;
        showSelected();
    });
    pros::lcd::register_btn2_cb([] {
        selected = (selected + 1) % AUTON_COUNT;
        showSelected();
    });
    showSelected();
}

void runSelectedAuton() {
    leftDrive.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
    rightDrive.set_brake_mode_all(pros::E_MOTOR_BRAKE_HOLD);
    autons[selected].run();
}

// =====================================================================
//  ROUTINES
//  Coordinates are in inches. The test routines start at (0, 0) facing 0;
//  the video route uses full field coordinates (see below).
// =====================================================================

// =====================================================================
//  ROUTE FROM VIDEO (IMG_7487.mov) - DRIVETRAIN ONLY
//
//  FIELD COORDINATES (inches), red alliance on the left:
//    (0, 0)     = bottom-left corner (red side, driver's corner)
//    +X         = toward the blue side (right)
//    +Y         = toward the top wall
//    heading 0  = facing the top wall, 90 = facing blue, 180 = facing bottom wall
//  The field is 6 x 6 tiles, 24" each = 144" x 144".
//
//  Field pieces sit on tile corners, so their positions are exact.
//  Where the ROBOT stops next to them depends on your robot's size:
//  set ROBOT_HALF and SCORE_DIST below, nothing else needs measuring.
// =====================================================================

//  TESTED in the VSim simulator (Override field, robot 66556Z, ROBOT_HALF 10):
//  every stop landed within 2.5", nothing hit a stand, run ends at ~44 s.
// =====================================================================

// ---- Your robot (MEASURE THESE) ----
static constexpr float ROBOT_HALF = 9;   // half your robot's width, inches (18" robot = 9)
static constexpr float SCORE_DIST = 14;  // robot center -> stand center when scoring.
                                         // Must be at least ROBOT_HALF + 3.5 or the
                                         // front of the robot hits the stand.

// ---- Field pieces (exact, from the field layout) ----
struct Pt { float x, y; };
static constexpr Pt STAND_A = {24, 48};  // red stand by the left wall (first tall stack)
static constexpr Pt STAND_B = {48, 24};  // red stand by the bottom wall (second tall stack)

// ---- Robot positions (all keep 13"+ clear of both stands) ----
// Start: against the left wall beside the yellow wall bar, facing the bottom wall.
static constexpr Pt START       = {ROBOT_HALF, 76};
// Load spot: just above the corner loader, back facing it. (Any lower and the
// robot jams on the loader - the first sim test stalled here every trip.)
static constexpr Pt LOAD        = {ROBOT_HALF + 2, 30};
// Opening: above stand A, across, down its right side, then below-right of it.
// (A straight line to its right side clipped the stand in the first test.)
static constexpr Pt ABOVE_A     = {24, 64};
static constexpr Pt ABOVE_RIGHT = {42, 64};
static constexpr Pt RIGHT_OF_A  = {42, 48};
static constexpr Pt BELOW_RIGHT = {36, 34};
// Final run: low lane along the bottom wall, then up past the right side of B.
static constexpr float WALL_GAP = ROBOT_HALF + 2;  // touching the wall jams turns
static constexpr Pt LOW_LANE    = {30, WALL_GAP};
static constexpr Pt BOTTOM_WALL = {62, WALL_GAP};
static constexpr Pt FINISH      = {62, 44};

// ---- Trip counts (counted frame by frame in the video) ----
static constexpr int TRIPS_A = 3;  // after the opening score (4 scores on A total)
static constexpr int TRIPS_B = 4;  // 4 scores on B

// ---- Pauses (time for loading / scoring; set to 0 for a pure drive test) ----
// The video's pauses (~1.5 s / ~2.5 s) push the run past 60 s, so these are trimmed.
static constexpr int SCORE_WAIT_MS = 1000;  // stopped at a stand
static constexpr int LOAD_WAIT_MS  = 1500;  // stopped at the loader

static void driveTo(Pt p, bool forwards = true, int timeout = 2000) {
    chassis.moveToPoint(p.x, p.y, timeout, {.forwards = forwards});
    chassis.waitUntilDone();
}

// Face the stand, then drive straight at it and stop SCORE_DIST short of its center.
static void approach(Pt stand, int timeout = 2000) {
    chassis.turnToPoint(stand.x, stand.y, 800);
    chassis.waitUntilDone();
    lemlib::Pose p = chassis.getPose();
    float dx = stand.x - p.x, dy = stand.y - p.y;
    float d = std::sqrt(dx * dx + dy * dy);
    driveTo({stand.x - dx / d * SCORE_DIST, stand.y - dy / d * SCORE_DIST}, true, timeout);
}

static void backToLoad() {
    driveTo(LOAD, false);  // reverse in, back to the loader
    pros::delay(LOAD_WAIT_MS);
}

void autonSkeleton() {
    chassis.setPose(START.x, START.y, 180);

    // 1. Opening (video 0-10 s): around stand A and score it from below-right
    driveTo(ABOVE_A);
    driveTo(ABOVE_RIGHT);
    driveTo(RIGHT_OF_A);
    driveTo(BELOW_RIGHT);
    approach(STAND_A);
    pros::delay(SCORE_WAIT_MS);
    driveTo(BELOW_RIGHT, false);  // back straight out before heading to the loader
    backToLoad();

    // 2. Stand A trips (12-28 s)
    for (int i = 0; i < TRIPS_A; i++) {
        approach(STAND_A);
        pros::delay(SCORE_WAIT_MS);
        backToLoad();
    }

    // 3. Stand B trips (30-53 s)
    for (int i = 0; i < TRIPS_B; i++) {
        approach(STAND_B);
        pros::delay(SCORE_WAIT_MS);
        backToLoad();
    }

    // 4. Final run (54-62 s): along the bottom wall, then up past stand B
    driveTo(LOW_LANE);
    driveTo(BOTTOM_WALL);
    driveTo(FINISH);
}

// =====================================================================
//  VIDEO 108 - the full route with the mechanisms, in the video's order:
//    1. Hit the left-wall toggle right at the start.
//    2. 4 on stand A (closest): the preload + 3 from the human loader.
//       Loader <-> A is an L: straight out from the loader, ONE 90 deg turn,
//       straight up to A (and the same L back).
//    3. 4 on stand B.
//    4. With the last load still in the claw, drive along the bottom wall with
//       the toggle mech out to flip the bottom toggle.
//    5. Drive to the middle and score that last piece in the middle goal.
//
//  Drives at 100% everywhere, turns at LemLib's default. Every move ends at
//  a full stop, and the robot sits still at the human loader. If the run is behind schedule it skips the
//  remaining B trips so it always gets the toggle + middle at the end.
//  Field: 12 x 12 ft = 144" x 144", (0,0) = red bottom-left corner.
// =====================================================================
namespace v108 {
// ---- Robot (CHECK THESE) ----
constexpr bool CLAW_ON_BACK = false;   // true if the claw/lift is on the back of the robot
constexpr bool TOGGLE_ON_RIGHT = true; // toggle mech side (right = it hits the left-wall
                                       // toggle when the robot starts facing the bottom wall)
constexpr float DRIVE_SPEED = 127;     // out of 127 = 100%
constexpr float SCORE_SPEED = 127;     // last leg into a stand / the loader = 100%
// Turns use LemLib's default speed (no cap).
constexpr int LOAD_WAIT_MS = 700;      // robot sits still this long for the human loader
constexpr int CLAW_MS = 300;           // ratchet claw time to grab / release
constexpr int TOGGLE_MS = 500;         // toggle mech out time
constexpr int LAST_B_TRIP_START_MS = 44000;  // no new B trip after this (leaves ~15 s for the end)

// Lift height (motor degrees) to drop onto each layer of a stand: [0] = empty stand.
// Tune: raise the lift until the held piece just clears the stack, read the degrees
// off the brain screen (line 4).
constexpr double LAYER[4] = {150, 270, 390, 510};
constexpr double MIDDLE_GOAL_LIFT = liftPos::TOP;
constexpr float MIDDLE_DIST = 14;      // robot center -> middle goal center when scoring

// ---- Field (inches) ----
constexpr Pt LOADER          = {ROBOT_HALF + 1, 13};   // robot center at the human loader
constexpr Pt LOADER_OUT      = {ROBOT_HALF + 9, 13};   // 8" straight out from the loader
constexpr Pt CORNER_A        = {STAND_A.x, LOADER.y};  // the 90 deg corner of the loader <-> A L
constexpr Pt SCORE_A         = {STAND_A.x, STAND_A.y - SCORE_DIST};  // under A, claw toward it
constexpr Pt LANE_START      = {40, ROBOT_HALF + 1};   // bottom-wall run; toggle is at x 72
constexpr Pt LANE_END        = {88, ROBOT_HALF + 1};
constexpr Pt MIDDLE_APPROACH = {88, 56};               // up the right side, clear of (72, 48)
constexpr Pt MIDDLE          = {72, 72};               // middle goal

// "Claw first" = the claw leads into the stand / loader.
inline bool clawFirst() { return !CLAW_ON_BACK; }
inline bool clawLast() { return CLAW_ON_BACK; }
inline float headingClawTo(float h) { return CLAW_ON_BACK ? std::fmod(h + 180, 360) : h; }

uint32_t startMs = 0;
uint32_t elapsed() { return pros::millis() - startMs; }

void turnTo(Pt p, bool forwards) {
    chassis.turnToPoint(p.x, p.y, 1200, {.forwards = forwards});
    chassis.waitUntilDone();
}
void turnToHeading(float h) {
    chassis.turnToHeading(h, 1200);
    chassis.waitUntilDone();
}
// Straight line (already facing the right way), full stop at the end.
void straightTo(Pt p, bool forwards, float speed = DRIVE_SPEED) {
    chassis.moveToPoint(p.x, p.y, 3000, {.forwards = forwards, .maxSpeed = speed});
    chassis.waitUntilDone();
}
// Turn in place to face the point, then drive straight to it.
void goTo(Pt p, bool forwards, float speed = DRIVE_SPEED) {
    turnTo(p, forwards);
    straightTo(p, forwards, speed);
}
// Settle, let go of the piece, back straight off 6", lower the lift.
void release(float backDx, float backDy) {
    pros::delay(150);  // stop swaying so the piece drops straight
    clawOpen();
    pros::delay(CLAW_MS);
    lemlib::Pose p = chassis.getPose();
    straightTo({p.x + backDx * 6, p.y + backDy * 6}, clawLast());
    liftTo(liftPos::DOWN);
}
// Claw-first at a goal from wherever the robot is: stop `dist` short of its center.
void scoreAt(Pt goal, double liftDeg, float dist) {
    liftTo(liftDeg);
    turnTo(goal, clawFirst());
    lemlib::Pose p = chassis.getPose();
    float dx = goal.x - p.x, dy = goal.y - p.y;
    float d = std::sqrt(dx * dx + dy * dy);
    straightTo({goal.x - dx / d * dist, goal.y - dy / d * dist}, clawFirst(), SCORE_SPEED);
    release(-dx / d, -dy / d);
}
// Claw-first into the human loader (already facing the wall), sit still, grab.
void takeLoad() {
    clawOpen();
    liftTo(liftPos::DOWN);
    straightTo(LOADER, clawFirst(), SCORE_SPEED);
    pros::delay(LOAD_WAIT_MS);
    clawClose();
    pros::delay(CLAW_MS);
}
// The L: straight out from the loader to the corner, one 90 deg turn, straight up to A.
void loaderToA(double liftDeg) {
    straightTo(CORNER_A, clawLast());
    turnToHeading(headingClawTo(0));         // the 90 deg turn: claw toward stand A
    liftTo(liftDeg);                          // lift rises while driving up
    straightTo(SCORE_A, clawFirst(), SCORE_SPEED);
    release(0, -1);
}
// Same L back: straight down to the corner, one 90 deg turn, straight into the loader.
void aToLoader() {
    straightTo(CORNER_A, clawLast());
    turnToHeading(headingClawTo(270));       // claw toward the loader wall
    takeLoad();
}
void loaderToB(double liftDeg) {
    straightTo(LOADER_OUT, clawLast());      // back straight off the wall first
    scoreAt(STAND_B, liftDeg, SCORE_DIST);
}
void bToLoader() {
    goTo(LOADER_OUT, clawLast());
    turnToHeading(headingClawTo(270));
    takeLoad();
}
}  // namespace v108

void autonVideo108() {
    using namespace v108;
    startMs = pros::millis();
    chassis.setPose(START.x, START.y, 180);
    clawClose();  // holding the preload

    // 1. Left-wall toggle, right away
    toggleMechOut();
    pros::delay(TOGGLE_MS);
    toggleMechIn();

    // 2. Stand A: preload along the video's opening (around the top of A, down its
    //    right side, score from below-right), then 3 loads using the L.
    goTo(ABOVE_A, true);
    goTo(ABOVE_RIGHT, true);
    goTo(RIGHT_OF_A, true);
    goTo(BELOW_RIGHT, true);
    scoreAt(STAND_A, LAYER[0], SCORE_DIST);
    goTo(CORNER_A, clawLast());
    turnToHeading(headingClawTo(270));
    takeLoad();
    for (int i = 1; i < 4; i++) {
        loaderToA(LAYER[i]);
        aToLoader();
    }

    // 3. Stand B: up to 4 loads. The last trip back grabs the piece for the middle.
    for (int i = 0; i < 4; i++) {
        if (elapsed() > LAST_B_TRIP_START_MS) break;  // behind schedule: go finish
        loaderToB(LAYER[i]);
        bToLoader();
    }

    // 4. Bottom toggle: along the bottom wall with the toggle mech out
    bool laneForwards = TOGGLE_ON_RIGHT;  // driving east, the right side faces the wall
    straightTo(LOADER_OUT, clawLast());
    goTo(LANE_START, laneForwards);
    toggleMechOut();
    straightTo(LANE_END, laneForwards);
    toggleMechIn();

    // 5. Middle: up the right side, score the last piece in the middle goal
    goTo(MIDDLE_APPROACH, true);
    scoreAt(MIDDLE, MIDDLE_GOAL_LIFT, MIDDLE_DIST);
}

// Use these two to tune PID: robot should stop on target without wobbling.
void autonTestDrive() {
    chassis.setPose(0, 0, 0);
    chassis.moveToPoint(0, 24, 3000);
}

void autonTestTurn() {
    chassis.setPose(0, 0, 0);
    chassis.turnToHeading(90, 2000);
}
