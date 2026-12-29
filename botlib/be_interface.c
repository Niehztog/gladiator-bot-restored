/*
 * be_interface.c — Gladiator Bot v0.96 botlib (Mr. Elusive, 1999), reconstructed
 * from the Windows gladiator.dll.  DLL extent 0x100376B0..0x10038562.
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
#include "be_interface.h"
#include "be_aas_bspq2.h"
#include "be_aas_entity.h"
#include "be_aas_light.h"
#include "be_aas_main.h"
#include "be_aas_sound.h"
#include "be_ai2_main.h"
#include "be_ea.h"
#include "l_crc.h"
#include "l_libvar.h"
#include "l_log.h"
#include "l_memory.h"
#include "l_precomp.h"

botimport_block_t botimport;   /* block 2 @0x10063FE0 — engine import callbacks */

botstate_block_t  botlibglobals;    /* block 1 @0x10064020 — setup flag + counts + libvars */

bot_export_t      botexport; /* block 3 @0x10063F80 — exported API table */

/* filecrcs (name from gladi386.so's .dynsym, where it is a 736-byte global whose
 * contents are byte-identical to this table) — 91 entries of { uint16 crc16, uint16
 * pad, uint32 flags } plus a NULL terminator.  This is the config-file CRC whitelist
 * of the integrity subsystem that also owns CRC_ProcessString / sub_10037820 and the "You are
 * not allowed to modify the bot characters" message; the flags column
 * (1/3/4/6/8/0x20/0x40) is an unidentified file category.  sub_100377E0 scans
 * all 92 entries by index. */
filecrc_t filecrcs[] = {
    { 0xA991, 0x1 },
    { 0xA757, 0x1 },
    { 0x7267, 0x1 },
    { 0x7A0D, 0x1 },
    { 0x937C, 0x1 },
    { 0xCF9B, 0x1 },
    { 0xC661, 0x1 },
    { 0xAAA3, 0x1 },
    { 0x9795, 0x1 },
    { 0x9C59, 0x1 },
    { 0x2528, 0x1 },
    { 0x55B2, 0x1 },
    { 0x879D, 0x1 },
    { 0xAE75, 0x1 },
    { 0xE512, 0x1 },
    { 0x218B, 0x1 },
    { 0x8E97, 0x1 },
    { 0x7437, 0x1 },
    { 0x0AE2, 0x1 },
    { 0x07C1, 0x1 },
    { 0x5CAD, 0x1 },
    { 0x74D6, 0x1 },
    { 0x694A, 0x1 },
    { 0x0E67, 0x1 },
    { 0xF2C4, 0x1 },
    { 0xEB92, 0x1 },
    { 0x6322, 0x1 },
    { 0xB8A5, 0x1 },
    { 0xE1CC, 0x1 },
    { 0x4E75, 0x1 },
    { 0x2BB0, 0x1 },
    { 0xC54F, 0x1 },
    { 0xCDD2, 0x1 },
    { 0xDD83, 0x1 },
    { 0x0CA7, 0x1 },
    { 0x107E, 0x1 },
    { 0x2874, 0x1 },
    { 0xCE27, 0x1 },
    { 0xDADC, 0x1 },
    { 0x97A9, 0x1 },
    { 0xA84B, 0x1 },
    { 0x36FC, 0x1 },
    { 0x90DA, 0x1 },
    { 0x5214, 0x1 },
    { 0xD714, 0x1 },
    { 0x9384, 0x1 },
    { 0x6490, 0x1 },
    { 0x1617, 0x1 },
    { 0x7113, 0x1 },
    { 0xCEFE, 0x1 },
    { 0x60E6, 0x1 },
    { 0x1F50, 0x1 },
    { 0xC7F8, 0x1 },
    { 0x568B, 0x1 },
    { 0x7CF6, 0x1 },
    { 0x0A17, 0x1 },
    { 0x5491, 0x1 },
    { 0x2920, 0x1 },
    { 0xC438, 0x1 },
    { 0xB379, 0x1 },
    { 0x3418, 0x1 },
    { 0xAC0B, 0x6 },
    { 0x35FB, 0x6 },
    { 0x5FC8, 0x6 },
    { 0xA486, 0x6 },
    { 0x9AAF, 0x6 },
    { 0x20C2, 0x6 },
    { 0xFB60, 0x6 },
    { 0x4FDE, 0x6 },
    { 0xF0AB, 0x4 },
    { 0xA9D4, 0x4 },
    { 0xDF88, 0x4 },
    { 0xE5CC, 0x4 },
    { 0x0ED6, 0x4 },
    { 0x8BE0, 0x6 },
    { 0xA236, 0x6 },
    { 0x0BCB, 0x6 },
    { 0xCC7C, 0x6 },
    { 0x3E22, 0x6 },
    { 0x0E04, 0x6 },
    { 0x4578, 0x6 },
    { 0x343F, 0x6 },
    { 0xFE11, 0x40 },
    { 0x8C2E, 0x40 },
    { 0xC665, 0x40 },
    { 0x8AC0, 0x3 },
    { 0xB1B7, 0x6 },
    { 0x6A8E, 0x8 },
    { 0x8DF3, 0x8 },
    { 0xBC7D, 0x8 },
    { 0xE488, 0x20 },
    { 0x0000, 0x0 },   /* NULL terminator (entry 91) */
};
/* dword_10063F2C — head of the filename-sorted scriptcrc_t list (an int in the 32-bit
 * original; must be a real pointer here).  Referenced only from this TU, which is
 * also where the .so puts its neighbours filecrcs and dumpcrcs. */
