#pragma once

void autonSelectorInit();  // call in initialize()
void runSelectedAuton();   // call in autonomous()

// Routines
void autonVideo108();  // full video route: toggle, 4 on A, 4 on B, toggle, middle
void autonSkeleton();  // drive-only trace of the video path (no mechanisms)
void autonTestDrive();
void autonTestTurn();
