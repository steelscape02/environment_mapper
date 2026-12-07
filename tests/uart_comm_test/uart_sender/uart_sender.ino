#include <math.h>

struct Sample { float pan, tilt, dist; };   // degrees, degrees, distance units
Sample sphereSampleFibonacci(uint16_t i, uint16_t n, float radius = 1.0f);
void printBin(byte aByte);
const uint16_t N_POINTS = 500;
uint16_t idx = 0;
uint16_t sync1 = 0x55;
uint16_t sync2 = 0x66;

void setup() {
  Serial.begin(115200);
}

void loop() {
  Sample s = sphereSampleFibonacci(idx, N_POINTS, 10.0f);
  
  // 0.01 deg accuracy
  int16_t panFixed  = (int16_t)lroundf(s.pan  * 100.0f);
  int16_t tiltFixed = (int16_t)lroundf(s.tilt * 100.0f);
  int16_t strength = 0x1234;

  uint8_t frame[1 + 1 + 2 + 2 + 2 + 2 + 1]; //11 bytes
  size_t i = 0;

  frame[i++] = 0x59;                         // sync 1
  frame[i++] = 0x59;                         // sync 2
  uint16_t dist = (uint16_t)lroundf(s.dist); 
  memcpy(&frame[i], &dist,  2); i += 2;    // dist
  memcpy(&frame[i], &strength, 2); i += 2;    // strength (placeholder value)
  memcpy(&frame[i], &panFixed,  2); i += 2;  // pan
  memcpy(&frame[i], &tiltFixed, 2); i += 2;  // tilt

  uint8_t sum = 0;
  for (size_t j = 2; j < i; j++) sum ^= frame[j];  // XOR checksum
  frame[i++] = sum;

  Serial.write(frame, i);

  idx = (idx + 1) % N_POINTS;

  delay(10); // 100 Hz transmission frequency testing
}

Sample sphereSampleFibonacci(uint16_t i, uint16_t n, float radius = 1.0f)
{
    const float GOLDEN_ANGLE = 2.39996323f;               // radians
    float z = 1.0f - 2.0f * (i + 0.5f) / n;               // sin(tilt), uniform in (-1, 1)

    Sample s;
    s.tilt = asinf(z) * RAD_TO_DEG;
    s.pan  = fmodf(i * GOLDEN_ANGLE, 2.0f * PI) * RAD_TO_DEG;
    s.dist = radius;
    return s;
}
