# VEX V5 Robot — PROS + LemLib

This repo is the whole robot project: our code plus PROS and LemLib, ready to build.

## 1. Install the tools (once per computer)
1. Install **VS Code**: https://code.visualstudio.com
2. In VS Code, open **Extensions** (the four-squares icon), search **PROS**, and install the one by
   **Purdue ACM SIGBots**. When it asks to install the PROS toolchain / CLI, click **Install** and let it finish.
3. Install **VEXcode V5** once (https://www.vexrobotics.com/vexcode) — it adds the USB driver so the
   computer can talk to the robot.

## 2. Get the code
1. On this GitHub page click the green **Code** button → **Download ZIP**.
2. Unzip it to a **short folder path**, like `C:\Robot\Cool`. Deep paths (Downloads, OneDrive)
   can break the build because of the Windows path-length limit.
3. In VS Code: **File → Open Folder** → pick that folder. Click **Yes** if it asks to trust it.

## 3. Build and upload
1. Turn the robot on.
2. Plug a USB cable into the **brain**, or into the **controller** while it's paired to the robot.
3. Open the PROS menu on the left and click **Build & Upload**
   (or `Ctrl+Shift+P` → `PROS: Build and Upload`).
4. Wait for it to finish. The program shows up on the brain as **NamelessRobot**.

Changed the code? Just click **Build & Upload** again.

> `upload.ps1` only works on the computer it was made on — use Build & Upload instead.

## Ports
Set in `include/robot_config.hpp`. Negative port = motor reversed.

| Port | Device |
|---|---|
| 11 / 12 / 14 | Left drive: front 11W, middle 11W, back 5.5W |
| 20 / 19 / 18 | Right drive (reversed): front 11W, middle 11W, back 5.5W |
| 1 / 2 | Lift left / right (right reversed so they spin opposite) |
| 16 | Ratchet claw, 5.5W |
| 17 | Inertial sensor |
| 21 | Toggle mech — nothing plugged in yet; set the port when it's added |

If a whole drive side runs backwards, flip the sign on all three of its ports.
If the claw spins the wrong way, flip the sign of `CLAW`.

## Controls
| Button | Action |
|---|---|
| Left / right stick | Tank drive |
| R1 / R2 (hold) | Lift up / down — holds position when released |
| L1 / L2 (hold) | Ratchet claw clockwise / counter-clockwise — holds when released |
| B | Toggle mech in / out |

## Autonomous
Pick the auton on the brain screen with the left / right buttons before the match:

| Name | What it does |
|---|---|
| **VIDEO 108 (full)** (default) | Toggle, 4 on stand A, 4 on stand B, bottom toggle, middle goal |
| Video path, drive only | The same route with only the drivetrain (for testing the path) |
| TEST: drive 24in | Drives 24" — check the distance and tune the drive PID |
| TEST: turn 90 | Turns 90° — tune the turn PID |

The auton runs at 100% drive speed. It hasn't been tested on the real robot yet, so tune these at the top
of the `v108` section in `src/autons.cpp` on the real field:

- `LAYER` — lift height (degrees) for each layer on a stand. Raise the lift until the piece just clears
  the stack and read the number off the brain screen.
- `LOADER` — where the robot stops at the human loader. Must be exact for the loader person.
- `CLAW_ON_BACK`, `TOGGLE_ON_RIGHT` — set these if the claw or toggle mech is on the other side.
- `ROBOT_HALF`, `SCORE_DIST` (near the top of the file) — half the robot's width, and how far the
  robot center stops from a stand.
- `clawPos` in `include/robot_config.hpp` — the ratchet claw's open / closed positions: spin it with
  L1 / L2 and read the claw value off the brain screen.

## Tuning the drive
1. Pick **TEST: drive 24in** and run auton. Did it go 24"?
   Wrong distance → fix `WHEEL_SIZE` / `WHEEL_RPM`. Wobbles → raise linear `kD`. Stops short → raise `kP`.
2. Same with **TEST: turn 90** for the turning PID.
3. Measure `TRACK_WIDTH` (center of left wheels to center of right) in `src/robot_config.cpp`.
