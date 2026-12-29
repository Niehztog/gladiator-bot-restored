/* l_unzip.h — interface of l_unzip.c, an original Gladiator Bot v0.96
 * translation unit (Mr. Elusive, 1999).  Windows only. */
#ifndef BOTLIB_L_UNZIP_H
#define BOTLIB_L_UNZIP_H

#ifdef _WIN32
//extracts one file from a zip archive with UNZIP32.DLL, returns true on success
int UnzipFile(char *zipfile, char *filename, char *extractdir);
void FreeUpMemory(void);
#endif

#endif /* BOTLIB_L_UNZIP_H */
