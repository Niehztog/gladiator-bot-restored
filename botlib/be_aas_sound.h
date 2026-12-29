/* be_aas_sound.h — interface of be_aas_sound.c, an original Gladiator Bot v0.96
 * translation unit (Mr. Elusive, 1999). */
#ifndef BOTLIB_BE_AAS_SOUND_H
#define BOTLIB_BE_AAS_SOUND_H

/* Declarations for what this TU defines — last, so the types above are in scope. */
extern structdef_t soundinfo_struct; /* sound info structdef — defined in be_aas_sound.c */

void __cdecl AAS_DumpSoundConfig(void);
int __cdecl AAS_LoadSoundConfig(char *Source);
void AAS_InitSoundHeap();
aas_soundpool_t *AAS_AllocSound();
void AAS_FreeSound(aas_soundpool_t *a1);
void AAS_AddSoundToList(aas_soundpool_t *a1);
void AAS_RemoveSoundFromList(aas_soundpool_t *a1);
void AAS_AddSoundToDelayedList(aas_soundpool_t *a1);
void AAS_RemoveSoundFromDelayedList(aas_soundpool_t *a1);
void __cdecl sub_1001CDD0(int a1, int a2);
int __cdecl AAS_AddSound(float *, int, int, int, float, float, float);
void __cdecl AAS_UpdateSounds(float a1);
int __cdecl AAS_NextSound(aas_soundpool_t *p);
int __cdecl AAS_SoundInfo(aas_soundpool_t *p);
float __cdecl AAS_SoundVolume(float *listener, aas_soundpool_t *emitter);
void sub_1001D140();
int AAS_SetupSound();
void AAS_ShutdownSound(void);

#endif /* BOTLIB_BE_AAS_SOUND_H */
