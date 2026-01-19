#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>

#include "play_sd_raw3.h"

// GUItool: begin automatically generated code
// AudioPlaySdWav           playSdWav1;     //xy=274,318
AudioPlaySdRaw3          playSdRaw3;
AudioOutputI2S           i2s1;           //xy=498,324
// AudioOutputPWM           pwmMouthTail;
// AudioConnection          patchCord1(playSdWav1, 0, i2s1, 0);
AudioConnection          patchCord1(playSdRaw3, 0, i2s1, 0);
// AudioConnection          patchCord2(playSdRaw3, 1, pwmMouthTail, 0);
// AudioConnection          patchCord3(playSdRaw3, 2, pwmMouthTail, 1);
AudioControlSGTL5000     sgtl5000_1;     //xy=293,179
// GUItool: end automatically generated code

// Use these with the Teensy 3.5 & 3.6 & 4.1 SD card
#define SDCARD_CS_PIN    BUILTIN_SDCARD

#define MOUTH_PIN 37
#define TAIL_PIN 33

Sd2Card card;

void setup() {
  Serial.begin(9600);
  pinMode(37, OUTPUT);
  digitalWrite(37, LOW);

  bool status = card.init(SPI_FULL_SPEED, SDCARD_CS_PIN);
  if (status) {
    Serial.println("SD card is connected :-)");
  } else {
    Serial.println("SD card is not connected or unusable :-(");
    return;
  }
  status = SD.begin(SDCARD_CS_PIN);
  if (status) {
    Serial.println("SD library is able to access the filesystem");
  } else {
    Serial.println("SD library can not access the filesystem!");
  }

  AudioMemory(10);

  sgtl5000_1.enable();
  sgtl5000_1.volume(0.8);

  // pwmMouthTail.begin(MOUT H_PIN, TAIL_PIN);

  // status = playSdWav1.play("egregarious_angle.wav");
  status = playSdRaw3.play("aliens.wav.raw3");
  if (status) {
    Serial.println("file opened");
  } else {
    Serial.println("unable to read file");
  }
}

void loop() {
  if (playSdRaw3.isPlaying()) {
    analogWrite(MOUTH_PIN, map(playSdRaw3.mouth_pos, -32768, 32767, 0, 1023));
    analogWrite(TAIL_PIN,  map(playSdRaw3.tail_pos, -32768, 32767, 0, 1023));
  } else {
    analogWrite(MOUTH_PIN, 0);
    analogWrite(TAIL_PIN, 0);
    delay(1000);
  }
  delay(100);
}
