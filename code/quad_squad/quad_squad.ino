// =====================================================================
//  QUAD SQUAD — Quadriceps Strength Device
//  Arduino Uno + DFRobot LCD Keypad Shield + HX711 + 500 kg bellows
//  compression load cell (WWA4M1C1)
//  Version 1.1 (handoff) – screen and button changes only; the way force,
//  torque, N·m/kg, best trial and LSI are measured and calculated is the
//  same as version 1.0, which was used for all verification testing.
// =====================================================================
//
//  SETUP
//    Library: "HX711" by Bogdan Necula (Tools > Manage Libraries)
//    CAL_FACTOR below was calibrated on 11/30/2026 with a 21 kg known
//    weight placed on the shin pad face (read 21.1 kg after calibration).
//    It can also be re-calibrated on the device without a laptop:
//    hold OK while switching the power on (see CALIBRATION below).
//
//  WIRING
//    HX711      DT -> D2     SCK -> D3     VCC -> 5V     GND -> GND
//    Load cell  red -> E+    black -> E-   green -> A+   white -> A-
//
//  BUTTONS  (enclosure label = shield button)
//    OK  = SELECT   confirm / start trial / end trial
//    <   = LEFT     go back
//    +   = UP       increase value (hold to scroll, scrolls faster after 2 s)
//    -   = DOWN     decrease value (hold to scroll); summary on results
//    (on the body mass screen, < switches between lb and kg)
//    N   = RIGHT    new patient (on a finished result screen, asks first)
//    R   = RST      hardware reset (restarts the Arduino)
//
//  SCREEN ORDER
//    Body mass -> Injured leg -> Test leg -> Pad hole -> Knee angle
//    -> Check: angle pin in the right hole -> Check: shin pad facing the
//    test leg (only asked when the test leg changes) -> Ready -> Trial
//    -> Result (with a 45 s rest countdown between trials)
//
//  TRIAL SETS
//    Each leg / angle / pad / mass combination is tested MIN_TRIALS
//    times; the BEST trial is the reported result (as in published
//    HHD / ForceFrame / Tindeq validation protocols). If the last trial
//    was the best so far, another trial is added (up to MAX_TRIALS)
//    until there is no improvement. Changing any setting starts a new set
//    (the device asks before throwing away an unfinished set).
//
//    Patient instructions per trial: relax, 3-2-1 countdown, build up
//    over ~2 s, push as hard as possible and HOLD ~3-5 s (no kicking).
//    The trial screen counts the seconds of the push to help with the hold.
//    Rest 45-60 s between trials.
//
//  NEW PATIENT
//    Power switch off/on (or R button) - everything resets.
//    N on a finished result screen does the same (after OK to confirm)
//    but keeps the last settings as a starting point.
//
//  RESULTS (screen only - no laptop in clinic)
//    After a finished set the bottom line cycles through:
//      Nm/kg of the best trial -> LSI (once both legs are done at that
//      angle) -> button hints.
//    LSI = injured / uninjured x 100, using each leg's best trial.
//    - on a finished result opens a SUMMARY of every angle tested:
//      "90° R2.85 L2.41" (Nm/kg)  /  "LSI 85%"   +/- = angle, < = back
//    Results are kept until power-off, R, or N (new patient).
//    Write results down before switching off.
//
//  CALIBRATION (no laptop needed)
//    1. Hold OK while switching the power on.
//    2. Follow the screens: leave the pad empty, then place a known weight
//       on the shin pad face (facing up), centered over the load cell.
//    3. Enter the weight with +/- and press OK. The new factor is shown;
//       OK saves it (it is kept after power-off), < cancels.
//    On the first calibration screen, - restores the original factor
//    (CAL_FACTOR below).
//
//  SAFEGUARDS
//    - A trial with a peak under MIN_PUSH_KG is thrown out ("No push
//      detected") and doesn't count toward the set.
//    - LOW BATTERY flashes every 30 s once the 5V rail drops below
//      LOW_BATT_MV (measured internally, no extra wiring). This only
//      happens when the 9V is nearly flat. The internal 1.1V reference
//      varies +/-10% between boards: to calibrate, measure the 5V pin with
//      a multimeter, compare it with the "Supply" value shown on the
//      startup screen, and scale VCC_CAL by (multimeter V / screen V).
//
//  SERIAL (optional, bench testing only)
//    If a laptop is plugged in, each trial is also printed as CSV at
//    57600 baud, with "BEST" and "MEAN" rows after each set.
// =====================================================================

