// PROJECT: Groove & Rhythm Trainer (Arduino + Node-RED Telemetry)

// 1. Hardware Pin Definitions (Joystick held with wires pointing UP)
const int POT_PIN = A0;         // Potentiometer for tempo control (0 - 200 BPM)
const int JOY_LR_PIN = A1;      // VRy wire -> Physical Left/Right (3/4, 4/4, 5/4)
const int JOY_UD_PIN = A2;      // VRx wire -> Physical Up/Down (4-bar re-sync & reset)
const int JOY_TAP_PIN = 2;      // SW wire  -> Built-in switch (tap the beat)
const int MODE_BTN_PIN = 3;     // Top tactile button: cycle through 3 modes
const int POWER_BTN_PIN = 4;    // Bottom tactile button: On/Off pause toggle

const int BUZZER_PIN = 8;       // Passive buzzer for audio clicks
const int GREEN_LED_PIN = 9;    // Green LED (Beat 1 accent / PERFECT hit / Signature +)
const int YELLOW_LED_PIN = 10;  // Yellow LED (Regular beat / ALMOST hit / Signature -)
const int RED_LED_PIN = 11;     // Red LED (MISS / Reset / Blind mode indicator)

// 2. System State Variables
bool isProgramOn = true;        // true = system active, false = paused
int currentMode = 0;            // 0 = Metronome, 1 = Sound Game, 2 = Blind Game
int beatsPerBar = 4;            // Time signature numerator (3, 4, or 5 beats)
int hitStreak = 0;              // Consecutive accurate hits counter
int rawPotValue = 0;     // Raw signal from potentiometer (0 - 1023)

// 3. Metronome Timing Variables
unsigned long lastBeatTime = 0;
unsigned long beatInterval = 500;
unsigned long ledOffTime = 0;
int beatCounter = 0;            // Current beat position in bar (1 to beatsPerBar)
int blindCountInBeats = 0;      // Audible count-in tracker (4 bars in Blind Mode)

// 4. Debouncing & Axis-Isolation Variables
unsigned long lastPowerBtnTime = 0;
unsigned long lastModeBtnTime = 0;
unsigned long lastResyncTime = 0;
unsigned long lastTimeSigTime = 0;
unsigned long lastTapTime = 0;

bool tapButtonReleased = true;  // Ensures one tap per physical button press
bool lrStickCentered = true;    // Hysteresis latch for Left/Right axis (A1 / VRy)
bool udStickCentered = true;    // Hysteresis latch for Up/Down axis (A2 / VRx)

// 5. setup() runs once on startup or hardware reset
void setup() {
  Serial.begin(9600); // Initialize USB Serial communication at 9600 baud

  // Enable internal pull-up resistors (pressed button reads LOW)
  pinMode(JOY_TAP_PIN, INPUT_PULLUP);
  pinMode(MODE_BTN_PIN, INPUT_PULLUP);
  pinMode(POWER_BTN_PIN, INPUT_PULLUP);

  // Configure buzzer and LEDs as outputs
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);

  Serial.println("SYSTEM_READY,version=1.4");
}

// Helper function to turn off all three feedback LEDs
void turnOffAllLeds() {
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(YELLOW_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);
}

// Reads the analog potentiometer (0-1023) and maps it to 0-200 BPM
int getCurrentBpm() {
  rawPotValue = analogRead(POT_PIN); // Save raw value (0-1023)
  return map(rawPotValue, 0, 1023, 0, 200); // Convert to 0-200 BPM
}

