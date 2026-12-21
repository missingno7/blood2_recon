// Evidence: Shogo Linux/Mac symbols and read-only B2.1 bodies. Seed: none; licence n/a.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: DE/Shared/lasm.cpp (source reconstructed from the binary).
// Seed licence: n/a; no source seed used. Evidence: Shogo Linux/Mac symbol and call-graph evidence; no seed source text copied.
// Names/layout: sibling symbols plus Blood II 2.1 call targets and object offsets.
// OURS: recovered prefixes of LASM manager/function structures for source-level reconstruction.
// Verified: eleven reconstructed LASM functions are strict in both shipping images; immediate-float helper at Server 0x11880 /25 B and Client 0x31b00 /32 B. The stack-top pointer is recovered; backing storage extent remains unresolved.

#include "de_memory.h"

struct __hhashtable;
struct __hhashelement;
struct LAsmMgr_t;
typedef void (*LAsmPrintCallback)(unsigned long, unsigned long, unsigned long, char *);
typedef void (*LAsmPrintTextCallback)(char *, ...);
typedef void (*LAsmUserFunction)(LAsmMgr_t *);
typedef unsigned long (*LAsmProcessCallback)(LAsmMgr_t *, char *);
typedef unsigned long (*LAsmAddUserCallback)(LAsmMgr_t *, char *, LAsmUserFunction);
typedef unsigned long (*LAsmUpdateCallback)(LAsmMgr_t *);
struct LFunction_t { unsigned long type; LAsmUserFunction callback; __hhashelement *element; char private_0c[0x50]; char **variables; unsigned long parameter_count; unsigned long variable_count; char *compiled; unsigned long compiled_size; };
// OURS measured manager view: fields through the inline function/name buffer are inferred from B2.1 accesses.
struct LAsmMgr_t {
    LAsmProcessCallback process_callback;          // +0x00
    LAsmAddUserCallback add_user_callback;         // +0x04
    LAsmUpdateCallback update_callback;            // +0x08
    LAsmPrintTextCallback print_callback;           // +0x0c
    LAsmPrintCallback error_callback;               // +0x10
    void *m_pUser;                                  // +0x14
    __hhashtable *m_pFunctionTable;                 // +0x18
    char update_sentinel[4];                        // +0x1c
    void *update_head;                              // +0x20
    unsigned long private_24;                       // +0x24
    unsigned long state;                            // +0x28
    char *code_buffer;                              // +0x2c
    unsigned long max_stack_slots;                  // +0x30
    LFunction_t current_function;                   // +0x34 (0x70 bytes)
    char function_name[100];                        // +0xa4
};
extern unsigned long lasm_AddUserFunction2(LAsmMgr_t *, char *, LAsmUserFunction, unsigned long);
// OURS: the remaining library/allocator declarations sit with the other file-scope externs, ahead of the VM
// state (the original declared them through headers; internal_Printf codegen depends on their position).
extern "C" int strcmp(const char *, const char *);
extern "C" void *memmove(void *, const void *, unsigned int);
extern "C" void *memcpy(void *, const void *, unsigned int);
extern "C" char *strcpy(char *, const char *);
extern "C" char *strncpy(char *, const char *, unsigned int);
extern "C" int sprintf(char *, const char *, ...);
#include <stdarg.h>
extern "C" int vsprintf(char *, const char *, va_list);
extern "C" void *memset(void *, int, unsigned int);
extern "C" unsigned long strlen(const char *);
extern __hhashelement *hs_FindElement(__hhashtable *, void *, unsigned long);
extern __hhashelement *hs_AddElement(__hhashtable *, void *, unsigned long);
extern void hs_RemoveElement(__hhashtable *, __hhashelement *);
extern void *hs_GetElementUserData(__hhashelement *);
extern void hs_SetElementUserData(__hhashelement *, void *);
struct __hhashiterator;
extern __hhashiterator *hs_GetFirstElement(__hhashtable *);
extern __hhashelement *hs_GetNextElement(__hhashiterator **);

LFunction_t *lasm_FindFunction(LAsmMgr_t *mgr, char *name)
{
    unsigned long length = strlen(name) + 1;
    __hhashelement *element = hs_FindElement(mgr->m_pFunctionTable, name, length);
    if (element)
        return (LFunction_t *)hs_GetElementUserData(element);
    return 0;
}

LFunction_t *lasm_AllocateFunction()
{
    LFunction_t *p = (LFunction_t *)dalloc_z(0x70);
    memset((char *)p + 0x0c, 0xff, 0x50);
    return p;
}