#include <LiquidCrystal.h>
#include <EEPROM.h>
#include "HX711.h"


// ============================ SETTINGS ===============================

const float CAL_FACTOR         = 4871.0;  // HX711 counts per kg (21 kg weight, 11/30/2026)
const bool  GRAVITY_CORRECTION = true;    // add lower-leg weight torque
const int   MIN_TRIALS         = 3;       // max-effort trials per setting
const int   MAX_TRIALS         = 5;       // cap on extra trials
const float MIN_PUSH_KG        = 2.0;     // peak below this = no real push, redo
const bool  START_IN_LB        = true;    // body mass entry starts in lb (< toggles)
const long  LOW_BATT_MV        = 4750;    // warn when the 5V rail drops below this
const long  VCC_CAL            = 1125300; // 1.1V ref x 1023 x 1000; tune per board
const int   REST_S             = 45;      // rest countdown between trials (s)

// Saved calibration (EEPROM). Only used if someone re-calibrates on the
// device; otherwise CAL_FACTOR above is used.
const long  CAL_MAGIC          = 0x51534331;  // marks a valid saved factor
const int   EE_MAGIC_ADDR      = 0;
const int   EE_FACTOR_ADDR     = 4;
const float CAL_MIN            = 1000.0;  // sanity range for a saved factor
const float CAL_MAX            = 20000.0;


// ============================ HARDWARE ===============================

const int HX_DT  = 2;
const int HX_SCK = 3;

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);      // DFRobot LCD Keypad Shield pins
HX711 scale;


// ============================ CONSTANTS ==============================

const float G       = 9.81;               // m/s^2
const float IN_TO_M = 0.0254;

const int ANGLES[4] = {0, 30, 60, 90};    // selectable knee angles (deg)
const int PAD_MIN   = 10;                 // pad hole range, inches from pivot
const int PAD_MAX   = 17;

const char DEG = (char)223;               // degree symbol on this LCD

// Lower leg (shank + foot), Winter anthropometrics:
//   mass  = 6.1% of body mass
//   COM   = 60.6% of knee-to-ankle length (approximated by pad distance)
const float LEG_MASS_FRACTION = 0.061;
const float LEG_COM_FRACTION  = 0.606;


// ============================== STATE ================================

enum Btn   { NONE, RIGHT, UP, DOWN, LEFT, SELECT };
enum State { SET_MASS, SET_INJURED, SET_LEG, SET_PAD, SET_ANGLE,
             CHECK_PIN, CHECK_PAD, READY, TESTING, RESULT, SUMMARY,
             CONFIRM_DISCARD, CONFIRM_NEW };

State state  = SET_MASS;
bool  redraw = true;

float calFactor = CAL_FACTOR;             // factor in use (CAL_FACTOR or saved)

// Test settings
bool  massLb    = START_IN_LB;            // entering body mass in lb?
int   massEntry = START_IN_LB ? 155 : 70; // value as entered (lb or kg)
float massKg    = START_IN_LB ? 155 / 2.20462 : 70;  // always kg, used in math
char  injured  = 'R';                     // injured leg (for LSI)
char  leg      = 'R';                     // leg being tested now
int   padIn    = 14;
int   angleIdx = 3;                       // starts at 90 deg
char  padSide  = 0;                       // leg the shin pad was last confirmed for

