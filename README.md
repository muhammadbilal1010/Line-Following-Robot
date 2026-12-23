# Line Following Robot (LFR)

**Author:** Muhammad Bilal (FA23-BCE-061)

An autonomous two-wheel robot that follows a black line using an array of analog IR reflective sensors, a weighted-average line-position estimate, and PID motor control on an Arduino Nano.

<p align="center">
  <img src="images/robot.png" alt="The line following robot" width="320" />
</p>

## Overview

The robot was designed, built and programmed to follow a black line path autonomously. The wider design goal also included obstacle detection, candle-flame detection and extinguishing with a small fan, and returning to the start point. The built and demonstrated result is reliable line following with calibrated sensors; the fire-rescue and return behaviour were not completed effectively and are listed honestly under [Results](#results) and [Future improvements](#future-improvements).

Full project report: **[report/LFR-Report.pdf](report/LFR-Report.pdf)**

## How it works

```text
IR sensor array  ->  calibration thresholds  ->  weighted-average error
      ->  PID correction  ->  left/right PWM speeds  ->  L298N  ->  motors
      ->  robot steers back towards the line  ->  repeat
```

1. **Sense** — six analog IR reflective sensors under the front of the chassis read how much infrared light the surface reflects. The white surface reflects strongly; the black line absorbs, so the line shows up as a clear change in reading.
2. **Calibrate** — at startup the firmware samples every sensor 1,250 times while the robot is swept over the line, records each sensor's minimum and maximum, and sets its threshold at the midpoint. Per-sensor thresholds are what make the robot work under changing ambient light.
3. **Estimate line position** — each sensor has a weight from `-6` (far left) to `+6` (far right). The weighted average of the sensors currently over the line is the steering **error**: near zero when centred, larger as the line drifts to one side.
4. **PID control** — the error feeds a PID controller (`KP = 30`, `KI = 0`, `KD = 20`) that outputs a speed difference between the wheels.
5. **Drive** — the L298N H-bridge applies PWM speeds around a normal speed of 80 (maximum 150): one wheel speeds up, the other slows down, and the robot turns back towards the line.
6. **Line lost** — if no sensor sees the line, the error is `-100`. The robot first keeps steering with the last known error; if the line stays lost, it reverses briefly and waits until the line is detected again.

![Control flowchart](images/flowchart.png)

## Hardware

| Component | Part used | Why this part |
|---|---|---|
| Microcontroller | Arduino Nano | Small and lightweight, enough analog pins for the sensor array, Arduino ecosystem |
| Line sensors | Analog IR reflective sensors (6 in firmware; report table says 8 — see note below) | Analog readings give finer precision for PID than digital threshold modules |
| Motor driver | L298N dual H-bridge | Drives two motors with PWM, sufficient current for small DC motors, easily available |
| Motors | 2× DC geared motors | Simple continuous-motion control, good torque |
| Distance sensor | HC-SR04 ultrasonic | Cheap, reliable obstacle detection |
| Flame sensor | IR flame sensor (digital) | Fast flame detection from the IR signature |
| Extinguisher | Small 5 V DC fan + 1-channel 5 V relay | Lightweight, safe, relay isolates the fan from the microcontroller |
| Power | 4-cell 3.7 V Li-ion pack | Rechargeable, enough current for motors and sensors |
| Chassis | 2-wheel + caster frame | Simple, balanced, supports all components |

> **Sensor-count note:** the report's component table lists 8 IR sensors, while the firmware screenshots use `SENSORS_COUNT = 6` on pins A5–A0. The code in this repository follows the firmware (6 sensors).

### Wiring (from the firmware)

| Function | Arduino Nano pin |
|---|---|
| IR sensors (left → right) | A5, A4, A3, A2, A1, A0 |
| Left motor IN1 / IN2 / EN (PWM) | D6 / D7 / D5 |
| Right motor IN1 / IN2 / EN (PWM) | D8 / D9 / D10 |

The firmware sets `analogReference(EXTERNAL)`, so the AREF pin must be wired to the sensor supply voltage, or that line removed to use the default reference.

## The sensors, explained

- **IR reflective line sensors** — each sensor shines infrared light at the floor and measures the reflection. White surface: strong reflection. Black line: weak reflection. Because the output is analog, the firmware knows *how strongly* each sensor sees the line, not just yes/no — that is what allows smooth weighted-average steering instead of jerky left/right switching.
- **HC-SR04 ultrasonic** — sends a 40 kHz pulse and times the echo to measure distance to an obstacle ahead.
- **IR flame sensor** — detects the infrared signature of a flame; fast and simple, but sunlight and other IR sources can cause false readings (one of the challenges recorded in the report).

More detail: [docs/sensors.md](docs/sensors.md) · [docs/motor-control-and-pid.md](docs/motor-control-and-pid.md) · [docs/calibration-and-tuning.md](docs/calibration-and-tuning.md)

## Code

Firmware: **[code/LineFollowingRobot/LineFollowingRobot.ino](code/LineFollowingRobot/LineFollowingRobot.ino)**

The report presents the firmware as screenshots. The constants, pin assignments, class declarations (`Motors`, `PID`, `Sensors`), `setup()` and main-loop structure are transcribed from those screenshots; the class method bodies were not shown, so they are completed in this repository to implement exactly the behaviour the report describes. **The firmware is therefore labelled reconstructed** in its header — it is not claimed to be the untouched original file, and the original `.ino` can replace it if available.

Key parameters from the report:

| Parameter | Value |
|---|---|
| Sensor weights | `-6, -4, -2, 2, 4, 6` |
| Normal / max / min speed | 80 / 150 / 0 (PWM) |
| PID gains | KP = 30, KI = 0, KD = 20 |
| Calibration samples | 1,250 per sensor |
| Line-lost error value | `-100` |
| Loop delay | 100 ms |

Code screenshots from the report:

| Constants and `Motors` class | `PID` class |
|---|---|
| ![Constants and Motors class](images/code-constants-and-motors-class.png) | ![PID class](images/code-pid-class.png) |

| `Sensors` class and setup | Main loop |
|---|---|
| ![Sensors class and setup](images/code-sensors-and-setup.png) | ![Main loop](images/code-main-loop.png) |

| Line-lost recovery | PID drive |
|---|---|
| ![Line lost recovery](images/code-line-lost-recovery.png) | ![PID drive](images/code-pid-drive.png) |

## Results

- The robot **successfully followed the black line** using the calibrated sensor values.
- The simulated fire-rescue mission and return to the starting position were **not completed effectively**; line following — the main purpose — was demonstrated.

### Challenges faced

- Line-sensor calibration was affected by ambient light.
- The fan had to be aimed carefully to extinguish the candle without moving the robot.
- The flame sensor sometimes gave false readings from sunlight or IR interference.
- Balancing motor speed on the return path required repeated testing.

## Future improvements

- Add fire detection and obstacle avoidance into the running behaviour.
- Implement full PID control tuning for smoother path following.
- Return-to-start navigation after mission completion.

## Repository contents

```text
code/LineFollowingRobot/   Arduino firmware (reconstructed, labelled)
docs/                      Sensor, motor-control and tuning explanations
images/                    Robot photo, flowchart and code screenshots
report/LFR-Report.pdf      Full project report
```
