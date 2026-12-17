# Robot Studio

Robot Studio runs on an ESP32 and controls 16 servo channels through a PCA9685. Use the Wi-Fi dashboard to edit poses, sequence movements, and assign gestures or saved routines to an infrared remote.

**Try it offline.** Open [dashboard.html](dashboard.html) in a browser after downloading the project. The local page simulates motion and leaves the IR receiver controls disabled.

![Robot Studio dashboard with Lunge 1, Lunge 2, Walk 5 s, gestures, poses and routines](dashboard-preview.png)

## Set up Robot Studio on another computer

**Already have a working robot?** To use its dashboard from a new computer, join `Humanoid-Control` with the robot's existing password and open [http://192.168.4.1](http://192.168.4.1). Stay connected if prompted about internet access. You can skip the software installation and firmware upload. Saved poses, routines and IR assignments live on the ESP32 and stay with that board.

### Install the development tools

1. Extract the project ZIP into a writable folder or clone the repository with Git. If copying files manually, leave out `.pio/`, `.vscode/` and `include/robot_secrets.h`. Keep `src/`, `include/` and `platformio.ini` together.
2. Install [Visual Studio Code](https://code.visualstudio.com/) and the [PlatformIO IDE extension](https://marketplace.visualstudio.com/items?itemName=platformio.platformio-ide). On Debian or Ubuntu, install `python3-venv` first. Wait for PlatformIO to finish installing and reload VS Code if prompted. The [extension includes the PlatformIO CLI](https://docs.platformio.org/en/latest/integration/ide/vscode.html).
3. Choose **File → Open Folder** and select the folder containing [platformio.ini](platformio.ini). The root `.ino` sketches are standalone references. The project already includes the dashboard in `include/interface.h`.

### Configure Wi-Fi and build

You can build without connecting the ESP32. Stay online for the first build so PlatformIO can download the ESP32 toolchain, Arduino framework and libraries listed in `platformio.ini`.

1. In `include/`, duplicate [robot_secrets.example.h](include/robot_secrets.example.h) as `robot_secrets.h` if the local file is missing. Leave the example unchanged.
2. In the new file, enter a private password of 8 to 63 printable ASCII characters between the empty quotes in `AP_PASSWORD[] = ""`. Use the existing robot password if you want devices to reconnect after upload. This password is for the ESP32's own Wi-Fi network. Git ignores the local header and build output. Keep both private because the firmware contains the password.
3. In VS Code, open **PlatformIO → Project Tasks → esp32dev → General → Build**. Alternatively, run the following in the PlatformIO terminal from the folder containing `platformio.ini`.

   ```sh
   pio run -e esp32dev
   ```

Look for **SUCCESS** and `.pio/build/esp32dev/firmware.bin`. If `pio` is unavailable in a regular terminal, use the extension's terminal or the **Build** task. If the compiler reports `robot_secrets.h` missing, check the filename for an extra `.txt` extension.

## Connect the controller

| Component | Project setting |
| --- | --- |
| PCA9685 | I2C address `0x40`, SDA on GPIO21, SCL on GPIO22 |
| Servo channels | 0 through 15 at 50 Hz |
| Optional IR receiver | GPIO27, configured in [src/ir_remote.cpp](src/ir_remote.cpp) |
| Serial monitor | 115200 baud |
| Wi-Fi access point | `Humanoid-Control` |

**Before powering the servos**, verify the channel mapping, standing pose, and per-joint limits in [src/main.cpp](src/main.cpp). The default 0 to 180 degree command range has not been verified against the hardware. There is no position or balance feedback. The controller has no mapping for a seventeenth joint.

1. Back up the current firmware and settings. Disconnect actuator power and connect the classic ESP32 Dev Module (`esp32dev`) with a USB data cable. Close any serial monitor. Select **Upload** under the same PlatformIO tasks or run `pio run -e esp32dev -t upload`. This replaces the running firmware.
2. Select **Monitor** or run `pio device monitor -b 115200`. Press **EN/Reset** if you missed the startup messages. Look for `Robot Studio v1` and `Initial state: PWM OFF`. If the PCA9685 is missing, the controller stops before starting Wi-Fi. Check its logic power, common ground, I2C address and wiring.
3. Join `Humanoid-Control` with the configured password. Open the address printed on Serial, usually [192.168.4.1](http://192.168.4.1). Stay connected if your device reports no internet access.
4. For powered tests, support the robot off the ground. Use a separate servo supply with a common ground and keep a physical power cutoff accessible. Start with small movements.

**Stop Motion** holds the last commanded position during playback. **Disable signals** removes PWM and can cause the robot to fall. Neither control disconnects actuator power.

### If the USB connection fails

Run `pio device list` before and after connecting the board to identify its port. If no new port appears, try another USB data cable and check the board manufacturer's USB-to-serial driver instructions. If PlatformIO picks the wrong port, substitute the port you found for `COM5` in both commands below.

```sh
pio run -e esp32dev -t upload --upload-port COM5
pio device monitor --port COM5 -b 115200
```

## Robot actions

| Mode | Dashboard button | What it does |
| --- | --- | --- |
| 1 | Stand | Hold the calibrated standing pose |
| 2 | Lunge 1 | Hold the first lunge pose |
| 3 | Lunge 2 | Hold the second lunge pose |
| 4 | Walk 5 s | Alternate the two poses for five seconds, then stand |
| 5 | Squat once | Squat, raise the arms and stand again |
| 6 | Squat loop | Repeat the squat until stopped |

The **Timing** panel controls the transition time for modes 1 to 3 and the step time for walking. [robot_mode.ino](robot_mode.ino) and [squat.ino](squat.ino) contain the standalone reference sketches.

## Save poses and routines

Use **Pose Editor** to save a set of 16 angles. In **Routine Builder**, choose up to 10 poses and set a transition time and hold time for each step. The ESP32 stores up to 14 poses including the protected Standing pose, and 10 routines. Saved movements persist across restarts.

Reusing a name overwrites the corresponding pose or routine. Routines reference poses by ID, so editing a pose changes every routine that uses it. The firmware boots with PWM disabled. Enabling signals applies the current working angles, which can differ from Standing on channels 3 and 11.

## Gestures and dance

Open **Motion Library → Gestures and dance** to play a built-in move. Open `dashboard.html` directly for the simulated preview. On the ESP32, these buttons become available once all servo signals are enabled. The highlighted button and header show the active move. **Stop Motion** cancels the remaining frames and holds the current commands.

**Check the arm mapping before powered tests.** Some standalone sketches label channels 5–7 as right and 13–15 as left. The original calibration and Pose Editor label them the other way around. The firmware keeps the channel numbers and angles from the sketches. Confirm the physical sides and joint limits on your robot.

| Dashboard action | Mode | Source | Sequence |
| --- | --- | --- | --- |
| Clap | 7 | `wave.ino` | Five claps |
| Wave | 8 | `wave.ino` | Four waves on channels 5–7 |
| Folk dance | 9 | `folkdance.ino` | Two cycles of Lateral, Hayon-Hayon and Salok |
| Flag signals | 10 | `flagsignals.ino` | A–D on channels 5–7, then E–G on 13–15 |
| Dab | 11 | `dab.ino` | Hold for two seconds |
| Lupang Hinirang | 12 | `beating.ino` | Conduct eight beats, then hold a hand over the chest |
| FSL greeting | 13 | `john.ino` | “Mabuhay! Ako si BB, Mahal Kita!” |

Flag signals preserves the current leg position and returns each arm to its side. The other moves start and finish at Standing. All use the sketch defaults for timing and the dashboard scheduler for smooth transitions, including ankle adjustments. Gesture timing is independent of the robot action settings.

These actions use `POST /api/mode` with the mode number above. The frame tables in `include/gestures.h` are compiled into the firmware and use no saved pose or routine slots. The root `.ino` files are standalone references. Changes to them are not imported automatically.

## Set up the IR remote

The IR Remote tab learns the handset's actual buttons. Firmware starts with an empty assignment list and PWM off. The receiver uses Arduino-IRremote 4.6.1, pinned in `platformio.ini`. The build target is the classic `esp32dev` with Espressif32 9.0.0 and Arduino-ESP32 4.0.0 in the development environment. The firmware accepts NEC (including extended addresses and NEC2 full-frame repeats), Sony, RC5 and Samsung. Other frames appear as unsupported in diagnostics.

1. Before uploading, back up the current firmware and configuration. With power disconnected, verify the receiver module's pinout, supply range and output voltage against its documentation. The G/R/Y markings alone are insufficient to identify the pins. For a confirmed 3.3 V-compatible receiver, connect its supply to 3.3 V, ground to common ground and signal to GPIO27 **after verifying that GPIO27 is free**. Change `RECEIVER_PIN` in `src/ir_remote.cpp` if needed. The PCA9685 still uses GPIO21/22.
2. After uploading, leave actuator power disconnected. Open Serial Monitor at 115200 and tap each key. Look for the protocol, address, command, raw data, flags and result. Hold a key to check the repeat indication. If you see only unsupported frames, check the module and handset protocol before assigning buttons.
3. Open **IR Remote** on the ESP32 dashboard. Choose **Learn button**, tap an easy-to-reach key such as **0**, and save **Stop**. The first assignment only offers Stop. Check that the key appears under **Button assignments**. Repeat with a different button and select a built-in gesture such as Wave, a saved pose or a saved routine. Learning captures one button and suppresses IR playback until save, cancel or timeout. An assigned Stop remains available. The capture and save windows each last 60 seconds.
4. With actuator power still disconnected, reboot and verify the assignments remain. Check that a motion key reports **Enable all outputs first**. The offline HTML preview leaves receiver controls disabled.
5. For powered tests, put the robot on a support stand, verify the channel mapping and joint limits, and prepare a physical cutoff for the correctly rated independent servo supply. Deliberately enable outputs. Test one verified small-angle pose, then a short routine. Check single-press playback, holding a button and Stop response with the phone disconnected. Record the firmware version, receiver pin, button identities and observed results.

### If a button registers but nothing moves

Keep servo power disconnected for diagnosis. The **Last press** line shows the result of the last distinct press, even when a later frame says **Repeat ignored**. After saving a button, release it and tap it again. The learning press itself never starts a move.

| Last press or setup message | What to check |
| --- | --- |
| Unassigned | Learn and save that key. Match its protocol, address and command with the assignment list. |
| Learning | Save or cancel. If learning expired, learn the button again. |
| Enable all outputs first | With outputs off, this is the expected result for a valid movement assignment. IR cannot arm the robot. |
| Movement changed | Review the move, then edit and save its assignment again. |
| Playing | The scheduler accepted the request. A pose that matches the current position can look stationary. The robot has no position feedback. |
| Storage or verification error | The ESP32 could not confirm the update. Check the serial log at 115200 baud, retry and verify the list after reboot before relying on the button. |

During ordinary playback, Stop cancels future motion and holds the last commanded angles. During staged activation, Stop disables PWM on all channels. **Stop is not an emergency power cutoff.** Disabling PWM leaves actuator power connected and can cause the robot to collapse.

Up to 24 buttons are stored in the separate `irremote` Preferences namespace. The identity shown for each button is protocol/address/command. Editing a pose, a routine or one of its referenced poses can mark an assignment as changed. Review the movement, then use **Edit** and **Save assignment** to enable it again. To undo remote setup, choose **Unassign** for each movement, then remove the last Stop. You can also assign another Stop before changing the original one. Removing assignments preserves the saved motion library.

## Calibrate through Serial Monitor

Upload the esp32dev firmware once for both interfaces. Open PlatformIO Monitor at 115200 baud and send one command per line. The original sketch remains in the backup folder.

| Command | Action |
| --- | --- |
| `p` | Print the current 16 commanded angles as a copyable homeAngles array. |
| `s 3` | Select and energize channel 3 at its working angle. |
| `85`, `+`, `-` | Set the selected channel angle or nudge it by two degrees within its configured limits. |
| `off`, `offall` | Disable PWM on the selected channel or on all channels. |
| `reset` | Energize the outputs and move to the calibrated Standing pose. |
| `load <16 angles>` | Apply a comma- or space-separated pose in channel order. The initializer printed by `p` is also accepted after `load`. |
| `stop` | Cancel motion. During staged activation this disables all outputs. |

Both interfaces share the last commanded angles. The dashboard shows **Partial outputs** when only some channels are energized. **Enable servo signals** activates the full set at the current working angles. Stop full-body playback before adjusting individual channels. Calibration changes are held in RAM, as in the original sketch. Use `p` to capture them before power cycling.

## Project files

| Path | Purpose |
| --- | --- |
| [src/main.cpp](src/main.cpp) | Motion scheduler, serial calibration, storage and dashboard API |
| [src/ir_remote.cpp](src/ir_remote.cpp) | IR decoding and button assignments |
| [include/gestures.h](include/gestures.h) | Built-in gesture sequences |
| [dashboard.html](dashboard.html) | Editable dashboard and offline preview |
| [include/interface.h](include/interface.h) | Generated dashboard embedded in the firmware |
| [backup/robot-calibration.ino](backup/robot-calibration.ino) | Original calibration sketch, excluded from the build |

After editing `dashboard.html`, run `python update_interface.py` and commit both the HTML and the regenerated header. Rebuild and upload the firmware to update the dashboard served by the ESP32.

**[Robot Studio project documentation (Google Docs)](https://docs.google.com/document/d/1oG6MCCzbX3_XXGlFYhK8_BYuS-yUwdCX/edit?usp=sharing&ouid=114872400088711259356&rtpof=true&sd=true)**
