// lasm.cpp -- LASM, the engine's small stack machine for console scripts.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: DE/Shared/lasm.cpp (source reconstructed from the binary).
// Seed: none; licence n/a. Evidence: Shogo Linux/Mac symbols and call graph, and read-only B2.1 bodies.
// Names/layout: sibling symbols plus Blood II 2.1 call targets and object offsets.
// OURS: recovered prefixes of LASM manager/function structures for source-level reconstruction.

#include <windows.h>
#include "de_memory.h"
#include "basetypes_de.h"
#include "de_codes.h"
#include "concommand.h"
#include "lasm.h"

// LVar_t::m_Type. OURS: names.
#define LVAR_CONSOLE_VAR    0
#define LVAR_FLOAT          1
#define LVAR_STRING         2
#define LVAR_REFERENCE      3   // l-value: a local variable slot
#define LVAR_FUNCTION       4

// LFunction_t::type. OURS: names. Operators are built in and cannot be redefined.
#define LFUNCTION_OPERATOR  1
#define LFUNCTION_SCRIPT    2

// Bytecode opcodes, the indices of the dispatch table in lasm_RunFunction. OURS: names.
#define LASM_OP_CALL            0
#define LASM_OP_STRING          1
#define LASM_OP_NUMBER          2
#define LASM_OP_LOCAL           3
#define LASM_OP_CONSOLE_VAR     4
#define LASM_NUM_OPS            5

#define LASM_MAX_LABELS     20
#define LASM_STACK_SLOTS    250

// LAsmMgr_t::state. OURS: name.
#define LASM_STATE_DEFINING 1   // between a function declaration and 'end'

extern unsigned long lasm_AddUserFunction2(LAsmMgr_t *, char *, LAsmUserFunction, unsigned long);
extern "C" int strcmp(const char *, const char *);
extern "C" void *memmove(void *, const void *, unsigned int);
extern "C" void *memcpy(void *, const void *, unsigned int);
extern "C" char *strcpy(char *, const char *);
extern "C" char *strncpy(char *, const char *, unsigned int);
extern "C" int sprintf(char *, const char *, ...);
#include <stdarg.h>
extern "C" int vsprintf(char *, const char *, va_list);
extern "C" void *memset(void *, int, unsigned int);

struct LVar_t
{
    unsigned long m_Type;
    union
    {
        unsigned long generic_value; // OURS: name for the untyped payload that lasm_PushGeneric stores at +4
        float float_value; // OURS: name for observed float payload at +4
        char *string_value; // OURS: name for observed string payload at +4
        LVar_t *lvalue_target; // OURS: name for observed l-value target payload at +4
        LFunction_t *function; // OURS: name for observed function payload at +4
        DECommandVar_t *command_var; // OURS: name for observed command-variable payload at +4
    } value; // OURS: name for the payload union
};
// Shogo ELF lasm_Pop and lasm_PushGeneric both reference g_pStackPos.
static LVar_t *g_pStackPos;
// OURS: VM frame block. Server 0x1004ef90..0x1004ef9f holds, in order, the active function, the return-value base,
// the bytecode cursor and the bytecode end; RunFunction saves and restores the block as one 16-byte copy.
struct LAsmFrame_t
{
    LFunction_t *m_pFunction;
    LVar_t *return_value;
    char *code;
    char *code_end;
};
static LAsmFrame_t g_FnState;

// Shogo ELF lasm_StartVMachine and lasm_RunFunction identify the active manager.
static LAsmMgr_t *g_pLAsmMgr;

// OURS: measured VM views for globals referenced by B2.1 dispatch and RunFunction.
static LVar_t *g_pStackTop;

// Shogo ELF lasm_StartVMachine identifies the stack bounds globals.
static LVar_t *g_pStackBottom;

// Name and signature: Shogo Linux lasm_PushGeneric(int, unsigned long).
inline void lasm_PushGeneric(int type, unsigned long value)
{
    g_pStackPos->m_Type = type;
    g_pStackPos->value.generic_value = value;
    ++g_pStackPos;
}

