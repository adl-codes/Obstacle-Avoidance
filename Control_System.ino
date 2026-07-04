#include <AFMotor.h>
#include <Servo.h>

AF_DCMotor motorLeftFront(1);   
AF_DCMotor motorLeftBack(2);    
AF_DCMotor motorRightFront(3);  
AF_DCMotor motorRightBack(4);   


Servo ultrasonicServo;

#define SERVO_PIN        9     
#define TRIG_PIN         7      
#define ECHO_PIN         6      
#define IR_LEFT_PIN      A0
#define IR_RIGHT_PIN     A1
#define MOTOR_SPEED      200   
#define FRONT_SAFE_DIST  25    
#define TURN_TIME        500    
#define BACKUP_TIME      350    


void setMotorSpeed(int speed) {
  motorLeftFront.setSpeed(speed);
  motorLeftBack.setSpeed(speed);
  motorRightFront.setSpeed(speed);
  motorRightBack.setSpeed(speed);
}

void moveForward() {
  setMotorSpeed(MOTOR_SPEED);
  motorLeftFront.run(FORWARD);
  motorLeftBack.run(FORWARD);
  motorRightFront.run(FORWARD);
  motorRightBack.run(FORWARD);
}

void moveBackward() {
  setMotorSpeed(MOTOR_SPEED);
  motorLeftFront.run(BACKWARD);
  motorLeftBack.run(BACKWARD);
  motorRightFront.run(BACKWARD);
  motorRightBack.run(BACKWARD);
}

void turnLeft() {
  setMotorSpeed(MOTOR_SPEED);
  motorLeftFront.run(BACKWARD);   
  motorLeftBack.run(BACKWARD);
  motorRightFront.run(FORWARD); 
  motorRightBack.run(FORWARD);
}

void turnRight() {
  setMotorSpeed(MOTOR_SPEED);
  motorLeftFront.run(FORWARD);   
  motorLeftBack.run(FORWARD);
  motorRightFront.run(BACKWARD);  
  motorRightBack.run(BACKWARD);
}

void stopMotors() {
  motorLeftFront.run(RELEASE);
  motorLeftBack.run(RELEASE);
  motorRightFront.run(RELEASE);
  motorRightBack.run(RELEASE);
}

long getUltrasonicDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(4);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return 999;
  return duration * 0.034 / 2;
}

long readDistanceAt(int angle) {
  ultrasonicServo.write(angle);
  delay(500);
  return getUltrasonicDistance();
}

void resetServoToFront() {
  ultrasonicServo.write(90);
  delay(400);
}

bool isLeftSideBlocked() {
  return digitalRead(IR_LEFT_PIN) == LOW;
}

bool isRightSideBlocked() {
  return digitalRead(IR_RIGHT_PIN) == LOW;
}

void handleFrontObstacle() {
  stopMotors();
  moveBackward();
  delay(BACKUP_TIME);
  stopMotors();

  long leftDistance  = readDistanceAt(150);

  long rightDistance = readDistanceAt(30);

  resetServoToFront();

  Serial.print("Scan Left: ");
  Serial.print(leftDistance);
  Serial.print("cm | Scan Right: ");
  Serial.print(rightDistance);
  Serial.println("cm");

  if (leftDistance > rightDistance &&
      leftDistance > FRONT_SAFE_DIST) {
    Serial.println("DECISION: Turn Left");
    turnLeft();
    delay(TURN_TIME);

  } else if (rightDistance >= leftDistance &&
             rightDistance > FRONT_SAFE_DIST) {
    Serial.println("DECISION: Turn Right");
    turnRight();
    delay(TURN_TIME);

  } else {
    Serial.println("DECISION: Dead End → U Turn");
    moveBackward();
    delay(600);
    turnRight();
    delay(TURN_TIME * 2);
  }

  stopMotors();
}

void setup() {

  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(IR_LEFT_PIN,  INPUT);
  pinMode(IR_RIGHT_PIN, INPUT);

  ultrasonicServo.attach(SERVO_PIN);
  resetServoToFront();

  setMotorSpeed(MOTOR_SPEED);

  delay(1000);
  Serial.println("=== Robot Ready ===");
}

void loop() {

  bool leftBlocked   = isLeftSideBlocked();
  bool rightBlocked  = isRightSideBlocked();
  long frontDistance = getUltrasonicDistance();

  Serial.print("Front: ");
  Serial.print(frontDistance);
  Serial.print("cm | L_IR: ");
  Serial.print(leftBlocked  ? "BLOCKED" : "clear");
  Serial.print(" | R_IR: ");
  Serial.println(rightBlocked ? "BLOCKED" : "clear");

  if (leftBlocked && rightBlocked) {
    Serial.println("ACTION: Both Sides Blocked → Backup");
    stopMotors();
    delay(200);
    moveBackward();
    delay(BACKUP_TIME);
    stopMotors();
    handleFrontObstacle();

  } else if (leftBlocked) {
    Serial.println("ACTION: Left Blocked → Turn Right");
    stopMotors();
    delay(150);
    turnRight();
    delay(TURN_TIME);
    stopMotors();
    resetServoToFront();

  } else if (rightBlocked) {
    Serial.println("ACTION: Right Blocked → Turn Left");
    stopMotors();
    delay(150);
    turnLeft();
    delay(TURN_TIME);
    stopMotors();
    resetServoToFront();

  } else if (frontDistance < FRONT_SAFE_DIST) {
    Serial.println("ACTION: Front Blocked → Scanning");
    handleFrontObstacle();

  } else {
    Serial.println("ACTION: All Clear → Forward");
    moveForward();
  }

  delay(80);
}
