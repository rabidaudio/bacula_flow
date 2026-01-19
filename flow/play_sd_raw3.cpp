#include <Arduino.h>
#include "play_sd_raw3.h"
#include "spi_interrupt.h"

void AudioPlaySdRaw3::begin(void)
{
	playing = false;
	file_offset = 0;
	file_size = 0;
}


bool AudioPlaySdRaw3::play(const char *filename)
{
	stop();
#if defined(HAS_KINETIS_SDHC)
	if (!(SIM_SCGC3 & SIM_SCGC3_SDHC)) AudioStartUsingSPI();
#else
	AudioStartUsingSPI();
#endif
	__disable_irq();
	rawfile = SD.open(filename);
	__enable_irq();
	if (!rawfile) {
		//Serial.println("unable to open file");
		#if defined(HAS_KINETIS_SDHC)
			if (!(SIM_SCGC3 & SIM_SCGC3_SDHC)) AudioStopUsingSPI();
		#else
			AudioStopUsingSPI();
		#endif
		return false;
	}
	file_size = rawfile.size();
	file_offset = 0;
	//Serial.println("able to open file");
	playing = true;
	return true;
}

void AudioPlaySdRaw3::stop(void)
{
	__disable_irq();
	if (playing) {
		playing = false;
		__enable_irq();
		rawfile.close();
		#if defined(HAS_KINETIS_SDHC)
			if (!(SIM_SCGC3 & SIM_SCGC3_SDHC)) AudioStopUsingSPI();
		#else
			AudioStopUsingSPI();
		#endif
	} else {
		__enable_irq();
	}
}

void AudioPlaySdRaw3::update(void)
{
  unsigned int i, n;
  audio_block_t *block_audio;
  audio_block_t *block_mouth;
  // audio_block_t *block_tail;

  if (!playing) return;

  block_audio = allocate();
  if (block_audio == NULL) return;

  block_mouth = allocate();
  if (block_mouth == NULL) return;

  // block_tail = allocate();
  // if (block_tail == NULL) return;

  if (rawfile.available()) {
    
    // read audio
    n = rawfile.read(block_audio->data, AUDIO_BLOCK_SAMPLES*2);
    file_offset += n;
    for (i=n/2; i < AUDIO_BLOCK_SAMPLES; i++) {
      block_audio->data[i] = 0;
    }
    transmit(block_audio, 0);

    // read mouth
    n = rawfile.read(block_mouth->data, AUDIO_BLOCK_SAMPLES*2);
    file_offset += n;
    for (i=n/2; i < AUDIO_BLOCK_SAMPLES; i++) {
      block_mouth->data[i] = 0;
    }
    // transmit(block_mouth, 1);
    mouth_pos=block_mouth->data[0];

    // read tail
    n = rawfile.read(block_mouth->data, AUDIO_BLOCK_SAMPLES*2);
    file_offset += n;
    for (i=n/2; i < AUDIO_BLOCK_SAMPLES; i++) {
      block_mouth->data[i] = 0;
    }
    // transmit(block_tail, 2);
    tail_pos=block_mouth->data[0];

  } else {
    rawfile.close();
    #if defined(HAS_KINETIS_SDHC)
      if (!(SIM_SCGC3 & SIM_SCGC3_SDHC)) AudioStopUsingSPI();
    #else
      AudioStopUsingSPI();
    #endif
    playing = false;
  }
  release(block_audio);
  release(block_mouth);
  // release(block_tail);
}

#define B2M (uint32_t)((double)4294967296000.0 / AUDIO_SAMPLE_RATE_EXACT / 2.0) // 97352592

uint32_t AudioPlaySdRaw3::positionMillis(void)
{
	return ((uint64_t)file_offset * B2M) >> 32;
}

uint32_t AudioPlaySdRaw3::lengthMillis(void)
{
	return ((uint64_t)file_size * B2M) >> 32;
}
