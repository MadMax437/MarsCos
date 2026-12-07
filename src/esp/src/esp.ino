const int ML_FWD = 0;
const int ML_REV = 1;
const int MR_FWD = 3;
const int MR_REV = 4;

const int FRONT_L = 5;
const int FRONT_R = 6;

const int BACK_L = 7;
const int BACK_R = 10;

float linearVel  = 0.0;
float angularVel = 0.0;
unsigned long lastCmdTime = 0;
const unsigned long CMD_TIMEOUT_MS = 300;

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(10);

  ledcAttach(ML_FWD, 20000, 8);
  ledcAttach(ML_REV, 20000, 8);
  ledcAttach(MR_FWD, 20000, 8);
  ledcAttach(MR_REV, 20000, 8);

  pinMode(FRONT_L, OUTPUT);
  pinMode(FRONT_R, OUTPUT);
  pinMode(BACK_L, OUTPUT);
  pinMode(BACK_R, OUTPUT);

  setDrive(0, 0);
  steerRover(0);
}

void setDrive(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  if (leftSpeed > 0) {
    ledcWrite(ML_FWD, leftSpeed);
    ledcWrite(ML_REV, 0);
  } 
  else if (leftSpeed < 0) {
    ledcWrite(ML_FWD, 0);
    ledcWrite(ML_REV, -leftSpeed);
  } 
  else {
    ledcWrite(ML_FWD, 0);
    ledcWrite(ML_REV, 0);
  }
  
  if (rightSpeed > 0) {
    ledcWrite(MR_FWD, rightSpeed);
    ledcWrite(MR_REV, 0);
  }
  else if (rightSpeed < 0) {
    ledcWrite(MR_FWD, 0);
    ledcWrite(MR_REV, -rightSpeed);
  }
  else {
    ledcWrite(MR_FWD, 0);
    ledcWrite(MR_REV, 0);
  }
}

void steerRover(int turnDir) {
  if (turnDir < 0) {
    digitalWrite(FRONT_L, HIGH);
    digitalWrite(FRONT_R, LOW);
    digitalWrite(BACK_L, LOW);
    digitalWrite(BACK_R, HIGH);
  } 
  else if (turnDir > 0) {
    digitalWrite(FRONT_L, LOW);
    digitalWrite(FRONT_R, HIGH);
    digitalWrite(BACK_L, HIGH);
    digitalWrite(BACK_R, LOW);
  } 
  else {
    digitalWrite(FRONT_L, LOW);
    digitalWrite(FRONT_R, LOW);
    digitalWrite(BACK_L, LOW);
    digitalWrite(BACK_R, LOW);
  }
}

void readSerialCommands() {
  if (Serial.available() > 0) {
    String packet = Serial.readStringUntil('\n');
    packet.trim();

    if (packet.startsWith("<") && packet.endsWith(">")) {
      int commaIndex = packet.indexOf(',');
      if (commaIndex > 0) {
        linearVel   = packet.substring(1, commaIndex).toFloat();
        angularVel  = packet.substring(commaIndex + 1, packet.length() - 1).toFloat();
        lastCmdTime = millis();
      }
    }
  }
}

void loop() {
  readSerialCommands();

  if (millis() - lastCmdTime > CMD_TIMEOUT_MS) {
    linearVel  = 0.0;
    angularVel = 0.0;
  }

  float leftNorm  = linearVel - (angularVel * 0.5);
  float rightNorm = linearVel + (angularVel * 0.5);

  int leftPWM  = (int)(leftNorm * 255.0);
  int rightPWM = (int)(rightNorm * 255.0);

  int turnDir = 0;
  if (angularVel > 0.1) {
    turnDir = -1;
  } else if (angularVel < -0.1) {
    turnDir = 1;
  }

  steerRover(turnDir);
  setDrive(leftPWM, rightPWM);
}