struct scriptcrc_s *dumpcrcs; // weak

/* num_demobots -- recovered from gladi386.so's .dynsym (4-byte .bss OBJECT at
 * 0x6295c, between `dumpcrcs` and `botlibglobals`, both of which this TU owns).
 * Unreferenced in the real image as well as here: the demo-bot path it counted
 * is not in the shipped build.  Name, size and TU are evidence; the `int` type
 * is from the name.  (dataaudit.py, 2026-08-16.) */
int num_demobots;   // weak -- unreferenced in BOTH images

/* The bot_export_t wrappers below (0x100379E0..0x10038460) all fall inside this TU's
 * range, and Q3's be_interface.c holds the same wrappers next to GetBotLibAPI. */

// gladiator.dll: 100376B0..10037791
// gladi386.so:   00048980..00048A76
/* Register or look up a (filename, CRC) pair in the sorted dword_10063F2C list: on a
 * name hit return the strcmpi result of that record, else allocate a scriptcrc_t,
 * store hash+name and insert it alphabetically. */
void __cdecl sub_100376B0(char *String1, unsigned __int16 a2)
{
  /* The sorted insert does its link-and-return INSIDE the second walk, and the
   * append-at-end after it -- gladi386.so's layout (the `prev = cur` step sits
   * behind the insert block); IDA's goto web matched the DLL only.  Same shape
   * as be_aas_sound.c's AAS_AddSoundToList. */
  scriptcrc_t *v2; // esi
  scriptcrc_t *v6; // edi (prev)
  scriptcrc_t *v4; // ebx (new record)

  for ( v2 = dumpcrcs; v2; v2 = v2->next )
  {
    if ( !strcmpi(String1, v2->name) )
      break;
  }
  if ( v2 )
    return;
  v4 = (scriptcrc_t *)GetClearedMemory(sizeof(scriptcrc_t));
  v4->hash = a2;
  strcpy(v4->name, String1);
  v6 = NULL;
  for ( v2 = dumpcrcs; v2; v2 = v2->next )
  {
    if ( strcmpi(v4->name, v2->name) < 0 )
    {
      v4->next = v2;
      if ( v6 )
        v6->next = v4;
      else
        dumpcrcs = v4;
      return;
    }
    v6 = v2;
  }
  if ( v6 )
    v6->next = v4;
  else
    dumpcrcs = v4;
  v4->next = NULL;
}

