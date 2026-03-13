// Monitor CNC Shield outputs: SpnEn(D12)->Nano D2, SpnDir(D13)->Nano D3, CoolEn(A3)->Nano D4
// Prints only when the 3-bit state changes, with 100 ms debounce.

#include <Servo.h>

const uint8_t PIN_SPN_EN  = 2;  // Spindle Enable  (shield D12) -> Nano D2
const uint8_t PIN_SPN_DIR = 3;  // Spindle Dir     (shield D13) -> Nano D3
const uint8_t PIN_COOL_EN = 4;  // Coolant Flood   (shield A3)  -> Nano D4

const int PIN_SERVO_Y = 5;
const int PIN_SERVO_C = 6;
const int PIN_SERVO_M = 7;
const int PIN_SERVO_K = 8;

const int UP_ANGLE_Y = 10;
const int UP_ANGLE_C = 100;
const int UP_ANGLE_M = 10;
const int UP_ANGLE_K = 100;

const int DOWN_ANGLE_Y = 100;
const int DOWN_ANGLE_C = 10;
const int DOWN_ANGLE_M = 100;
const int DOWN_ANGLE_K = 10;

const unsigned long DEBOUNCE_MS = 20;  // debounce time in ms
const unsigned long MOVE_SETTLE_MS = 750; // wait after move before detach

uint8_t lastStable = 0xFF;
uint8_t lastRead   = 0xFF;
unsigned long lastEdgeMs = 0;

Servo penY;
Servo penC;
Servo penM;
Servo penK;

// ---- attach->move->wait->detach helpers (minimal change) ----
void moveY(int angle) {
  if (!penY.attached()) penY.attach(PIN_SERVO_Y);
  penY.write(angle);
  delay(MOVE_SETTLE_MS);
  penY.detach();
}
void moveC(int angle) {
  if (!penC.attached()) penC.attach(PIN_SERVO_C);
  penC.write(angle);
  delay(MOVE_SETTLE_MS);
  penC.detach();
}
void moveM(int angle) {
  if (!penM.attached()) penM.attach(PIN_SERVO_M);
  penM.write(angle);
  delay(MOVE_SETTLE_MS);
  penM.detach();
}
void moveK(int angle) {
  if (!penK.attached()) penK.attach(PIN_SERVO_K);
  penK.write(angle);
  delay(MOVE_SETTLE_MS);
  penK.detach();
}

void liftAllAndDetach() {
  if (!penY.attached()) penY.attach(PIN_SERVO_Y);
  if (!penC.attached()) penC.attach(PIN_SERVO_C);
  if (!penM.attached()) penM.attach(PIN_SERVO_M);
  if (!penK.attached()) penK.attach(PIN_SERVO_K);

  penY.write(UP_ANGLE_Y);
  penC.write(UP_ANGLE_C);
  penM.write(UP_ANGLE_M);
  penK.write(UP_ANGLE_K);

  delay(MOVE_SETTLE_MS);

  penY.detach();
  penC.detach();
  penM.detach();
  penK.detach();
}

uint8_t readBus() {
  uint8_t en   = digitalRead(PIN_SPN_EN)  ? 1 : 0;
  uint8_t dir  = digitalRead(PIN_SPN_DIR) ? 1 : 0;
  uint8_t cool = digitalRead(PIN_COOL_EN) ? 1 : 0;
  return (en << 2) | (dir << 1) | cool;
}

void printBus(uint8_t v) {
  Serial.print(F("State: ["));
  Serial.print((v & 0b100) ? 1 : 0); // SpnEn
  Serial.print(' ');
  Serial.print((v & 0b010) ? 1 : 0); // SpnDir
  Serial.print(' ');
  Serial.print((v & 0b001) ? 1 : 0); // CoolEn
  Serial.print(F("]  bin="));
  Serial.print((v & 0b100) ? 1 : 0);
  Serial.print((v & 0b010) ? 1 : 0);
  Serial.print((v & 0b001) ? 1 : 0);
  Serial.print(F("  dec="));
  Serial.println(v, DEC);
}

// ---- user handlers for the four patterns (unchanged logic) ----
void on00() //Y Active
{
  moveK(DOWN_ANGLE_K);
  Serial.println(F("Mode 00 (DIR=0, EN=0)"));
}

void on01() 
{
  moveC(DOWN_ANGLE_C);
  Serial.println(F("Mode 01 (DIR=0, EN=1)"));
}

void on10() 
{
  moveM(DOWN_ANGLE_M);
  Serial.println(F("Mode 10 (DIR=1, EN=0)"));
}

void on11() 
{
  moveY(DOWN_ANGLE_Y);
  Serial.println(F("Mode 11 (DIR=1, EN=1)"));
}

void onOFF()
{
  liftAllAndDetach();
}

void handleTwoBit(uint8_t v) {
  // v: [EN:bit2][DIR:bit1][COOL:bit0]

  uint8_t cool = (v >> 2) & 0x1;        // NOTE: kept as-is per your code
  Serial.print("Cool: ");
  Serial.println(cool);
  if (!cool) {
    Serial.println(F("OFF"));
    onOFF();
    return;
  }

  uint8_t dir = (v >> 1) & 0x1;  // bit1 = DIR
  uint8_t en  = (v >> 0) & 0x1;  // bit2 = EN

  uint8_t two = (dir << 1) | en; // [DIR EN] packed into 0..3

  switch (two) {
    case 0b00: on00(); break;
    case 0b01: on01(); break;
    case 0b10: on10(); break;
    case 0b11: on11(); break;
  }
}

void setup() {
  Serial.begin(115200);  // make sure Serial Monitor matches
  pinMode(PIN_SPN_EN,  INPUT);
  pinMode(PIN_SPN_DIR, INPUT);
  pinMode(PIN_COOL_EN, INPUT);

  // Keep your initial attach+writes; they’ll detach on first commanded move
  penY.attach(PIN_SERVO_Y);
  penC.attach(PIN_SERVO_C);
  penM.attach(PIN_SERVO_M);
  penK.attach(PIN_SERVO_K);

  penY.write(UP_ANGLE_Y);
  penC.write(UP_ANGLE_C);
  penM.write(UP_ANGLE_M);
  penK.write(UP_ANGLE_K);

  delay(50);
  lastStable = lastRead = readBus();
  printBus(lastStable);
}

void loop() {
  uint8_t now = readBus();

  if (now != lastRead) {         // change detected
    lastRead = now;
    lastEdgeMs = millis();
  }

  if ((millis() - lastEdgeMs) >= DEBOUNCE_MS && now != lastStable) {
    lastStable = now;            // new debounced state
    printBus(lastStable);        // existing log
    handleTwoBit(lastStable);    // run the 4-way handler if coolant is ON
  }
}
