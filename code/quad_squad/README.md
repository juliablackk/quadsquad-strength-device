# Arduino Code

`quad_squad.ino` runs the device: it reads the load cell, finds the peak force in each trial, converts it to knee torque, and shows N·m/kg and LSI on the screen.

## Uploading to the Arduino
1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Install the **HX711** library by Bogdan Necula (Tools → Manage Libraries → search "HX711").
3. Keep `quad_squad.ino` inside a folder named `quad_squad` (the Arduino IDE requires this).
4. Open the file, select **Tools → Board → Arduino Uno** and the right port, then click **Upload**.

## Key settings (top of the file)
| Setting | Value | Meaning |
|---|---|---|
| `CAL_FACTOR` | 4871 | Load cell calibration, set 11/30/2026 with a 21 kg weight |
| `MIN_TRIALS` / `MAX_TRIALS` | 3 / 5 | Max-effort trials per setting; the best one counts |
| `MIN_PUSH_KG` | 2.0 | Trials below this are thrown out |
| `REST_S` | 45 | Rest countdown between trials (s) |

The device can also be recalibrated without a laptop (hold OK at power-on). See Section 7 of the [user manual](../../docs/Quad_Squad_User_Manual.pdf).

## Versions
- **v1.1 (current):** screen and button changes only (setup checks, hold timer, rest countdown, confirmation screens, on-device calibration).
- **v1.0:** used for all verification testing. The force, torque, N·m/kg and LSI calculations are the same in both versions. v1.0 is in this file's commit history.

## Optional: data output
With a laptop plugged in, each trial is also printed as CSV over Serial at 57600 baud (bench testing only).