// gladiator.dll: 100377E0..1003780C
// gladi386.so:   00048A78..00048B74
int __cdecl sub_100377E0(char *String1, unsigned __int16 a2)
{
  /* An indexed scan over the TYPED table with the count in its own local:
   * gladi386.so compares the counter against 92 held in a register
   * (`mov esi,0x5c ... cmp ecx,esi; jl`), which a literal or a bare sizeof
   * bound does not give (those compare against an immediate, the sizeof one
   * unsigned), and cl.exe reduces the same loop to the DLL's pointer walk
   * against the table's end address -- which IDA had rendered literally, with
   * an invented `unk_1005E958` for that address.  `a2 == ...`, not the other
   * way round: cl.exe keeps the textual operand order (`cmp cx,[eax]`).  The
   * result is unused; this build records every CRC it sees. */
  int i, numcrcs;

  numcrcs = sizeof(filecrcs) / sizeof(filecrcs[0]);
  for ( i = 0; i < numcrcs; i++ )
  {
    if ( a2 == filecrcs[i].crc )
      break;
  }
  sub_100376B0(String1, a2);
  return 256;
}

// gladiator.dll: 10037820..1003783E
// gladi386.so:   00048B74..00048BA7
/* CRC-hash the buffer and register the (name, crc) pair — byte-identical to
 * CheckFileCRC below; /INCREMENTAL kept two compiled copies of the same source
 * function. */
int __cdecl sub_10037820(char *name, const unsigned char *buf, int len)
{
  unsigned short crc; // ax

  crc = CRC_ProcessString(buf, len);
  return sub_100377E0(name, crc);
}

// gladiator.dll: 10037850..1003786E
// gladi386.so:   00048BA8..00048BDB
int __cdecl CheckFileCRC(char *String1, const unsigned char *a2, int a3)
{
  unsigned short v3; // ax

  v3 = CRC_ProcessString(a2, a3);
  return sub_100377E0(String1, v3);
}

// gladiator.dll: 10037880..100378AE
// gladi386.so:   00048BDC..00048C1C
// Walk the dword_10063F2C scriptcrc list and Log_Write each entry as a C array
// initializer line:  \t{0x%04X, 1}, //name
// Format string at 0x1005E9EC, next-pointer at scriptcrc_t offset +0x94.  A dev tool
// for dumping the known-CRC table into a config; dead in the shipped DLL.
void __cdecl DumpFileCRCs(void)
{
  scriptcrc_t *p;

  for ( p = dumpcrcs; p; p = p->next )
    Log_Write("\t{0x%04X, 1}, //%s", (unsigned int)(unsigned __int16)p->hash, p->name);
}

// gladiator.dll: 100378C0..100378E5
// gladi386.so:   00048C1C..00048C38
int Sys_MilliSeconds()
{
  return clock() * 1000 / CLOCKS_PER_SEC;
}

// gladiator.dll: 10037900..10037932
// gladi386.so:   00048C38..00048C90
/* Q3's form, and the two are NOT interchangeable: the guarded-Print shape puts the
 * Print in the fall-through and the `return 1` epilogue at the cold end, which is what
 * gladi386.so has.  The inverted `if (ok) return 1;` spelling swaps the two and, once
 * inlined, folds the 0/1 the seven BotExport* callers test. */
qboolean __cdecl ValidClientNumber(int num, const char *str)
{
  if ( num < 0 || num > botlibglobals.num_clients )
  {
    botimport.Print(PRT_ERROR, "%s: invalid client number %d, [0, %d]\n", str, num, botlibglobals.num_clients);
    return 0;
  }
  return 1;
}

// gladiator.dll: 10037950..10037982
// gladi386.so:   00048C90..00048CE8
qboolean __cdecl ValidEntityNumber(int num, const char *str)
{
  if ( num < 0 || num > botlibglobals.num_entities )
  {
    botimport.Print(PRT_ERROR, "%s: invalid entity number %d, [0, %d]\n", str, num, botlibglobals.num_entities);
    return 0;
  }
  return 1;
}

// gladiator.dll: 100379A0..100379C7
// gladi386.so:   00048CE8..00048D27
qboolean __cdecl BotLibSetup(const char *str)
{
  if ( !botlibglobals.setup )
  {
    botimport.Print(PRT_ERROR, "%s: bot library used before being setup\n", str);
    return 0;
  }
  return 1;
}

