#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <SoftwareSerial.h>

// ---------- ESP32 serial (UNO D2/D3) ----------
SoftwareSerial esp(2, 3); // D2=RX, D3=TX
const long ESP_BAUD = 115200;

// ---------- Obstacle sensor ----------
const uint8_t OBST_PIN = 4;
const bool OBJECT_IS_LOW = true;
const unsigned long COOLDOWN_MS = 4000;
unsigned long lastRun = 0;

// ---------- PCA9685 ----------
Adafruit_PWMServoDriver pwm(0x40);
const uint16_t SERVO_FREQ = 50;

// ---------- Arm channels ----------
const uint8_t CH_BASE     = 0;
const uint8_t CH_SHOULDER = 1;
const uint8_t CH_ELBOW    = 2;
const uint8_t CH_GRIPPER  = 3;

// ================= BASE / BINS =================
const int BASE_HOME = 1000;   

const int BIN_METAL     = BASE_HOME - 300;
const int BIN_CARDBOARD = BASE_HOME - 500;
const int BIN_PAPER     = BASE_HOME - 700;

// ================= ARM RANGES =================
const int SHOULDER_MIN = 1400;
const int SHOULDER_MAX = 2200;

const int ELBOW_MIN = 1400;
const int ELBOW_MAX = 2200;

// Shoulder normal, elbow inverted (IMPORTANT)
const bool SHOULDER_INVERT = false;
const bool ELBOW_INVERT    = true;

// ================= POSES =================
// UP = forward, not vertical
const int ARM_UP_SHOULDER = 1650;
const int ARM_UP_ELBOW    = 1650;

// PICK = down and forward
const int ARM_PICK_SHOULDER = 2200;
const int ARM_PICK_ELBOW    = 2200;

// ================= GRIPPER =================
const int GRIP_OPEN  = 2200;
const int GRIP_CLOSE = 900;
const int GRIP_SQUEEZE_MS = 600;

// ================= MOTION =================
const int SERVO_STEP_US = 5;
const int SERVO_STEP_DELAY_MS = 10;

// ================= STATE =================
int curBase, curShoulder, curElbow, curGrip;
bool espReady = false;

// ---------- Helpers ----------
uint16_t usToCounts(int us) {
  us = constrain(us, 500, 2500);
  return (uint16_t)((us * 4096UL) / 20000UL);
}

int mapJoint(int us, int jmin, int jmax, bool invert) {
  us = constrain(us, jmin, jmax);
  if (!invert) return us;
  return jmin + (jmax - us);
}

void setBase(int us)     { pwm.setPWM(CH_BASE, 0, usToCounts(us)); }
void setShoulder(int us) { pwm.setPWM(CH_SHOULDER, 0, usToCounts(mapJoint(us, SHOULDER_MIN, SHOULDER_MAX, SHOULDER_INVERT))); }
void setElbow(int us)    { pwm.setPWM(CH_ELBOW, 0, usToCounts(mapJoint(us, ELBOW_MIN, ELBOW_MAX, ELBOW_INVERT))); }
void setGrip(int us)     { pwm.setPWM(CH_GRIPPER, 0, usToCounts(us)); }

void moveSlow(void (*fn)(int), int &cur, int target) {
  if (cur < target) {
    for (int u = cur; u <= target; u += SERVO_STEP_US) { fn(u); delay(SERVO_STEP_DELAY_MS); }
  } else {
    for (int u = cur; u >= target; u -= SERVO_STEP_US) { fn(u); delay(SERVO_STEP_DELAY_MS); }
  }
  cur = target;
}

void smoothTo(int b, int s, int e, int g) {
  moveSlow(setShoulder, curShoulder, s);
  moveSlow(setElbow,    curElbow,    e);
  moveSlow(setBase,     curBase,     b);
  moveSlow(setGrip,     curGrip,     g);
}

// ---------- Sensor ----------
bool objectPresent() {
  return digitalRead(OBST_PIN) == (OBJECT_IS_LOW ? LOW : HIGH);
}

// ---------- ESP32 comm ----------
String readLineESP(uint32_t timeoutMs) {
  String line;
  uint32_t t0 = millis();
  while (millis() - t0 < timeoutMs) {
    while (esp.available()) {
      char c = esp.read();
      if (c == '\n') { line.trim(); return line; }
      if (c != '\r') line += c;
    }
  }
  return "";
}

String requestClassification(float &score) {
  esp.print("GO\n");

  String line = readLineESP(8000);
  Serial.print("ESP RAW: ");
  Serial.println(line);

  if (line == "ESP32_READY") {
    line = readLineESP(8000);
    Serial.print("ESP RAW2: ");
    Serial.println(line);
  }

  int comma = line.indexOf(',');
  if (comma < 0) { score = 0; return "unknown"; }

  String label = line.substring(0, comma);
  score = line.substring(comma + 1).toFloat();
  label.toLowerCase();
  return label;
}

int baseForLabel(const String &label) {
  if (label.indexOf("metal") >= 0)     return BIN_METAL;
  if (label.indexOf("cardboard") >= 0) return BIN_CARDBOARD;
  if (label.indexOf("paper") >= 0)     return BIN_PAPER;
  return BIN_CARDBOARD;
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);
  esp.begin(ESP_BAUD);

  pinMode(OBST_PIN, INPUT);

  Wire.begin();
  pwm.begin();
  pwm.setPWMFreq(SERVO_FREQ);
  delay(10);

  curBase = BASE_HOME;
  curShoulder = ARM_UP_SHOULDER;
  curElbow = ARM_UP_ELBOW;
  curGrip = GRIP_OPEN;

  setBase(curBase);
  setShoulder(curShoulder);
  setElbow(curElbow);
  setGrip(curGrip);

  Serial.println("UNO ready. Waiting for ESP32...");
}

// ---------- LOOP ----------
void loop() {

  // Handshake phase
  if (!espReady) {
    if (esp.available()) {
      String line = esp.readStringUntil('\n');
      line.trim();
      if (line == "ESP32_READY") {
        espReady = true;
        Serial.println("ESP32 connected");
      }
    }
    return;
  }

  if (millis() - lastRun < COOLDOWN_MS) return;
  if (!objectPresent()) return;

  delay(200);
  if (!objectPresent()) return;

  lastRun = millis();

  Serial.println("Object detected. Requesting classification...");
  float score = 0;
  String label = requestClassification(score);

  Serial.print("TRASH: ");
  Serial.print(label);
  Serial.print("  SCORE: ");
  Serial.println(score, 3);

  int dropBase = baseForLabel(label);

  smoothTo(BASE_HOME, ARM_UP_SHOULDER, ARM_UP_ELBOW, GRIP_OPEN);
  smoothTo(BASE_HOME, ARM_PICK_SHOULDER, ARM_PICK_ELBOW, GRIP_OPEN);
  smoothTo(BASE_HOME, ARM_PICK_SHOULDER, ARM_PICK_ELBOW, GRIP_CLOSE);
  delay(GRIP_SQUEEZE_MS);
  smoothTo(BASE_HOME, ARM_UP_SHOULDER, ARM_UP_ELBOW, GRIP_CLOSE);
  smoothTo(dropBase, ARM_UP_SHOULDER, ARM_UP_ELBOW, GRIP_CLOSE);
  smoothTo(dropBase, ARM_UP_SHOULDER, ARM_UP_ELBOW, GRIP_OPEN);
  smoothTo(BASE_HOME, ARM_UP_SHOULDER, ARM_UP_ELBOW, GRIP_OPEN);
}