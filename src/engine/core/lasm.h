// Reconstructed source, not original Monolith source.
// Console script VM types and callbacks. Original header name unknown.
#ifndef ENGINE_LASM_H
#define ENGINE_LASM_H

#include "dlink.h"

struct __HHASHTABLE;
struct __HHASHELEMENT;
struct ConsoleState_t;
struct LAsmMgr_t;
struct LVar_t;
typedef void (*LAsmPrintCallback)(unsigned char, unsigned char, unsigned char, char *, ...);
typedef void (*LAsmPrintTextCallback)(char *, ...);
typedef void (*LAsmUserFunction)(LAsmMgr_t *);
typedef unsigned long (*LAsmProcessCallback)(LAsmMgr_t *, char *);
typedef unsigned long (*LAsmAddUserCallback)(LAsmMgr_t *, char *, LAsmUserFunction);
typedef unsigned long (*LAsmUpdateCallback)(LAsmMgr_t *);
struct LFunction_t
{
    unsigned long type;
    LAsmUserFunction callback;
    __HHASHELEMENT *element;
    long labels[20];
    char **variables;
    unsigned long parameter_count;
    unsigned long m_nVars;
    char *compiled;
    unsigned long compiled_size;
};

// OURS: callback layout follows lasm_Create and the console's LASM setup.
struct LAsmMgr_t
{
    LAsmProcessCallback m_HandleCommand;      // +0x00
    LAsmAddUserCallback m_AddUserFunction;    // +0x04
    LAsmUpdateCallback m_Update;              // +0x08
    LAsmPrintTextCallback m_PrintFn;          // +0x0c
    LAsmPrintCallback m_DebugPrintFn;         // +0x10
    ConsoleState_t *m_pConsoleState;          // +0x14
    __HHASHTABLE *m_pFunctionTable;           // +0x18
    DLink update_list;                        // +0x1c
    unsigned long state;                      // +0x28
    LVar_t *stack_buffer;                     // +0x2c
    unsigned long max_stack_slots;            // +0x30
    LFunction_t current_function;             // +0x34 (0x70 bytes)
    char function_name[100];                  // +0xa4
};
unsigned long lasm_Create(LAsmMgr_t **ppMgr); // Server.dll 0x12005, nonzero on failure

#endif
