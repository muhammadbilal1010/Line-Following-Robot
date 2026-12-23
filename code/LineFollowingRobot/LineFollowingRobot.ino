/*
 * Line Following Robot (LFR)
 * Author: Muhammad Bilal (FA23-BCE-061)
 *
 * RECONSTRUCTED FIRMWARE - read this first.
 * The project report shows the firmware as screenshots: the constants,
 * pin assignments, class declarations (Motors / PID / Sensors), setup()
 * and the main loop structure below are transcribed from those
 * screenshots. The class method bodies were not shown in the report,
 * so they have been completed here to implement exactly the behaviour
 * the report describes (startup calibration, weighted-average line
 * error, PID speed difference, reverse-and-search when the line is
 * lost). If the original .ino file is available it should replace
 * this reconstruction.
 *
 * Hardware (from the project report):
 *   - Arduino Nano
 *   - 6 analog IR reflective line sensors on A5..A0
 *     (the report's component table says 8 sensors; the firmware
 *      screenshots use SENSORS_COUNT = 6, so 6 are used here)
 *   - L298N dual H-bridge driving 2 DC geared motors
 *   - 2-wheel + caster chassis, 4-cell 3.7 V Li-ion pack
 */

#include <Arduino.h>

// --- Configuration (transcribed from the report screenshots) ---
const int SENSORS_COUNT = 6;
const int SENSOR_PINS[SENSORS_COUNT] = {A5, A4, A3, A2, A1, A0};
const int SENSOR_WEIGHTS[SENSORS_COUNT] = {-6, -4, -2, 2, 4, 6};
const int NORMAL_SPEED = 80;
const int MAX_SPEED = 150;
const int MIN_SPEED = 0;

const int LEFT_IN1 = 6;
const int LEFT_IN2 = 7;
const int LEFT_EN = 5;
const int RIGHT_IN1 = 8;
const int RIGHT_IN2 = 9;
const int RIGHT_EN = 10;

const float KP = 30;
const float KI = 0;
const float KD = 20;

const bool DEBUG = false;
const int DELAY_TIME = 100;

// Set to true if your sensor modules read HIGHER over the black line
// than over the white surface; flip it if the robot steers away
// from the line instead of towards it.
const bool LINE_READS_HIGH = true;

// --- Class: Motors ---
class Motors {
  public:
    Motors(int normal_speed, int in1, int in2, int enL,
           int in3, int in4, int enR);
    void initialize();                          // Setup motor pins
    void drive(int speed_difference, bool debug);  // Drive with speed adjustment
    void reverse(int speed);                    // Both motors backwards
    void stop();                                // Both motors stopped
  private:
    int normalize_speed(int speed);             // Constrain speed within limits
    void set_motor(int in1, int in2, int en, int speed);
    int normal_speed_;
    int left_in1_, left_in2_, left_en_;
    int right_in1_, right_in2_, right_en_;
};

Motors::Motors(int normal_speed, int in1, int in2, int enL,
               int in3, int in4, int enR)
    : normal_speed_(normal_speed),
      left_in1_(in1), left_in2_(in2), left_en_(enL),
      right_in1_(in3), right_in2_(in4), right_en_(enR) {}

void Motors::initialize() {
  pinMode(left_in1_, OUTPUT);
  pinMode(left_in2_, OUTPUT);
  pinMode(left_en_, OUTPUT);
  pinMode(right_in1_, OUTPUT);
  pinMode(right_in2_, OUTPUT);
  pinMode(right_en_, OUTPUT);
  stop();
}

int Motors::normalize_speed(int speed) {
  return constrain(speed, -MAX_SPEED, MAX_SPEED);
}

void Motors::set_motor(int in1, int in2, int en, int speed) {
  speed = normalize_speed(speed);
  if (speed >= 0) {                 // Forward
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
    analogWrite(en, speed);
  } else {                          // Reverse
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
    analogWrite(en, -speed);
  }
}

void Motors::drive(int speed_difference, bool debug) {
  int left_speed = normalize_speed(normal_speed_ + speed_difference);
  int right_speed = normalize_speed(normal_speed_ - speed_difference);
  if (debug) {
    Serial.print("L=");
    Serial.print(left_speed);
    Serial.print(" R=");
    Serial.println(right_speed);
  }
  set_motor(left_in1_, left_in2_, left_en_, left_speed);
  set_motor(right_in1_, right_in2_, right_en_, right_speed);
}

void Motors::reverse(int speed) {
  set_motor(left_in1_, left_in2_, left_en_, -speed);
  set_motor(right_in1_, right_in2_, right_en_, -speed);
}

