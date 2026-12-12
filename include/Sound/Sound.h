#ifndef GITEN_SOUND_SOUND_H
#define GITEN_SOUND_SOUND_H

#include <rva.h>

#include <Ints.h>

#define SOUND_CANCEL 2
#define SOUND_STOP 0x1b

#define MUSIC_TRACK_NONE (-1)
#define MUSIC_FILE_COUNT 24

i16 MapEffectSoundId(i16 id);

void PlaySoundEffect(i16 sound);

i16 MapScriptSoundId(i16 id);

i16 PlayMusic(i16 track, i16 unused);

i16 GetRequestedMusicTrack(void);

#endif