// Test results
float peakKg   = 0;
int   trialNum = 0;

// Current set of trials (all with the same settings)
float setSumKg  = 0;                      // sum of peak kg in this set
float setBestKg = 0;                      // best peak kg in this set
bool  lastWasBest = false;                // did the latest trial set a new best?
int   setCount = 0;                       // trials finished in this set
char  setLeg   = 0;                       // settings the set was run with
int   setPad   = 0, setAngle = 0;
float setMass  = 0;

// Battery
bool          lowBattery  = false;
unsigned long lastBattChk = 0, lastBattWarn = 0;

// Result screen
unsigned long lastFlip = 0;
int           page     = 0;               // which bottom-line message is showing
int           sumIdx   = 0;               // angle shown on the summary screen
unsigned long restStart = 0;              // when the last trial ended

// Trial screen (display only)
unsigned long pushStart = 0;              // when the current push began (0 = not yet)

// Best torque (Nm) for each leg [R=0, L=1] at each angle; 0 = not tested
float bestT[2][4];


// ============================= BUTTONS ===============================

// Analog values measured on our shield:
//   none 1023 | RIGHT 0 | UP 207 | DOWN 408 | LEFT 624 | SELECT 824
Btn readButton() {
  int v = analogRead(A0);
  if (v < 103) return RIGHT;
  if (v < 307) return UP;
  if (v < 516) return DOWN;
  if (v < 724) return LEFT;
  if (v < 923) return SELECT;
  return NONE;
}

// One press = one event. Holding UP or DOWN auto-repeats, and repeats
// faster after 2 s (handy for body mass in lb).
Btn getPress() {
  static Btn last = NONE;
  static unsigned long pressedAt = 0, lastRepeat = 0;

  Btn b = readButton();
  unsigned long now = millis();

  if (b == NONE) {
    last = NONE;
    return NONE;
  }

  // New press: debounce, then report once
  if (b != last) {
    delay(30);
    if (readButton() != b) return NONE;
    last = b;
    pressedAt = lastRepeat = now;
    return b;
  }

  // Held UP/DOWN: repeat after 500 ms, every 120 ms (every 40 ms after 2 s)
  unsigned long every = (now - pressedAt > 2000) ? 40 : 120;
  if ((b == UP || b == DOWN) && now - pressedAt > 500 && now - lastRepeat > every) {
    lastRepeat = now;
    return b;
  }

  return NONE;
}

// Wait for any button press (used by the calibration screens)
Btn waitPress() {
  Btn b = NONE;
  while ((b = getPress()) == NONE) {}
  return b;
}


// ============================= DISPLAY ===============================

// Clear the screen and write both lines
void show(const String &l1, const String &l2) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(l1);
  lcd.setCursor(0, 1); lcd.print(l2);
}

// Rewrite one line without clearing (pads with spaces to erase old text)
void line(int row, const String &text) {
  String t = text;
  while (t.length() < 16) t += ' ';
  lcd.setCursor(0, row);
  lcd.print(t);
}

// Left-aligned text + right-aligned text on one 16-character line.
// If both don't fit, the right-hand text is dropped.
String fit(const String &left, const String &right) {
  String t = left;
  while (t.length() + right.length() < 16) t += ' ';
  if (t.length() + right.length() > 16) return left;
  return t + right;
}

String legName(char l) { return l == 'R' ? "RIGHT" : "LEFT"; }

// "T2/3" for the first MIN_TRIALS trials, "T4+" for extra trials
String trialLabel(int n) {
  if (n <= MIN_TRIALS) return "T" + String(n) + "/" + String(MIN_TRIALS);
  return "T" + String(n) + "+";
}


// ============================== MATH =================================

float padMeters() {
  return padIn * IN_TO_M;
}