// Enables two-way communication for Pause, Mode, Time Signature, and Reset.
void readDashboardCommands(unsigned long now) {
  if (Serial.available() == 0) return; // Keep metronome timing uninterrupted if no command arrived

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();

  // 1. Pause or Resume (PAUSE=1 -> Pause, PAUSE=0 -> Resume)
  if (cmd == "PAUSE=1") {
    isProgramOn = false;
    turnOffAllLeds();
    noTone(BUZZER_PIN);
    Serial.println("EVENT,type=POWER_OFF");
  } 
  else if (cmd == "PAUSE=0") {
    isProgramOn = true;
    lastBeatTime = now;
    beatCounter = 0;
    blindCountInBeats = 0;
    Serial.println("EVENT,type=POWER_ON");
  }
  // 2. Switch Mode (MODE=0 Metronome, MODE=1 Sound Game, MODE=2 Blind Game)
  else if (cmd.startsWith("MODE=")) {
    isProgramOn = true;
    currentMode = constrain(cmd.substring(5).toInt(), 0, 2);
    lastBeatTime = now;
    beatCounter = 0;
    blindCountInBeats = 0;
    hitStreak = 0;
    turnOffAllLeds();

    if (currentMode == 0) {
      digitalWrite(GREEN_LED_PIN, HIGH);
      Serial.println("EVENT,type=MODE_METRONOME");
    } else if (currentMode == 1) {
      digitalWrite(YELLOW_LED_PIN, HIGH);
      Serial.println("EVENT,type=MODE_GAME_SOUND");
    } else {
      digitalWrite(RED_LED_PIN, HIGH);
      Serial.println("EVENT,type=MODE_GAME_BLIND");
    }
    ledOffTime = now + 220;
  }
  // 3. Change Time Signature (SIG=3, SIG=4, or SIG=5)
  else if (cmd.startsWith("SIG=")) {
    int newSig = cmd.substring(4).toInt();
    if (newSig >= 3 && newSig <= 5) {
      beatsPerBar = newSig;
      if (beatCounter >= beatsPerBar) beatCounter = 0;
      blindCountInBeats = 0;
      Serial.print("EVENT,type=TIME_SIG,dir=WEB,beats=");
      Serial.println(beatsPerBar);
    }
  }
  // 4. Reset streak and 4-bar count-in (RESET)
  else if (cmd == "RESET") {
    hitStreak = 0;
    beatCounter = 0;
    blindCountInBeats = 0;
    lastBeatTime = now;
    turnOffAllLeds();
    digitalWrite(RED_LED_PIN, HIGH);
    ledOffTime = now + 150;
    Serial.println("EVENT,type=RESET_4_BARS");
  }
}

// Handles both tactile buttons (On/Off Pause and 3-Mode Switching)
void checkButtons(unsigned long now) {
  // Bottom button (Pin D4): Toggle program On / Off (Pause)
  if (digitalRead(POWER_BTN_PIN) == LOW && (now - lastPowerBtnTime > 300)) {
    lastPowerBtnTime = now;
    isProgramOn = !isProgramOn;

    if (!isProgramOn) {
      turnOffAllLeds();
      noTone(BUZZER_PIN);
      Serial.println("EVENT,type=POWER_OFF");
    } else {
      lastBeatTime = now;
      beatCounter = 0;
      blindCountInBeats = 0;
      Serial.println("EVENT,type=POWER_ON");
    }
  }

  // Do not process other controls while the trainer is paused
  if (!isProgramOn) return;

  // Top button (Pin D3): Cycle through modes 0 -> 1 -> 2 -> 0
  if (digitalRead(MODE_BTN_PIN) == LOW && (now - lastModeBtnTime > 300)) {
    lastModeBtnTime = now;
    currentMode = (currentMode + 1) % 3;
    lastBeatTime = now;
    beatCounter = 0;
    blindCountInBeats = 0;
    hitStreak = 0;
    turnOffAllLeds();

    // Flash the corresponding LED briefly to confirm the active mode
    if (currentMode == 0) {
      digitalWrite(GREEN_LED_PIN, HIGH);
      Serial.println("EVENT,type=MODE_METRONOME");
    } else if (currentMode == 1) {
      digitalWrite(YELLOW_LED_PIN, HIGH);
      Serial.println("EVENT,type=MODE_GAME_SOUND");
    } else {
      digitalWrite(RED_LED_PIN, HIGH);
      Serial.println("EVENT,type=MODE_GAME_BLIND");
    }

    ledOffTime = now + 220;
  }
}

