# Motor control and PID

**Author:** Muhammad Bilal (FA23-BCE-061)

## L298N dual H-bridge

The Arduino cannot drive DC motors directly, so an L298N dual H-bridge sits between the Nano and the two geared motors. Each motor channel has:

- **IN1 / IN2** — direction: one HIGH and the other LOW spins the motor one way; swapping them reverses it.
- **EN (enable)** — speed: a PWM signal (0–255) on this pin sets how fast the motor turns.

| Motor | IN1 | IN2 | EN (PWM) |
|---|---|---|---|
| Left | D6 | D7 | D5 |
| Right | D8 | D9 | D10 |

Steering a two-wheel robot is differential: to turn left, the right wheel goes faster than the left; to turn right, the opposite. The firmware expresses this as a single **speed difference** around the normal speed of 80:

```text
left speed  = 80 + speed difference
right speed = 80 - speed difference
```

with both speeds constrained to the maximum of 150.

## Weighted-average error

Each of the six sensors carries a weight: `-6, -4, -2, +2, +4, +6` from left to right. The error is the average weight of the sensors currently over the black line:

- Line centred → error near 0.
- Line drifting left → negative error.
- Line drifting right → positive error.
- No sensor over the line → error `-100` (line lost).

Outer sensors have larger weights, so the further the line drifts, the stronger the correction demanded.

## PID controller

The error feeds a PID controller with gains from the report:

```text
correction = KP x error + KI x integral(error) + KD x (error - last error)
KP = 30, KI = 0, KD = 20
```

- **Proportional (KP = 30)** — steers in proportion to how far off the line the robot is. This does most of the work.
- **Integral (KI = 0)** — disabled; it would correct long-term steady offset but can cause oscillation on a line follower.
- **Derivative (KD = 20)** — reacts to how fast the error is changing, damping overshoot so the robot does not zig-zag across the line.

The correction becomes the speed difference between the wheels. The report notes full PID tuning as a future improvement for smoother following.

## Line-lost recovery

When the error is `-100` (no sensor sees the line):

1. For the first 50 loop iterations, the robot keeps steering using the last known error — this rides through small gaps and sharp corners.
2. If the line is still lost, the robot reverses briefly to search for it.
3. It then waits, checking every 250 ms, until a sensor detects the line again, and normal PID following resumes.