/* ---- SLOT 0 — BotVersion ------------------------------------------------ */
// gladiator.dll: 100379E0..100379E6
// gladi386.so:   00048D28..00048D3D
char *BotExportVersion(void)
{
    return "BotLib v0.96";
}

// gladiator.dll: 10037A00..10037B47
// gladi386.so:   00048D40..00048F33
/* The name is Q3's.  The jump table of gladiator.dll shows that it was another one here
 * (asm_matching/msvc6/linknames.h). */
void BotSetupMoveAI()
{
  libvar_sv_friction = LibVar("sv_friction", (char *)"6");
  libvar_sv_stopspeed = LibVar("sv_stopspeed", (char *)"100");
  libvar_sv_gravity = LibVar("sv_gravity", (char *)"800");
  libvar_sv_waterfriction = LibVar("sv_waterfriction", (char *)"1");
  libvar_sv_watergravity = LibVar("sv_watergravity", (char *)"400");
  libvar_sv_maxvelocity = LibVar("sv_maxvelocity", (char *)"300");
  libvar_sv_maxwalkvelocity = LibVar("sv_maxwalkvelocity", (char *)"300");
  libvar_sv_maxcrouchvelocity = LibVar("sv_maxcrouchvelocity", (char *)"100");
  libvar_sv_maxswimvelocity = LibVar("sv_maxswimvelocity", (char *)"150");
  libvar_sv_maxaccelerate = LibVar("sv_maxacceleration", (char *)"2200");
  libvar_sv_airaccelerate = LibVar("sv_airaccelerate", (char *)"0");
  libvar_sv_step = LibVar("sv_step", (char *)"18");
  libvar_sv_maxbarrier = LibVar("sv_maxbarrier", (char *)"50");
  libvar_sv_maxsteepness = LibVar("sv_maxsteepness", (char *)"0.7");
  libvar_sv_jumpvel = LibVar("sv_jumpvel", (char *)"224");
  libvar_sv_maxwaterjump = LibVar("sv_maxwaterjump", (char *)"21");
}

/* ---- SLOT 1 — BotSetupLibrary (0x10037BB0) ------------------------------ */
// gladiator.dll: 10037BB0..10037CA6
// gladi386.so:   00048F34..00049066
int BotExportSetupLibrary(void)
{
    /* A local named `errno` (Q3: `errnum`): a CRT call per use in the DLL, a register
     * in the .so -- see BotAI_Setup in be_ai2_main.c and botlib_port.h. */
    int errno;

    if (botlibglobals.setup) {
        botimport.Print(PRT_ERROR, "bot library already setup\n");
        return BLERR_LIBRARYALREADYSETUP;
    }

    Log_Open("botlib.log");
    botimport.Print(PRT_MESSAGE, "------- BotLib Initialization -------\n");
    botimport.Print(PRT_MESSAGE, "BotLib v0.96\n");

    Swap_Init();
    botlibglobals.setup = 1;

    botlibglobals.num_clients  = (int)LibVarValue("maxclients",  "4");
    botlibglobals.num_entities = (int)LibVarValue("maxentities", "1024");

    BotSetupMoveAI();

    errno = AAS_Setup(botlibglobals.num_entities, botlibglobals.num_clients);
    if (errno != BLERR_NOERROR) return errno;

    errno = BotAI_Setup();
    if (errno != BLERR_NOERROR) return errno;

    EA_Setup();

    botimport.Print(PRT_MESSAGE, "-------------------------------------\n");
    return BLERR_NOERROR;
}

/* ---- SLOT 2 — BotShutdownLibrary (0x10037CF0) --------------------------- */
// gladiator.dll: 10037CF0..10037D56
// gladi386.so:   00049068..000490FC
int BotExportShutdownLibrary(void)
{
    if (!botlibglobals.setup) {
        botimport.Print(PRT_ERROR, "bot library already shutdown\n");
        return BLERR_LIBRARYNOTSETUP;
    }

    BotAI_Shutdown();
    AAS_Shutdown();
    EA_Shutdown();
    Log_Shutdown();
    DumpMemory();

    /* Three rep stos (20 / 10 / 20 dwords) over the contiguous interface blocks, then
     * the scalar botlibsetup = 0.  sizeof keeps the clears 64-bit-correct; see
     * botlib_state.h for the block layout. */
    memset(&botlibglobals,    0, sizeof(botlibglobals));     /* block 1 @0x10064020, 20 dwords */
    memset(&botimport,   0, sizeof(botimport));    /* block 2 @0x10063FE0, 10 dwords */
    memset(&botexport, 0, sizeof(botexport));  /* block 3 @0x10063F80, 20 dwords */
    botlibglobals.setup = 0;

    return BLERR_NOERROR;
}

