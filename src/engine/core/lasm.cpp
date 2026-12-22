// Evidence: Shogo Linux/Mac symbols and read-only B2.1 bodies. Seed: none; licence n/a.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: DE/Shared/lasm.cpp (source reconstructed from the binary).
// Seed licence: n/a; no source seed used. Evidence: Shogo Linux/Mac symbol and call-graph evidence; no seed source text copied.
// Names/layout: sibling symbols plus Blood II 2.1 call targets and object offsets.
// OURS: recovered prefixes of LASM manager/function structures for source-level reconstruction.

#include "de_memory.h"
#include "dlink.h"

struct __HHASHTABLE;
struct __HHASHELEMENT;
struct LAsmMgr_t;
struct LVar_t;
typedef void (*LAsmPrintCallback)(unsigned long, unsigned long, unsigned long, char *);
typedef void (*LAsmPrintTextCallback)(char *, ...);
typedef void (*LAsmUserFunction)(LAsmMgr_t *);
typedef unsigned long (*LAsmProcessCallback)(LAsmMgr_t *, char *);
typedef unsigned long (*LAsmAddUserCallback)(LAsmMgr_t *, char *, LAsmUserFunction);
typedef unsigned long (*LAsmUpdateCallback)(LAsmMgr_t *);
struct LFunction_t { unsigned long type; LAsmUserFunction callback; __HHASHELEMENT *element; long labels[20]; char **variables; unsigned long parameter_count; unsigned long m_nVars; char *compiled; unsigned long compiled_size; };
// OURS measured manager view: fields through the inline function/name buffer are inferred from B2.1 accesses.
struct LAsmMgr_t {
    LAsmProcessCallback process_callback;          // +0x00
    LAsmAddUserCallback add_user_callback;         // +0x04
    LAsmUpdateCallback update_callback;            // +0x08
    LAsmPrintTextCallback print_callback;           // +0x0c
    LAsmPrintCallback error_callback;               // +0x10
    void *m_pUser;                                  // +0x14
    __HHASHTABLE *m_pFunctionTable;                 // +0x18
    DLink update_list;                              // +0x1c
    unsigned long state;                            // +0x28
    LVar_t *stack_buffer;                              // +0x2c
    unsigned long max_stack_slots;                  // +0x30
    LFunction_t current_function;                   // +0x34 (0x70 bytes)
    char function_name[100];                        // +0xa4
};
extern unsigned long lasm_AddUserFunction2(LAsmMgr_t *, char *, LAsmUserFunction, unsigned long);
// Keep library declarations before VM state to preserve historical compiler output.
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
extern __HHASHELEMENT *hs_FindElement(__HHASHTABLE *, void *, unsigned long);
extern __HHASHELEMENT *hs_AddElement(__HHASHTABLE *, void *, unsigned long);
extern void hs_RemoveElement(__HHASHTABLE *, __HHASHELEMENT *);
extern void *hs_GetElementUserData(__HHASHELEMENT *);
extern void hs_SetElementUserData(__HHASHELEMENT *, void *);
struct __HHASHITERATOR;
extern __HHASHITERATOR *hs_GetFirstElement(__HHASHTABLE *);
extern __HHASHELEMENT *hs_GetNextElement(__HHASHITERATOR **);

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
    LFunction_t *p = (LFunction_t *)dalloc_z(0x70);
    memset(p->labels, 0xff, sizeof(p->labels));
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
    memset(function->labels, 0xff, sizeof(function->labels));
    return 0;
}

unsigned long lasm_RemoveFunction(LAsmMgr_t *mgr, LFunction_t *function)
{
    lasm_ClearFunction(mgr, function);
    dfree(function);
    return 0;
}


struct DECommandVar_t { char m_Buffer[16]; char *pVarName; char *pStringVal; float floatVal; char private_1c[8]; };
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
// Name and signature: Shogo Linux lasm_PushGeneric(int, unsigned long).
inline void lasm_PushGeneric(int type, unsigned long value)
{
    g_pStackPos->m_Type = type;
    g_pStackPos->value.generic_value = value;
    ++g_pStackPos;
}

void lasm_PushFloat(float value)
{
    lasm_PushGeneric(1, *(unsigned long *)&value);
}


extern float lasm_ReadLVarFloat(LVar_t *value);
float lasm_PopFloat()
{
    --g_pStackPos;
    return lasm_ReadLVarFloat(g_pStackPos);
}

extern unsigned long lasm_RunFunction(LFunction_t *function);
extern "C" double atof(const char *text);
extern "C" int atoi(const char *text);
float lasm_ReadLVarFloat(LVar_t *value)
{
    if (value->m_Type == 0)
        return value->value.command_var->floatVal;
    if (value->m_Type == 1)
        return value->value.float_value;
    if (value->m_Type == 2)
        return (float)atof(value->value.string_value);
    if (value->m_Type == 3)
        return lasm_ReadLVarFloat(value->value.lvalue_target);
    lasm_RunFunction(value->value.function);
    return lasm_PopFloat();
}


