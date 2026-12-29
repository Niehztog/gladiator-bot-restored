/* l_zip.h — interface of l_zip.c, an original Gladiator Bot v0.96
 * translation unit (Mr. Elusive, 1999).  Windows only. */
#ifndef BOTLIB_L_ZIP_H
#define BOTLIB_L_ZIP_H

#ifdef _WIN32
//adds one file to a zip archive with ZIP32.DLL, returns true on success
int sub_10041FF0(char *zipfile, char *filename);
void FreeUpMemoryZip(void);
#endif

#endif /* BOTLIB_L_ZIP_H */
