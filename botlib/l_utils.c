/*
 * l_utils.c — Gladiator Bot v0.96 botlib (Mr. Elusive, 1999), reconstructed
 * from the Windows gladiator.dll.  DLL extent 0x10041790..0x10041FCB.
 */

#include "botlib_port.h"
#include "l_libvar.h"
#include "be_ea.h"
#include "q2files.h"
#include "aasfile.h"
#include "be_aas_def.h"
#include "l_script.h"
#include "l_precomp.h"
#include "l_struct.h"
#include "l_utils.h"
#include "be_ai_def.h"
#include "be_interface.h"
#include "struct_sizes_asserts.h"
#include "l_utils.h"
#include "be_interface.h"
#include "l_libvar.h"
#include "l_log.h"
#include "l_memory.h"

// gladiator.dll: 10041790..10041883
// gladi386.so:   00053C3C..00053D94
/* Q3 bspc/l_utils.c's `#ifdef BOTLIB` Vector2Angles: the (int) truncation of both
 * angles and the value1[0]/value1[1] zero test are that variant's, not the game-side
 * vectoangles'.  First of the l_utils.c family, as in Q3. */
void __cdecl Vector2Angles(float *value1, float *angles)
{
  float forward;
  float yaw, pitch;

  if ( value1[1] == 0 && value1[0] == 0 )
  {
    yaw = 0;
    if ( value1[2] > 0 )
      pitch = 90;
    else
      pitch = 270;
  }
  else
  {
    yaw = (float)(int)(atan2(value1[1], value1[0]) * 180 / M_PI);
    if ( yaw < 0 )
      yaw += 360;
    forward = sqrt(value1[0]*value1[0] + value1[1]*value1[1]);
    pitch = (float)(int)(atan2(value1[2], forward) * 180 / M_PI);
    if ( pitch < 0 )
      pitch += 360;
  }
  angles[PITCH] = -pitch;
  angles[YAW] = yaw;
  angles[ROLL] = 0;
}

/* The path separator ConvertPath folds to.  The original folds both '/' and '\\'
 * to '\\'; POSIX must fold to '/' instead, or access()/fopen() reject the path.
 * The _WIN32 branch is verbatim.  Defined ABOVE the docblock: gen_ref_funcmap.sh
 * takes the first non-comment line after a docblock as the definition, and an
 * #ifdef there silently dropped this function from the DLL audit. */
#ifdef _WIN32
#  define BOTLIB_PATHSEP '\\'
#else
#  define BOTLIB_PATHSEP '/'
#endif

// gladiator.dll: 100418D0..100418EE
// gladi386.so:   00053D94..00053DB4
/* In-place path-separator normalisation.  Named from two independent sources that
 * carry this exact body: Q3 bspc/l_utils.c and the 1999 Gladiator game source's
 * own game/bl_botcfg.c.  Byte-identical in both originals as written. */
void __cdecl ConvertPath(char *path)
{
  while ( *path )
  {
    if ( *path == '/' || *path == '\\' ) *path = BOTLIB_PATHSEP;
    path++;
  }
}

// gladiator.dll: 10041900..10041943
// gladi386.so:   00053DB4..00053E05
/* Q3 bspc/l_utils.c and the 1999 game/bl_botcfg.c both carry this body under this
 * name, "Seperator" spelling and the "AppenPathSeperator" end comment included.
 * Genuinely void: every guard routes to the same bare epilogue. */
void __cdecl AppendPathSeperator(char *path, int length)
{
  int pathlen = strlen(path);

  if ( strlen(path) && length-pathlen > 1 && path[pathlen-1] != '/' && path[pathlen-1] != '\\' )
  {
    path[pathlen] = BOTLIB_PATHSEP;
    path[pathlen+1] = '\0';
  }
} //end of the function AppenPathSeperator

/* PAK directory entry — 64 bytes on either word width.  Declared above the docblock so
 * the ref-funcmap generator attributes the address to the function. */
typedef struct pak_direntry_s {
    char    name[56];
    int32_t filepos;
    int32_t filelen;
} pak_direntry_t;
// gladiator.dll: 10041970..10041B29
// gladi386.so:   00053E08..00054014
/* Q3 bspc/l_utils.c's FindFileInPak, verbatim (kept there under `#if 0`, i.e. the
 * botlib code bspc inherited).  Byte-identical in both originals as written. */