extern unsigned long lasm_RunFunction(LFunction_t *function);

void vm_FunctionCall()
{
    LFunction_t *function = *(LFunction_t **)g_FnState.code;
    g_FnState.code += 4;
    lasm_RunFunction(function);
}
#include <ctype.h>
#undef isalnum
extern "C" int isalnum(int);

static void vm_String();
void vm_Number();
static void vm_Variable();
static void vm_ConsoleVariable();

static void (*g_Ops[LASM_NUM_OPS])() = {
    vm_FunctionCall,
    vm_String,
    vm_Number,
    vm_Variable,
    vm_ConsoleVariable
};

static inline int IsValidNameChar(char c)
{
    if (isalnum(c))
        return 1;
    // Shogo server opChars.432 is nine writable bytes. Server 0x48970, Client 0x88820.
    static char opChars[] = { '[', ']', '+', '-', '/', '*', '^', '=', '.' };
    for (unsigned long i = 0; i < sizeof(opChars); ++i)
        if (opChars[i] == c)
            return 1;
    return 0;
}

// Shogo lasm_ParseToken tests the first character and the character after a minus sign.
static inline int IsNumeric(char c)
{
    return (c >= '0' && c <= '9') || c == '.';
}

unsigned long lasm_Process(LAsmMgr_t *, char *);
unsigned long lasm_Update(LAsmMgr_t *);
unsigned long lasm_AddFunctionVar(LAsmMgr_t *, LFunction_t *, char *);
unsigned long lasm_FindFunctionVar(LFunction_t *, char *, unsigned short *);
unsigned long lasm_AddOp(LAsmMgr_t *, unsigned char, void *, unsigned long);

// Advance past the string terminator after pushing the literal's address.
static void vm_String()
{
    char *text = g_FnState.code;
    lasm_PushGeneric(LVAR_STRING, (unsigned long)text);
    while (*g_FnState.code)
        g_FnState.code += 1;
    g_FnState.code += 1;
}

void lasm_PushFloat(float);

// Opcode 2: push the four-byte float at the current bytecode cursor (name and signature: Shogo Linux and Mac vm_Number()).
void vm_Number()
{
    lasm_PushFloat(*(float *)g_FnState.code);
    g_FnState.code += 4;
}

void lasm_PushFloat(float value)
{
    lasm_PushGeneric(LVAR_FLOAT, *(unsigned long *)&value);
}

// Bytecode stores the local's index relative to the function frame.
static void vm_Variable()
{
    unsigned short index = *(unsigned short *)g_FnState.code;
    g_FnState.code += 2;
    LVar_t *variable = g_FnState.return_value + index;
    lasm_PushGeneric(LVAR_REFERENCE, (unsigned long)variable);
}
// Shogo vm_ConsoleVariable handles opcode 4. The cursor advances after the push.
static void vm_ConsoleVariable()
{
    DECommandVar_t *variable = *(DECommandVar_t **)g_FnState.code;
    lasm_PushGeneric(LVAR_CONSOLE_VAR, (unsigned long)variable);
    g_FnState.code += 4;
}

float lasm_PopFloat();

// Arithmetic callback names follow the Shogo ELF lasm_Create registrations. Shogo Windows debug 0x2b7ae,
// 0x2b88b, 0x2b8b4 and 0x2b8dd store both pops at -4 then -8. As in Pow,
// the right operand is the higher float. Original array spelling unknown.
void internal_Add(LAsmMgr_t *)
{
    float operands[2];
    operands[1] = lasm_PopFloat();
    operands[0] = lasm_PopFloat();
    lasm_PushFloat(operands[0] + operands[1]);
}
extern float lasm_ReadLVarFloat(LVar_t *pVar);

float lasm_PopFloat()
{
    --g_pStackPos;
    return lasm_ReadLVarFloat(g_pStackPos);
}