// Handles Joystick axes (Wires pointing UP: VRy -> A1, VRx -> A2):
// - Physical Right (lrVal < 180): Increase beats per bar (3 -> 4 -> 5)
// - Physical Left  (lrVal > 840): Decrease beats per bar (5 -> 4 -> 3)
// - Physical Up/Down (A2): Reset hit streak & replay 4-bar audible count-in
void checkJoystickAxes(unsigned long now) {
  int lrVal = analogRead(JOY_LR_PIN); // A1 (VRy): Right (~0) <-> Center (~512) <-> Left (~1023)
  int udVal = analogRead(JOY_UD_PIN); // A2 (VRx): Up/Down axis

  int lrOffset = abs(lrVal - 512);
  int udOffset = abs(udVal - 512);

  // Re-arm Left/Right latch only when stick returns inside the center deadzone
  if (lrOffset < 140) {
    lrStickCentered = true;
  }

  // Re-arm Up/Down latch only when stick returns inside the center deadzone
  if (udOffset < 140) {
    udStickCentered = true;
  }

  // --- Physical Left/Right (A1 / VRy): Time Signature Adjustment (3/4 <-> 4/4 <-> 5/4) ---
  if (lrStickCentered && udOffset < 180 && (now - lastTimeSigTime > 280)) {
    if (lrVal < 180) {
      // Pushed RIGHT -> Increase beats per bar (3 -> 4 -> 5)
      lrStickCentered = false;
      lastTimeSigTime = now;

      if (beatsPerBar < 5) {
        beatsPerBar++;
      }
      if (beatCounter >= beatsPerBar) {
        beatCounter = 0;
      }
      blindCountInBeats = 0;

      turnOffAllLeds();
      digitalWrite(GREEN_LED_PIN, HIGH); // Green pulse confirms higher beat count
      ledOffTime = now + 130;

      Serial.print("EVENT,type=TIME_SIG,dir=RIGHT,beats=");
      Serial.println(beatsPerBar);
    } else if (lrVal > 840) {
      // Pushed LEFT -> Decrease beats per bar (5 -> 4 -> 3)
      lrStickCentered = false;
      lastTimeSigTime = now;

      if (beatsPerBar > 3) {
        beatsPerBar--;
      }
      if (beatCounter >= beatsPerBar) {
        beatCounter = 0;
      }
      blindCountInBeats = 0;

      turnOffAllLeds();
      digitalWrite(YELLOW_LED_PIN, HIGH); // Yellow pulse confirms lower beat count
      ledOffTime = now + 130;

      Serial.print("EVENT,type=TIME_SIG,dir=LEFT,beats=");
      Serial.println(beatsPerBar);
    }
  }

  // --- Physical Up/Down (A2 / VRx): Reset Streak & Replay 4-Bar Count-In ---
  if (udStickCentered && lrOffset < 180 && (now - lastResyncTime > 280)) {
    if (udVal < 180 || udVal > 840) {
      udStickCentered = false;
      lastResyncTime = now;

      blindCountInBeats = 0;
      beatCounter = 0;
      hitStreak = 0;
      lastBeatTime = now;

      turnOffAllLeds();
      digitalWrite(RED_LED_PIN, HIGH); // Red pulse confirms reset
      ledOffTime = now + 150;

      Serial.println("EVENT,type=RESET_4_BARS");
    }
  }
}

// Evaluates beat-tapping precision using tempo-adaptive timing windows
void checkBeatTap(unsigned long now, int bpm) {
  // Only score taps during Game modes (1 or 2) when tempo is above 0 BPM
  if (currentMode == 0 || bpm == 0) return;

  int tapState = digitalRead(JOY_TAP_PIN);

  // Detect release so holding the stick down does not trigger repeated hits
  if (tapState == HIGH) {
    tapButtonReleased = true;
    return;
  }

  if (tapState == LOW && tapButtonReleased && (now - lastTapTime > 100)) {
    tapButtonReleased = false;
    lastTapTime = now;

    // Calculate timing error (in ms) relative to the nearest beat
    long sinceLastBeat = (long)(now - lastBeatTime);
    long toNextBeat = (long)beatInterval - sinceLastBeat;

    // Positive diffMs = late tap; Negative diffMs = early tap
    long diffMs = (sinceLastBeat <= toNextBeat) ? sinceLastBeat : -toNextBeat;
    long absDiff = abs(diffMs);

    // Scale tolerance windows proportionally to beatInterval (25% Green, 43% Yellow)
    long perfectWindow = constrain((long)(beatInterval * 25 / 100), 80, 140);
    long almostWindow = constrain((long)(beatInterval * 43 / 100), 130, 235);

    // Add a 15 ms grace buffer in Blind Mode (Mode 2) where audio is muted
    if (currentMode == 2) {
      perfectWindow += 15;
      almostWindow += 15;
    }

    turnOffAllLeds();
    String rating = "MISS";

    if (absDiff <= perfectWindow) {
      rating = "PERFECT";
      hitStreak++;
      digitalWrite(GREEN_LED_PIN, HIGH);  // Green LED: On beat
    } else if (absDiff <= almostWindow) {
      rating = "ALMOST";
      digitalWrite(YELLOW_LED_PIN, HIGH); // Yellow LED: Close / almost on beat
    } else {
      rating = "MISS";
      hitStreak = 0;
      digitalWrite(RED_LED_PIN, HIGH);    // Red LED: Completely off beat
    }

    ledOffTime = now + 180;

    // Transmit structured hit telemetry to Node-RED
    Serial.print("HIT,bpm=");
    Serial.print(bpm);
    Serial.print(",diff=");
    Serial.print(diffMs);
    Serial.print(",rating=");
    Serial.print(rating);
    Serial.print(",streak=");
    Serial.print(hitStreak);
    Serial.print(",mode=");
    Serial.println(currentMode);
  }
}

