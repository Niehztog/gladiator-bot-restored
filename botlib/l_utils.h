/* l_utils.h — interface of l_utils.c, an original Gladiator Bot v0.96
 * translation unit (Mr. Elusive, 1999). */
#ifndef BOTLIB_L_UTILS_H
#define BOTLIB_L_UTILS_H

/* Q2/Q3's random()/crandom(), verbatim (Q2 g_local.h, Q3 q_shared.h).  The botlib
 * compiles against Q2's q_shared.h, which has neither, so it carried its own.  IDA
 * renders every use as `(float)(rand() & 0x7FFF) * 0.000030518509f` because both
 * compilers fold the division into a reciprocal multiply (cl.exe /O2; gcc 2.7 under
 * -ffast-math), but the macro's PARENTHESES are not neutral for cl.exe: an FP
 * paren group blocks reassociation, and BotChooseInitialChatMessage's
 * `random() * n` byte-matches the DLL only with them.  Must follow the system
 * headers (glibc declares a random(void) function). */
#define random()	((rand () & 0x7fff) / ((float)0x7fff))
#define crandom()	(2.0 * (random() - 0.5))

/* Q3's l_utils.h bound helpers (ReadNumber's intmin/intmax clamp). */
#define Maximum(x,y)			(x > y ? x : y)
#define Minimum(x,y)			(x < y ? x : y)

/* bot_fileref_t: the pak/file reference this TU's search path builds. */
/* bot_fileref_t — file location returned by FindQuakeFile / FindQuakeFile2.  Q2-specific
 * (Q3's transparent VFS handles paks internally).  The decompilations show it as
 * "int Offset[38]" or as three separate locals. */
typedef struct bot_fileref_s {
    int  fileofs;              /* file offset within pak  (0 = file is directly on disk)  */
    int  filelen;              /* file length within pak  (0 = read whole file from disk)  */
    char path[144];            /* pak path, or direct file path when fileofs == 0;
                                  144 = MAX_FILEPATH from gladq2_src/botlib.h              */
} bot_fileref_t;               /* sizeof = 152 */

/* Declarations for what this TU defines — last, so the types above are in scope. */
void __cdecl Vector2Angles(float *value1, float *angles);
void __cdecl ConvertPath(char *path);
void __cdecl AppendPathSeperator(char *path, int length);
int __cdecl FindFileInPak(char *pakfile, const char *filename, bot_fileref_t *file);
int __cdecl FindQuakeFile2(char *basedir, char *gamedir, char *filename, bot_fileref_t *file); /* search basePath+subdir+paks for file */
BOOL __cdecl FindQuakeFile(char *filename, bot_fileref_t *file);

#endif /* BOTLIB_L_UTILS_H */