// Opcode 2: push the four-byte float at the current bytecode cursor (name and signature: Shogo Linux and Mac vm_Number()).
void vm_Number()
{
    lasm_PushFloat(*(float *)g_FnState.code);
    g_FnState.code += 4;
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

// The Shogo lasm_Create table registers internal_Return for "return".
// The return callback copies the value to the frame base and ends the bytecode.
void internal_Return(LAsmMgr_t *mgr)
{
    LVar_t *value = g_pStackPos - 1;
    if (value->m_Type == 3)
        *g_FnState.return_value = *value->value.lvalue_target;
    else
        *g_FnState.return_value = *value;
    g_FnState.code = g_FnState.code_end;
    g_pStackPos = g_FnState.return_value + 1;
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
    __HHASHITERATOR *iterator = hs_GetFirstElement(mgr->m_pFunctionTable);
    while (iterator)
    {
        __HHASHELEMENT *element = hs_GetNextElement(&iterator);
        LFunction_t *function = (LFunction_t *)hs_GetElementUserData(element);
        lasm_RemoveFunction(mgr, function);
    }
}

// Shogo ELF internal_Equals calls lasm_Pop twice before resolving the right value.
LVar_t *lasm_Pop()
{
    --g_pStackPos;
    return g_pStackPos;
}
// Shogo ELF lasm_StartVMachine and lasm_RunFunction identify the active manager.
static LAsmMgr_t *g_pLAsmMgr;

void internal_jz(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value == 0.0f)
    {
        long offset;
        if (label < 20)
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
void internal_jnz(LAsmMgr_t *mgr)
{
    unsigned short label = (unsigned short)lasm_PopFloat();
    float value = lasm_PopFloat();
    if (value != 0.0f)
    {
        long offset;
        if (label < 20)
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
        if (label < 20)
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
        if (label < 20)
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
        if (label < 20)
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
        if (label < 20)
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

// Shogo internal_Equals calls lasm_GetRVal(LVar_t *, LVar_t *) for this copy.
void lasm_GetRVal(LVar_t *source, LVar_t *destination)
{
    if (source->m_Type == 3)
        *destination = *source->value.lvalue_target;
    else
        *destination = *source;
}
void vm_FunctionCall()
{
    LFunction_t *function = *(LFunction_t **)g_FnState.code;
    g_FnState.code += 4;
    lasm_RunFunction(function);
}
#include <ctype.h>
#undef isalnum
extern "C" int isalnum(int);
typedef unsigned long TypeOfToken;

static inline int IsValidNameChar(char c)
{
    if (isalnum(c))
        return 1;
    static const char punctuation[] = "[]+-/*^=.";
    for (unsigned long i = 0; i < 9; ++i)
        if (punctuation[i] == c)
            return 1;
    return 0;
}

// Shogo lasm_ParseToken tests the first character and the character after a minus sign.
static inline int IsNumeric(char c)
{
    return (c >= '0' && c <= '9') || c == '.';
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
        while (IsValidNameChar(*p) && out - token < 99)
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
    while (IsValidNameChar(*p) && out - token < 99)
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

    if (IsNumeric(*token) || (*token == '-' && IsNumeric(token[1])))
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


// Bodies below are reconstructed from static B2.1 Client.exe/Server.dll evidence.
// Names not backed by Shogo Linux/Mac symbols are descriptive OURS labels. No sibling source text
// was copied. Manager/function offsets remain local to this translation unit.
extern __HHASHTABLE *hs_CreateHashTable(unsigned long, int);
struct ConsoleState_t;
extern void cc_HandleCommand(ConsoleState_t *, char *);
extern DECommandVar_t *cc_FindConsoleVar(ConsoleState_t *, char *);

// OURS: measured VM views for globals referenced by B2.1 dispatch and RunFunction.
static LVar_t *g_pStackTop;
// Shogo ELF lasm_StartVMachine identifies the stack bounds globals.
static LVar_t *g_pStackBottom;

unsigned long lasm_Process(LAsmMgr_t *, char *);
unsigned long lasm_Update(LAsmMgr_t *);
unsigned long lasm_AddFunctionVar(LAsmMgr_t *, LFunction_t *, char *);
unsigned long lasm_FindFunctionVar(LFunction_t *, char *, unsigned short *);
unsigned long lasm_AddOp(LAsmMgr_t *, unsigned char, void *, unsigned long);


// Shogo vm_String pushes the current string. Native evidence (both images): the
// string header is written before the frame advance, and the cursor global is walked and stored on each step.
static void vm_String()
{
    char *text = g_FnState.code;
    lasm_PushGeneric(2, (unsigned long)text);
    while (*g_FnState.code)
        g_FnState.code += 1;
    g_FnState.code += 1;
}

// Shogo vm_Variable handles opcode 3. Native evidence: the
// return-frame element pointer is formed before the type word is stored, and the code cursor advances by 2 first.
static void vm_Variable()
{
    unsigned short index = *(unsigned short *)g_FnState.code;
    g_FnState.code += 2;
    LVar_t *variable = g_FnState.return_value + index;
    lasm_PushGeneric(3, (unsigned long)variable);
}
// Shogo vm_ConsoleVariable handles opcode 4. The cursor advances after the push.
static void vm_ConsoleVariable()
{
    DECommandVar_t *variable = *(DECommandVar_t **)g_FnState.code;
    lasm_PushGeneric(0, (unsigned long)variable);
    g_FnState.code += 4;
}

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

// OURS reconstructed from B2.1: the l-value must be a function variable or console variable. Source form from the
// Shogo debug body 0x2b938 (EXACT in Server): pop right then left; the type-3 and type-0 paths each push *left,
// while the error path pushes 1 and 0 through lasm_PushGeneric and returns.
void internal_Equals(LAsmMgr_t *mgr)
{
    LVar_t *left;
    LVar_t *right;
    right = lasm_Pop();
    left = lasm_Pop();
    if (left->m_Type == 3)
    {
        lasm_GetRVal(right, left->value.lvalue_target);
        lasm_PushGeneric(left->m_Type, left->value.generic_value);
    }
    else if (left->m_Type == 0)
    {
        char command[256];
        if (right->m_Type == 2)
            sprintf(command, "#%s %s", left->value.command_var->pVarName, right->value.string_value);
        else
            sprintf(command, "#%s %f", left->value.command_var->pVarName, (double)lasm_ReadLVarFloat(right));
        cc_HandleCommand((ConsoleState_t *)mgr->m_pUser, command);
        lasm_PushGeneric(left->m_Type, left->value.generic_value);
    }
    else
    {
        lasm_Error(g_pLAsmMgr, "Error: = operator needs l-value");
        lasm_PushGeneric(1, 0);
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

    pVar = g_pStackPos - 1;
    if (pVar->m_Type == 2)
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
                    if (pVar->m_Type == 2)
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
        if (mgr->print_callback)
            mgr->print_callback(str);
    }
    else
    {
        val = lasm_ReadLVarFloat(g_pStackPos - 1);
        g_pStackPos--;
        if (mgr->print_callback)
            mgr->print_callback("%.3f", val);
    }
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

// OURS decompilation of the B2.1 VM runner. Native evidence (both images): the frame block is copied to a local as one
// 16-byte struct copy (four movsd) before the body, stores run in the order return base, active function, stack, code,
// bytecode end, and only the normal end and the callback path restore the saved block (return 1 does not).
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

    static void (*g_Ops[5])() = {
        vm_FunctionCall,
        vm_String,
        vm_Number,
        vm_Variable,
        vm_ConsoleVariable
    };
    while (g_FnState.code < g_FnState.code_end)
    {
        unsigned char opcode = *(unsigned char *)g_FnState.code;
        g_FnState.code += 1;
        if (opcode >= 5)
            return 1;
        g_Ops[opcode]();
    }

    g_FnState = saved;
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
    mgr->stack_buffer = (LVar_t *)dalloc_z(mgr->max_stack_slots * sizeof(LVar_t));
    if (!mgr->stack_buffer)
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
    lasm_AddUserFunction2(mgr, "jnz", internal_jnz, 1);
    lasm_AddUserFunction2(mgr, "jz", internal_jz, 1);
    lasm_AddUserFunction2(mgr, "jg", internal_jg, 1);
    lasm_AddUserFunction2(mgr, "jge", internal_jge, 1);
    lasm_AddUserFunction2(mgr, "jl", internal_jl, 1);
    lasm_AddUserFunction2(mgr, "jle", internal_jle, 1);
    lasm_AddUserFunction2(mgr, "je", internal_jz, 1);
    *out = mgr;
    return 0;
}

// OURS symbol/logic reconstruction from B2.1; error strings are directly readable native data.
// Source form: Shogo debug sibling 0x2c6a0 (medium confidence): statement order, the switch on type (case order 8,0,2,3,4,5,6,7),
// `return 1` after each lasm_Error, and the state test before the VM start. Release evidence (both images): the 9-entry
// jump table has no body for case 1, type 4 (bare name) is the function-variable push, type 5 (`[name]`) the console push.
// OURS: command storage extent is inferred; the original buffer length remains uncertain.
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
            if (mgr->current_function.labels[label] != -1)
            {
                lasm_Error(mgr, "Error: Label redefinition (%d)", label);
                return 1;
            }
            mgr->current_function.labels[label] = (long)mgr->current_function.compiled_size;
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
                index = (unsigned short)function->m_nVars;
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
                function->parameter_count = function->m_nVars;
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

// OURS: the update record holds its list link and the function to run (+0x0c).
struct LAsmUpdate_t { DLink link; LFunction_t *function; };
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
