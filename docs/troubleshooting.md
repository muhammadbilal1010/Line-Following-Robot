# Troubleshooting

| Symptom | Likely cause | Check |
|---|---|---|
| Robot oscillates around the line | KP too high or KD too low for the speed | Lower KP in small steps, then raise KD until oscillation settles |
| Robot loses the line on curves | Speed too high, or sensor bar too far ahead/behind | Lower base PWM, check sensor height and alignment |
| One motor weaker than the other | Wiring resistance, motor mismatch, low battery | Swap L298N outputs to isolate motor vs channel, charge battery |
| Sensors read all black or all white | Calibration done in different lighting, or AREF not wired as firmware expects | Recalibrate on the actual track surface and lighting; firmware uses `analogReference(EXTERNAL)`, so AREF must be connected |
| Arduino resets when motors start | Motor current dragging down logic supply | Power motors separately through the L298N, common ground, never from Arduino 5 V pin |
| Robot stops and waits | Line-lost handling after reverse-and-wait | Place robot back on the line; check sensor thresholds from calibration |

Tune on the actual track: surface contrast and lighting change sensor thresholds more than code changes do.
