/*
 * l_zip.c — Gladiator Bot v0.96 botlib (Mr. Elusive, 1999), reconstructed
 * from the Windows gladiator.dll.  DLL extent 0x10041FF0..0x100423FA.
 *
 * WINDOWS ONLY: linux-i386.mak does not list this file and gladi386.so has none of it.
 *
 * This is Info-ZIP's sample program for ZIP32.DLL (windll/example.c of Zip 2.x) with
 * main() turned into sub_10041FF0.  The file name is inferred: the DLL links its objects
 * in alphabetical order, this one between l_utils and q_shared.  See
 * .claude/memory/tu_partition.md.
 *
 * DEAD in Gladiator: sub_10041FF0 has no caller.
 */

#ifdef _WIN32

#include <windows.h>
#include <direct.h>
#include "botlib_port.h"
#include "l_libvar.h"			//for be_interface.h
#include "be_ea.h"				//for be_interface.h
#include "be_interface.h"		//for botimport.Print
#include "l_zip.h"

#define ZIP_DLL_NAME "ZIP32.DLL\0"

/* ---- Info-ZIP's api.h --------------------------------------------------- */
#undef PATH_MAX                   /* MinGW has one of its own */
#define PATH_MAX 128

typedef int (WINAPI DLLPRNT) (LPSTR, unsigned long);
typedef int (WINAPI DLLPASSWORD) (LPSTR, int, LPCSTR, LPCSTR);
typedef void (WINAPI DLLCOMMENT)(LPSTR);

/* The layout before Zip 2.3, which made Date and szRootDir pointers and passes the
 * structure by address.  The sample's own assignments fix every field up to fOffsets;
 * the tail follows from the size and from where Date and szRootDir start. */
typedef struct {        /* zip options */
	BOOL fSuffix;           /* include suffixes (not implemented) */
	BOOL fEncrypt;          /* encrypt files */
	BOOL fSystem;           /* include system and hidden files */
	BOOL fVolume;           /* Include volume label */
	BOOL fExtra;            /* Include extra attributes */
	BOOL fNoDirEntries;     /* Do not add directory entries */
	BOOL fExcludeDate;      /* Exclude files newer than specified date */
	BOOL fIncludeDate;      /* Include only files newer than specified date */
	BOOL fVerbose;          /* Mention oddities in zip file structure */
	BOOL fQuiet;            /* Quiet operation */
	BOOL fCRLF_LF;          /* Translate CR/LF to LF */
	BOOL fLF_CRLF;          /* Translate LF to CR/LF */
	BOOL fJunkDir;          /* Junk directory names */
	BOOL fRecurse;          /* Recurse into subdirectories */
	BOOL fGrow;             /* Allow appending to a zip file */
	BOOL fForce;            /* Make entries using DOS names (k for Katz) */
	BOOL fMove;             /* Delete files added or updated in zip file */
	BOOL fDeleteEntries;    /* Delete files from zip file */
	BOOL fUpdate;           /* Update zip file--overwrite only if newer */
	BOOL fFreshen;          /* Freshen zip file--overwrite only */
	BOOL fJunkSFX;          /* Junk SFX prefix */
	BOOL fLatestTime;       /* Set zip file time to time of latest file in it */
	BOOL fComment;          /* Put comment in zip file */
	BOOL fOffsets;          /* Update archive offsets for SFX files */
	BOOL fPrivilege;        /* Use privileges (WIN32 only) */
	BOOL fEncryption;       /* TRUE if encryption supported, else FALSE.
							   this is a read only flag */
	int  fRepair;           /* Repair archive. 1 => -F, 2 => -FF */
	char fLevel;            /* Compression level (0 - 9) */
	char Date[9];           /* Date to include after */
	char szRootDir[PATH_MAX]; /* Directory to use as base for zipping */
} ZPOPT, *LPZPOPT;          /* 0xf8 bytes */

typedef struct {
	int  argc;              /* Count of files to zip */
	LPSTR lpszZipFN;        /* name of archive to create/update */
	char **FNV;             /* array of file names to zip up */
} ZCL, *LPZCL;              /* 0x0c bytes */

