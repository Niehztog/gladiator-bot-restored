/*
 * l_unzip.c — Gladiator Bot v0.96 botlib (Mr. Elusive, 1999), reconstructed
 * from the Windows gladiator.dll.  DLL extent 0x10041240..0x10041777.
 *
 * WINDOWS ONLY: linux-i386.mak does not list this file and gladi386.so has none of it.
 *
 * This is Info-ZIP's sample program for UNZIP32.DLL -- windll/example.c of UnZip 5.32,
 * see reference/unzip532/README.md -- with main() turned into UnzipFile().  Functions,
 * their order, and the globals all come from there, unused ones included.  The file name
 * is inferred: the DLL links its objects in alphabetical order, this one between
 * l_struct and l_utils.  See .claude/memory/tu_partition.md.
 */

#ifdef _WIN32

#include <windows.h>
#include "botlib_port.h"
#include "l_libvar.h"			//for be_interface.h
#include "be_ea.h"				//for be_interface.h
#include "be_interface.h"		//for botimport.Print
#include "l_unzip.h"

#define UNZ_DLL_NAME "UNZIP32.DLL\0"

/* ---- Info-ZIP's windll/structs.h ---------------------------------------- */
#undef PATH_MAX                   /* MinGW has one of its own */
#define PATH_MAX 128              /* max total file or directory name path */

typedef unsigned short  ush;
typedef int (WINAPI DLLPRNT) (LPSTR, unsigned long);
typedef int (WINAPI DLLPASSWORD) (LPSTR, int, const LPSTR, const LPSTR);
typedef void (WINAPI DLLSND) (void);
typedef int (WINAPI DLLREPLACE)(LPSTR);
typedef void (WINAPI DLLMESSAGE)(unsigned long,unsigned long,
	ush, ush, ush, ush, ush, ush, char, LPSTR, LPSTR, unsigned long, char);

typedef struct {
	DLLPRNT *print;
	DLLSND *sound;
	DLLREPLACE *replace;
	DLLPASSWORD *password;
	DLLMESSAGE *SendApplicationMessage;
	WORD cchComment;
	unsigned long TotalSizeComp;
	unsigned long TotalSize;
	int CompFactor;
	unsigned int NumMembers;
} USERFUNCTIONS, *LPUSERFUNCTIONS;  /* 0x28 bytes */

typedef struct {
	int ExtractOnlyNewer;
	int SpaceToUnderscore;
	int PromptToOverwrite;
	int fQuiet;
	int ncflag;
	int ntflag;
	int nvflag;
	int nUflag;
	int nzflag;
	int ndflag;
	int noflag;
	int naflag;
	int nZIflag;
	int C_flag;
	int fPrivilege;
	LPSTR lpszZipFN;
	LPSTR lpszExtractDir;
} DCL, *LPDCL;                      /* 0x44 bytes */

/* ---- Info-ZIP's windll/example.h ---------------------------------------- */
typedef int (WINAPI * _DLL_UNZIP)(int, char **, int, char **,
								  LPDCL, LPUSERFUNCTIONS);
typedef int (WINAPI * _USER_FUNCTIONS)(LPUSERFUNCTIONS);

int hFile;              /* file handle; unused, but the DLL keeps room for it */

LPUSERFUNCTIONS lpUserFunctions;
HANDLE hUF = (HANDLE)NULL;
LPDCL lpDCL = NULL;
HANDLE hDCL = (HANDLE)NULL;
HINSTANCE hUnzipDll;
HANDLE hZCL = (HANDLE)NULL;         /* unused, as in the sample */
DWORD dwPlatformId = 0xFFFFFFFF;

/* Forward References */
int WINAPI DisplayBuf(LPSTR buf, unsigned long size);
int WINAPI GetReplaceDlgRetVal(LPSTR filename);
int WINAPI password(LPSTR p, int n, const LPSTR m, const LPSTR name);
void WINAPI ReceiveDllMessage(unsigned long ucsize,unsigned long csiz,
	ush cfactor, ush mo, ush dy, ush yr, ush hh, ush mm,
	char c, LPSTR filename, LPSTR methbuf, unsigned long crc, char fCrypt);
_DLL_UNZIP windll_unzip;
_USER_FUNCTIONS UzInit; /* unused, likewise */

// gladiator.dll: 10041240..1004151C
// gladi386.so:   absent
/* The sample's main(): extract one file from an archive.  The sample passes argv on as
 * the list of files; here the one name goes into a list of ten slots. */