int __cdecl FindFileInPak(char *pakfile, const char *filename, bot_fileref_t *file)
{
  FILE *fp;
  dpackheader_t packheader;
  dpackfile_t *packfiles;
  int numdirs, i;
  char path[144];

  //open the pak file
  fp = fopen(pakfile, "rb");
  if ( !fp )
  {
    return 0;
  }
  //read pak header, check for valid pak id and seek to the dir entries
  if ( (fread(&packheader, 1, sizeof(dpackheader_t), fp) != sizeof(dpackheader_t))
    || (packheader.ident != IDPAKHEADER)
    || (fseek(fp, LittleLong(packheader.dirofs), SEEK_SET)) )
  {
    fclose(fp);
    return 0;
  }
  //number of dir entries in the pak file
  numdirs = LittleLong(packheader.dirlen) / sizeof(dpackfile_t);
  packfiles = (dpackfile_t *) GetMemory(numdirs * sizeof(dpackfile_t));
  //read the dir entry
  if ( fread(packfiles, sizeof(dpackfile_t), numdirs, fp) != numdirs )
  {
    fclose(fp);
    FreeMemory(packfiles);
    return 0;
  }
  fclose(fp);
  //
  strcpy(path, filename);
  ConvertPath(path);
  //find the dir entry in the pak file
  for ( i = 0; i < numdirs; i++ )
  {
    //convert the dir entry name
    ConvertPath(packfiles[i].name);
    //compare the dir entry name with the filename
    /* `Q_strcasecmp`, not `Q_stricmp` -- the real .so calls the former here
     * (contentseq, 2026-08-16).  They are distinct functions in q_shared.c. */
    if ( Q_strcasecmp(packfiles[i].name, path) == 0 )
    {
      strcpy(file->path, pakfile);
      file->fileofs = LittleLong(packfiles[i].filepos);
      file->filelen = LittleLong(packfiles[i].filelen);
      FreeMemory(packfiles);
      return 1;
    }
  }
  FreeMemory(packfiles);
  return 0;
}

// gladiator.dll: 10041BA0..10041E9A
// gladi386.so:   00054014..00054456
/* Q3 bspc/l_utils.c's FindQuakeFile2, verbatim -- down to the `"pak%d.pak\0"`
 * literal, whose doubled NUL gladi386.so's .rodata still shows (gcc 2.7 does not
 * pad strings; the DLL's padding hides it).  Byte-identical in both originals. */
int __cdecl FindQuakeFile2(char *basedir, char *gamedir, char *filename, bot_fileref_t *file)
{
  int dir, i;
  //NOTE: 3 is necessary (LCC bug???)
  char gamedirs[3][144] = {"","",""};
  char filedir[144] = "";

  //
  if ( gamedir ) strncpy(gamedirs[0], gamedir, 144);
  strncpy(gamedirs[1], "baseq2", 144);
  //
  //find the file in the two game directories
  for ( dir = 0; dir < 2; dir++ )
  {
    //check if the file is in a directory
    filedir[0] = 0;
    if ( basedir && strlen(basedir) )
    {
      strncpy(filedir, basedir, 144);
      AppendPathSeperator(filedir, 144);
    }
    if ( strlen(gamedirs[dir]) )
    {
      strncat(filedir, gamedirs[dir], 144 - strlen(filedir));
      AppendPathSeperator(filedir, 144);
    }
    strncat(filedir, filename, 144 - strlen(filedir));
    ConvertPath(filedir);
    Log_Write("accessing %s", filedir);
    if ( !access(filedir, 0x04) )
    {
      strcpy(file->path, filedir);
      file->filelen = 0;
      file->fileofs = 0;
      return 1;
    }
    //check if the file is in a pak?.pak
    for ( i = 0; i < 10; i++ )
    {
      filedir[0] = 0;
      if ( basedir && strlen(basedir) )
      {
        strncpy(filedir, basedir, 144);
        AppendPathSeperator(filedir, 144);
      }
      if ( strlen(gamedirs[dir]) )
      {
        strncat(filedir, gamedirs[dir], 144 - strlen(filedir));
        AppendPathSeperator(filedir, 144);
      }
      sprintf(&filedir[strlen(filedir)], "pak%d.pak\0", i);
      if ( !access(filedir, 0x04) )
      {
        Log_Write("searching %s in %s", filename, filedir);
        if ( FindFileInPak(filedir, filename, file) ) return 1;
      }
    }
  }
  file->fileofs = 0;
  file->filelen = 0;
  return 0;
}

// gladiator.dll: 10041F60..10041FCB
// gladi386.so:   00054458..000544E2
/* Q3 bspc/l_utils.c's BOTLIB FindQuakeFile: FindQuakeFile2 over the "basedir" and
 * "gamedir" libvars.  Gladiator then retries with "cddir" as the base, a fallback
 * Q3 dropped along with the CD-install layout. */
BOOL __cdecl FindQuakeFile(char *filename, bot_fileref_t *file)
{
  if ( FindQuakeFile2(LibVarGetString("basedir"), LibVarGetString("gamedir"), filename, file) )
    return 1;
  if ( FindQuakeFile2(LibVarGetString("cddir"), LibVarGetString("gamedir"), filename, file) )
    return 1;
  return 0;
} //end of the function FindQuakeFile