// Torque from the weight of the lower leg (0 deg = most, 90 deg = none)
float gravityTorque() {
  if (!GRAVITY_CORRECTION) return 0;

  float legMass  = LEG_MASS_FRACTION * massKg;
  float comM     = LEG_COM_FRACTION * padMeters();
  float angleRad = ANGLES[angleIdx] * PI / 180.0;

  return legMass * G * comM * cos(angleRad);
}

// Knee extension torque (Nm) for a given pad force in kg
float torqueFor(float kg) {
  return kg * G * padMeters() + gravityTorque();
}

// Peak knee extension torque (Nm) for the current trial
float peakTorque() {
  return torqueFor(peakKg);
}


// ============================ TRIAL SETS =============================

// Done after MIN_TRIALS, unless the last trial improved (then keep going,
// up to MAX_TRIALS)
bool setComplete() {
  if (setCount >= MAX_TRIALS) return true;
  return setCount >= MIN_TRIALS && !lastWasBest;
}

// Record a finished trial's peak into the set
void addTrial(float kg) {
  lastWasBest = (setCount == 0 || kg > setBestKg);
  if (lastWasBest) setBestKg = kg;
  setSumKg += kg;
  setCount++;
}

float avgKg() {
  return setCount > 0 ? setSumKg / setCount : 0;
}

// True if the current settings match the set in progress
bool sameSettings() {
  return leg == setLeg && padIn == setPad &&
         angleIdx == setAngle && massKg == setMass;
}

// Which trial of the set the next START will be (1 = new set)
int nextInSet() {
  if (setComplete() || !sameSettings()) return 1;
  return setCount + 1;
}

int  legIdx(char l)   { return l == 'R' ? 0 : 1; }
char otherLeg(char l) { return l == 'R' ? 'L' : 'R'; }

bool hasResult(char l, int a) {
  return bestT[legIdx(l)][a] > 0;
}

bool anyResults() {
  for (int a = 0; a < 4; a++)
    if (hasResult('R', a) || hasResult('L', a)) return true;
  return false;
}

// Limb symmetry index (%) at angle index a, or -1 if a leg is missing
float lsiAt(int a) {
  char u = otherLeg(injured);
  if (!hasResult(injured, a) || !hasResult(u, a)) return -1;
  return 100.0 * bestT[legIdx(injured)][a] / bestT[legIdx(u)][a];
}

// Clear everything for a new patient
void clearResults() {
  for (int l = 0; l < 2; l++)
    for (int a = 0; a < 4; a++) bestT[l][a] = 0;
  trialNum  = 0;
  setCount  = 0;
  setSumKg  = 0;
  setBestKg = 0;
}

// Called at START: begin a fresh set if the last one is done or settings changed
void startSetIfNeeded() {
  if (nextInSet() == 1) {
    setCount  = 0;
    setSumKg  = 0;
    setBestKg = 0;
    setLeg    = leg;
    setPad   = padIn;
    setAngle = angleIdx;
    setMass  = massKg;
  }
}


// ============================ DATA LOG ===============================

void printHeader() {
  Serial.println(F("trial,leg,angle_deg,pad_in,mass_kg,peak_kg,force_N,torque_Nm,torque_Nm_per_kg"));
}

// CSV: trial,leg,angle_deg,pad_in,mass_kg,peak_kg,force_N,torque_Nm,torque_Nm_per_kg
void logRow(const String &label, float kg) {
  float forceN = kg * G;
  float t      = torqueFor(kg);

  Serial.print(label);             Serial.print(',');
  Serial.print(leg);               Serial.print(',');
  Serial.print(ANGLES[angleIdx]);  Serial.print(',');
  Serial.print(padIn);             Serial.print(',');
  Serial.print(massKg, 1);         Serial.print(',');
  Serial.print(kg, 2);             Serial.print(',');
  Serial.print(forceN, 1);         Serial.print(',');
  Serial.print(t, 1);              Serial.print(',');
  Serial.println(t / massKg, 3);
}