unsigned long lasm_AddUserFunction2(LAsmMgr_t *mgr, char *name, LAsmUserFunction callback, unsigned long type)
{
    LFunction_t *function = lasm_FindFunction(mgr, name);
    if (function)
    {
        if (function->type == 1)
            return 1;
        hs_RemoveElement(mgr->m_pFunctionTable, function->element);
        function->element = 0;
    }
    else
        function = lasm_AllocateFunction();

    function->type = type;
    function->callback = callback;
    function->element = hs_AddElement(mgr->m_pFunctionTable, name, strlen(name) + 1);
    hs_SetElementUserData(function->element, function);
    return 0;
}

unsigned long lasm_AddUserFunction(LAsmMgr_t *mgr, char *name, LAsmUserFunction fn)
{
    return lasm_AddUserFunction2(mgr, name, fn, 0);
}

int lasm_SkipPast(char **text, char delimiter)
{
    char *p = *text;
    while (*p == delimiter)
        ++p;
    if (*p == 0)
        return 1;
    *text = p;
    return 0;
}




unsigned long lasm_ClearFunction(LAsmMgr_t *mgr, LFunction_t *function)
{
    hs_RemoveElement(mgr->m_pFunctionTable, function->element);
    for (unsigned long i = 0; i < function->parameter_count; ++i)
        dfree(function->variables[i]);
    dfree(function->variables);
    dfree(function->compiled);
    memset(function, 0, 0x70);
    memset((char *)function + 0x0c, 0xff, 0x50);
    return 0;
}

unsigned long lasm_RemoveFunction(LAsmMgr_t *mgr, LFunction_t *function)
{
    lasm_ClearFunction(mgr, function);
    dfree(function);
    return 0;
}


struct DECommandVar_t;
struct LVar_t
{
    unsigned long type;
    union
    {
        float float_value; // OURS: name for observed float payload at +4
        char *string_value; // OURS: name for observed string payload at +4
        LVar_t *lvalue_target; // OURS: name for observed l-value target payload at +4
        DECommandVar_t *command_var; // OURS: name for observed command-variable payload at +4
    } value; // OURS: name for the four-way payload union
};
// OURS: symbol label for the verified stack-top pointer; backing stack extent is not reconstructed here.
static LVar_t *g_lasm_stack;
// OURS: VM frame block. Server 0x1004ef90..0x1004ef9f holds, in order, the active function, the return-value base,
// the bytecode cursor and the pending frame end; RunFunction saves and restores the block as one 16-byte copy.
struct LAsmFrame_t
{
    LFunction_t *function;
    LVar_t *return_value;
    unsigned short *code;
    LVar_t *pending_frame;
};
static LAsmFrame_t g_lasm_frame;
void lasm_PushFloat(float value)
{
    g_lasm_stack->type = 1;
    *(unsigned long *)(&g_lasm_stack->value.float_value) = *(unsigned long *)(&value);
    g_lasm_stack = (LVar_t *)((char *)g_lasm_stack + 8);
}


extern float lasm_ReadLVarFloat(LVar_t *value);
float lasm_PopFloat()
{
    --g_lasm_stack;
    return lasm_ReadLVarFloat(g_lasm_stack);
}

extern unsigned long lasm_RunFunction(LFunction_t *function);
extern "C" double atof(const char *text);
extern "C" int atoi(const char *text);
float lasm_ReadLVarFloat(LVar_t *value)
{
    if (value->type == 0)
        return *(float *)(*(char **)((char *)value + 4) + 0x18);
    if (value->type == 1)
        return value->value.float_value;
    if (value->type == 2)
        return (float)atof(value->value.string_value);
    if (value->type == 3)
        return lasm_ReadLVarFloat(value->value.lvalue_target);
    lasm_RunFunction((LFunction_t *)*(char **)((char *)value + 4));
    return lasm_PopFloat();
}


// OURS: push the four-byte floating value encoded at the current bytecode cursor.
void lasm_OURSPushFloatConstant(LAsmMgr_t *mgr)
{
    lasm_PushFloat(*(float *)g_lasm_frame.code);
    g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.code + 4);
}

// OURS reconstructed callback; the name/signature are high-confidence Shogo Linux/Mac evidence,
// while the body is independently reconstructed from the uniquely identical Blood II 1.0 function.
extern "C" double pow(double, double);
void internal_Pow(LAsmMgr_t *mgr)
{
    // OURS: operands and array spelling inferred. Shogo debug 0x2baab and Linux
    // 0x6991c store the exponent one float above the base, popping it first.
    float operands[2];
    operands[1] = lasm_PopFloat();
    operands[0] = lasm_PopFloat();
    lasm_PushFloat((float)pow((double)operands[0], (double)operands[1]));
}

