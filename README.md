# Groove & Rhythm Trainer (Computer Toolkit Project)

## Concept
A desktop musical rhythm and tempo trainer designed for guitarists, drummers, and music learners. It generates an adjustable BPM beat with audio and RGB visual cues, while the user taps along on a joystick. The system evaluates timing precision into three tiers (`PERFECT`, `ALMOST`, `MISS`), tracks consecutive hit streaks, and supports a "Blind Game" (muted) mode to test internal tempo stability on a live Node-RED dashboard.

## Tier
**Tier 2** (Target: 20/20)

- [x] At least 3 input components (Joystick module, Potentiometer, Push button)
- [x] Two-way communication (dashboard controls affecting Arduino)
- [x] Adjustable streak thresholds from the dashboard
- [x] Richer live statistics + reset button
- [x] Dashboard structured over at least 2 tabs
- [x] Custom HTML/CSS styling

## Live Statistics & Node-RED Dashboard
Real-time USB Serial telemetry (`9600 baud`) parsed by a 5-output JavaScript `function` node:
- **Tempo (BPM):** Live gauge (`0-200 BPM`)
- **Active Mode:** `Metronome`, `Sound Game`, `Blind Game`, or `PAUSED`
- **Hit Feedback & Streak:** `PERFECT` (+1 streak), `ALMOST` (streak frozen), or `MISS` (reset to `0`)
- **Streak Progress Chart:** Real-time line graph of consecutive hits

## How to Run
1. **Arduino:** Open `arduino/arduino.ino` in Arduino IDE, upload to Arduino Uno, and close Serial Monitor.
2. **Node-RED:** Ensure `node-red-dashboard` and `node-red-node-serialport` are installed, run `node-red` in terminal, open `http://localhost:1880`, and import `node-red/flows.json`.
3. **Dashboard:** Select your Arduino COM port (`9600 baud`) in both `serial in` and `serial out` nodes, click **Deploy**, and open `http://localhost:1880/ui`.

## Process & Reflection
- **Week 1 (Nov 22–28):** Set up repository structure, finalized Groove & Rhythm Trainer concept, and tested potentiometer BPM control with buzzer and LED beat output.
- **Week 2 (Nov 29–Dec 5):** Built all three operating modes (`Metronome`, `Sound Game`, `Blind Game`), joystick axis controls, and the 5-output Node-RED dashboard. 
- **Week 3 (Dec 6–12):** Added two-way serial commands from the dashboard, split the UI into two tabs (`Live Trainer` and `Stats & Settings`), applied custom Studio Dark CSS styling, and completed the wiring diagram and final testing.
**Reflection:** The biggest problem was that sending too many timing numbers at high speed made the dashboard slow, and pushing the joystick diagonally sometimes triggered two actions at the same time. I fixed this by making the Arduino send three clear results (`PERFECT`, `ALMOST`, `MISS`) and adding a small center check so the joystick reads only one direction at a time. I also fixed the CSS styling so text fits cleanly inside the dashboard cards.

**Sources & Tools Used:** Arduino official reference (`millis()`, `map()`, `tone()`, `INPUT_PULLUP`), Node-RED & `node-red-dashboard` documentation, Cirkit Designer (wiring diagram), and Gemini AI (used for debugging CSS card styling and serial command parsing).