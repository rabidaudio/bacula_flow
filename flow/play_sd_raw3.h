#ifndef play_sd_raw3_h_
#define play_sd_raw3_h_

#include <Arduino.h>     // github.com/PaulStoffregen/cores/blob/master/teensy4/Arduino.h
#include <AudioStream.h> // github.com/PaulStoffregen/cores/blob/master/teensy4/AudioStream.h
#include <SD.h>          // github.com/PaulStoffregen/SD/blob/Juse_Use_SdFat/src/SD.h

class AudioPlaySdRaw3 : public AudioStream
{
public:
	AudioPlaySdRaw3(void) : AudioStream(0, NULL) { begin(); }
	void begin(void);
	bool play(const char *filename);
	void stop(void);
	bool isPlaying(void) { return playing; }
	uint32_t positionMillis(void);
	uint32_t lengthMillis(void);
	virtual void update(void);

  int16_t mouth_pos;
  int16_t tail_pos;

private:
	File rawfile;
	uint32_t file_size;
	volatile uint32_t file_offset;
	volatile bool playing;
};

#endif
