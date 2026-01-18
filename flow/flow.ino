#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>

// GUItool: begin automatically generated code
AudioPlaySdWav           playSdWav1;     //xy=274,318
AudioOutputI2S           i2s1;           //xy=498,324
AudioConnection          patchCord1(playSdWav1, 0, i2s1, 0);
AudioControlSGTL5000     sgtl5000_1;     //xy=293,179
// GUItool: end automatically generated code

// Use these with the Teensy 3.5 & 3.6 & 4.1 SD card
#define SDCARD_CS_PIN    BUILTIN_SDCARD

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

  status = playSdWav1.play("egregarious_angle.wav");
  if (status) {
    Serial.println("file opened");
  } else {
    Serial.println("unable to read file");
  }
}

void loop() {
  digitalWrite(37, playSdWav1.isPlaying() ? HIGH : LOW);
  delay(100);
}