// OURS: return-stack views inferred from Blood II instruction/data references; the Shogo 
// internal_Return name has medium-confidence sibling evidence. The target code
// aliases its current bytecode cursor with the return-frame continuation slot; native ownership
// and the meanings of the remaining global pointers remain uncertain.
void internal_Return(LAsmMgr_t *mgr)
{
    LVar_t *value = g_lasm_stack - 1;
    if (value->type == 3)
        *g_lasm_frame.return_value = *(LVar_t *)*(char **)((char *)value + 4);
    else
        *g_lasm_frame.return_value = *value;
    g_lasm_frame.code = (unsigned short *)g_lasm_frame.pending_frame;
    g_lasm_stack = (LVar_t *)((char *)g_lasm_frame.return_value + 8);
}

// OURS reconstructed varargs error adapter; name/signature have medium-confidence Shogo evidence.
unsigned long lasm_Error(LAsmMgr_t *mgr, char *format, ...)
{
    if (mgr->error_callback)
    {
        char buffer[256];
        va_list args;
        va_start(args, format);
        vsprintf(buffer, format, args);
        va_end(args);
        mgr->error_callback(0xff, 0, 0, buffer);
    }
    return 0;
}

// OURS reconstructed table-drain body; the Shogo Mac/Linux name has medium confidence.
void lasm_Destroy(LAsmMgr_t *mgr)
{
    if (!mgr)
        return;
    __hhashiterator *iterator = hs_GetFirstElement(mgr->m_pFunctionTable);
    while (iterator)
    {
        __hhashelement *element = hs_GetNextElement(&iterator);
        LFunction_t *function = (LFunction_t *)hs_GetElementUserData(element);
        lasm_RemoveFunction(mgr, function);
    }
}

// OURS reconstructed stack helper; low-confidence Shogo Linux symbol evidence names it lasm_Pop.
LVar_t *lasm_Pop()
{
    --g_lasm_stack;
    return g_lasm_stack;
}
// OURS: descriptive names for the six x87 condition callbacks; no original sibling symbols identify these names.
static LAsmMgr_t *g_lasm_active_manager;

