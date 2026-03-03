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
}

void loop() {
  // if (playSdRaw3.isPlaying()) {
  //   analogWrite(MOUTH_PIN, map(playSdRaw3.mouth_pos, -32768, 32767, 0, 1023));
  //   analogWrite(TAIL_PIN,  map(playSdRaw3.tail_pos, -32768, 32767, 0, 1023));
  // } else {
  //   analogWrite(MOUTH_PIN, 0);
  //   analogWrite(TAIL_PIN, 0);
  //   delay(1000);
  // }
  // delay(100);

  play();
  delay(1000);
}

size_t folder_index = 0;

String folders[] = {
  "/TSANTMM",
  "/general_threats",
  "/gloating",
  "/HA_HA",
  "/pussy_musings",
  "/smoking_on_various_things"
};

size_t clip_counts[] = {
  11, // TSANTMM
  17, // general_threats
  22, // gloating
  3,  // HA_HA
  18, // pussy_musings
  23, // smoking_on_various_things
};

int play() {
  String path = folders[folder_index];
  File dir = SD.open(path.c_str());
  size_t clip_index = random(clip_counts[folder_index]);

  folder_index = (folder_index + 1) % 6;

  Serial.println("folder/clip"); Serial.println(dir.name()); Serial.println(clip_index);

  if (!dir) {
    return 1; // Couldn't open folder
  }
  if (!dir.isDirectory()) {
    return 2; // Problem with directory structure
  }

  File clip;  
  size_t i = 0;
  while (true) {
    clip = dir.openNextFile();
    String clip_name = String(clip.name());
    if (!clip_name.startsWith(".") && clip_name.endsWith(".wav")) {
      i += 1;
      if (i == clip_index) break;
    }
  }
  if (!clip) {
    return 3; // unable to open file
  }
  if (clip.isDirectory()) {
    return 4; // Problem with directory structure
  }

  Serial.println("playing");
  path += "/";
  path += clip.name();
  Serial.println(path);
  
  bool ok = playSdWav1.play(path.c_str());
  if (!ok) return 5; // unable to play file

  while (playSdWav1.isPlaying()) {
    delay(1);
  }
  return 0; // ok

  // // status = playSdWav1.play("egregarious_angle.wav");
  // // status = playSdRaw3.play("aliens.wav.raw3");
  // if (status) {
  //   Serial.println("file opened");
  // } else {
  //   Serial.println("unable to read file");
  // }
}
