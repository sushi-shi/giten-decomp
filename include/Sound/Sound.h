#ifndef GITEN_SOUND_SOUND_H
#define GITEN_SOUND_SOUND_H

#include <rva.h>

#include <Ints.h>

// Sound effects and music.

#define SOUND_CANCEL 2
#define SOUND_STOP 0x1b

#define MUSIC_TRACK_NONE (-1)
#define MUSIC_FILE_COUNT 24

RVA_DECL(0x00048b80)
i16 MapEffectSoundId(i16 id);

RVA_DECL(0x000489f0)
void PlaySoundEffect(i16 sound);

i16 MapScriptSoundId(i16 id);

// @identity-TODO: the original second argument role is unproved; Windows
// ignores it and passes true to the stream player independently.
RVA_DECL(0x00049a60)
i16 PlayMusic(i16 track, i16 unused);

// The last requested selector, including failed and out-of-range requests.
RVA_DECL(0x00049b70)
i16 GetRequestedMusicTrack(void);

#endif // GITEN_SOUND_SOUND_H
