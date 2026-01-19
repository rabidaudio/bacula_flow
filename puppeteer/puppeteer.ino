#define MOUTH_PIN 37
#define TAIL_PIN 33
// #define HEAD_PIN 33

#define MOUTH_READ A16 // 40
#define TAIL_READ A15 // 39
// #define HEAD_READ A14 // 38

void setup() {
  Serial.begin(115200);

  pinMode(MOUTH_PIN, OUTPUT);
  pinMode(TAIL_PIN, OUTPUT);
  // pinMode(HEAD_PIN, OUTPUT);

  pinMode(MOUTH_READ, INPUT);
  pinMode(TAIL_READ, INPUT);
}

void loop() {
  uint16_t m = analogRead(MOUTH_READ);
  uint16_t t = analogRead(TAIL_READ);
  // uint16[_t h = analogRead(HEAD_READ);
  
  analogWrite(MOUTH_PIN, (uint8_t) (m >> 2));
  analogWrite(TAIL_PIN, (uint8_t) (t >> 2));
  // analogWrite(HEAD_PIN, (uint8_t) (h >> 2));

  while (Serial.available()) {
    Serial.read();
    Serial.write((uint8_t)(m >> 8)); Serial.write((uint8_t)(m & 0xFF)); Serial.write('\t');
    Serial.write((uint8_t)(t >> 8)); Serial.write((uint8_t)(t & 0xFF)); Serial.write('\n');
    // Serial.print(m); Serial.write('\t');
    // Serial.print(t); Serial.write('\t');
    // Serial.print(h); Serial.write('\t');
    // Serial.write('\n');
  }
}

// uint16_t linearize(uint16_t in) {
//   return (uint16_t) log10((double) in)/log10(1024)*1024;
// }