// Plays audio and visual cues for each metronome beat depending on active mode
void playMetronomeBeat(unsigned long now, int beatNum) {
  // Mode 0: Standard Metronome (Audio click + Visual LED pulse)
  if (currentMode == 0) {
    turnOffAllLeds();
    if (beatNum == 1) {
      digitalWrite(GREEN_LED_PIN, HIGH);  // Downbeat visual accent
      tone(BUZZER_PIN, 1000, 55);         // 1000 Hz high-pitch accent
    } else {
      digitalWrite(YELLOW_LED_PIN, HIGH); // Secondary beat pulse
      tone(BUZZER_PIN, 600, 45);          // 600 Hz regular click
    }
    ledOffTime = now + 70;
  }
  // Mode 1: Sound Game (Audio click only; LEDs reserved for tap feedback)
  else if (currentMode == 1) {
    if (beatNum == 1) {
      tone(BUZZER_PIN, 1000, 55);
    } else {
      tone(BUZZER_PIN, 600, 45);
    }
  }
  // Mode 2: Blind Game (4 full bars of audible count-in, then silent internal clock)
  else if (currentMode == 2) {
    int countInLimit = beatsPerBar * 4;
    if (blindCountInBeats < countInLimit) {
      blindCountInBeats++;
      if (beatNum == 1) {
        tone(BUZZER_PIN, 1000, 55);
      } else {
        tone(BUZZER_PIN, 600, 45);
      }
    }
  }
}

// 6. Main non-blocking execution loop
void loop() {
  unsigned long now = millis();

  readDashboardCommands(now); // Check for commands from the web dashboard
  checkButtons(now);
  if (!isProgramOn) return;

  // Automatically turn off temporary LED flashes when their timer expires
  if (ledOffTime > 0 && now >= ledOffTime) {
    turnOffAllLeds();
    ledOffTime = 0;
  }

  checkJoystickAxes(now);

  int bpm = getCurrentBpm();

  // Pause beat generation safely when potentiometer is at 0 BPM
  if (bpm == 0) {
    noTone(BUZZER_PIN);
    return;
  }

  // Calculate milliseconds per beat (60,000 ms = 1 minute)
  beatInterval = 60000UL / (unsigned long)bpm;

  // Trigger a new metronome beat at the exact interval
  if (now - lastBeatTime >= beatInterval) {
    lastBeatTime = now;
    beatCounter++;
    if (beatCounter > beatsPerBar) {
      beatCounter = 1;
    }

    playMetronomeBeat(now, beatCounter);

    // Stream live beat telemetry to Serial Monitor / Node-RED (with raw 0-1023 value)
    Serial.print("BEAT,raw=");
    Serial.print(rawPotValue);
    Serial.print(",bpm=");
    Serial.print(bpm);
    Serial.print(",beat=");
    Serial.print(beatCounter);
    Serial.print(",sig=");
    Serial.print(beatsPerBar);
    Serial.print(",mode=");
    Serial.println(currentMode);
  }

  // Continuously check for user beat taps
  checkBeatTap(now, bpm);
}