extern "C" double atof(const char *text);
extern "C" int atoi(const char *text);
float lasm_ReadLVarFloat(LVar_t *pVar)
{
    if (pVar->m_Type == LVAR_CONSOLE_VAR)
        return pVar->value.command_var->floatVal;
    if (pVar->m_Type == LVAR_FLOAT)
        return pVar->value.float_value;
    if (pVar->m_Type == LVAR_STRING)
        return (float)atof(pVar->value.string_value);
    if (pVar->m_Type == LVAR_REFERENCE)
        return lasm_ReadLVarFloat(pVar->value.lvalue_target);
    // Debug builds of the engine assert pVar->m_Type == LVAR_FUNCTION here.
    lasm_RunFunction(pVar->value.function);
    return lasm_PopFloat();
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

// Shogo internal_Equals calls lasm_GetRVal(LVar_t *, LVar_t *) for this copy.
void lasm_GetRVal(LVar_t *source, LVar_t *destination)
{
    if (source->m_Type == LVAR_REFERENCE)
        *destination = *source->value.lvalue_target;
    else
        *destination = *source;
}

LVar_t *lasm_Pop();

unsigned long lasm_Error(LAsmMgr_t *, char *, ...);

// OURS reconstructed from B2.1: the l-value must be a function variable or console variable. Source form from the
// Shogo debug body 0x2b938 (EXACT in Server): pop right then left; the type-3 and type-0 paths each push *left,
// while the error path pushes 1 and 0 through lasm_PushGeneric and returns.
void internal_Equals(LAsmMgr_t *mgr)
{
    LVar_t *left;
    LVar_t *right;
    right = lasm_Pop();
    left = lasm_Pop();
    if (left->m_Type == LVAR_REFERENCE)
    {
        lasm_GetRVal(right, left->value.lvalue_target);
        lasm_PushGeneric(left->m_Type, left->value.generic_value);
    }
    else if (left->m_Type == LVAR_CONSOLE_VAR)
    {
        char command[256];
        if (right->m_Type == LVAR_STRING)
            sprintf(command, "#%s %s", left->value.command_var->pVarName, right->value.string_value);
        else
            sprintf(command, "#%s %f", left->value.command_var->pVarName, (double)lasm_ReadLVarFloat(right));
        cc_HandleCommand(mgr->m_pConsoleState, command);
        lasm_PushGeneric(left->m_Type, left->value.generic_value);
    }
    else
    {
        lasm_Error(g_pLAsmMgr, "Error: = operator needs l-value");
        lasm_PushGeneric(LVAR_FLOAT, 0);
        return;
    }
}

// OURS reconstructed varargs error adapter; name/signature have medium-confidence Shogo evidence.
unsigned long lasm_Error(LAsmMgr_t *mgr, char *format, ...)
{
    if (mgr->m_DebugPrintFn)
    {
        char buffer[256];
        va_list args;
        va_start(args, format);
        vsprintf(buffer, format, args);
        va_end(args);
        mgr->m_DebugPrintFn(0xff, 0, 0, buffer);
    }
    return 0;
}

// Shogo ELF internal_Equals calls lasm_Pop twice before resolving the right value.
LVar_t *lasm_Pop()
{
    --g_pStackPos;
    return g_pStackPos;
}

extern "C" double pow(double, double);
// OURS reconstructed callback; the name/signature are high-confidence Shogo Linux/Mac evidence,
// while the body is independently reconstructed from the uniquely identical Blood II 1.0 function.
void internal_Pow(LAsmMgr_t *mgr)
{
    // OURS: operands and array spelling inferred. Shogo debug 0x2baab and Linux
    // 0x6991c store the exponent one float above the base, popping it first.
    float operands[2];
    operands[1] = lasm_PopFloat();
    operands[0] = lasm_PopFloat();
    lasm_PushFloat((float)pow((double)operands[0], (double)operands[1]));
}

void internal_jnz(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value != 0.0f)
    {
        long offset;
        if (label < LASM_MAX_LABELS)
        {
            offset = g_FnState.m_pFunction->labels[label];
            if (offset != -1)
            {
                g_FnState.code = g_FnState.m_pFunction->compiled + offset;
                return;
            }
        }
        lasm_Error(g_pLAsmMgr, "Error: invalid jump label (%d)", label);
        g_FnState.code = g_FnState.code_end;
    }
}

