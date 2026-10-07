// OURS: reconstructed text and layout views; native-name evidence and uncertainty follow.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file hypothesis: Console.cpp, from the Client.exe console-function cluster.
// Seed: none copied; AVP2/Jupiter console implementations differ structurally (major source delta).
// Names/signatures: Shogo Mac/Linux sibling symbols and Blood II caller/disassembly evidence.
// Layout names/fields for ConsoleState and TextLine are OURS, inferred from disassembly offsets.
// con_PrintString is an own-text structural reconstruction and remains non-strict in this candidate.
// Verification: scratch build against Blood II 2.1 Client.exe; strict status recorded separately.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

typedef unsigned long uint32;
typedef void (*ErrorLogFn)(char *);
struct HistoryEntry { unsigned char reserved[8]; char text[256]; };
struct TextLine { TextLine *prev, *next; uint32 color; char text[256]; };
struct ConsoleState {
    uint32 reserved0;
    int filterLevel;
    unsigned char reserved1[0x230];
    ErrorLogFn errorLog;
    unsigned char reserved2[0x14];
    int lineCount;
    TextLine *lineHead;
    uint32 reserved4;
    HistoryEntry *history;
    int historyPosition;
    int historyCount;
    unsigned char reserved3[0x14];
    char currentCommand[256];
};
static ConsoleState g_Console;

void con_SetErrorLog(ErrorLogFn fn)
{
    g_Console.errorLog = fn;
}

void con_CycleCommandsBack()
{
    int index = --g_Console.historyPosition;
    if (index < 0)
        index = g_Console.historyPosition = g_Console.historyCount - 1;
    strncpy(g_Console.currentCommand, g_Console.history[index].text, 256);
}

void con_CycleCommandsForward()
{
    int index = ++g_Console.historyPosition;
    if (index >= g_Console.historyCount)
        index = g_Console.historyPosition = 0;
    strncpy(g_Console.currentCommand, g_Console.history[index].text, 256);
}

static int g_CV_TraceConsole;
extern "C" void __stdcall OutputDebugStringA(const char *text);
void con_PrintString(uint32 color, int filterLevel, char *text)
{
    if (filterLevel > g_Console.filterLevel)
        return;
    if (g_Console.errorLog)
        g_Console.errorLog(text);
    if (g_CV_TraceConsole) {
        OutputDebugStringA(text);
        OutputDebugStringA("\n");
    }
    if (g_Console.lineCount > 0) {
        TextLine *line = g_Console.lineHead;
        TextLine *next = line->next;
        line->prev->next = next;
        line->next->prev = line->prev;
        if (line == g_Console.lineHead)
            g_Console.lineHead = next;
        --g_Console.lineCount;
        if (g_Console.lineCount == 0)
            g_Console.lineHead = 0;
        line->color = color;
        strncpy(line->text, text, 255);
        if (g_Console.lineHead) {
            TextLine *head = g_Console.lineHead;
            next = head->next;
            next->prev = line;
            line->next = next;
            line->prev = head;
            head->next = line;
            ++g_Console.lineCount;
        } else {
            line->next = line;
            line->prev = line;
            g_Console.lineHead = line;
            ++g_Console.lineCount;
        }
    }
}

void con_Printf(uint32 color, int filterLevel, char *format, ...)
{
    if (filterLevel > g_Console.filterLevel)
        return;
    char buffer[500];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);
    con_PrintString(color, filterLevel, buffer);
}

void con_WhitePrintf(char *format, ...)
{
    char buffer[500];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);
    con_PrintString(0x00ffffff, 0, buffer);
}
