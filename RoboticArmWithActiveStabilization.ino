#include <ESP32Servo.h>
#include <SPI.h>

// =====================
// === PIN DEFINITIONS ==
// =====================
#define PIN_MPU_CS   5
#define PIN_MPU_SCK  18
#define PIN_MPU_MISO 19
#define PIN_MPU_MOSI 23

#define SERVO_LR_PIN 2
#define SERVO_FB_PIN 4

// =====================
// === MPU6500 REGISTERS
// =====================
#define REG_PWR_MGMT_1  0x6B
#define REG_ACCEL_XOUT_H 0x3B
#define REG_GYRO_ZOUT_H  0x47

// =====================
Servo servoLeftRight;
Servo servoForwardBackward;

int lrPos = 90;
int fbPos = 90;

float filteredPitch = 0;
float filteredRoll  = 0;

float yawAngle = 0;
unsigned long lastTime = 0;

// =====================
// === SPI HELPERS =====
// =====================
void mpuWrite(uint8_t reg, uint8_t data) {
  digitalWrite(PIN_MPU_CS, LOW);
  SPI.transfer(reg & 0x7F);  // write
  SPI.transfer(data);
  digitalWrite(PIN_MPU_CS, HIGH);
}

uint8_t mpuRead(uint8_t reg) {
  digitalWrite(PIN_MPU_CS, LOW);
  SPI.transfer(reg | 0x80);  // read
  uint8_t data = SPI.transfer(0x00);
  digitalWrite(PIN_MPU_CS, HIGH);
  return data;
}

int16_t mpuRead16(uint8_t reg) {
  digitalWrite(PIN_MPU_CS, LOW);
  SPI.transfer(reg | 0x80);
  uint8_t high = SPI.transfer(0x00);
  uint8_t low  = SPI.transfer(0x00);
  digitalWrite(PIN_MPU_CS, HIGH);
  return (int16_t)((high << 8) | low);
}

// =====================
// === MPU INIT ========
// =====================
void initMPU() {
  Serial.println("Inicializando MPU6500 (SPI directo)");

  pinMode(PIN_MPU_CS, OUTPUT);
  digitalWrite(PIN_MPU_CS, HIGH);

  SPI.begin(PIN_MPU_SCK, PIN_MPU_MISO, PIN_MPU_MOSI);
  delay(100);

  // Wake up MPU (clear sleep bit)
  mpuWrite(REG_PWR_MGMT_1, 0x00);
  delay(100);

  uint8_t whoami = mpuRead(0x75);
  Serial.print("WHO_AM_I = 0x");
  Serial.println(whoami, HEX);

  if (whoami != 0x70 && whoami != 0x71) {
    Serial.println("MPU no responde correctamente");
  } else {
    Serial.println("MPU listo ✅");
  }
}

// =====================
// === SETUP ===========
// =====================
void setup() {

  Serial.begin(115200);
  delay(1000);

  servoLeftRight.attach(SERVO_LR_PIN);
  servoForwardBackward.attach(SERVO_FB_PIN);

  servoLeftRight.write(lrPos);
  servoForwardBackward.write(fbPos);

  initMPU();

  lastTime = millis();
}

// =====================
// === LOOP ============
// =====================
void loop() {

  unsigned long now = millis();
  float dt = (now - lastTime) / 1000.0;
  lastTime = now;

  int16_t ax = mpuRead16(REG_ACCEL_XOUT_H);
  int16_t ay = mpuRead16(REG_ACCEL_XOUT_H + 2);
  int16_t az = mpuRead16(REG_ACCEL_XOUT_H + 4);
  int16_t gz = mpuRead16(REG_GYRO_ZOUT_H);

  // Convert to g (approx)
  float fax = ax / 16384.0;
  float fay = ay / 16384.0;
  float faz = az / 16384.0;

  // Calculate pitch and roll
  float pitch = atan2(fax, sqrt(fay * fay + faz * faz)) * 180.0 / PI;
  float roll  = atan2(fay, sqrt(fax * fax + faz * faz)) * 180.0 / PI;

  // === YAW usando giroscopio (integración) ===
  float gyroZ = gz / 131.0;   // °/s (sensibilidad por defecto ±250dps)
  yawAngle += gyroZ * dt;

  // pequeño limitador de drift
  yawAngle *= 0.999;

  // === FILTRO SUAVIZADO (Low Pass Filter) ===
  float alpha = 0.1;  // cuanto menor, mas suave (0.05 - 0.2 ideal)

  filteredPitch = filteredPitch + alpha * (pitch - filteredPitch);
  filteredRoll  = filteredRoll  + alpha * (roll  - filteredRoll);

  // Sensibilidad independiente
  float sensitivityYaw = 1.5;  // giro cabeza
  float sensitivityFB  = 1.0;  // arriba/abajo

  int newLr = 90 + (yawAngle * sensitivityYaw);
  int newFb = 90 + (filteredPitch * sensitivityFB);

  newLr = constrain(newLr, 0, 180);
  newFb = constrain(newFb, 0, 180);

  // === DEADZONE para evitar micro vibraciones ===
  if (abs(newLr - lrPos) > 1) {
    lrPos = newLr;
    servoLeftRight.write(lrPos);
  }

  if (abs(newFb - fbPos) > 1) {
    fbPos = newFb;
    servoForwardBackward.write(fbPos);
  }

  Serial.print("Pitch: ");
  Serial.print(filteredPitch);
  Serial.print(" | Yaw: ");
  Serial.print(yawAngle);
  Serial.print(" | ServoLR: ");
  Serial.print(lrPos);
  Serial.print(" | ServoFB: ");
  Serial.println(fbPos);

  delay(20);
}