typedef struct {
	DLLPRNT *print;
	DLLCOMMENT *comment;
	DLLPASSWORD *password;
} ZIPUSERFUNCTIONS, *LPZIPUSERFUNCTIONS;

/* ---- Info-ZIP's windll/example.h ---------------------------------------- */
typedef int (WINAPI * _DLL_ZIP)(ZCL);
typedef int (WINAPI * _ZIP_USER_FUNCTIONS)(LPZIPUSERFUNCTIONS);
typedef BOOL (WINAPI * ZIPSETOPTIONS)(ZPOPT);

ZCL ZpZCL;
LPZIPUSERFUNCTIONS lpZipUserFunctions;
HANDLE hZUF = (HANDLE)NULL;
HANDLE hFileList;
ZPOPT ZpOpt;
HINSTANCE hZipDll;

/* Forward References */
_DLL_ZIP ZpArchive;
_ZIP_USER_FUNCTIONS ZpInit;
ZIPSETOPTIONS ZpSetOptions;

int WINAPI DummyPassword(LPSTR p, int n, LPCSTR m, LPCSTR name);
int DummyPrint(char *buf, unsigned long size);
void WINAPI DummyComment(LPSTR szBuf);

// gladiator.dll: 10041FF0..100422BD
// gladi386.so:   absent
/* The sample's main(): add one file to an archive. */
int sub_10041FF0(char *zipfile, char *filename)
{
	LPSTR szFileList;
	char **index, *sz;
	int retcode, cc;
	char szFullPath[PATH_MAX];
	char *ptr;

	if (!filename || !zipfile)
		return 0;

	hZUF = GlobalAlloc( GPTR, (DWORD)sizeof(ZIPUSERFUNCTIONS));
	if (!hZUF)
	{
		return 0;
	}
	lpZipUserFunctions = (LPZIPUSERFUNCTIONS)GlobalLock(hZUF);

	if (!lpZipUserFunctions)
	{
		GlobalFree(hZUF);
		return 0;
	}

	/* DummyPrint is not WINAPI, so ZIP32.DLL would lose its stack here.  The DLL has a
	 * plain `ret` at 100423D4, so the bug is original. */
	lpZipUserFunctions->print = (DLLPRNT *)DummyPrint;
	lpZipUserFunctions->password = DummyPassword;
	lpZipUserFunctions->comment = DummyComment;

	/* Let's go find the dll */
	if (SearchPath(
		NULL,               /* address of search path               */
		ZIP_DLL_NAME,       /* address of filename                  */
		NULL,               /* address of extension                 */
		PATH_MAX,           /* size, in characters, of buffer       */
		szFullPath,         /* address of buffer for found filename */
		&ptr                /* address of pointer to file component */
		) == 0)
	{
		FreeUpMemoryZip();
		return 0;
	}
	hZipDll = LoadLibrary(ZIP_DLL_NAME);
	if (hZipDll != NULL)
	{
		ZpArchive = (_DLL_ZIP)GetProcAddress(hZipDll, "ZpArchive");
		ZpSetOptions = (ZIPSETOPTIONS)GetProcAddress(hZipDll, "ZpSetOptions");
		if (!ZpArchive || !ZpSetOptions)
		{
			FreeUpMemoryZip();
			return 0;
		}
	}
	else
	{
		FreeUpMemoryZip();
		return 0;
	}

	ZpInit = (_ZIP_USER_FUNCTIONS)GetProcAddress(hZipDll, "ZpInit");
	if (!ZpInit)
	{
		FreeLibrary(hZipDll);
		FreeUpMemoryZip();
		return 0;
	}
	if (!(*ZpInit)(lpZipUserFunctions))
	{
		FreeLibrary(hZipDll);
		FreeUpMemoryZip();
		return 0;
	}

	/* Here is where the action starts */
	ZpOpt.fSuffix = FALSE;        /* include suffixes (not yet implemented) */
	ZpOpt.fEncrypt = FALSE;       /* true if encryption wanted */
	ZpOpt.fSystem = FALSE;        /* true to include system/hidden files */
	ZpOpt.fVolume = FALSE;        /* true if storing volume label */
	ZpOpt.fExtra = FALSE;         /* true if including extra attributes */
	ZpOpt.fNoDirEntries = FALSE;  /* true if ignoring directory entries */
	ZpOpt.fVerbose = FALSE;       /* true if full messages wanted */
	ZpOpt.fQuiet = TRUE;          /* true if minimum messages wanted */
	ZpOpt.fCRLF_LF = FALSE;       /* true if translate CR/LF to LF */
	ZpOpt.fLF_CRLF = FALSE;       /* true if translate LF to CR/LF */
	ZpOpt.fJunkDir = TRUE;        /* true if junking directory names */
	ZpOpt.fRecurse = FALSE;       /* true if recursing into subdirectories */
	ZpOpt.fGrow = FALSE;          /* true if allow appending to zip file */
	ZpOpt.fForce = FALSE;         /* true if making entries using DOS names */
	ZpOpt.fMove = FALSE;          /* true if deleting files added or updated */
	ZpOpt.fUpdate = FALSE;        /* true if updating zip file--overwrite only
									  if newer */
	ZpOpt.fFreshen = FALSE;       /* true if freshening zip file--overwrite only */
	ZpOpt.fJunkSFX = FALSE;       /* true if junking sfx prefix*/
	ZpOpt.fLatestTime = FALSE;    /* true if setting zip file time to time of
									  latest file in archive */
	ZpOpt.fComment = FALSE;       /* true if putting comment in zip file */
	ZpOpt.fOffsets = FALSE;       /* true if updating archive offsets for sfx
									  files */
	ZpOpt.fDeleteEntries = FALSE; /* true if deleting files from archive */
	ZpOpt.Date[0] = '\0';         /* Not using, set to 0 length */
	_getcwd(ZpOpt.szRootDir, MAX_PATH); /* Set directory to current directory */

	ZpZCL.argc = 1;               /* number of files to archive */
	ZpZCL.lpszZipFN = zipfile;    /* archive to be created/updated */

	hFileList = GlobalAlloc( GPTR, 0x10000L);
	if ( hFileList )
	{
		szFileList = (char *)GlobalLock(hFileList);
	}
	index = (char **)szFileList;
	cc = (sizeof(char *) * ZpZCL.argc);
	sz = szFileList + cc;
	cc = lstrlen(filename);
	lstrcpy(sz, filename);
	index[0] = sz;
	ZpZCL.FNV = (char **)szFileList;  /* list of files to archive */

	/* Set the options */
	ZpSetOptions(ZpOpt);

	/* Go zip 'em up */
	retcode = ZpArchive(ZpZCL);
	if (retcode != 0)
		botimport.Print(PRT_ERROR, "Error during archiving.\nUnable to create \"%s\"\n", zipfile);

	GlobalUnlock(hFileList);
	GlobalFree(hFileList);
	FreeUpMemoryZip();
	FreeLibrary(hZipDll);
	return retcode == 0;
}

