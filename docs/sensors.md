# Sensors

**Author:** Muhammad Bilal (FA23-BCE-061)

## IR reflective line sensors

Each sensor contains an infrared LED and a phototransistor facing the floor:

- The LED shines IR light down at the surface.
- A **white surface reflects** most of it back into the phototransistor.
- A **black line absorbs** most of it, so very little comes back.

The analog output voltage therefore changes clearly between line and background. Six sensors are mounted in a row across the front of the robot (firmware pins A5–A0, left to right), so the pattern of readings shows *where* the line is under the robot:

```text
Sensor:   S0   S1   S2   S3   S4   S5
Weight:   -6   -4   -2   +2   +4   +6
Line centred:        [##][##]        -> error near 0, drive straight
Line to the left: [##]               -> negative error, steer left
Line to the right:              [##] -> positive error, steer right
No sensor on line:                   -> error -100, line lost
```

Analog sensors were chosen over digital IR modules because the graded reading allows a weighted-average position estimate and PID steering, instead of simple on/off threshold switching.

### Why calibration matters

No two sensors read exactly the same values, and ambient light shifts every reading. At startup the firmware samples each sensor 1,250 times while the robot is swept across the line, then sets each threshold to the midpoint of that sensor's own minimum and maximum. A sensor counts as "on the line" only relative to its own calibrated range, which is what made the robot follow reliably despite ambient-light changes — the main calibration challenge recorded in the report.

## HC-SR04 ultrasonic distance sensor

The HC-SR04 emits a short 40 kHz ultrasonic pulse from its trigger pin and measures how long the echo takes to return. Distance follows from the speed of sound:

```text
distance = (echo time x speed of sound) / 2
```

It was selected for obstacle detection because it is cheap, reliable at short range, and widely supported. Obstacle avoidance was part of the design goal; it is listed as a future improvement in the report rather than demonstrated behaviour.

## IR flame sensor

The flame sensor detects the infrared light signature emitted by a flame and outputs a digital signal. It reacts quickly and needs no complex processing, which suits a candle-extinguishing task. Its weakness, observed during testing, is false readings from sunlight and other IR interference. In the design it works with a small 5 V fan switched through a relay module, so the fan's current never passes through the microcontroller.
