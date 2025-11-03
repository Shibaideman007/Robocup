#include <Wire.h>
#include <Adafruit_MotorShield.h>
#include <NewPing.h>
#include <limits.h>

// Motor Shield Setup
Adafruit_MotorShield AFMS = Adafruit_MotorShield();
Adafruit_DCMotor *leftFront = AFMS.getMotor(1);
Adafruit_DCMotor *rightFront = AFMS.getMotor(2);
Adafruit_DCMotor *leftRear = AFMS.getMotor(3);
Adafruit_DCMotor *rightRear = AFMS.getMotor(4);

// Ultrasonic Sensors
#define LEFT_TRIG A0
#define LEFT_ECHO A1
#define FRONT_TRIG A2
#define FRONT_ECHO A3
#define RIGHT_TRIG A14
#define RIGHT_ECHO A15

NewPing leftSonar(LEFT_TRIG, LEFT_ECHO, 20);
NewPing frontSonar(FRONT_TRIG, FRONT_ECHO, 20);
NewPing rightSonar(RIGHT_TRIG, RIGHT_ECHO, 20);

// Color Sensor Pins
#define S0 3
#define S1 4
#define S2 5
#define S3 6
#define OUT 2

// Color Detection Variables
volatile byte counter = 0;
byte countR = 0, countG = 0, countB = 0;
bool colorDetected = false;

// Maze Configuration
#define MAZE_SIZE 8
#define WALL_THRESHOLD 15
#define TURN_DELAY 2500
#define MOVE_DELAY 1000

struct Cell {
  bool walls[4] = {false};
  int visits = 0;
  bool explored = false;
};

Cell maze[MAZE_SIZE][MAZE_SIZE];
int currentX = MAZE_SIZE/2;
int currentY = MAZE_SIZE/2;
int heading = 0;
unsigned long lastAction = 0;

void setMotors(int left, int right) {
  leftFront->setSpeed(abs(left));
  rightFront->setSpeed(abs(right));
  leftRear->setSpeed(abs(left));
  rightRear->setSpeed(abs(right));
  
  leftFront->run(left > 0 ? FORWARD : BACKWARD);
  rightFront->run(right > 0 ? FORWARD : BACKWARD);
  leftRear->run(left > 0 ? FORWARD : BACKWARD);
  rightRear->run(right > 0 ? FORWARD : BACKWARD);
}

void stopMotors() {
  setMotors(0, 0);
  delay(50);
}

bool checkFront() {
  return frontSonar.ping_cm() > WALL_THRESHOLD || frontSonar.ping_cm() == 0;
}

bool checkRight() {
  return rightSonar.ping_cm() > WALL_THRESHOLD || rightSonar.ping_cm() == 0;
}

bool checkLeft() {
  return leftSonar.ping_cm() > WALL_THRESHOLD || leftSonar.ping_cm() == 0;
}

void moveForward() {
  setMotors(150, 150);
  delay(MOVE_DELAY);
  stopMotors();
  updatePosition();
}

void turnRight() {
  setMotors(150, -150);
  delay(TURN_DELAY);
  stopMotors();
  heading = (heading + 1) % 4;
}

void turnLeft() {
  setMotors(-150, 150);
  delay(TURN_DELAY);
  stopMotors();
  heading = (heading + 3) % 4;
}

void uTurn() {
  turnRight();
  turnRight();
}

void updatePosition() {
  switch(heading) {
    case 0: currentY++; break;
    case 1: currentX++; break;
    case 2: currentY--; break;
    case 3: currentX--; break;
  }
}

void setupColorSensor() {
  pinMode(S0, OUTPUT);
  pinMode(S1, OUTPUT);
  pinMode(S2, OUTPUT);
  pinMode(S3, OUTPUT);
  pinMode(OUT, INPUT);
  
  digitalWrite(S0, HIGH);
  digitalWrite(S1, LOW);
  attachInterrupt(digitalPinToInterrupt(OUT), colorISR, CHANGE);
}

void colorISR() {
  counter++;
}

void readColor() {
  // Red
  digitalWrite(S2, LOW);
  digitalWrite(S3, LOW);
  delay(10);
  countR = counter;
  counter = 0;

  // Green
  digitalWrite(S2, HIGH);
  digitalWrite(S3, HIGH);
  delay(10);
  countG = counter;
  counter = 0;

  // Blue
  digitalWrite(S2, LOW);
  digitalWrite(S3, HIGH);
  delay(10);
  countB = counter;
  counter = 0;

  // Check conditions
  if(countR < 25 && countG < 10 && countB < 10) {
    // Black tile - U-turn
    uTurn();
    moveForward();
    colorDetected = true;
  }
  else if(countR < 100 && countG < 60 && countB < 60) {
    // Blue tile - stop 5 seconds
    stopMotors();
    delay(5000);
    colorDetected = true;
  }
}

void decideMovement() {
  if(millis() - lastAction < 500) return; // Debouncing
  
  // Priority 1: Move Forward
  if(checkFront()) {
    moveForward();
    lastAction = millis();
    return;
  }

  // Priority 2: Turn Right
  if(checkRight()) {
    turnRight();
    moveForward();
    lastAction = millis();
    return;
  }

  // Priority 3: Turn Left
  if(checkLeft()) {
    turnLeft();
    moveForward();
    lastAction = millis();
    return;
  }

  // Dead end: U-turn
  uTurn();
  moveForward();
  lastAction = millis();
}

void setup() {
  AFMS.begin();
  setupColorSensor();
  delay(1000);
}

void loop() {
  readColor();
  if(!colorDetected) {
    decideMovement();
  }
  colorDetected = false;
  delay(100);
}