// Log this trial, plus the set average once the set is finished
void logResult() {
  logRow(String(trialNum), peakKg);
  if (setComplete()) {
    logRow("BEST", setBestKg);
    logRow("MEAN", avgKg());
  }
}


// ============================= BATTERY ===============================

// Measure the Uno's own 5V rail (mV) against its internal 1.1V reference.
// No extra wiring. While the 9V battery is healthy the regulator holds this
// at ~5000 mV; it starts dropping once the battery is nearly flat.
long readVccMv() {
  ADMUX = _BV(REFS0) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);   // read 1.1V ref vs AVcc
  delay(2);                                                 // let the ref settle
  ADCSRA |= _BV(ADSC);
  while (bit_is_set(ADCSRA, ADSC)) {}
  uint8_t low  = ADCL;                                      // ADCL must be read first
  uint8_t high = ADCH;
  long raw = (high << 8) | low;
  analogRead(A0);                                           // restore normal ADC setup
  return raw > 0 ? VCC_CAL / raw : 0;
}

// Check every 10 s (not during a trial). Once low, stays low until power-off.
void checkBattery() {
  if (lowBattery || millis() - lastBattChk < 10000) return;
  lastBattChk = millis();
  if (readVccMv() < LOW_BATT_MV) lowBattery = true;
}


// ============================ CALIBRATION ============================

// Use a factor saved by on-device calibration, if there is a valid one
void loadCalibration() {
  long  magic = 0;
  float f     = 0;
  EEPROM.get(EE_MAGIC_ADDR, magic);
  EEPROM.get(EE_FACTOR_ADDR, f);
  if (magic == CAL_MAGIC && f > CAL_MIN && f < CAL_MAX) calFactor = f;
  else                                                  calFactor = CAL_FACTOR;
}

// On-device calibration with one known weight (entered when OK is held at
// power-on). Uses the same formula as the manual method:
//   new factor = old factor x (reading / true weight)
void calibrate() {
  show("CALIBRATION", "OK=go -=dflt <=x");
  while (readButton() != NONE) {}         // wait for OK from power-on to be released
  Btn b = waitPress();

  if (b == LEFT) return;                  // exit, keep current factor
  if (b == DOWN) {                        // restore the original CAL_FACTOR
    EEPROM.put(EE_MAGIC_ADDR, (long)0);
    calFactor = CAL_FACTOR;
    scale.set_scale(calFactor);
    show("Default factor", String(calFactor, 0) + " restored");
    delay(2000);
    return;
  }

  show("Pad EMPTY, face", "up. OK=zero");
  while (waitPress() != SELECT) {}
  show("Zeroing...", "Don't touch pad");
  scale.set_scale(calFactor);
  scale.tare(20);

  int knownKg = 20;
  redraw = true;
  while (true) {
    if (redraw) {
      show("Known wt: " + String(knownKg) + " kg", "+/- OK=read <=x");
      redraw = false;
    }
    b = getPress();
    if (b == UP   && knownKg < 200) { knownKg++; redraw = true; }
    if (b == DOWN && knownKg > 5)   { knownKg--; redraw = true; }
    if (b == LEFT) { scale.set_scale(calFactor); return; }
    if (b == SELECT) break;
  }

  show("Place weight,", "center. OK=read");
  while (waitPress() != SELECT) {}
  show("Reading...", "Keep still");
  float reading = scale.get_units(20);

  if (reading < 1.0) {
    show("No weight seen", "Not saved");
    delay(2500);
    return;
  }

  float newF = calFactor * reading / knownKg;
  if (newF < CAL_MIN || newF > CAL_MAX) {
    show("Factor out of", "range. Not saved");
    delay(2500);
    return;
  }

  show("Read " + String(reading, 1) + " kg", "New " + String(newF, 0) + " OK=sv");
  while (true) {
    b = waitPress();
    if (b == SELECT) {
      EEPROM.put(EE_FACTOR_ADDR, newF);
      EEPROM.put(EE_MAGIC_ADDR, CAL_MAGIC);
      calFactor = newF;
      scale.set_scale(calFactor);
      show("Saved. Check", "with a weight.");
      delay(2500);
      return;
    }
    if (b == LEFT) {
      show("Cancelled", "Not saved");
      delay(1500);
      return;
    }
  }
}


