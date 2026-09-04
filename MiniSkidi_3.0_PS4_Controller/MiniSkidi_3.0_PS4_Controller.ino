#include <Arduino.h>
#include <ESP32Servo.h>  // by Kevin Harrington
#include <Bluepad32.h>

ControllerPtr myControllers[BP32_MAX_GAMEPADS];

#define rightMotor0 25
#define rightMotor1 26

#define leftMotor0 33
#define leftMotor1 32

#define armMotor0 21
#define armMotor1 19

#define bucketServoPin  23
#define clawServoPin 22

#define auxLights0 18
#define auxLights1 5

Servo bucketServo;
Servo clawServo;

int bucketServoValue = 140;
int clawServoValue = 150;
int servoDelay = 0;
int lightSwitchTime = 0;

bool auxLightsOn = false;

unsigned long lastInputTime = 0;
unsigned long lastDebugPrint = 0;
unsigned long lastWaitPrint = 0;
const unsigned long INPUT_TIMEOUT = 200;

// Bluepad32 axes are ~-512..511. Divide by 4 so the original PS3 thresholds
// (115 to move, 30 deadzone) still apply.
static int stickToPs3(int axisValue) {
  return axisValue / 4;
}

void onConnectedController(ControllerPtr ctl) {
  bool foundEmptySlot = false;
  for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
    if (myControllers[i] == nullptr) {
      Serial.printf("CALLBACK: Controller is connected, index=%d\n", i);
      ControllerProperties properties = ctl->getProperties();
      Serial.printf("Controller model: %s, VID=0x%04x, PID=0x%04x\n", ctl->getModelName().c_str(), properties.vendor_id,
                    properties.product_id);
      myControllers[i] = ctl;
      foundEmptySlot = true;
      break;
    }
  }
  if (!foundEmptySlot) {
    Serial.println("CALLBACK: Controller connected, but could not found empty slot");
  }
}

void onDisconnectedController(ControllerPtr ctl) {
  bool foundController = false;

  for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
    if (myControllers[i] == ctl) {
      Serial.printf("CALLBACK: Controller disconnected from index=%d\n", i);
      myControllers[i] = nullptr;
      foundController = true;
      break;
    }
  }

  if (!foundController) {
    Serial.println("CALLBACK: Controller disconnected, but not found in myControllers");
  }

  digitalWrite(rightMotor0, LOW);
  digitalWrite(rightMotor1, LOW);
  digitalWrite(leftMotor0, LOW);
  digitalWrite(leftMotor1, LOW);
  digitalWrite(armMotor0, LOW);
  digitalWrite(armMotor1, LOW);
}

void processDrive(int axisXValue, int axisYValue) {
  int LXValue = stickToPs3(axisXValue);
  int LYValue = stickToPs3(axisYValue);

  if (LXValue > 115)
  {
    digitalWrite(rightMotor0, LOW);
    digitalWrite(rightMotor1, HIGH);
    digitalWrite(leftMotor0, HIGH);
    digitalWrite(leftMotor1, LOW);
  }
  if (LXValue < -115)
  {
    digitalWrite(rightMotor0, HIGH);
    digitalWrite(rightMotor1, LOW);
    digitalWrite(leftMotor0, LOW);
    digitalWrite(leftMotor1, HIGH);
  }

  if (LYValue > 115)
  {
    digitalWrite(rightMotor0, LOW);
    digitalWrite(rightMotor1, HIGH);
    digitalWrite(leftMotor0, LOW);
    digitalWrite(leftMotor1, HIGH);
  }
  if (LYValue < -115)
  {
    digitalWrite(rightMotor0, HIGH);
    digitalWrite(rightMotor1, LOW);
    digitalWrite(leftMotor0, HIGH);
    digitalWrite(leftMotor1, LOW);
  }
  if (LXValue > -30 && LXValue < 30 && LYValue > -30 && LYValue < 30)
  {
    digitalWrite(rightMotor0, LOW);
    digitalWrite(rightMotor1, LOW);
    digitalWrite(leftMotor0, LOW);
    digitalWrite(leftMotor1, LOW);
  }
}

// Right stick Y, Triangle (up), and Cross/X (down) all drive the arm.
// Stick up / Triangle -> one direction; stick down / Cross -> the other.
void processArm(int axisRYValue, bool triangle, bool cross) {
  int RYValue = stickToPs3(axisRYValue);

  // Half-stick (~64 of ~127) so the arm starts earlier than full throw.
  bool armDown = (RYValue > 115) || cross;
  bool armUp = (RYValue < -115) || triangle;

  if (armDown && !armUp)
  {
    digitalWrite(armMotor0, LOW);
    digitalWrite(armMotor1, HIGH);

  }
  else if (armUp && !armDown)
  {
    digitalWrite(armMotor0, HIGH);
    digitalWrite(armMotor1, LOW);
  }
  else
  {
    digitalWrite(armMotor0, LOW);
    digitalWrite(armMotor1, LOW);
  }
}

void processClaw(bool l1, bool r1) {
  if (l1)
  {
    if (servoDelay == 2)
    {
      if (clawServoValue >= 10 && clawServoValue < 170)
      {
        clawServoValue = clawServoValue + 1;
        clawServo.write(clawServoValue);
      }
      servoDelay = 0;
    }
    servoDelay++;
  }
  if (r1)
  {
    if (servoDelay == 2)
    {
      if (clawServoValue <= 170 && clawServoValue > 10)
      {
        clawServoValue = clawServoValue - 1;
        clawServo.write(clawServoValue);
      }
      servoDelay = 0;
    }
    servoDelay++;
  }
}