void internal_EqualZero(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value == 0.0f)
    {
        long offset;
        if (label < 20)
        {
            offset = ((long *)((char *)g_lasm_frame.function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_frame.code = (unsigned short *)g_lasm_frame.pending_frame;
    }
}
void internal_NotZero(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value != 0.0f)
    {
        long offset;
        if (label < 20)
        {
            offset = ((long *)((char *)g_lasm_frame.function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_frame.code = (unsigned short *)g_lasm_frame.pending_frame;
    }
}
void internal_LessOrEqual(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value <= 0.0f)
    {
        long offset;
        if (label < 20)
        {
            offset = ((long *)((char *)g_lasm_frame.function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_frame.code = (unsigned short *)g_lasm_frame.pending_frame;
    }
}
void internal_Less(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value < 0.0f)
    {
        long offset;
        if (label < 20)
        {
            offset = ((long *)((char *)g_lasm_frame.function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_frame.code = (unsigned short *)g_lasm_frame.pending_frame;
    }
}
void internal_GreaterOrEqual(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value >= 0.0f)
    {
        long offset;
        if (label < 20)
        {
            offset = ((long *)((char *)g_lasm_frame.function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_frame.code = (unsigned short *)g_lasm_frame.pending_frame;
    }
}
void internal_Greater(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value > 0.0f)
    {
        long offset;
        if (label < 20)
        {
            offset = ((long *)((char *)g_lasm_frame.function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_frame.code = (unsigned short *)g_lasm_frame.pending_frame;
    }
}

// OURS: descriptive helper name inferred from Equals callback's two-word copies; original symbol name is unresolved.
void lasm_CopyLVar(LVar_t *source, LVar_t *destination)
{
    if (source->type == 3)
        *destination = *source->value.lvalue_target;
    else
        *destination = *source;
}
void lasm_OURSCallBytecodeFunction()
{
    LFunction_t *function = *(LFunction_t **)g_lasm_frame.code;
    g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.code + 4);
    lasm_RunFunction(function);
}
#include <ctype.h>
#undef isalnum
extern "C" int isalnum(int);
typedef unsigned long TypeOfToken;

static inline int lasm_OURSTokenCharacter(char c)
{
    if (isalnum(c))
        return 1;
    static const char punctuation[] = "[]+-/*^=.";
    for (unsigned long i = 0; i < 9; ++i)
        if (punctuation[i] == c)
            return 1;
    return 0;
}

// OURS binary-decompiled tokenizer; name/signature supported by high-confidence Shogo sibling symbols.
// Source form: Shogo debug body 0x2cdb5 (low-confidence mapping, confirmed by its 14 calls and string constants):
// statement order, one shared `out` cursor for every branch, returns placed per branch.
int lasm_ParseToken(LAsmMgr_t *mgr, char **text, char *token, TypeOfToken *type)
{
    char *p = *text;
    char *out;
    if (lasm_SkipPast(&p, ' '))
        return 61;

    if (p[0] == '(' && p[1] == ')')
    {
        p += 2;
        out = token;
        while (lasm_OURSTokenCharacter(*p) && out - token < 99)
            *out++ = *p++;
        *out = 0;
        *type = 6;
        *text = p;
        return *token ? 0 : 61;
    }

    if (lasm_SkipPast(&p, '(') || lasm_SkipPast(&p, ')') || lasm_SkipPast(&p, ' '))
        return 61;

    if (*p == '"')
    {
        ++p;
        out = token;
        while (*p && *p != '\n')
        {
            if (*p == '"')
            {
                ++p;
                break;
            }
            *out++ = *p++;
        }
        *text = p;
        *out = 0;
        *type = 2;
        return 0;
    }

    out = token;
    while (lasm_OURSTokenCharacter(*p) && out - token < 99)
        *out++ = *p++;
    *out = 0;
    if (!*token)
        return 61;
    *text = p;

    if (p[0] == '(' && p[1] == ')')
    {
        *text = p + 2;
        *type = 0;
        return 0;
    }
    if (strcmp(token, "end") == 0)
    {
        *type = 7;
        return 0;
    }

    if (((*token >= '0' && *token <= '9') || *token == '.') || (*token == '-' && ((token[1] >= '0' && token[1] <= '9') || token[1] == '.')))
    {
        if (*p == ':')
        {
            ++p;
            *type = 8;
            return 0;
        }
        *type = 3;
        return 0;
    }

    if (*token == '[')
    {
        if (token[strlen(token) - 1] == ']')
            token[strlen(token) - 1] = 0;
        memmove(token, token + 1, strlen(token));
        *type = 5;
        return 0;
    }

    LFunction_t *function = lasm_FindFunction(mgr, token);
    if (function && function->type == 1)
        *type = 0;
    else
        *type = 4;
    return 0;
}


// CANDIDATE: bodies below are reconstructed from static B2.1 Client.exe/Server.dll evidence.
// Names not backed by Shogo Linux/Mac symbols are descriptive OURS labels. No sibling source text
// was copied. Manager/function offsets remain local to this candidate pending parent review.
extern __hhashtable *hs_CreateHashTable(unsigned long, int);
struct ConsoleState_t;
struct DECommandVar_t { char m_Buffer[16]; char *pVarName; char *pStringVal; float floatVal; char private_1c[8]; };
extern void cc_HandleCommand(ConsoleState_t *, char *);
extern DECommandVar_t *cc_FindConsoleVar(ConsoleState_t *, char *);

// OURS: measured VM views for globals referenced by B2.1 dispatch and RunFunction.
static LVar_t *g_lasm_stack_limit;
// OURS name: global at Server 0x4efa0, written only by lasm_StartVMachine from mgr->code_buffer (no reader found in Server.dll).
static unsigned short *g_lasm_code_base;

unsigned long lasm_Process(LAsmMgr_t *, char *);
unsigned long lasm_Update(LAsmMgr_t *);
unsigned long lasm_AddFunctionVar(LAsmMgr_t *, LFunction_t *, char *);
unsigned long lasm_FindFunctionVar(LFunction_t *, char *, unsigned short *);
unsigned long lasm_AddOp(LAsmMgr_t *, unsigned char, void *, unsigned long);


// OURS descriptive name inferred from opcode 1 in both B2.1 dispatch tables. Native evidence (both images): the
// string header is written before the frame advance, and the cursor global is walked and stored on each step.
static void internal_PushString()
{
    char *text = (char *)g_lasm_frame.code;
    g_lasm_stack->type = 2;
    g_lasm_stack->value.string_value = text;
    ++g_lasm_stack;
    while (*(char *)g_lasm_frame.code)
        g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.code + 1);
    g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.code + 1);
}

// OURS descriptive names inferred from the opcode 3/4 handlers in both B2.1 images. Native evidence: the
// return-frame element pointer is formed before the type word is stored, and the code cursor advances by 2 first.
static void internal_PushFunctionVar()
{
    unsigned short index = *(unsigned short *)g_lasm_frame.code;
    g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.code + 2);
    LVar_t *variable = g_lasm_frame.return_value + index;
    g_lasm_stack->type = 3;
    g_lasm_stack->value.lvalue_target = variable;
    ++g_lasm_stack;
}
// Native evidence (both images): the bytecode cursor advances by 4 only after the stack slot is pushed.
static void internal_PushConsoleVar()
{
    DECommandVar_t *variable = *(DECommandVar_t **)g_lasm_frame.code;
    g_lasm_stack->type = 0;
    g_lasm_stack->value.command_var = variable;
    ++g_lasm_stack;
    g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.code + 4);
}

// OURS descriptive names and operand grouping. Shogo Windows debug 0x2b7ae,
// 0x2b88b, 0x2b8b4 and 0x2b8dd store both pops at -4 then -8. As in Pow,
// the right operand is the higher float. Original array spelling unknown.
void internal_Add(LAsmMgr_t *)
{
    float operands[2];
    operands[1] = lasm_PopFloat();
    operands[0] = lasm_PopFloat();
    lasm_PushFloat(operands[0] + operands[1]);
}
void internal_Sub(LAsmMgr_t *)
{
    float operands[2];
    operands[1] = lasm_PopFloat();
    operands[0] = lasm_PopFloat();
    lasm_PushFloat(operands[0] - operands[1]);
}
void internal_Mul(LAsmMgr_t *)
{
    float operands[2];
    operands[1] = lasm_PopFloat();
    operands[0] = lasm_PopFloat();
    lasm_PushFloat(operands[0] * operands[1]);
}
void internal_Div(LAsmMgr_t *)
{
    float operands[2];
    operands[1] = lasm_PopFloat();
    operands[0] = lasm_PopFloat();
    lasm_PushFloat(operands[0] / operands[1]);
}

// OURS: push helper inferred from the Shogo debug body 0x2b6be (the debug build calls it from every push opcode and
// from Equals, e.g. lasm_PushFloat 0x2b70c is helper(1, value); the release inlines it). Only the Equals result push uses it
// here; the opcode bodies keep their measured statement forms. Name OURS.
static inline void lasm_OURSPushWords(unsigned long type, unsigned long value)
{
    g_lasm_stack->type = type;
    *(unsigned long *)&g_lasm_stack->value.float_value = value;
    ++g_lasm_stack;
}

// OURS reconstructed from B2.1: the l-value must be a function variable or console variable. Source form from the
// Shogo debug body 0x2b938 (EXACT in Server): pop right then left; the type-3 and type-0 paths each push *left,
// while the error path pushes 1 and 0 through the helper below and returns.
void internal_Equals(LAsmMgr_t *mgr)
{
    LVar_t *left;
    LVar_t *right;
    right = lasm_Pop();
    left = lasm_Pop();
    if (left->type == 3)
    {
        lasm_CopyLVar(right, left->value.lvalue_target);
        lasm_OURSPushWords(left->type, *(unsigned long *)&left->value.float_value);
    }
    else if (left->type == 0)
    {
        char command[256];
        if (right->type == 2)
            sprintf(command, "#%s %s", left->value.command_var->pVarName, right->value.string_value);
        else
            sprintf(command, "#%s %f", left->value.command_var->pVarName, (double)lasm_ReadLVarFloat(right));
        cc_HandleCommand((ConsoleState_t *)mgr->m_pUser, command);
        lasm_OURSPushWords(left->type, *(unsigned long *)&left->value.float_value);
    }
    else
    {
        lasm_Error(g_lasm_active_manager, "Error: = operator needs l-value");
        lasm_OURSPushWords(1, 0);
        return;
    }
}

// Statement form follows the Shogo 2.2 debug server body (debug 0x2bea8): count the %d/%f/%s
// conversions, pop them with the format LVar, then format into one buffer (sprintf + strlen per
// conversion; %% copies one '%') and hand it to the print callback. Local names are OURS.
void internal_Printf(LAsmMgr_t *mgr)
{
    char str[256];
    char *pOut;
    unsigned long iArg;
    char *pStr;
    LVar_t *pVar;
    unsigned long nArgs;
    float val;

    pVar = g_lasm_stack - 1;
    if (pVar->type == 2)
    {
        nArgs = 0;
        for (pStr = *(char **)((char *)pVar + 4); *pStr; pStr++)
        {
            if (*pStr == '%' && (pStr[1] == 'd' || pStr[1] == 'f' || pStr[1] == 's'))
                nArgs++;
        }

        g_lasm_stack -= nArgs + 1;

        iArg = 0;
        pStr = *(char **)((char *)pVar + 4);
        pOut = str;
        while (*pStr)
        {
            if (*pStr == '%')
            {
                if (pStr[1] == 'd')
                {
                    val = lasm_ReadLVarFloat(&g_lasm_stack[iArg]);
                    sprintf(pOut, "%d", (int)val);
                    pOut += strlen(pOut);
                    iArg++;
                    pStr += 2;
                }
                else if (pStr[1] == 'f')
                {
                    val = lasm_ReadLVarFloat(&g_lasm_stack[iArg]);
                    sprintf(pOut, "%.3f", val);
                    pOut += strlen(pOut);
                    iArg++;
                    pStr += 2;
                }
                else if (pStr[1] == 's')
                {
                    pVar = &g_lasm_stack[iArg];
                    if (pVar->type == 2)
                    {
                        sprintf(pOut, "%s", *(char **)((char *)pVar + 4));
                        pOut += strlen(pOut);
                    }
                    iArg++;
                    pStr += 2;
                }
                else if (pStr[1] == '%')
                {
                    *pOut = *pStr;
                    pOut++;
                    pStr++;
                    pStr++;
                }
                else
                {
                    *pOut = *pStr;
                    pOut++;
                    pStr++;
                }
            }
            else
            {
                *pOut = *pStr;
                pOut++;
                pStr++;
            }
        }

        *pOut = 0;
        if (mgr->print_callback)
            mgr->print_callback(str);
    }
    else
    {
        val = lasm_ReadLVarFloat(g_lasm_stack - 1);
        g_lasm_stack--;
        if (mgr->print_callback)
            mgr->print_callback("%.3f", val);
    }
}
// OURS measured VM entry: the dispatch table is opcode 0..4 (call, string, float, local ref, console ref).
// Native evidence (both images) and Shogo debug body: the stack limit is formed from the code base first,
// then return and stack slots are set from the same base; the cursor global is not written here.
int lasm_StartVMachine(LAsmMgr_t *mgr)
{
    g_lasm_active_manager = mgr;
    g_lasm_code_base = (unsigned short *)mgr->code_buffer;
    g_lasm_stack_limit = (LVar_t *)g_lasm_code_base + mgr->max_stack_slots;
    g_lasm_frame.return_value = (LVar_t *)g_lasm_code_base;
    g_lasm_stack = g_lasm_frame.return_value;
    return 0;
}

// OURS decompilation of the B2.1 VM runner. Native evidence (both images): the frame block is copied to a local as one
// 16-byte struct copy (four movsd) before the body, stores run in the order return base, active function, stack, code,
// pending end, and only the normal end and the callback path restore the saved block (return 1 does not).
unsigned long lasm_RunFunction(LFunction_t *function)
{
    if (function->callback)
    {
        function->callback(g_lasm_active_manager);
        return 0;
    }
    if (!function->compiled_size)
        return 0;

    LAsmFrame_t saved = g_lasm_frame;
    g_lasm_frame.return_value = g_lasm_stack - function->parameter_count;
    g_lasm_stack = g_lasm_stack + (function->variable_count - function->parameter_count);
    g_lasm_frame.function = function;
    g_lasm_frame.code = (unsigned short *)function->compiled;
    g_lasm_frame.pending_frame = (LVar_t *)(function->compiled + function->compiled_size);

    static void (*dispatch[5])() = {
        lasm_OURSCallBytecodeFunction,
        internal_PushString,
        (void (*)())lasm_OURSPushFloatConstant,
        internal_PushFunctionVar,
        internal_PushConsoleVar
    };
    while (g_lasm_frame.code < (unsigned short *)g_lasm_frame.pending_frame)
    {
        unsigned char opcode = *(unsigned char *)g_lasm_frame.code;
        g_lasm_frame.code = (unsigned short *)((char *)g_lasm_frame.code + 1);
        if (opcode >= 5)
            return 1;
        dispatch[opcode]();
    }

    g_lasm_frame = saved;
    return 0;
}

// OURS: symbol labels follow Shogo Linux/Mac; creation details follow static B2.1 manager accesses.
unsigned long lasm_Create(LAsmMgr_t **out)
{
    LAsmMgr_t *mgr = (LAsmMgr_t *)dalloc_z(0x108);
    if (!mgr)
        return 1;
    mgr->m_pFunctionTable = hs_CreateHashTable(500, 2);
    if (!mgr->m_pFunctionTable)
    {
        lasm_Destroy(mgr);
        return 1;
    }
    mgr->max_stack_slots = 0xfa;
    mgr->code_buffer = (char *)dalloc_z(0x7d0);
    if (!mgr->code_buffer)
    {
        lasm_Destroy(mgr);
        return 1;
    }
    mgr->process_callback = lasm_Process;
    mgr->add_user_callback = lasm_AddUserFunction;
    mgr->update_callback = lasm_Update;
    mgr->state = 0;
    lasm_AddUserFunction2(mgr, "+", internal_Add, 1);
    lasm_AddUserFunction2(mgr, "-", internal_Sub, 1);
    lasm_AddUserFunction2(mgr, "*", internal_Mul, 1);
    lasm_AddUserFunction2(mgr, "/", internal_Div, 1);
    lasm_AddUserFunction2(mgr, "=", internal_Equals, 1);
    lasm_AddUserFunction2(mgr, "^", internal_Pow, 1);
    lasm_AddUserFunction2(mgr, "printf", internal_Printf, 1);
    lasm_AddUserFunction2(mgr, "return", internal_Return, 1);
    lasm_AddUserFunction2(mgr, "cmp", internal_Sub, 1);
    lasm_AddUserFunction2(mgr, "jnz", internal_NotZero, 1);
    lasm_AddUserFunction2(mgr, "jz", internal_EqualZero, 1);
    lasm_AddUserFunction2(mgr, "jg", internal_Greater, 1);
    lasm_AddUserFunction2(mgr, "jge", internal_GreaterOrEqual, 1);
    lasm_AddUserFunction2(mgr, "jl", internal_Less, 1);
    lasm_AddUserFunction2(mgr, "jle", internal_LessOrEqual, 1);
    lasm_AddUserFunction2(mgr, "je", internal_EqualZero, 1);
    *out = mgr;
    return 0;
}

// OURS symbol/logic reconstruction from B2.1; error strings are directly readable native data.
// Source form: Shogo debug sibling 0x2c6a0 (medium confidence): statement order, the switch on type (case order 8,0,2,3,4,5,6,7),
// `return 1` after each lasm_Error, and the state test before the VM start. Release evidence (both images): the 9-entry
// jump table has no body for case 1, type 4 (bare name) is the function-variable push, type 5 (`[name]`) the console push.
// OURS: char command[112] is the largest size that fits the release frame (0xe4) beside token[100].
// Native evidence: the CRT calls are atoi (label), atof (float), strncpy (function name, n=99) and memcpy
// (struct copy of 0x70 bytes; Client inlines it as rep movsd, Server calls the memcpy shared with AddOp).
unsigned long lasm_Process(LAsmMgr_t *mgr, char *text)
{
    char *cursor = text;
    char token[100];
    TypeOfToken type;
    LFunction_t *function;
    while (lasm_ParseToken(mgr, &cursor, token, &type) == 0)
    {
        switch (type)
        {
        case 8:
        {
            if (mgr->state != 1)
            {
                lasm_Error(mgr, "Error: Labels only valid inside functions");
                return 1;
            }
            unsigned short label = (unsigned short)atoi(token);
            if (label >= 20)
            {
                lasm_Error(mgr, "Error: Can't have more than %d labels", 20);
                return 1;
            }
            if (((long *)((char *)&mgr->current_function + 0x0c))[label] != -1)
            {
                lasm_Error(mgr, "Error: Label redefinition (%d)", label);
                return 1;
            }
            ((long *)((char *)&mgr->current_function + 0x0c))[label] = (long)mgr->current_function.compiled_size;
            break;
        }
        case 0:
            function = lasm_FindFunction(mgr, token);
            if (!function)
            {
                lasm_Error(mgr, "Error: Function %s does not exist", token);
                return 1;
            }
            lasm_AddOp(mgr, 0, &function, 4);
            break;
        case 2:
            lasm_AddOp(mgr, 1, token, strlen(token) + 1);
            break;
        case 3:
        {
            float value = (float)atof(token);
            lasm_AddOp(mgr, 2, &value, 4);
            break;
        }
        case 4:
        {
            unsigned short index;
            function = &mgr->current_function;
            if (lasm_FindFunctionVar(function, token, &index))
            {
                index = (unsigned short)function->variable_count;
                lasm_AddFunctionVar(mgr, function, token);
            }
            lasm_AddOp(mgr, 3, &index, 2);
            break;
        }
        case 5:
        {
            DECommandVar_t *variable = cc_FindConsoleVar((ConsoleState_t *)mgr->m_pUser, token);
            if (!variable)
            {
                char command[112];
                sprintf(command, "#%s 0", token);
                cc_HandleCommand((ConsoleState_t *)mgr->m_pUser, command);
                variable = cc_FindConsoleVar((ConsoleState_t *)mgr->m_pUser, token);
                if (!variable)
                {
                    lasm_Error(mgr, "Error: unable to setup console variable '%s'", token);
                    return 1;
                }
            }
            lasm_AddOp(mgr, 4, &variable, 4);
            break;
        }
        case 6:
            if (mgr->state == 1)
            {
                lasm_Error(mgr, "Error: Already defining a function");
                return 1;
            }
            function = &mgr->current_function;
            lasm_ClearFunction(mgr, function);
            strncpy(mgr->function_name, token, 99);
            while (lasm_ParseToken(mgr, &cursor, token, &type) == 0)
            {
                lasm_AddFunctionVar(mgr, function, token);
                function->parameter_count = function->variable_count;
            }
            mgr->state = 1;
            break;
        case 7:
        {
            if (mgr->state == 1)
            {
                function = lasm_FindFunction(mgr, mgr->function_name);
                if (function)
                    lasm_ClearFunction(mgr, function);
                else
                    function = lasm_AllocateFunction();
                memcpy(function, &mgr->current_function, 0x70);
                memset(&mgr->current_function, 0, 0x70);
                unsigned long name_size = strlen(mgr->function_name) + 1;
                function->element = hs_AddElement(mgr->m_pFunctionTable, mgr->function_name, name_size);
                hs_SetElementUserData(function->element, function);
                function->type = 2;
                mgr->state = 0;
                return 0;
            }
            lasm_Error(mgr, "Error: no current function to 'end'");
            return 1;
        }
        }
    }

    if (mgr->state != 1)
    {
        if (!lasm_StartVMachine(mgr))
            lasm_RunFunction(&mgr->current_function);
        lasm_ClearFunction(mgr, &mgr->current_function);
    }
    return 0;
}

// OURS recovered allocator/copy behavior. The existing LFunction_t view separates parameter and total counts.
unsigned long lasm_AddFunctionVar(LAsmMgr_t *, LFunction_t *function, char *name)
{
    char **variables = (char **)dalloc((function->variable_count + 1) * sizeof(char *));
    memcpy(variables, function->variables, function->variable_count * sizeof(char *));
    variables[function->variable_count] = (char *)dalloc(strlen(name) + 1);
    strcpy(variables[function->variable_count], name);
    dfree(function->variables);
    function->variable_count++;
    function->variables = variables;
    return 0;
}

// OURS recovered name supported by Shogo; native returns decimal 61 when the name is absent.
unsigned long lasm_FindFunctionVar(LFunction_t *function, char *name, unsigned short *index)
{
    for (unsigned long i = 0; i < function->variable_count; ++i)
        if (strcmp(function->variables[i], name) == 0)
        {
            *index = (unsigned short)i;
            return 0;
        }
    return 61;
}

// OURS recovered append/copy/free body for the current inline function's bytecode.
unsigned long lasm_AddOp(LAsmMgr_t *mgr, unsigned char opcode, void *operand, unsigned long operand_size)
{
    LFunction_t *function = &mgr->current_function;
    char *compiled = (char *)dalloc(function->compiled_size + operand_size + 1);
    memcpy(compiled, function->compiled, function->compiled_size);
    memcpy(&compiled[function->compiled_size], &opcode, 1);
    memcpy(&compiled[function->compiled_size + 1], operand, operand_size);
    dfree(function->compiled);
    function->compiled_size += operand_size + 1;
    function->compiled = compiled;
    return 0;
}

// OURS recovered update loop; node +4 is next and node +8 points at the update record.
unsigned long lasm_Update(LAsmMgr_t *mgr)
{
    char *sentinel = (char *)mgr + 0x1c;
    char *node = (char *)mgr->update_head;
    while (node != sentinel)
    {
        char *next = *(char **)(node + 4);
        char *record = *(char **)(node + 8);
        lasm_StartVMachine(mgr);
        LFunction_t *function = *(LFunction_t **)(record + 0x0c);
        lasm_RunFunction(function);
        node = next;
    }
    return 0;
}