/* ---- SLOT 3 — BotLibraryInitialized (0x10037D80); tail-jmp AAS_Initialized */
// gladiator.dll: 10037D80..10037D85
// gladi386.so:   000490FC..00049110
int BotExportLibraryInitialized(void)
{
    return AAS_Initialized();
}

/* ---- SLOT 4 — BotLibVarSet (0x10037DA0).  Returns 0 unconditionally; the
 * original has no null-check. --------------------------------------------- */
// gladiator.dll: 10037DA0..10037DB5
// gladi386.so:   00049110..00049133
int BotExportLibVarSet(char *var_name, char *value)
{
    LibVarSet(var_name, value);
    return BLERR_NOERROR;
}

/* ---- SLOT 5 — BotDefine (0x10037DD0) ----------------------------------- */
// gladiator.dll: 10037DD0..10037DF7
// gladi386.so:   00049134..00049170
int BotExportDefine(char *string)
{
    if (!PC_AddGlobalDefine(string))
        botimport.Print(PRT_ERROR, "couldn't add define %s\n", string);
    return BLERR_NOERROR;
}

/* ---- SLOT 6 — BotLoadMap (0x10037E10).  A NULL mapname is the unload
 * path. ------------------------------------------------------------------- */
// gladiator.dll: 10037E10..10037EC3
// gladi386.so:   00049170..00049255
int BotExportLoadMap(char *mapname, int modelindexes, char **modelindex,
                     int soundindexes, char **soundindex,
                     int imageindexes, char **imageindex)
{
    int errno;  /* see BotExportSetupLibrary */

    if (!BotLibSetup("BotLoadMap")) return BLERR_LIBRARYNOTSETUP;

    if (!mapname) {
        return sub_1000ECD0(0, modelindexes, modelindex,
                          soundindexes, soundindex,
                          imageindexes, imageindex);
    }

    botimport.Print(PRT_MESSAGE, "------------ Map Loading ------------\n");

    errno = sub_1000ECD0(mapname, modelindexes, modelindex,
                       soundindexes, soundindex,
                       imageindexes, imageindex);
    if (errno != BLERR_NOERROR) return errno;

    sub_10029C10();
    botimport.Print(PRT_MESSAGE, "-------------------------------------\n");
    return BLERR_NOERROR;
}

/* ---- SLOT 7 — BotSetupClient (0x10037F00) ------------------------------ */
// gladiator.dll: 10037F00..10037F47
// gladi386.so:   00049258..0004930D
int BotExportSetupClient(int client, void *settings)
{
    if (!BotLibSetup("BotSetupClient")) return 0;
    if (!ValidClientNumber(client, "BotSetupClient")) return 0;
    sub_100085F0();
    if (BotAI_SetupClient(client, settings)) return 1;
    return 0;
}

/* ---- SLOT 8 — BotShutdownClient (0x10037F70) --------------------------- */
// gladiator.dll: 10037F70..10037FB1
// gladi386.so:   00049310..000493C0
int BotExportShutdownClient(int client)
{
    if (!BotLibSetup("BotShutdownClient")) return BLERR_LIBRARYNOTSETUP;
    if (!ValidClientNumber(client, "BotShutdownClient")) return BLERR_INVALIDCLIENTNUMBER;
    return BotAI_ShutdownClient(client);
}

