// Evidence: Shogo Linux/Mac symbols and read-only B2.1 bodies. Seed: none; licence n/a.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: DE/Shared/lasm.cpp (source reconstructed from the binary).
// Seed licence: n/a; no source seed used. Evidence: Shogo Linux/Mac symbol and call-graph evidence; no seed source text copied.
// Names/layout: sibling symbols plus Blood II 2.1 call targets and object offsets.
// OURS: recovered prefixes of LASM manager/function structures for source-level reconstruction.
// Verified: eleven reconstructed LASM functions are strict in both shipping images; immediate-float helper at Server 0x11880 /25 B and Client 0x31b00 /32 B. The stack-top pointer is recovered; backing storage extent remains unresolved.

struct __hhashtable;
struct __hhashelement;
typedef void (*LAsmPrintCallback)(unsigned long, unsigned long, unsigned long, char *);
struct LAsmMgr_t { char pad_00[0x10]; LAsmPrintCallback error_callback; char pad_14[4]; __hhashtable *m_pFunctionTable; };
typedef void (*LAsmUserFunction)(LAsmMgr_t *);
struct LFunction_t { unsigned long type; LAsmUserFunction callback; __hhashelement *element; char private_0c[0x50]; char **variables; unsigned long variable_count; char private_64[4]; char *compiled; unsigned long compiled_size; };
extern unsigned long lasm_AddUserFunction2(LAsmMgr_t *, char *, LAsmUserFunction, unsigned long);
extern void *dalloc_z(unsigned long);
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



extern void dfree(void *);

