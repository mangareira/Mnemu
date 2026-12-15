#ifndef PC_AUDIO_H
#define PC_AUDIO_H

int audio_init(void);
void audio_push(const signed short *samples, unsigned int count);
void audio_sync(void);

#endif