void Motors::stop() {
  analogWrite(left_en_, 0);
  analogWrite(right_en_, 0);
  digitalWrite(left_in1_, LOW);
  digitalWrite(left_in2_, LOW);
  digitalWrite(right_in1_, LOW);
  digitalWrite(right_in2_, LOW);
}

// --- Class: PID ---
class PID {
  public:
    PID(float KP, float KI, float KD);
    int calculate_speed_difference(int proportional);  // Apply PID formula
  private:
    float kp_, ki_, kd_;
    float correction, last_proportional, integral;
};

PID::PID(float KP, float KI, float KD)
    : kp_(KP), ki_(KI), kd_(KD),
      correction(0), last_proportional(0), integral(0) {}

int PID::calculate_speed_difference(int proportional) {
  integral += proportional;
  float derivative = proportional - last_proportional;
  correction = kp_ * proportional + ki_ * integral + kd_ * derivative;
  last_proportional = proportional;
  return (int)correction;
}

// --- Class: Sensors ---
class Sensors {
  public:
    Sensors(int count, int* sensor_pins);
    void calibrate(int samples = 1250);  // Capture threshold values
    int calculate_error();               // Return weighted error from line
    int previous_error;
  private:
    int count_;
    int* pins_;
    int thresholds[6];
    int min_values[6];
    int max_values[6];
};

Sensors::Sensors(int count, int* sensor_pins)
    : previous_error(0), count_(count), pins_(sensor_pins) {
  for (int i = 0; i < count_; i++) {
    thresholds[i] = 512;
    min_values[i] = 1023;
    max_values[i] = 0;
  }
}

// During calibration, sweep the robot left/right over the line so every
// sensor sees both the black line and the white surface. Each sensor's
// threshold becomes the midpoint of its own min/max, which is what
// makes the robot tolerant of ambient light and sensor variation.
void Sensors::calibrate(int samples) {
  for (int s = 0; s < samples; s++) {
    for (int i = 0; i < count_; i++) {
      int value = analogRead(pins_[i]);
      if (value < min_values[i]) min_values[i] = value;
      if (value > max_values[i]) max_values[i] = value;
    }
    delay(2);
  }
  for (int i = 0; i < count_; i++) {
    thresholds[i] = (min_values[i] + max_values[i]) / 2;
    if (DEBUG) {
      Serial.print("Sensor ");
      Serial.print(i);
      Serial.print(" min=");
      Serial.print(min_values[i]);
      Serial.print(" max=");
      Serial.print(max_values[i]);
      Serial.print(" threshold=");
      Serial.println(thresholds[i]);
    }
  }
}

// Weighted-average line position. Sensors further from the centre
// carry larger weights (-6..+6), so the error grows as the line
// drifts towards the edge of the array. Returns -100 when no sensor
// sees the line at all (line lost).
int Sensors::calculate_error() {
  long weighted_sum = 0;
  int active = 0;
  for (int i = 0; i < count_; i++) {
    int value = analogRead(pins_[i]);
    bool on_line = LINE_READS_HIGH ? (value > thresholds[i])
                                   : (value < thresholds[i]);
    if (on_line) {
      weighted_sum += SENSOR_WEIGHTS[i];
      active++;
    }
  }
  if (active == 0) {
    return -100;  // Line lost
  }
  int error = (int)(weighted_sum / active);
  previous_error = error;
  return error;
}

// --- Global Objects ---
Sensors sensors(SENSORS_COUNT, (int*)SENSOR_PINS);
Motors motors(NORMAL_SPEED, LEFT_IN1, LEFT_IN2, LEFT_EN,
              RIGHT_IN1, RIGHT_IN2, RIGHT_EN);
PID pid(KP, KI, KD);

// --- Setup Function ---
void setup() {
  analogReference(EXTERNAL);  // As in the report: AREF wired to sensor supply
  Serial.begin(9600);
  motors.initialize();
  sensors.calibrate();  // Calibrate IR line sensors
}

// --- Main Loop ---
void loop() {
  static int back_counter = 0;

  int error = sensors.calculate_error();
  int speed_difference = 0;

  if (error == -100) {  // Line lost
    back_counter++;
    if (back_counter > 50) {
      back_counter = 0;

      // Reverse the robot briefly to search for the line again
      motors.reverse(NORMAL_SPEED);
      delay(250);
      motors.stop();

      // Wait until line is detected again
      while (sensors.calculate_error() == -100) {
        delay(250);
      }
    } else {
      // Briefly keep steering with the last known error
      error = sensors.previous_error;
      speed_difference = pid.calculate_speed_difference(error);
      motors.drive(speed_difference, DEBUG);
    }
  } else {
    back_counter = 0;
    speed_difference = pid.calculate_speed_difference(error);
    motors.drive(speed_difference, DEBUG);
  }

  delay(DELAY_TIME);
}