unsigned long lasm_ClearFunction(LAsmMgr_t *mgr, LFunction_t *function)
{
    hs_RemoveElement(mgr->m_pFunctionTable, function->element);
    for (unsigned long i = 0; i < function->variable_count; ++i)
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


struct LVar_t { unsigned long type; float value; };
// OURS: symbol label for the verified stack-top pointer; backing stack extent is not reconstructed here.
static LVar_t *g_lasm_stack;
// OURS measured view: destination for the returned two-word LVar_t.
static LVar_t *g_lasm_return_value;
// OURS measured view: source pointer copied into the code-cursor slot during return.
static LVar_t *g_lasm_pending_frame;
void lasm_PushFloat(float value)
{
    g_lasm_stack->type = 1;
    *(unsigned long *)(&g_lasm_stack->value) = *(unsigned long *)(&value);
    g_lasm_stack = (LVar_t *)((char *)g_lasm_stack + 8);
}


extern float lasm_ReadLVarFloat(LVar_t *value);
float lasm_PopFloat()
{
    --g_lasm_stack;
    return lasm_ReadLVarFloat(g_lasm_stack);
}

extern void lasm_RunFunction(LFunction_t *function);
extern "C" double atof(const char *text);
float lasm_ReadLVarFloat(LVar_t *value)
{
    if (value->type == 0)
        return *(float *)(*(char **)((char *)value + 4) + 0x18);
    if (value->type == 1)
        return value->value;
    if (value->type == 2)
        return (float)atof(*(char **)((char *)value + 4));
    if (value->type == 3)
        return lasm_ReadLVarFloat((LVar_t *)*(char **)((char *)value + 4));
    lasm_RunFunction((LFunction_t *)*(char **)((char *)value + 4));
    return lasm_PopFloat();
}


// OURS: cursor view used by the immediate-float opcode; native variable name and backing bytecode allocation are unknown.
static unsigned short *g_lasm_code;

// OURS: push the four-byte floating value encoded at the current bytecode cursor.
void lasm_OURSPushFloatConstant(LAsmMgr_t *mgr)
{
    lasm_PushFloat(*(float *)g_lasm_code);
    g_lasm_code = (unsigned short *)((char *)g_lasm_code + 4);
}

// OURS reconstructed callback; the name/signature are high-confidence Shogo Linux/Mac evidence,
// while the body is independently reconstructed from the uniquely identical Blood II 1.0 function.
extern "C" double pow(double, double);
void internal_Pow(LAsmMgr_t *mgr)
{
    float exponent = lasm_PopFloat();
    float base = lasm_PopFloat();
    lasm_PushFloat((float)pow((double)base, (double)exponent));
}

// OURS: return-stack views inferred from Blood II instruction/data references; the Shogo 
// internal_Return name has medium-confidence sibling evidence. The target code
// aliases its current bytecode cursor with the return-frame continuation slot; native ownership
// and the meanings of the remaining global pointers remain uncertain.
void internal_Return(LAsmMgr_t *mgr)
{
    LVar_t *value = g_lasm_stack - 1;
    if (value->type == 3)
        *g_lasm_return_value = *(LVar_t *)*(char **)((char *)value + 4);
    else
        *g_lasm_return_value = *value;
    g_lasm_code = (unsigned short *)g_lasm_pending_frame;
    g_lasm_stack = (LVar_t *)((char *)g_lasm_return_value + 8);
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
static LFunction_t *g_lasm_active_function;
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
            offset = ((long *)((char *)g_lasm_active_function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_code = (unsigned short *)((char *)g_lasm_active_function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_code = (unsigned short *)g_lasm_pending_frame;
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
            offset = ((long *)((char *)g_lasm_active_function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_code = (unsigned short *)((char *)g_lasm_active_function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_code = (unsigned short *)g_lasm_pending_frame;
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
            offset = ((long *)((char *)g_lasm_active_function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_code = (unsigned short *)((char *)g_lasm_active_function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_code = (unsigned short *)g_lasm_pending_frame;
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
            offset = ((long *)((char *)g_lasm_active_function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_code = (unsigned short *)((char *)g_lasm_active_function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_code = (unsigned short *)g_lasm_pending_frame;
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
            offset = ((long *)((char *)g_lasm_active_function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_code = (unsigned short *)((char *)g_lasm_active_function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_code = (unsigned short *)g_lasm_pending_frame;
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
            offset = ((long *)((char *)g_lasm_active_function + 0x0c))[label];
            if (offset != -1)
            {
                g_lasm_code = (unsigned short *)((char *)g_lasm_active_function->compiled + offset);
                return;
            }
        }
        lasm_Error(g_lasm_active_manager, "Error: invalid jump label (%d)", label);
        g_lasm_code = (unsigned short *)g_lasm_pending_frame;
    }
}

// OURS: descriptive helper name inferred from Equals callback's two-word copies; original symbol name is unresolved.
void lasm_CopyLVar(LVar_t *source, LVar_t *destination)
{
    if (source->type == 3)
        *destination = *(LVar_t *)*(char **)((char *)source + 4);
    else
        *destination = *source;
}
void lasm_OURSCallBytecodeFunction()
{
    LFunction_t *function = *(LFunction_t **)g_lasm_code;
    g_lasm_code = (unsigned short *)((char *)g_lasm_code + 4);
    lasm_RunFunction(function);
}
#include <ctype.h>
#undef isalnum
extern "C" int isalnum(int);
extern "C" int strcmp(const char *, const char *);
extern "C" void *memmove(void *, const void *, unsigned int);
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
int lasm_ParseToken(LAsmMgr_t *mgr, char **text, char *token, TypeOfToken *type)
{
    char *p = *text;
    if (lasm_SkipPast(&p, ' '))
        return 61;

    if (p[0] == '(' && p[1] == ')')
    {
        p += 2;
        char *out = token;
        while (lasm_OURSTokenCharacter((unsigned char)*p) && out - token < 99)
            *out++ = *p++;
        *out = 0;
        *text = p;
        *type = 6;
        return *token ? 0 : 61;
    }

    if (lasm_SkipPast(&p, '(') || lasm_SkipPast(&p, ')') || lasm_SkipPast(&p, ' '))
    {
        *text = p;
        return 61;
    }

    if (*p == '"')
    {
        ++p;
        char *out = token;
        while (*p && *p != '\n' && *p != '"')
            *out++ = *p++;
        if (*p == '"')
            ++p;
        *out = 0;
        *text = p;
        *type = 2;
        return 0;
    }

    char *out = token;
    while (lasm_OURSTokenCharacter((unsigned char)*p) && out - token < 99)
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

    if ((*token >= '0' && *token <= '9') || *token == '.' ||
        (*token == '-' && ((token[1] >= '0' && token[1] <= '9') || token[1] == '.')))
    {
        *type = (*p == ':') ? 8 : 3;
        return 0;
    }

    if (*token == '[')
    {
        char *close = token + strlen(token);
        if (close > token + 1 && close[-1] == ']')
        {
            --close;
            *close = 0;
            memmove(token, token + 1, (unsigned int)(close - token));
        }
        *type = 5;
        return 0;
    }

    LFunction_t *function = lasm_FindFunction(mgr, token);
    *type = (function && function->type == 1) ? 0 : 4;
    return 0;
}
