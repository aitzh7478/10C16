#include <Servo.h>
#include <math.h>

#define PIN_SERVO 10
#define TRIG 8
#define ECHO 9

Servo barrier;

int detectCount = 0;   // counts consecutive detections
int detectThreshold = 3; // require 3 consecutive detections
int barrierUp = 90;    // barrier raised angle
int barrierDown = 0;   // barrier lowered angle

// Measure distance using ultrasonic sensor (average of 5 samples)
long getDistance() {
  long sum = 0;
  int valid = 0;

  for (int i = 0; i < 5; i++) {
    digitalWrite(TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG, LOW);

    long duration = pulseIn(ECHO, HIGH, 20000); // timeout 20ms
    if (duration > 0) {
      long dist = duration * 0.034 / 2; // convert to cm
      sum += dist;
      valid++;
    }
    delay(10);
  }

  if (valid == 0) return -1; // invalid reading
  return sum / valid;
}

// Smooth motion using sigmoid curve
void moveServoSigmoid(int from, int to) {
  for (int i = 0; i <= 100; i++) {
    float x = i / 100.0;
    float y = 1.0 / (1.0 + exp(-12 * (x - 0.5))); // sigmoid
    int angle = from + (to - from) * y;
    barrier.write(angle);
    delay(15);
  }
}

// Smooth motion using simple linear steps
void moveServoLinear(int from, int to) {
  int step = (from < to) ? 1 : -1;
  for (int pos = from; pos != to; pos += step) {
    barrier.write(pos);
    delay(15);
  }
  barrier.write(to);
}

void setup() {
  Serial.begin(9600);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  barrier.attach(PIN_SERVO);
  barrier.write(barrierDown); // start with barrier down
  Serial.println("Parking Barrier System Ready");
}

void loop() {
  long d = getDistance();
  Serial.print("Distance: ");
  Serial.println(d);

  if (d > 0 && d < 20) {  // car detected within 20 cm
    detectCount++;
  } else {
    detectCount = 0;  // reset if no car
  }

  if (detectCount >= detectThreshold) {
    Serial.println("Car detected → Opening barrier...");
    moveServoSigmoid(barrierDown, barrierUp); // raise barrier smoothly
    delay(2000); // wait for car to pass
    Serial.println("Closing barrier...");
    moveServoLinear(barrierUp, barrierDown); // lower barrier smoothly
    detectCount = 0;
  }
}