void internal_jz(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value == 0.0f)
    {
        long offset;
        if (label < LASM_MAX_LABELS)
        {
            offset = g_FnState.m_pFunction->labels[label];
            if (offset != -1)
            {
                g_FnState.code = g_FnState.m_pFunction->compiled + offset;
                return;
            }
        }
        lasm_Error(g_pLAsmMgr, "Error: invalid jump label (%d)", label);
        g_FnState.code = g_FnState.code_end;
    }
}

void internal_jg(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value > 0.0f)
    {
        long offset;
        if (label < LASM_MAX_LABELS)
        {
            offset = g_FnState.m_pFunction->labels[label];
            if (offset != -1)
            {
                g_FnState.code = g_FnState.m_pFunction->compiled + offset;
                return;
            }
        }
        lasm_Error(g_pLAsmMgr, "Error: invalid jump label (%d)", label);
        g_FnState.code = g_FnState.code_end;
    }
}

void internal_jge(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value >= 0.0f)
    {
        long offset;
        if (label < LASM_MAX_LABELS)
        {
            offset = g_FnState.m_pFunction->labels[label];
            if (offset != -1)
            {
                g_FnState.code = g_FnState.m_pFunction->compiled + offset;
                return;
            }
        }
        lasm_Error(g_pLAsmMgr, "Error: invalid jump label (%d)", label);
        g_FnState.code = g_FnState.code_end;
    }
}

void internal_jl(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value < 0.0f)
    {
        long offset;
        if (label < LASM_MAX_LABELS)
        {
            offset = g_FnState.m_pFunction->labels[label];
            if (offset != -1)
            {
                g_FnState.code = g_FnState.m_pFunction->compiled + offset;
                return;
            }
        }
        lasm_Error(g_pLAsmMgr, "Error: invalid jump label (%d)", label);
        g_FnState.code = g_FnState.code_end;
    }
}