// ============================== SETUP ================================

void setup() {
  Serial.begin(57600);
  lcd.begin(16, 2);
  bool wantCal = (readButton() == SELECT);   // OK held at power-on

  show("  QUAD SQUAD", "Supply " + String(readVccMv() / 1000.0, 2) + "V");
  delay(1500);                            // time to read it (for calibration)

  loadCalibration();
  scale.begin(HX_DT, HX_SCK);
  scale.set_scale(calFactor);

  if (!scale.wait_ready_timeout(2000)) {
    show("SENSOR ERROR", "Check HX711 wire");
    while (true) {}                       // halt
  }

  if (wantCal) calibrate();

  show("Keep pad empty", "Starting...");
  scale.tare(10);                         // keep load cell unloaded at power-up
  delay(800);

  printHeader();
  redraw = true;
}


// ============================ MAIN LOOP ==============================

void loop() {
  Btn b = getPress();

  // Low-battery warning: flash for 2 s every 30 s, never during a trial
  if (state != TESTING) {
    checkBattery();
    if (lowBattery && millis() - lastBattWarn > 30000) {
      show("LOW BATTERY!", "Charge 9V soon");
      delay(2000);
      lastBattWarn = millis();
      redraw = true;
      b = NONE;
    }
  }

  switch (state) {

    // ---------------- 1. Body mass ----------------
    case SET_MASS: {
      int lo = massLb ? 44 : 20, hi = massLb ? 440 : 200;   // same range in both units
      if (b == UP   && massEntry < hi) { massEntry++; redraw = true; }
      if (b == DOWN && massEntry > lo) { massEntry--; redraw = true; }
      if (b == LEFT) {                                    // < toggles lb / kg
        massEntry = massLb ? (int)(massEntry / 2.20462 + 0.5)
                           : (int)(massEntry * 2.20462 + 0.5);
        massLb = !massLb;
        redraw = true;
      }
      massKg = massLb ? massEntry / 2.20462 : massEntry;
      if (b == SELECT) { state = SET_INJURED; redraw = true; break; }

      if (redraw) {
        show("Body mass: " + String(massEntry) + (massLb ? "lb" : "kg"),
             massLb ? "+/- <=kg OK=ok" : "+/- <=lb OK=ok");
        redraw = false;
      }
      break;
    }

    // ---------------- 2. Injured leg --------------
    case SET_INJURED:
      if (b == UP || b == DOWN) { injured = otherLeg(injured); redraw = true; }
      if (b == LEFT)            { state = SET_MASS; redraw = true; break; }
      if (b == SELECT) {
        leg   = otherLeg(injured);            // test the healthy leg first
        state = SET_LEG;
        redraw = true;
        break;
      }

      if (redraw) {
        show("Injured: " + legName(injured), "+/-=change OK=ok");
        redraw = false;
      }
      break;

    // ---------------- 3. Leg to test --------------
    case SET_LEG:
      if (b == UP || b == DOWN) { leg = otherLeg(leg); redraw = true; }
      if (b == LEFT)            { state = SET_INJURED; redraw = true; break; }
      if (b == SELECT)          { state = SET_PAD;     redraw = true; break; }

      if (redraw) {
        show("Test leg: " + legName(leg),
             leg == injured ? "(injured) +/- OK" : "(healthy) +/- OK");
        redraw = false;
      }
      break;

    // ---------------- 4. Pad hole -----------------
    case SET_PAD:
      if (b == UP   && padIn < PAD_MAX) { padIn++; redraw = true; }
      if (b == DOWN && padIn > PAD_MIN) { padIn--; redraw = true; }
      if (b == LEFT)                    { state = SET_LEG;   redraw = true; break; }
      if (b == SELECT)                  { state = SET_ANGLE; redraw = true; break; }

      if (redraw) {
        show("Pad hole: " + String(padIn) + " in", "Match arm label");
        redraw = false;
      }
      break;

    // ---------------- 5. Knee angle ---------------
    case SET_ANGLE:
      if (b == UP   && angleIdx < 3) { angleIdx++; redraw = true; }
      if (b == DOWN && angleIdx > 0) { angleIdx--; redraw = true; }
      if (b == LEFT)                 { state = SET_PAD;   redraw = true; break; }
      if (b == SELECT)               { state = CHECK_PIN; redraw = true; break; }

      if (redraw) {
        show("Knee angle: " + String(ANGLES[angleIdx]) + DEG, "+/-=change OK=ok");
        redraw = false;
      }
      break;

    // ---------------- 6. Check: angle pin ---------
    case CHECK_PIN:
      if (b == LEFT) { state = SET_ANGLE; redraw = true; break; }
      if (b == SELECT) {
        state  = (padSide == leg) ? READY : CHECK_PAD;  // ask about the pad only if the leg changed
        redraw = true;
        break;
      }

      if (redraw) {
        show("Pin in " + String(ANGLES[angleIdx]) + DEG + " hole,", "fully in? OK=yes");
        redraw = false;
      }
      break;

    // ---------------- 7. Check: shin pad side -----
    case CHECK_PAD:
      if (b == LEFT) { state = CHECK_PIN; redraw = true; break; }
      if (b == SELECT) {
        padSide = leg;
        state   = READY;
        redraw  = true;
        break;
      }

      if (redraw) {
        show("Shin pad facing", legName(leg) + " leg? OK");
        redraw = false;
      }
      break;

    // ---------------- 8. Ready (leg relaxed) ------
    case READY:
      if (b == LEFT) { state = SET_ANGLE; redraw = true; break; }

      if (b == SELECT) {
        startSetIfNeeded();
        show("Zeroing...", "Keep leg relaxed");
        scale.tare(10);
        peakKg = 0;
        pushStart = 0;
        trialNum++;
        state = TESTING;
        redraw = true;
        break;
      }

      if (redraw) {
        show(String(leg) + " " + String(ANGLES[angleIdx]) + DEG + " pad " + String(padIn) + "in",
             fit("Relax " + trialLabel(nextInSet()), "OK=GO"));
        redraw = false;
      }
      break;

    // ---------------- 9. Testing (patient pushes) -
    case TESTING:
      if (redraw) { lcd.clear(); redraw = false; }

      if (scale.is_ready()) {
        float kg = scale.get_units(1);
        if (kg > peakKg) peakKg = kg;

        // Display only: count the seconds since the push began
        if (pushStart == 0 && kg >= MIN_PUSH_KG) pushStart = millis();
        String held = pushStart ? String((millis() - pushStart) / 1000) + "s" : String("PUSH");

        line(0, fit("Now " + String(kg, 1) + " kg", held));
        line(1, fit("MAX " + String(peakKg, 1), "OK=END"));
      }

      if (b == SELECT && peakKg < MIN_PUSH_KG) {   // no real push: discard
        trialNum--;
        show("No push detected", "Redo this trial");
        delay(2000);
        state  = READY;
        redraw = true;
        break;
      }

      if (b == SELECT) {
        addTrial(peakKg);
        if (setComplete()) bestT[legIdx(leg)][angleIdx] = torqueFor(setBestKg);
        state     = RESULT;
        redraw    = true;
        page      = 0;
        lastFlip  = millis();
        restStart = millis();
        logResult();
      }
      break;

    // ---------------- 10. Result ------------------
    case RESULT: {
      bool done = setComplete();
      bool otherPending = !hasResult(otherLeg(leg), angleIdx);
      long restLeft = REST_S - (long)((millis() - restStart) / 1000);

      // Bottom line cycles through a few messages every 2.5 s
      if (millis() - lastFlip > 2500) {
        page++;
        lastFlip = millis();
        redraw   = true;
      }

      if (redraw) {
        // Mid-set: this trial's torque.  Set done: the best trial.
        float  t   = done ? torqueFor(setBestKg) : peakTorque();
        String tag = done ? String("BEST ") : trialLabel(setCount) + " ";
        line(0, tag + String(t, 1) + " Nm");

        String msgs[4];
        int    n = 0;
        msgs[n++] = String(t / massKg, 2) + " Nm/kg";
        if (done) {
          if (lsiAt(angleIdx) >= 0) msgs[n++] = "LSI " + String(lsiAt(angleIdx), 0) + "%";
          msgs[n++] = otherPending ? "<=test other leg" : "<=change setting";
          msgs[n++] = "-=summary N=new";
        } else {
          if (restLeft > 0) msgs[n++] = "Rest " + String(restLeft) + " s";
          msgs[n++] = (setCount >= MIN_TRIALS) ? "Best yet! 1 more" : "OK=next trial";
        }
        line(1, msgs[page % n]);
        redraw = false;
      }

      if (b == SELECT) { state = READY; redraw = true; }        // next trial (or new set)
      if (b == LEFT) {                                          // change leg/pad/angle
        if (!done) { state = CONFIRM_DISCARD; redraw = true; break; }
        if (otherPending) leg = otherLeg(leg);                  // pre-select other leg
        state  = SET_LEG;
        redraw = true;
      }
      if (b == DOWN && anyResults()) {                          // summary of all angles
        sumIdx = angleIdx;
        state  = SUMMARY;
        redraw = true;
      }
      if (b == RIGHT && done) {                                 // new patient (asks first)
        state  = CONFIRM_NEW;
        redraw = true;
      }
      break;
    }

    // ---------------- 11. Summary (all angles) ----
    case SUMMARY: {
      // UP/DOWN step through angles that have a result
      if (b == UP || b == DOWN) {
        int step = (b == DOWN) ? 1 : 3;                         // +1 or -1 (mod 4)
        for (int i = 0; i < 4; i++) {
          sumIdx = (sumIdx + step) % 4;
          if (hasResult('R', sumIdx) || hasResult('L', sumIdx)) break;
        }
        redraw = true;
      }
      if (b == LEFT || b == SELECT) { state = RESULT; redraw = true; break; }

      if (redraw) {
        int a = sumIdx;
        String r = hasResult('R', a) ? String(bestT[0][a] / massKg, 2) : String("--");
        String l = hasResult('L', a) ? String(bestT[1][a] / massKg, 2) : String("--");
        float  s = lsiAt(a);
        line(0, String(ANGLES[a]) + DEG + " R" + r + " L" + l);
        line(1, fit("LSI " + (s >= 0 ? String(s, 0) + "%" : String("--")), "Nm/kg"));
        redraw = false;
      }
      break;
    }

    // ---------------- 12. Confirm: leave unfinished set
    case CONFIRM_DISCARD:
      if (b == SELECT) { state = SET_LEG; redraw = true; break; }   // change settings
      if (b == LEFT)   { state = RESULT;  redraw = true; break; }   // stay in this set

      if (redraw) {
        show("Set not done " + String(setCount) + "/" + String(MIN_TRIALS),
             "OK=change <=stay");
        redraw = false;
      }
      break;

    // ---------------- 13. Confirm: new patient ----
    case CONFIRM_NEW:
      if (b == SELECT) {
        clearResults();
        padSide = 0;
        Serial.println();                                       // blank line between patients
        printHeader();
        state  = SET_MASS;
        redraw = true;
        break;
      }
      if (b == LEFT) { state = RESULT; redraw = true; break; }

      if (redraw) {
        show("New patient?", "Clears! OK  <=no");
        redraw = false;
      }
      break;
  }
}
