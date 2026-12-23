# Calibration and tuning

**Author:** Muhammad Bilal (FA23-BCE-061)

## Startup calibration

1. Place the robot so the sensor array straddles the black line.
2. Power on. The firmware immediately takes 1,250 samples from every sensor.
3. During sampling, sweep the robot left and right so **every** sensor passes over both the black line and the white surface.
4. Each sensor's threshold is set to the midpoint of its recorded minimum and maximum.

Calibrate under the same lighting the robot will run in — ambient light shifting the readings was the main calibration challenge in testing, and thresholds captured in different light will be wrong for the run.

## Tuning guide

| Symptom | Likely cause | Adjustment |
|---|---|---|
| Robot zig-zags across the line | KP too high or KD too low | Reduce `KP`, or raise `KD` |
| Robot reacts too slowly on curves | KP too low | Raise `KP` |
| Robot leaves the line on sharp turns | Normal speed too high | Reduce `NORMAL_SPEED` (80) |
| Robot stalls or barely moves | Normal speed too low for the motors/battery | Raise `NORMAL_SPEED`, check battery charge |
| Robot steers away from the line | Sensor polarity inverted | Flip `LINE_READS_HIGH` in the firmware |
| Line never detected after calibration | Sensors not swept over both surfaces, or lighting changed | Recalibrate in run lighting |
| Readings look noisy in Serial Monitor | AREF not wired while using `analogReference(EXTERNAL)` | Wire AREF to the sensor supply, or remove that line |

Set `DEBUG = true` in the firmware to print calibration thresholds and left/right speeds over Serial (9600 baud) while tuning.

## Power notes

The robot runs from a 4-cell 3.7 V Li-ion pack. Motor speed — and therefore the effective steering response — drops as the pack discharges, so tune with a reasonably charged battery and expect to recalibrate if behaviour changes between runs.