void processBucket(bool l2, bool r2) {
  if (r2)
  {
    if (servoDelay == 2)
    {
      if (bucketServoValue >= 10 && bucketServoValue < 170)
      {
        bucketServoValue = bucketServoValue + 1;
        bucketServo.write(bucketServoValue);
      }
      servoDelay = 0;
    }
    servoDelay++;
  }
  if (l2)
  {
    if (servoDelay == 2)
    {
      if (bucketServoValue <= 170 && bucketServoValue > 10)
      {
        bucketServoValue = bucketServoValue - 1;
        bucketServo.write(bucketServoValue);
      }
      servoDelay = 0;
    }
    servoDelay++;
  }
}

void processAuxLights(bool buttonValue) {
  if (buttonValue && (millis() - lightSwitchTime) > 200) {
    if (!auxLightsOn)
    {
      digitalWrite(auxLights0, HIGH);
      digitalWrite(auxLights1, LOW);
      auxLightsOn = true;
    }
    else
    {
      digitalWrite(auxLights0, LOW);
      digitalWrite(auxLights1, LOW);
      auxLightsOn = false;
    }
    lightSwitchTime = millis();
  }
}

void processGamepad(ControllerPtr ctl) {
  lastInputTime = millis();

  processDrive(ctl->axisX(), ctl->axisY());
  // y() = Triangle (north), a() = Cross/X (south) on PS4 via Bluepad32
  processArm(ctl->axisRY(), ctl->y(), ctl->a());
  processAuxLights(ctl->thumbR());
  processClaw(ctl->l1(), ctl->r1());
  processBucket(ctl->l2(), ctl->r2());

  if (millis() - lastDebugPrint > 200) {
    lastDebugPrint = millis();
    Serial.printf(
      "RX lx=%d ly=%d rx=%d ry=%d L1=%d R1=%d L2=%d R2=%d R3=%d Tri=%d X=%d\n",
      stickToPs3(ctl->axisX()),
      stickToPs3(ctl->axisY()),
      stickToPs3(ctl->axisRX()),
      stickToPs3(ctl->axisRY()),
      ctl->l1(),
      ctl->r1(),
      ctl->l2(),
      ctl->r2(),
      ctl->thumbR(),
      ctl->y(),
      ctl->a()
    );
  }
}

void processControllers() {
  for (auto myController : myControllers) {
    if (myController && myController->isConnected() && myController->hasData()) {
      if (myController->isGamepad()) {
        processGamepad(myController);
      } else {
        Serial.println("Unsupported controller");
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.printf("Firmware: %s\n", BP32.firmwareVersion());
  const uint8_t *addr = BP32.localBdAddress();
  Serial.printf("BD Addr: %2X:%2X:%2X:%2X:%2X:%2X\n", addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]);

  BP32.setup(&onConnectedController, &onDisconnectedController);
  BP32.forgetBluetoothKeys();
  BP32.enableVirtualDevice(false);

  Serial.println("Ready.");
  Serial.println("PS4: hold Share + PS until the light bar flashes.");
  Serial.println("If it was paired to a PlayStation, forget it on the console first.");

  pinMode(rightMotor0, OUTPUT);
  pinMode(rightMotor1, OUTPUT);
  pinMode(leftMotor0, OUTPUT);
  pinMode(leftMotor1, OUTPUT);
  pinMode(armMotor0, OUTPUT);
  pinMode(armMotor1, OUTPUT);
  pinMode(auxLights0, OUTPUT);
  pinMode(auxLights1, OUTPUT);

  digitalWrite(rightMotor0, LOW);
  digitalWrite(rightMotor1, LOW);
  digitalWrite(leftMotor0, LOW);
  digitalWrite(leftMotor1, LOW);
  digitalWrite(armMotor0, LOW);
  digitalWrite(armMotor1, LOW);
  digitalWrite(auxLights0, LOW);
  digitalWrite(auxLights1, LOW);

  bucketServo.attach(bucketServoPin);
  clawServo.attach(clawServoPin);

  bucketServo.write(bucketServoValue);
  clawServo.write(clawServoValue);
}

bool controllerConnected() {
  for (auto myController : myControllers) {
    if (myController && myController->isConnected()) {
      return true;
    }
  }
  return false;
}

void loop() {
  bool dataUpdated = BP32.update();
  if (dataUpdated) {
    processControllers();
  } else {
    vTaskDelay(1);
  }

  if (!controllerConnected() && millis() - lastWaitPrint > 2000) {
    lastWaitPrint = millis();
    Serial.println("Waiting for PS4 controller... hold Share + PS until the light bar flashes.");
  }

  if (millis() - lastInputTime > INPUT_TIMEOUT) {
    digitalWrite(rightMotor0, LOW);
    digitalWrite(rightMotor1, LOW);
    digitalWrite(leftMotor0, LOW);
    digitalWrite(leftMotor1, LOW);
    digitalWrite(armMotor0, LOW);
    digitalWrite(armMotor1, LOW);
  }
}
