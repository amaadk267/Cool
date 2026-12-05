# VEX V5 Robot — PROS + LemLib

## 1. Create the project (once)
Install the **PROS extension** in VS Code, then in the PROS terminal:

```
pros conduct new-project MyRobot v5
cd MyRobot
pros c add-depot LemLib https://raw.githubusercontent.com/LemLib/LemLib/depot/stable.json
pros c apply LemLib
```

## 2. Drop in these files
Copy into the project, replacing `src/main.cpp`:

| File | What it is |
|---|---|
| `include/robot_config.hpp` | **Ports** and lift preset heights |
| `src/robot_config.cpp` | Motors, pistons, IMU, LemLib chassis + PID |
| `src/main.cpp` | Driver control |
| `include/autons.hpp`, `src/autons.cpp` | Auton selector + routines |

## 3. Fill in your robot's numbers
Already set: blue 11W drive motors, 5.5W geared 3:1, 2.75" wheels at 450 RPM,
lift = 2× 11W red, claw and toggle mech = one 5.5W motor each.

Still to do:
- `include/robot_config.hpp`: **every port number** (negative = reversed). Placeholders are in there now.
- `src/robot_config.cpp`: measure `TRACK_WIDTH`.
- `include/robot_config.hpp`: tune `liftPos`, `clawPos`, `togglePos`. Power on with the lift down,
  the claw open and the toggle mech in, then move each one by hand and read its angle off the brain screen.

> **Claw:** if the claw closes onto an object and the motor keeps pushing, it will heat up.
> Set `clawPos::CLOSED` to just where it grips.

## 4. Check it works
1. `pros mu` to build and upload.
2. Drive with tank sticks. If a side goes backwards, flip the sign of those ports.
3. Pick **TEST: drive 24in** on the brain screen and run auton. Measure: did it go 24"?
   Wrong distance → fix `WHEEL_SIZE` / `WHEEL_RPM`. Wobbles → raise linear `kD`. Stops short → raise `kP`.
4. Same with **TEST: turn 90** for the angular PID.

## Controls
| Button | Action |
|---|---|
| Left / right stick | Tank drive |
| R1 / R2 | Lift up / down (hold button; holds position when released) |
| L1 / L2 | Ratchet claw clockwise / counter-clockwise (holds when released) |
| B | Toggle mech in/out (5.5W motor) |

## Ports
| Port | Device |
|---|---|
| 11 / 12 / 14 | Left drive: front 11W, middle 11W, back 5.5W |
| 20 / 19 / 18 | Right drive (reversed): front 11W, middle 11W, back 5.5W |
| 1 / 2 | Lift left / right (right reversed so they spin opposite) |
| 16 | Ratchet claw, 5.5W |
| 21 | Toggle mech — nothing plugged in yet; set the port when it's added |
| 17 | Inertial sensor |