int UnzipFile(char *zipfile, char *filename, char *extractdir)
{
	char **infv;
	char szFullPath[PATH_MAX];
	int retcode;
	char *ptr;
	HANDLE hInfv;
	HANDLE hName;

	if (!zipfile)   /* We must have an archive to unzip */
		return 0;

	hDCL = GlobalAlloc( GPTR, (DWORD)sizeof(DCL));
	if (!hDCL)
	{
		return 0;
	}
	lpDCL = (LPDCL)GlobalLock(hDCL);
	if (!lpDCL)
	{
		GlobalFree(hDCL);
		return 0;
	}

	hUF = GlobalAlloc( GPTR, (DWORD)sizeof(USERFUNCTIONS));
	if (!hUF)
	{
		GlobalUnlock(hDCL);
		GlobalFree(hDCL);
		return 0;
	}
	lpUserFunctions = (LPUSERFUNCTIONS)GlobalLock(hUF);

	if (!lpUserFunctions)
	{
		GlobalUnlock(hDCL);
		GlobalFree(hDCL);
		GlobalFree(hUF);
		return 0;
	}

	lpUserFunctions->password = password;
	lpUserFunctions->print = DisplayBuf;
	lpUserFunctions->sound = NULL;
	lpUserFunctions->replace = GetReplaceDlgRetVal;
	lpUserFunctions->SendApplicationMessage = ReceiveDllMessage;

	/* First we go look for the unzip dll */
	if (SearchPath(
		NULL,               /* address of search path               */
		UNZ_DLL_NAME,       /* address of filename                  */
		NULL,               /* address of extension                 */
		PATH_MAX,           /* size, in characters, of buffer       */
		szFullPath,         /* address of buffer for found filename */
		&ptr                /* address of pointer to file component */
		) == 0)
	{
		FreeUpMemory();
		return 0;
	}
	hUnzipDll = LoadLibrary(UNZ_DLL_NAME);
	if (hUnzipDll != NULL)
	{
		windll_unzip = (_DLL_UNZIP)GetProcAddress(hUnzipDll, "windll_unzip");
	}
	else
	{
		FreeUpMemory();
		return 0;
	}

	/*
	   Here is where the actual extraction process begins. First we set up the
	   flags to be passed into the dll.
	 */
	lpDCL->ncflag = 0; /* Write to stdout if true */
	lpDCL->fQuiet = 2; /* We want all messages.
						  1 = fewer messages,
						  2 = no messages */
	lpDCL->ntflag = 0; /* test zip file if true */
	lpDCL->nvflag = 0; /* give a verbose listing if true */
	lpDCL->nUflag = 0; /* Do not extract only newer */
	lpDCL->nzflag = 0; /* display a zip file comment if true */
	lpDCL->ndflag = 0; /* Recreate directories if true */
	lpDCL->noflag = 1; /* Over-write all files if true */
	lpDCL->naflag = 0; /* Do not convert CR to CRLF */
	lpDCL->lpszZipFN = zipfile; /* The archive name */
	lpDCL->lpszExtractDir = extractdir; /* The directory to extract to. This is set
									 to NULL if you are extracting to the
									 current directory.
								   */
	lpDCL->C_flag = 1;

	hInfv = GlobalAlloc(GMEM_MOVEABLE, 10 * sizeof(char *));
	if (!hInfv)
	{
		FreeUpMemory();
		FreeLibrary(hUnzipDll);
		return 0;
	}
	hName = GlobalAlloc(GMEM_MOVEABLE, MAX_PATH);
	if (!hName)
	{
		FreeUpMemory();
		FreeLibrary(hUnzipDll);
		return 0;
	}
	infv = (char **)GlobalLock(hInfv);
	memset(infv, 0, 10 * sizeof(char *));
	infv[0] = (char *)GlobalLock(hName);
	memset(infv[0], 0, MAX_PATH);
	strcpy(infv[0], filename);

	retcode = (*windll_unzip)(1, infv, 0, NULL, lpDCL, lpUserFunctions);

	GlobalUnlock(hName);
	GlobalFree(hName);
	GlobalUnlock(hInfv);
	GlobalFree(hInfv);

	FreeUpMemory();
	FreeLibrary(hUnzipDll);
	return retcode == 0;
}

// gladiator.dll: 100415E0..100415E8
// gladi386.so:   absent
int WINAPI GetReplaceDlgRetVal(LPSTR filename)
{
	/* This is where you will decide if you want to replace, rename etc existing
	   files.
	 */
	return 1;
}

// gladiator.dll: 10041600..1004163A
// gladi386.so:   absent
void FreeUpMemory(void)
{
	if (hDCL)
	{
		GlobalUnlock(hDCL);
		GlobalFree(hDCL);
	}
	if (hUF)
	{
		GlobalUnlock(hUF);
		GlobalFree(hUF);
	}
}

// gladiator.dll: 10041650..1004166F
// gladi386.so:   absent
/* This simply determines if we are running on NT or Windows 95 */
BOOL IsNT(VOID)
{
	if (dwPlatformId != 0xFFFFFFFF)
		return dwPlatformId;
	else
	/* note: GetVersionEx() doesn't exist on WinNT 3.1 */
	{
		if (GetVersion() < 0x80000000)
		{
			dwPlatformId = TRUE;
		}
		else
		{
			dwPlatformId = FALSE;
		}
	}
	return dwPlatformId;
}

// gladiator.dll: 10041680..1004170A
// gladi386.so:   absent
/* This is a very stripped down version of what is done in WiZ. Essentially
   what this function is for is to do a listing of an archive contents. It
   is actually never called in this example, but a dummy procedure had to
   be put in, so this was used.
 */
void WINAPI ReceiveDllMessage(unsigned long ucsize,unsigned long csiz,
	ush cfactor, ush mo, ush dy, ush yr, ush hh, ush mm,
	char c, LPSTR filename, LPSTR methbuf, unsigned long crc, char fCrypt)
{
	char CompFactorStr[] = "%c%d%%";
	char CompFactor100[] = "100%%";
	char szCompFactor[10];
	char sgn;

	if (csiz > ucsize)
		sgn = '-';
	else
		sgn = ' ';
	if (cfactor == 100)
		lstrcpy(szCompFactor, CompFactor100);
	else
		sprintf(szCompFactor, CompFactorStr, sgn, cfactor);
}

// gladiator.dll: 10041740..10041748
// gladi386.so:   absent
/* Password entry routine - see password.c in the wiz directory for how
   this is actually implemented in WiZ. If you have an encrypted file,
   this will probably give you great pain.
 */
int WINAPI password(LPSTR p, int n, const LPSTR m, const LPSTR name)
{
	return 1;
}

// gladiator.dll: 10041760..10041777
// gladi386.so:   absent
/* Dummy "print" routine that simply outputs what is sent from the dll */
int WINAPI DisplayBuf(LPSTR buf, unsigned long size)
{
	botimport.Print(PRT_MESSAGE, buf);
	return (unsigned int) size;
}

#endif /* _WIN32 */