void internal_jle(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value <= 0.0f)
    {
        long offset;
        if (label < LASM_MAX_LABELS)
        {
            offset = g_FnState.m_pFunction->labels[label];
            if (offset != -1)
            {
                g_FnState.code = g_FnState.m_pFunction->compiled + offset;
                return;
            }
        }
        lasm_Error(g_pLAsmMgr, "Error: invalid jump label (%d)", label);
        g_FnState.code = g_FnState.code_end;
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

    pVar = g_pStackPos - 1;
    if (pVar->m_Type == LVAR_STRING)
    {
        nArgs = 0;
        for (pStr = pVar->value.string_value; *pStr; pStr++)
        {
            if (*pStr == '%' && (pStr[1] == 'd' || pStr[1] == 'f' || pStr[1] == 's'))
                nArgs++;
        }

        g_pStackPos -= nArgs + 1;

        iArg = 0;
        pStr = pVar->value.string_value;
        pOut = str;
        while (*pStr)
        {
            if (*pStr == '%')
            {
                if (pStr[1] == 'd')
                {
                    val = lasm_ReadLVarFloat(&g_pStackPos[iArg]);
                    sprintf(pOut, "%d", (int)val);
                    pOut += strlen(pOut);
                    iArg++;
                    pStr += 2;
                }
                else if (pStr[1] == 'f')
                {
                    val = lasm_ReadLVarFloat(&g_pStackPos[iArg]);
                    sprintf(pOut, "%.3f", val);
                    pOut += strlen(pOut);
                    iArg++;
                    pStr += 2;
                }
                else if (pStr[1] == 's')
                {
                    pVar = &g_pStackPos[iArg];
                    if (pVar->m_Type == LVAR_STRING)
                    {
                        sprintf(pOut, "%s", pVar->value.string_value);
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
        if (mgr->m_PrintFn)
            mgr->m_PrintFn(str);
    }
    else
    {
        val = lasm_ReadLVarFloat(g_pStackPos - 1);
        g_pStackPos--;
        if (mgr->m_PrintFn)
            mgr->m_PrintFn("%.3f", val);
    }
}
// The Shogo lasm_Create table registers internal_Return for "return".
// The return callback copies the value to the frame base and ends the bytecode.
void internal_Return(LAsmMgr_t *mgr)
{
    LVar_t *value = g_pStackPos - 1;
    if (value->m_Type == LVAR_REFERENCE)
        *g_FnState.return_value = *value->value.lvalue_target;
    else
        *g_FnState.return_value = *value;
    g_FnState.code = g_FnState.code_end;
    g_pStackPos = g_FnState.return_value + 1;
}

// A nested call saves the bytecode frame and reserves space for its locals.
// An invalid opcode exits before restoring the caller's frame.
unsigned long lasm_RunFunction(LFunction_t *function)
{
    if (function->callback)
    {
        function->callback(g_pLAsmMgr);
        return 0;
    }
    if (!function->compiled_size)
        return 0;

    LAsmFrame_t saved = g_FnState;
    g_FnState.return_value = g_pStackPos - function->parameter_count;
    g_pStackPos = g_pStackPos + (function->m_nVars - function->parameter_count);
    g_FnState.m_pFunction = function;
    g_FnState.code = function->compiled;
    g_FnState.code_end = function->compiled + function->compiled_size;

    while (g_FnState.code < g_FnState.code_end)
    {
        unsigned char opcode = *(unsigned char *)g_FnState.code;
        g_FnState.code += 1;
        if (opcode >= LASM_NUM_OPS)
            return 1;
        g_Ops[opcode]();
    }

    g_FnState = saved;
    return 0;
}

void lasm_Destroy(LAsmMgr_t *);

unsigned long lasm_AddUserFunction(LAsmMgr_t *, char *, LAsmUserFunction);

// OURS: symbol labels follow Shogo Linux/Mac; creation details follow static B2.1 manager accesses.
unsigned long lasm_Create(LAsmMgr_t **out)
{
    LAsmMgr_t *mgr = (LAsmMgr_t *)dalloc_z(sizeof(LAsmMgr_t));
    if (!mgr)
        return 1;
    mgr->m_pFunctionTable = hs_CreateHashTable(500, HASH_RAW);
    if (!mgr->m_pFunctionTable)
    {
        lasm_Destroy(mgr);
        return 1;
    }
    mgr->max_stack_slots = LASM_STACK_SLOTS;
    mgr->stack_buffer = (LVar_t *)dalloc_z(mgr->max_stack_slots * sizeof(LVar_t));
    if (!mgr->stack_buffer)
    {
        lasm_Destroy(mgr);
        return 1;
    }
    mgr->m_HandleCommand = lasm_Process;
    mgr->m_AddUserFunction = lasm_AddUserFunction;
    mgr->m_Update = lasm_Update;
    mgr->state = 0;
    lasm_AddUserFunction2(mgr, "+", internal_Add, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "-", internal_Sub, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "*", internal_Mul, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "/", internal_Div, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "=", internal_Equals, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "^", internal_Pow, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "printf", internal_Printf, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "return", internal_Return, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "cmp", internal_Sub, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "jnz", internal_jnz, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "jz", internal_jz, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "jg", internal_jg, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "jge", internal_jge, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "jl", internal_jl, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "jle", internal_jle, LFUNCTION_OPERATOR);
    lasm_AddUserFunction2(mgr, "je", internal_jz, LFUNCTION_OPERATOR);
    *out = mgr;
    return 0;
}

LFunction_t *lasm_FindFunction(LAsmMgr_t *, char *);

LFunction_t *lasm_AllocateFunction();

unsigned long lasm_AddUserFunction2(LAsmMgr_t *mgr, char *name, LAsmUserFunction callback, unsigned long type)
{
    LFunction_t *function = lasm_FindFunction(mgr, name);
    if (function)
    {
        if (function->type == LFUNCTION_OPERATOR)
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

LFunction_t *lasm_FindFunction(LAsmMgr_t *mgr, char *name)
{
    unsigned long length = strlen(name) + 1;
    __HHASHELEMENT *element = hs_FindElement(mgr->m_pFunctionTable, name, length);
    if (element)
        return (LFunction_t *)hs_GetElementUserData(element);
    return 0;
}

LFunction_t *lasm_AllocateFunction()
{
    LFunction_t *p = (LFunction_t *)dalloc_z(sizeof(LFunction_t));
    memset(p->labels, 0xff, sizeof(p->labels));
    return p;
}

unsigned long lasm_AddUserFunction(LAsmMgr_t *mgr, char *name, LAsmUserFunction fn)
{
    return lasm_AddUserFunction2(mgr, name, fn, 0);
}

// Token categories of lasm_ParseToken (type name from its Shogo signature; the values are OURS).
enum TypeOfToken
{
    LASM_CALL = 0,
    LASM_STRING = 2,
    LASM_NUMBER = 3,
    LASM_LOCAL = 4,
    LASM_CONSOLE_VAR = 5,
    LASM_DECLARE_FUNCTION = 6,
    LASM_END_FUNCTION = 7,
    LASM_LABEL = 8
};

int lasm_StartVMachine(LAsmMgr_t *);

int lasm_ParseToken(LAsmMgr_t *, char **, char *, TypeOfToken *);

unsigned long lasm_ClearFunction(LAsmMgr_t *, LFunction_t *);

// Shogo debug lasm_Process: 0x2c6a0.
// Function definitions accumulate bytecode until 'end'. Other commands run as soon as the line is parsed.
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
        case LASM_LABEL:
        {
            if (mgr->state != LASM_STATE_DEFINING)
            {
                lasm_Error(mgr, "Error: Labels only valid inside functions");
                return 1;
            }
            unsigned short label = (unsigned short)atoi(token);
            if (label >= LASM_MAX_LABELS)
            {
                lasm_Error(mgr, "Error: Can't have more than %d labels", LASM_MAX_LABELS);
                return 1;
            }
            if (mgr->current_function.labels[label] != -1)
            {
                lasm_Error(mgr, "Error: Label redefinition (%d)", label);
                return 1;
            }
            mgr->current_function.labels[label] = (long)mgr->current_function.compiled_size;
            break;
        }
        case LASM_CALL:
            function = lasm_FindFunction(mgr, token);
            if (!function)
            {
                lasm_Error(mgr, "Error: Function %s does not exist", token);
                return 1;
            }
            lasm_AddOp(mgr, LASM_OP_CALL, &function, 4);
            break;
        case LASM_STRING:
            lasm_AddOp(mgr, LASM_OP_STRING, token, strlen(token) + 1);
            break;
        case LASM_NUMBER:
        {
            float value = (float)atof(token);
            lasm_AddOp(mgr, LASM_OP_NUMBER, &value, 4);
            break;
        }
        case LASM_LOCAL:
        {
            unsigned short index;
            function = &mgr->current_function;
            if (lasm_FindFunctionVar(function, token, &index))
            {
                index = (unsigned short)function->m_nVars;
                lasm_AddFunctionVar(mgr, function, token);
            }
            lasm_AddOp(mgr, LASM_OP_LOCAL, &index, 2);
            break;
        }
        case LASM_CONSOLE_VAR:
        {
            DECommandVar_t *variable = cc_FindConsoleVar(mgr->m_pConsoleState, token);
            if (!variable)
            {
                char command[112];
                sprintf(command, "#%s 0", token);
                cc_HandleCommand(mgr->m_pConsoleState, command);
                variable = cc_FindConsoleVar(mgr->m_pConsoleState, token);
                if (!variable)
                {
                    lasm_Error(mgr, "Error: unable to setup console variable '%s'", token);
                    return 1;
                }
            }
            lasm_AddOp(mgr, LASM_OP_CONSOLE_VAR, &variable, 4);
            break;
        }
        case LASM_DECLARE_FUNCTION:
            if (mgr->state == LASM_STATE_DEFINING)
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
                function->parameter_count = function->m_nVars;
            }
            mgr->state = LASM_STATE_DEFINING;
            break;
        case LASM_END_FUNCTION:
        {
            if (mgr->state == LASM_STATE_DEFINING)
            {
                function = lasm_FindFunction(mgr, mgr->function_name);
                if (function)
                    lasm_ClearFunction(mgr, function);
                else
                    function = lasm_AllocateFunction();
                memcpy(function, &mgr->current_function, sizeof(mgr->current_function));
                memset(&mgr->current_function, 0, sizeof(mgr->current_function));
                unsigned long name_size = strlen(mgr->function_name) + 1;
                function->element = hs_AddElement(mgr->m_pFunctionTable, mgr->function_name, name_size);
                hs_SetElementUserData(function->element, function);
                function->type = LFUNCTION_SCRIPT;
                mgr->state = 0;
                return 0;
            }
            lasm_Error(mgr, "Error: no current function to 'end'");
            return 1;
        }
        }
    }

    if (mgr->state != LASM_STATE_DEFINING)
    {
        if (!lasm_StartVMachine(mgr))
            lasm_RunFunction(&mgr->current_function);
        lasm_ClearFunction(mgr, &mgr->current_function);
    }
    return 0;
}

// OURS measured VM entry: the dispatch table is opcode 0..4 (call, string, float, local ref, console ref).
// Native evidence (both images) and Shogo debug body: the stack limit is formed from the stack base first,
// then return and stack slots are set from the same base; the cursor global is not written here.
int lasm_StartVMachine(LAsmMgr_t *mgr)
{
    g_pLAsmMgr = mgr;
    g_pStackBottom = mgr->stack_buffer;
    g_pStackTop = g_pStackBottom + mgr->max_stack_slots;
    g_FnState.return_value = g_pStackBottom;
    g_pStackPos = g_FnState.return_value;
    return 0;
}

unsigned long lasm_ClearFunction(LAsmMgr_t *mgr, LFunction_t *function)
{
    hs_RemoveElement(mgr->m_pFunctionTable, function->element);
    for (unsigned long i = 0; i < function->parameter_count; ++i)
        dfree(function->variables[i]);
    dfree(function->variables);
    dfree(function->compiled);
    memset(function, 0, sizeof(*function));
    memset(function->labels, 0xff, sizeof(function->labels));
    return 0;
}

// OURS recovered allocator/copy behavior. The existing LFunction_t view separates parameter and total counts.
unsigned long lasm_AddFunctionVar(LAsmMgr_t *, LFunction_t *function, char *name)
{
    char **variables = (char **)dalloc((function->m_nVars + 1) * sizeof(char *));
    memcpy(variables, function->variables, function->m_nVars * sizeof(char *));
    variables[function->m_nVars] = (char *)dalloc(strlen(name) + 1);
    strcpy(variables[function->m_nVars], name);
    dfree(function->variables);
    function->m_nVars++;
    function->variables = variables;
    return 0;
}

// OURS recovered name supported by Shogo; native returns decimal 61 when the name is absent.
unsigned long lasm_FindFunctionVar(LFunction_t *function, char *name, unsigned short *index)
{
    for (unsigned long i = 0; i < function->m_nVars; ++i)
        if (strcmp(function->variables[i], name) == 0)
        {
            *index = (unsigned short)i;
            return 0;
        }
    return DE_NOTFOUND;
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

// OURS: the update record holds its list link and the function to run (+0x0c).
struct LAsmUpdate_t { DLink link; LFunction_t *function; };
int lasm_SkipPast(char **, char);

// OURS binary-decompiled tokenizer; name/signature supported by high-confidence Shogo sibling symbols.
// Source form: Shogo debug body 0x2cdb5 (low-confidence mapping, confirmed by its 14 calls and string constants):
// statement order, one shared `out` cursor for every branch, returns placed per branch.
int lasm_ParseToken(LAsmMgr_t *mgr, char **text, char *token, TypeOfToken *type)
{
    char *p = *text;
    char *out;
    if (lasm_SkipPast(&p, ' '))
        return DE_NOTFOUND;

    if (p[0] == '(' && p[1] == ')')
    {
        p += 2;
        out = token;
        while (IsValidNameChar(*p) && out - token < 99)
            *out++ = *p++;
        *out = 0;
        *type = LASM_DECLARE_FUNCTION;
        *text = p;
        return *token ? 0 : DE_NOTFOUND;
    }

    if (lasm_SkipPast(&p, '(') || lasm_SkipPast(&p, ')') || lasm_SkipPast(&p, ' '))
        return DE_NOTFOUND;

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
        *type = LASM_STRING;
        return 0;
    }

    out = token;
    while (IsValidNameChar(*p) && out - token < 99)
        *out++ = *p++;
    *out = 0;
    if (!*token)
        return DE_NOTFOUND;
    *text = p;

    if (p[0] == '(' && p[1] == ')')
    {
        *text = p + 2;
        *type = LASM_CALL;
        return 0;
    }
    if (strcmp(token, "end") == 0)
    {
        *type = LASM_END_FUNCTION;
        return 0;
    }

    if (IsNumeric(*token) || (*token == '-' && IsNumeric(token[1])))
    {
        if (*p == ':')
        {
            ++p;
            *type = LASM_LABEL;
            return 0;
        }
        *type = LASM_NUMBER;
        return 0;
    }

    if (*token == '[')
    {
        if (token[strlen(token) - 1] == ']')
            token[strlen(token) - 1] = 0;
        memmove(token, token + 1, strlen(token));
        *type = LASM_CONSOLE_VAR;
        return 0;
    }

    LFunction_t *function = lasm_FindFunction(mgr, token);
    if (function && function->type == LFUNCTION_OPERATOR)
        *type = LASM_CALL;
    else
        *type = LASM_LOCAL;
    return 0;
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

unsigned long lasm_Update(LAsmMgr_t *mgr)
{
    DLink *node = mgr->update_list.m_pNext;
    while (node != &mgr->update_list)
    {
        DLink *next = node->m_pNext;
        LAsmUpdate_t *record = (LAsmUpdate_t *)node->m_pData;
        lasm_StartVMachine(mgr);
        LFunction_t *function = record->function;
        lasm_RunFunction(function);
        node = next;
    }
    return 0;
}
unsigned long lasm_RemoveFunction(LAsmMgr_t *, LFunction_t *);

// OURS reconstructed table-drain body; the Shogo Mac/Linux name has medium confidence.
void lasm_Destroy(LAsmMgr_t *mgr)
{
    if (!mgr)
        return;
    __HHASHITERATOR *iterator = hs_GetFirstElement(mgr->m_pFunctionTable);
    while (iterator)
    {
        __HHASHELEMENT *element = hs_GetNextElement(&iterator);
        LFunction_t *function = (LFunction_t *)hs_GetElementUserData(element);
        lasm_RemoveFunction(mgr, function);
    }
}

unsigned long lasm_RemoveFunction(LAsmMgr_t *mgr, LFunction_t *function)
{
    lasm_ClearFunction(mgr, function);
    dfree(function);
    return 0;
}