/* ---- SLOT 9 — BotMoveClient (0x10037FE0) ------------------------------- */
// gladiator.dll: 10037FE0..10038044
// gladi386.so:   000493C0..000494C5
int BotExportMoveClient(int oldclnum, int newclnum)
{
    if (!BotLibSetup("BotMoveClient")) return BLERR_LIBRARYNOTSETUP;
    if (!ValidClientNumber(oldclnum, "BotMoveClient, parm0")) return BLERR_INVALIDCLIENTNUMBER;
    if (!ValidClientNumber(newclnum, "BotMoveClient, parm1")) return BLERR_INVALIDCLIENTNUMBER;
    return BotAI_MoveClient(oldclnum, newclnum);
}

/* ---- SLOT 10 — BotClientSettings (0x10038070); body at 0x10029920 ------ */
// gladiator.dll: 10038070..100380B6
// gladi386.so:   000494C8..0004957D
int BotExportClientSettings(int client, void *settings)
{
    if (!BotLibSetup("BotClientSettings")) return BLERR_LIBRARYNOTSETUP;
    if (!ValidClientNumber(client, "BotClientSettings")) return BLERR_INVALIDCLIENTNUMBER;
    return BotAI_ClientSettings(client, settings);
}

/* ---- SLOT 11 — BotSettings (0x100380E0); body at 0x100299D0 ------------ */
// gladiator.dll: 100380E0..10038126
// gladi386.so:   00049580..00049635
int BotExportSettings(int client, void *settings)
{
    if (!BotLibSetup("BotSettings")) return BLERR_LIBRARYNOTSETUP;
    if (!ValidClientNumber(client, "BotSettings")) return BLERR_INVALIDCLIENTNUMBER;
    return BotAI_Settings(client, settings);
}

// gladiator.dll: 10038150..1003817C
// gladi386.so:   00049638..0004969F
int __cdecl BotExportStartFrame(float time)
{
  if ( !BotLibSetup("BotStartFrame") )
    return BLERR_LIBRARYNOTSETUP;
  botlibglobals.time = time;
  return AAS_StartFrame(time);
}

/* ---- SLOT 13 — BotUpdateClient (0x10038190) ---------------------------- */
// gladiator.dll: 10038190..100381D6
// gladi386.so:   000496A0..00049755
int BotExportUpdateClient(int client, void *buc)
{
    if (!BotLibSetup("BotUpdateClient")) return BLERR_LIBRARYNOTSETUP;
    if (!ValidClientNumber(client, "BotUpdateClient")) return BLERR_INVALIDCLIENTNUMBER;
    return BotAI_UpdateClient(client, buc);
}

/* ---- SLOT 14 — BotUpdateEntity (0x10038200) ---------------------------- */
// gladiator.dll: 10038200..10038246
// gladi386.so:   00049758..0004980D
int BotExportUpdateEntity(int ent, void *bue)
{
    if (!BotLibSetup("BotUpdateEntity")) return BLERR_LIBRARYNOTSETUP;
    if (!ValidEntityNumber(ent, "BotUpdateEntity")) return BLERR_INVALIDENTITYNUMBER;
    return AAS_UpdateEntity(ent, (bot_updateentity_t *)bue);
}

/* ---- SLOT 15 — BotAddSound (0x10038270).  The context string really is
 * "BotUpdateSound".  volume/attenuation/timeofs all reach AAS_AddSound as plain
 * floats, matching game/botlib.h's export signature verbatim. ---- */
// gladiator.dll: 10038270..100382CF
// gladi386.so:   00049810..000498F5
int BotExportAddSound(int *origin, int ent, int channel, int soundindex,
                       float volume, float attenuation, float timeofs)
{
    if (!BotLibSetup("BotUpdateSound")) return BLERR_LIBRARYNOTSETUP;
    if (!ValidEntityNumber(ent, "BotUpdateSound")) return BLERR_INVALIDENTITYNUMBER;
    return AAS_AddSound((intptr_t)origin, ent, channel, soundindex,
                        volume,
                        attenuation,
                        timeofs);
}

