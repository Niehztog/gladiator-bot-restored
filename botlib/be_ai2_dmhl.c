/*
 * be_ai2_dmhl.c — Gladiator Bot v0.96 botlib (Mr. Elusive, 1999).
 *
 * An EMPTY translation unit: the Half-Life deathmatch AI.  linux-i386.mak links
 * be_ai2_dmq2 -> be_ai2_dmhl -> be_ai2_dmnet, and gladi386.so has no code or data
 * between the dmq2 and dmnet runs.
 *
 * Kept for the same reason as be_aas_bsphl.c: the object's `.comment` / `.note`
 * entries are part of gladi386.so (41 of each).  gladiator.dll had it, too: its Rich
 * header counts 178 C objects, which our files and LIBCMT's only make with both empty
 * ones.  Nothing of its text survives.
 */