// gladiator.dll: 10042380..1004239D
// gladi386.so:   absent
/* The sample's FreeUpMemory, renamed because l_unzip.c already has one. */
void FreeUpMemoryZip(void)
{
	if (hZUF)
	{
		GlobalUnlock(hZUF);
		GlobalFree(hZUF);
	}
}

// gladiator.dll: 100423B0..100423B8
// gladi386.so:   absent
/* Password entry routine - see password.c in the wiz directory for how
   this is actually implemented in Wiz. If you have an encrypted file,
   this will probably give you great pain. Note that none of the
   parameters are being used here, and this will give you warnings.
 */
int WINAPI DummyPassword(LPSTR p, int n, LPCSTR m, LPCSTR name)
{
	return 1;
}

// gladiator.dll: 100423D0..100423D5
// gladi386.so:   absent
/* Dummy "print" routine that simply outputs what is sent from the dll */
int DummyPrint(char *buf, unsigned long size)
{
	return (unsigned int) size;
}

// gladiator.dll: 100423F0..100423FA
// gladi386.so:   absent
/* Dummy "comment" routine. See comment.c in the wiz directory for how
   this is actually implemented in Wiz. This will probably cause you
   great pain if you ever actually make a call into it.
 */
void WINAPI DummyComment(LPSTR szBuf)
{
	szBuf[0] = '\0';
}

#endif /* _WIN32 */