/* ---- SLOT 16 — BotAddPointLight (0x100382F0); floats passed as bits ---- */
// gladiator.dll: 100382F0..10038354
// gladi386.so:   000498F8..000499CD
int BotExportAddPointLight(int *origin, int ent, float radius,
                            float r, float g, float b,
                            float time, float decay)
{
    if (!BotLibSetup("BotAddPointLight")) return BLERR_LIBRARYNOTSETUP;
    if (!ValidEntityNumber(ent, "BotAddPointLight")) return BLERR_INVALIDENTITYNUMBER;
    /* Straight pass-through: AAS_AddPointLight takes floats, so the arguments are
     * re-pushed as the dwords they already are.  A bit-punned form only works against
     * an `extern` declaring the callee as taking ints; against the real declaration it
     * makes MSVC convert each one back (fild/fstp), +6 instructions. */
    return AAS_AddPointLight((vec_t *)origin, ent, radius, r, g, b, time, decay);
}

// gladiator.dll: 10038380..100383C6
// gladi386.so:   000499D0..00049A84
int BotExportAI(int a1, float a2)
{
  if ( !BotLibSetup("BotAI") )
    return BLERR_LIBRARYNOTSETUP;
  if ( !ValidClientNumber(a1, "BotAI") )
    return BLERR_INVALIDCLIENTNUMBER;
  return BotAI(a1, a2);
}

// gladiator.dll: 100383F0..1003843B
// gladi386.so:   00049A84..00049B46
int __cdecl BotExportConsoleMessage(int client, int a2, char *message)
{
  if ( !BotLibSetup("BotConsoleMessage") )
    return BLERR_LIBRARYNOTSETUP;
  if ( !ValidClientNumber(client, "BotConsoleMessage") )
    return BLERR_INVALIDCLIENTNUMBER;
  return BotAI_ConsoleMessage(client, a2, message);
}

/* ---- SLOT 19 — Test (0x10038460); returns 0 ---------------------------- */
// gladiator.dll: 10038460..10038463
// gladi386.so:   00049B48..00049B4B
int BotExportTest(int parm0, char *parm1, float *parm2, float *parm3)
{
    (void)parm0; (void)parm1; (void)parm2; (void)parm3;
    return 0;
}

// gladiator.dll: 10038480..10038562
// gladi386.so:   00049B4C..00049CA2
/* The original ends with a plain `ret`, not `ret 4`, so this export is __cdecl even
 * though gladq2_src/bl_main.c declares the function pointer WINAPI.  Both sides are
 * individually faithful; the mismatch is authentic. */
bot_export_t *GetBotAPI(bot_import_t *import)
{
  /* One shot: botimport_block_t is exactly the 10 import callbacks, so this is the
   * original's `rep movs` of 10 dwords, and sizeof keeps it 64-bit-correct.  GetBotAPI
   * makes no other call — the SEH crash-handler install belongs in botlib_debug.c's
   * DllMain, where the original had it. */
  memcpy(&botimport, import, sizeof(botimport));

  botexport.BotVersion           = BotExportVersion;
  botexport.BotSetupLibrary      = BotExportSetupLibrary;
  botexport.BotShutdownLibrary   = BotExportShutdownLibrary;
  botexport.BotLibraryInitialized = BotExportLibraryInitialized;
  botexport.BotLibVarSet         = BotExportLibVarSet;
  botexport.BotDefine            = BotExportDefine;
  botexport.BotLoadMap           = (void *)BotExportLoadMap;
  botexport.BotSetupClient       = (void *)BotExportSetupClient;
  botexport.BotShutdownClient    = BotExportShutdownClient;
  botexport.BotMoveClient        = BotExportMoveClient;
  botexport.BotClientSettings    = (void *)BotExportClientSettings;
  botexport.BotSettings          = (void *)BotExportSettings;
  botexport.BotStartFrame        = BotExportStartFrame;
  botexport.BotUpdateClient      = (void *)BotExportUpdateClient;
  botexport.BotUpdateEntity      = (void *)BotExportUpdateEntity;
  botexport.BotAddSound          = (void *)BotExportAddSound;
  botexport.BotAddPointLight     = (void *)BotExportAddPointLight;
  botexport.BotAI                = BotExportAI;
  botexport.BotConsoleMessage    = BotExportConsoleMessage;
  botexport.Test                 = (void *)BotExportTest;
  return &botexport;
}


/* `memory`/`totalmemorysize`/`numblocks` and the ten memory-tracker functions live in
 * their own TU: botlib/l_memory.c (DLL 0x10038F10..0x100391FF). */
