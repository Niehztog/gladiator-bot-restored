/*
 * botlib_port.h — the parts of the build environment that have NO counterpart in
 * Mr. Elusive's 1999 sources.  Everything here exists only because we compile 32-bit
 * MSVC6 source for a 64-bit, POSIX toolchain, and is kept apart from the
 * reconstruction so the line between "restored" and "scaffolding" stays visible:
 *
 *   - the system #include set (the original .c files each included what they needed;
 *     we cannot know which, so one common set stands in)
 *   - shims for MSVC keywords and CRT names that POSIX spells differently
 *   - the IDA type names the reconstruction still uses (_DWORD, _BYTE, LODWORD, ...)
 *   - the 64-bit side-band GATE (its per-struct accessor macros unavoidably live next
 *     to the structures they wrap)
 *   - P()/FE()/FE_END, our spelling of the structdef field tables recovered from .data
 *
 * Nothing in this file corresponds to anything in the shipped DLL.
 */
#ifndef BOTLIB_PORT_H
#define BOTLIB_PORT_H

/* THE ORDER AND NUMBER OF DECLARATIONS HERE ARE PART OF THE MSVC6 CODEGEN.
 *
 * cl.exe 12.00.8168 breaks a few register ties by a symbol's declaration number: how
 * many symbols the TU has declared before it, modulo 64, and only part of that cycle
 * gives the original's code.  Names do not matter and macros do not count.  Four
 * functions sit on such a tie:
 *
 *   AAS_Reachability_Jump   counts what precedes `vec3_origin` in q_shared.h;
 *   BotLoadCharacter, BotLoadSynonyms, PC_ReadDefineParms
 *                           count everything above them in their TU.
 *
 * <unistd.h> (<io.h>, <direct.h> and <process.h> on MSVC, see asm_matching/shim_include)
 * stands before q_shared.h for the first one, which needs more declarations there than
 * our q_shared.h brings along.  The original had them too, from another header or a
 * longer q_shared.h; the binary does not say which.  After changing any header, run the
 * PE audit (asm_matching/msvc6): it tells whether all four still match. */
#include <unistd.h>
#include "../game/q_shared.h"
#include "../game/botlib.h"

#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
/* NOT <errno.h>: it is part of the codegen.  be_ai2_main.c's BotAI_Setup keeps its
 * status in a local named `errno`.  MSVC's <stdlib.h> defines errno as (*_errno()), so
 * in the DLL that local becomes a block-scope _errno() declaration and every use a CRT
 * call; glibc's <stdlib.h> defines nothing, so in the .so it is a plain register.
 * be_aas_main.c, whose .so calls __errno_location, includes <errno.h> itself. */

/* MSVC keywords. */
#ifdef _MSC_VER
#if _MSC_VER < 1900
#define inline __inline
#endif
#else
#define __int8 char
#define __int16 short
#define __int32 int
#define __int64 long long
#endif

/* MSVC calling conventions — no-ops on non-Windows targets.  On MinGW these are
 * built-in GCC keywords: do NOT redefine them, or the attribute is silently discarded
 * and GetBotAPI breaks (game.dll calls it __stdcall). */
#if !defined(_MSC_VER) && !defined(_WIN32)
#ifndef __cdecl
#define __cdecl
#endif
#ifndef __stdcall
#define __stdcall
#endif
#ifndef __fastcall
#define __fastcall
#endif
#endif

#ifndef _WIN32
/* POSIX equivalents for the Windows CRT functions the reconstruction calls. */
#include <strings.h>
#define strcmpi    strcasecmp
#endif

/* IDA's names for untyped values, and Win32's BOOL. */
typedef unsigned int   _DWORD;
typedef unsigned short _WORD;
typedef unsigned char  _BYTE;
typedef int            BOOL;

/* Reinterpret the low byte / dword of a value, as MSVC's partial-register reads do. */
#undef LOBYTE  /* <windows.h> has another */
#define LOBYTE(x)    (*(unsigned char *)&(x))
#define LODWORD(x)   (*(unsigned int *)&(x))

/* AI node function pointer type (used for the BotAINode side-band table).  bot_state_s
 * is only completed later, by be_ai_def.h; forward-declare it at file scope so the tag
 * in the prototype below refers to that same struct rather than a fresh one scoped to
 * the parameter list. */
struct bot_state_s;
typedef int (*ai_node_fn_t)(struct bot_state_s *bs);

/* ------------------------------------------------------------------------
 * Side-band gate.
 *
 * Every "pointer slot" in bot_state_t / bot_chatstate_t / aas_entity_t is a 4-byte int
 * field holding a pointer bit-pattern.  On 64-bit those slots are too narrow, so each
 * is mirrored into a parallel heap array (the side-band) reached through helper macros
 * (BotCharacter, BotAINode, BotWS, …).
 *
 * On 32-bit the macros just reinterpret the inline int slot and the side-band tables
 * compile out entirely, reproducing the original memory image exactly. */
#if defined(__x86_64__) || defined(__aarch64__)
#define BOTLIB_NEED_SIDEBAND 1
#else
#define BOTLIB_NEED_SIDEBAND 0
#endif


/* Field-table spelling for the structdef_t descriptors recovered from .data.  Shared by
 * be_aas_sound / be_ai_goal / be_ai_weap, which own one table each.  A structdef is
 * { int size; char **fields; }; each field entry is 7 (char *) slots: name, byte
 * offset, type flags, array count, 0, default float-bits, 0. */
/* Cast integer constant to char * for mixed pointer/int field table slots */
#define P(x) ((char *)(uintptr_t)(x))

/* One field table entry (7 slots): name, offset, flags, arrcount, 0, default, 0 */
#define FE(name, off, flags, arr, def) \
    (name), P(off), P(flags), P(arr), P(0), P(def), P(0)

/* Null terminator entry */
#define FE_END \
    P(0),  P(0),   P(0),   P(0),  P(0),  P(0),  P(0)


#endif /* BOTLIB_PORT_H */
