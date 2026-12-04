# Groove & Rhythm Trainer (Computer Toolkit Project)

## Concept
A desktop musical rhythm and tempo trainer designed for guitarists, drummers, and music learners. It generates an adjustable BPM beat with audio and RGB visual cues, while the user taps along on a joystick. The system evaluates timing precision into three tiers (`PERFECT`, `ALMOST`, `MISS`), tracks consecutive hit streaks, and supports a "Blind Game" (muted) mode to test internal tempo stability on a live Node-RED dashboard.

## Tier
**Tier 2** (Target: 20/20)

- [x] At least 3 input components (Joystick module, Potentiometer, Push button)
- [ ] Two-way communication (dashboard controls affecting Arduino)
- [ ] Adjustable thresholds and BPM from the dashboard
- [x] Richer live statistics + reset button
- [ ] Dashboard structured over at least 2 tabs
- [ ] Custom HTML/CSS styling

## Live Statistics & Node-RED Dashboard
Real-time USB Serial telemetry (`9600 baud`) parsed by a 5-output JavaScript `function` node:
- **Tempo (BPM):** Live gauge (`0-200 BPM`)
- **Current Beat & Meter:** Active beat position (`1/4`, `3/4`, `5/4`)
- **Active Mode:** `Metronome`, `Sound Game`, `Blind Game`, or `PAUSED`
- **Hit Feedback & Streak:** `PERFECT` (+1 streak), `ALMOST` (streak frozen), or `MISS` (reset to `0`)
- **Streak Progress Chart:** Real-time line graph of consecutive hits

## How to Run
1. **Arduino:** Open `arduino/arduino.ino` in Arduino IDE, upload to Arduino Uno, and close Serial Monitor.
2. **Node-RED:** Run `node-red` in terminal, open `http://localhost:1880`, and import `node-red/flows.json`.
3. **Dashboard:** Select your COM port in the `serial in` node, click **Deploy**, and open `http://localhost:1880/ui`.

## Process & Reflection
- **Week 1 (Nov 22–28):** Set up repository structure, finalized Groove & Rhythm Trainer concept, and tested potentiometer BPM control with buzzer and LED beat output.
- **Week 2 (Nov 29–Dec 5):** Built all three operating modes (`Metronome`, `Sound Game`, `Blind Game`), joystick axis controls, and the 5-output Node-RED dashboard. 
**Reflection:** Streaming raw millisecond offsets caused UI lag at high tempos, so switching to three clear states (`PERFECT`, `ALMOST` to freeze streak, `MISS` to reset) and plotting the live streak made the dashboard much smoother and easier to read.