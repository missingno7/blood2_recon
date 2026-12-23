// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/kernel/mem/src/de_memory.h). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Engine allocation and failure callbacks. Original header name unknown.
// The released StdLith struct_bank.h also declares dalloc and dfree.

#ifndef __DE_MEMORY_H__
#define __DE_MEMORY_H__

typedef void (*MemoryFailureFn)(void *pUser);     // OURS name and signature. Blood II shows a call with pUser.

void    dm_Init();
void    dm_Term();
void    dm_HeapCompact();
void    dm_AddCleanupHandler(MemoryFailureFn fn, void *pUser);   // Name from Shogo Linux.

void*   dalloc(unsigned long size);
void*   dalloc_z(unsigned long size);
void    dfree(void *ptr);

extern void dsi_OnMemoryFailure();

#endif  // __DE_MEMORY_H__
