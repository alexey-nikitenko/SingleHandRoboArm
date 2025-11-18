#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Encoder.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

#define SERVOMIN  70
#define SERVOMAX  660

#define FIRST_SERVO_PIN 0
#define SECOND_SERVO_PIN 1
#define THIRD_SERVO_PIN 2
#define FOURTH_SERVO_PIN 3

#define ENCODER_PIN_A 5
#define ENCODER_PIN_B 4
#define ENCODER_BUTTON_PIN 3  // Encoder switch pin
#define DEBOUNCE_DELAY 50  // 50ms debounce time

Encoder encoder(ENCODER_PIN_A, ENCODER_PIN_B);
int servoSelection = 0;  // 0: FIRST, 1: SECOND, 2: THIRD, 3: FOURTH
long oldPosition = 0;
bool buttonPressed = false;

void setup() {
  Serial.begin(9600);
  pwm.begin();
  pwm.setPWMFreq(60);
  pinMode(ENCODER_BUTTON_PIN, INPUT_PULLUP);  // Set the button pin as input with pullup
}

void loop() {
  handleEncoderSwitch();
  adjustSelectedServo();

  // Serial command handling
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    handleSerialCommand(command);
  }
}

unsigned long lastDebounceTime = 0;  // the last time the button was pressed

void handleEncoderSwitch() {
  bool currentState = digitalRead(ENCODER_BUTTON_PIN);
  if (currentState == LOW) {  // Button is pressed
    unsigned long currentTime = millis();
    if ((currentTime - lastDebounceTime) > DEBOUNCE_DELAY) {
      if (!buttonPressed) {  // Avoid multiple detections
        buttonPressed = true;
        servoSelection = (servoSelection + 1) % 3;  // Cycle through 0, 1, 2
        lastDebounceTime = currentTime;  // Save the time of the last debounce
      }
    }
  } else {
    buttonPressed = false;
  }
}

int currentAngles[3] = {0, 0, 0};  // Tracking array for the current angles of the servos

void adjustSelectedServo() {
  long newPosition = encoder.read();
  if (newPosition != oldPosition) {
    if (newPosition > oldPosition) {
      currentAngles[servoSelection]++;  // Increment the angle
    } else {
      currentAngles[servoSelection]--;  // Decrement the angle
    }
    currentAngles[servoSelection] = constrain(currentAngles[servoSelection], 0, 200);
    
    int pulse = calculatePulse200(currentAngles[servoSelection]);
    switch (servoSelection) {
      case 0:
        pwm.setPWM(FIRST_SERVO_PIN, 0, pulse);
        break;
      case 1:
        pwm.setPWM(SECOND_SERVO_PIN, 0, pulse);
        break;
      case 2:
        pwm.setPWM(THIRD_SERVO_PIN, 0, pulse);
        break;
    }
    oldPosition = newPosition;
  }
}

int getCurrentAngleFromServo(int servoSelection) {
  // A hypothetical function to get the current angle based on the last pulse width.
  // If such a function doesn't exist in the library, we might need to maintain our own tracking.
  int currentPulse = pwm.getPWM(servoSelection);
  return map(currentPulse, SERVOMIN, SERVOMAX, 0, 200);
}


void handleSerialCommand(String &command) {
    int targetAngles[3] = {-1, -1, -1};  // Temporary storage for target angles
    int maxDiff = 0;

    if (command.startsWith("FI:")) {
        targetAngles[0] = command.substring(3, command.indexOf(",")).toInt();
        maxDiff = max(maxDiff, abs(targetAngles[0] - currentAngles[0]));
        command = command.substring(command.indexOf(",") + 1);
    }

    if (command.startsWith("SE:")) {
        targetAngles[1] = command.substring(3, command.indexOf(",")).toInt();
        maxDiff = max(maxDiff, abs(targetAngles[1] - currentAngles[1]));
        command = command.substring(command.indexOf(",") + 1);
    }

    if (command.startsWith("TH:")) {
        targetAngles[2] = command.substring(3, command.indexOf(",")).toInt();
        maxDiff = max(maxDiff, abs(targetAngles[2] - currentAngles[2]));
        command = command.substring(command.indexOf(",") + 1);
    }

    // Now, move the motors synchronously
    for (int i = 0; i < maxDiff; i++) {
        for (int j = 0; j < 3; j++) {
            if (targetAngles[j] != -1) {  // If the motor's target angle was set
                if (currentAngles[j] < targetAngles[j]) {
                    currentAngles[j]++;
                } else if (currentAngles[j] > targetAngles[j]) {
                    currentAngles[j]--;
                }
                int pulse = calculatePulse200(currentAngles[j]);
                pwm.setPWM(j, 0, pulse);
            }
        }
        delay(5);  // You can adjust this delay to control the speed
    }

    if (command.startsWith("FO:")) {

        delay(500);
        int angle = command.substring(3).toInt();  // This assumes FO is the last command in the string

        // Now move it to the provided angle
        int pulse = calculatePulse200(angle);
        pwm.setPWM(FOURTH_SERVO_PIN, 0, pulse);
        delay(500);  // Add a delay to allow the servo to reach 190°. You might need to adjust this value.
        // Set the servo to 190° first
        int pulse190 = calculatePulse200(190);
        pwm.setPWM(FOURTH_SERVO_PIN, 0, pulse190);

    }

    // Responding to the GET_ANGLES command
    if (command == "GET_ANGLES") {
        String response = String(currentAngles[0]) + "," + String(currentAngles[1]) + "," + String(currentAngles[2]) + ", 10";
        Serial.println(response);  // Send the response back through the serial interface
    }
}

int calculatePulse200(int angle) {
  return map(angle, 0, 200, SERVOMIN, SERVOMAX);
}
