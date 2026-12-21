// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/mem/src/de_memory.h). See docs/licensing.md.
// de_memory.h -- engine memory manager.
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: AVP2-Reconstructed / Jupiter de_memory.h (names). dalloc/dfree are also declared by the
//   released StdLith struct_bank.h with these exact signatures.
// Ours: layout, the MemoryFailureFn signature (only the call shape fn(pUser) is visible in 2.1).

#ifndef __DE_MEMORY_H__
#define __DE_MEMORY_H__

typedef void (*MemoryFailureFn)(void *pUser);     // OURS (typedef name)

void    dm_Init();
void    dm_Term();
void    dm_HeapCompact();
void    dm_AddCleanupHandler(MemoryFailureFn fn, void *pUser);   // name: SIBLING_SYMBOL (Shogo Linux)

void*   dalloc(unsigned long size);
void*   dalloc_z(unsigned long size);
void    dfree(void *ptr);

extern void dsi_OnMemoryFailure();

#endif  // __DE_MEMORY_H__
