// OURS: reconstructed text and layout views; native-name evidence and uncertainty follow.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file hypothesis: Console.cpp, from the Client.exe console-function cluster.
// Seed: none copied; AVP2/Jupiter console implementations differ structurally (major source delta).
// Names/signatures: Shogo Mac/Linux sibling symbols and Blood II caller/disassembly evidence.
// Layout names/fields for ConsoleState and TextLine are OURS, inferred from disassembly offsets.
// con_PrintString: list order follows native store order (tail insertion) and is strict in this candidate.
// Verification: scratch build against Blood II 2.1 Client.exe; strict status recorded separately.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

typedef unsigned long uint32;
typedef void (*ErrorLogFn)(char *);
struct HistoryEntry { unsigned char reserved[8]; char text[256]; };
struct TextLine { TextLine *prev, *next; uint32 color; char text[256]; };
// OURS complete consumed LT1 views, measured against the native console body.
// Descendant names are retained where supported; no shared layout is changed.
#include <windows.h>
#include <mmsystem.h>
#include <stddef.h>
#include "bdefs.h"
#include "dstream.h"
#include "streamsim.h"
#include "load_pcx.h"
#include "concommand.h"
#include "client_de.h"
#include "dsys.h"

struct RenderStruct_t;
struct ConsoleRenderView {
    BYTE unknown00[0x34];
    int width, height;
    BYTE unknown3c[0xa4-0x3c];
    int (*format)();
    BYTE unknowna8[0xc4-0xa8];
    DBOOL (*lock)(int,int,int,int,void **,long *);
    void (*unlock)();
};
typedef char ConsoleRenderLockOffset[(offsetof(ConsoleRenderView,lock)==0xc4)?1:-1];
struct CConsole;
class CConCommandBox {
public:
    CConCommandBox();
    void Term();
    void Draw();
    void OnKeyPress(char key);
    uint32 color;
    DRect rect;
    char text[256];
    uint32 unknown114;
    uint32 backColor, borderColor;
    CConsole *console;
    uint32 flashTime;
};
typedef char ConsoleCommandBoxSize[(sizeof(CConCommandBox)==0x128)?1:-1];
// OURS list layout view, operations from GoodLinkList.h.
struct ConsoleTextList {
    uint32 lineCount;
    TextLine *lineHead;

    ConsoleTextList()
    {
        lineCount=0;
        lineHead=0;
    }
    ~ConsoleTextList() { RemoveAll(); }
    void RemoveAll()
    {
        lineHead=0;
        lineCount=0;
    }
    uint32 GetSize() const { return lineCount; }
    TextLine *FindIndex(uint32 index) const
    {
        if(index>=lineCount) return 0;
        TextLine *line=lineHead;
        do
        {
            if(!index) return line;
            line=line->next;
            --index;
        } while(line!=lineHead);
        return 0;
    }
    TextLine *GetNext(TextLine *&pos) const
    {
        TextLine *current=pos;
        if(pos->next==lineHead) pos=0;
        else pos=pos->next;
        return current;
    }
};
struct CConsole {
    CConsole()
    {
        unknown24=0;
        unknown28=0;
        fontPixels=0;
        window=0;
        commandHandler=0;
        filterLevel=1;
        backgroundColor=0;
        borderColor=0xffffff;
        metrics[254]=1;
        historyCount=0;
        historyPosition=0;
        history=0;
        render=0;
        errorLog=0;
        background=0;
    }

    uint32 reserved0;
    int filterLevel;
    uint32 backgroundColor, borderColor;
    RenderStruct_t *render;
    BYTE unknown14[0x24-0x14];
    DWORD unknown24, unknown28; // OURS names and types
    WORD *fontPixels;
    int fontPitch;
    HSURFACE background;
    // 127 positions, 127 widths, line height and bitmap height. The flat
    // storage also preserves native char127's access into the adjacent height.
    WORD metrics[256];
    ErrorLogFn errorLog;
    DRect rect;
    HWND window;
    ConsoleTextList lines;
    int visibleLines;
    HistoryEntry *history;
    int historyPosition, historyCount;
    CConCommandBox commandBox;
    void (*commandHandler)(char *);
    uint32 unknown394;
};
typedef char ConsoleSize398[(sizeof(CConsole)==0x398)?1:-1];
typedef char ConsoleErrorOffset[(offsetof(CConsole,errorLog)==0x238)?1:-1];
typedef char ConsoleBoxOffset[(offsetof(CConsole,commandBox)==0x268)?1:-1];
typedef char ConsoleHandlerOffset[(offsetof(CConsole,commandHandler)==0x390)?1:-1];
extern ConsoleState g_ClientConsoleState;
HSURFACE cis_CreateSurfaceFromPcx(LoadedBitmap *);
DRESULT cis_DeleteSurface(HSURFACE);
struct ClientMgrConsolePrefix { void *messageHelper; ClientDE *clientDE; };

static void con_TermFont(CConsole *);
static void con_TermCommandList(CConsole *);
static void con_AllocateTextLines(CConsole *);
static BOOL con_InitFont(CConsole *);
static void con_InitCommandList(CConsole *);
static void con_FreeBackground(CConsole *);
static void con_DrawTextLines(CConsole *,int);
static void con_AddCommand(CConsole *,char *);
void con_Term(int);
static void con_DrawTextLine(RenderStruct_t *,char *,DRect *,DWORD,WORD *,int,WORD *,WORD *,WORD);
static void con_DrawBorderedRect(RenderStruct_t *,DWORD,DWORD,DRect);

static CConsole g_Console;

static unsigned long con_GetTextWidth(char *text, WORD *widths)
{
    unsigned long width=0;
    while(*text) { width+=widths[(signed char)*text]; ++text; }
    return width;
}

static void con_DrawTextLine(RenderStruct_t *pRender, char *text, DRect *clipRect,
                      DWORD color, WORD *fontPixels, int fontPitch,
                      WORD *glyphOffsets, WORD *glyphWidths, WORD fontHeight)
{
    ConsoleRenderView *render=(ConsoleRenderView *)pRender;
	WORD pixelColor;
	int screenFormat = render->format();

	// Native format code 1 uses 1555 packing; every other value uses 565.
	// The channel expressions preserve the observed bit layout exactly.
	if (screenFormat == 1)
	{
		pixelColor = (WORD)(((color >> 19) & 0x001f) |
		                    ((color >> 6) & 0x03e0) |
		                    ((color & 0x00f8) << 7));
	}
	else
	{
		pixelColor = (WORD)(((color >> 19) & 0x001f) |
		                    ((color >> 5) & 0x07e0) |
		                    ((color & 0x00f8) << 8));
	}

	int textLength = (int)strlen(text);
	int textY = clipRect->top;
	if (textY < 0 || clipRect->bottom >= render->height ||
	    textY + (int)fontHeight >= render->height)
	{
		return;
	}

	WORD *screenPixels;
	long screenPitch;
	if (!render->lock(clipRect->left, clipRect->top,
	                  clipRect->right, clipRect->bottom,
	                  (void **)&screenPixels, &screenPitch))
	{
		return;
	}

	// Both native pitches are byte counts; the source and destination are WORDs.
	int fontPitchWords = fontPitch >> 1; // Matches the native arithmetic SAR.
	unsigned int screenPitchWords = ((unsigned int)screenPitch) >> 1; // Native SHR.

	int x = 0;
	for (int i = 0; i < textLength; ++i)
	{
		// Native signed-byte test discards every text byte with bit 7 set.
		signed char ch = (signed char)text[i];
		if (ch < 0)
			continue;

		WORD glyphWidth = glyphWidths[(unsigned char)ch];
		int nextX = x + (int)glyphWidth;

		// The native tests the glyph's left and right edges against screen width.
		// A clipped positive glyph advances x; the rectangle right is only passed
		// to lock and is not used for this per-glyph test.
		if (x < 0 || nextX >= render->width) { x=nextX; continue; }

		for (int row = 0; row < (int)fontHeight; ++row)
		{
			WORD glyphOffset = glyphOffsets[(unsigned char)ch];
			WORD *src = fontPixels + glyphOffset + row * fontPitchWords;
			WORD *dst = screenPixels + x + row * screenPitchWords;
			for (int column = 0; column < (int)glyphWidth; ++column)
			{
				if (src[column] != 0)
					dst[column] = pixelColor;
			}
		}

		x = nextX;
	}

	render->unlock();
}

static void con_AllocateTextLines(CConsole *p)
{
    if(p->lines.lineCount) return;
    for(int i=0;i<90;++i)
    {
        TextLine *line=new TextLine;
        memset(line,0,sizeof(*line));
        if(p->lines.lineHead)
        {
            TextLine *head=p->lines.lineHead;
            head->prev->next=line;
            line->prev=head->prev;
            line->next=head;
            head->prev=line;
            ++p->lines.lineCount;
            if(line->next==p->lines.lineHead) p->lines.lineHead=line;
        }
        else
        {
            line->prev=line->next=line;
            p->lines.lineHead=line;
            ++p->lines.lineCount;
        }
    }
}

extern int g_CV_TraceConsole;
static BOOL con_InitFont(CConsole *p)
{
    uint32 i;
    int font=140;
    DECommandVar *var=cc_FindConsoleVar(&g_ClientConsoleState,"ConsoleFont");
    if(var) font=atoi(var->pStringVal);
    HRSRC resource=FindResource(NULL,MAKEINTRESOURCE((WORD)font),"#12345");
    if(!resource) resource=FindResource(NULL,MAKEINTRESOURCE(140),"#12345");
    if(!resource) return FALSE;
    HGLOBAL loaded=LoadResource(NULL,resource);
    if(!loaded) return FALSE;
    void *data=LockResource(loaded);
    if(!data) return FALSE;
    DStream *stream=streamsim_OpenMemStream();
    if(!stream) return FALSE;
    DWORD size=SizeofResource(NULL,resource); // OURS name
    stream->Write(data,size);
    stream->SeekTo(0);
    BOOL result=FALSE;
    LoadedBitmap *bitmap=pcx_Create(stream);
    if(bitmap)
    {
        HDC dc=GetDC(p->window);
        if(dc)
        {
            p->fontPixels=(WORD *)::operator new(bitmap->m_Width*bitmap->m_Height*2);
            if(p->fontPixels)
            {
                uint32 width=bitmap->m_Width/16, height=bitmap->m_Height/16;
                p->fontPitch=width*512;
                p->metrics[254]=p->metrics[255]=(WORD)height;
                WORD position=0;
                for(i=0;i<127;++i)
                {
                    p->metrics[127+i]=(WORD)width;
                    p->metrics[i]=(WORD)position;
                    position+=p->metrics[127+i];
                }
                // OURS local names for the strip and cell pointers.
                WORD *pixels=p->fontPixels;
                for(i=0;i<16;++i)
                {
                    BYTE *strip=bitmap->m_Data+bitmap->m_Pitch*(i*height);
                    for(uint32 gridX=0;gridX<16;++gridX)
                    {
                        BYTE *cell=strip+gridX*width;
                        WORD *glyph=pixels+width*(i*16+gridX);
                        for(uint32 y=0;y<height;++y)
                        {
                            BYTE *src=cell+y*bitmap->m_Pitch;
                            WORD *dest=glyph+y*((uint32)p->fontPitch>>1);
                            for(uint32 x=0;x<width;++x)
                                *dest++=*src++;
                        }
                    }
                }
                result=TRUE;
            }
            ReleaseDC(p->window,dc);
        }
        pcx_Destroy(bitmap);
    }
    stream->Release();
    return result;
}

static void con_TermFont(CConsole *p)
{
    if(p->fontPixels) { ::operator delete(p->fontPixels); p->fontPixels=0; }
}

static void con_InitCommandList(CConsole *p)
{
    p->historyCount=20;
    p->historyPosition=0;
    p->history=(HistoryEntry *)::operator new(sizeof(HistoryEntry)*20);
    memset(p->history,0,sizeof(HistoryEntry)*p->historyCount);
}

static void con_TermCommandList(CConsole *p)
{
    if(p->history) { ::operator delete(p->history); p->history=0; }
    p->historyCount=0;
    p->historyPosition=0;
}
static void con_FreeBackground(CConsole *p)
{
    if(p->background) { cis_DeleteSurface(p->background); p->background=0; }
}
static WORD con_PackColor(ConsoleRenderView *render,DWORD color)
{
    if(render->format()==1)
        return (WORD)(((color>>19)&31)|((color>>6)&0x3e0)|((color&0xf8)<<7));
    return (WORD)(((color>>19)&31)|((color>>5)&0x7e0)|((color&0xf8)<<8));
}
static void con_FillWords(WORD *dest,uint32 count,WORD color)
{
    if((count&3)==0)
    {
        uint32 packed=((uint32)color<<16)|color;
        uint32 *out=(uint32 *)dest;
        for(uint32 i=0;i<count/2;++i) out[i]=packed;
    }
    else for(uint32 i=0;i<count;++i) dest[i]=color;
}
// OURS name: native16870 is a two-color rectangle with a one-pixel border.
static void con_DrawBorderedRect(RenderStruct_t *pRender,DWORD fill,DWORD border,DRect rect)
{
    ConsoleRenderView *render=(ConsoleRenderView *)pRender;
    WORD fillPixel=con_PackColor(render,fill);
    WORD borderPixel=con_PackColor(render,border);
    void *pixels;
    long pitch;
    if(!render->lock(rect.left,rect.top,rect.right,rect.bottom,&pixels,&pitch)) return;
    uint32 width=rect.right-rect.left,height=rect.bottom-rect.top;
    uint32 pitchWords=((uint32)pitch)>>1;
    WORD *row=(WORD *)pixels;
    con_FillWords(row,width,borderPixel);
    con_FillWords(row+(height-1)*pitchWords,width,borderPixel);
    row+=pitchWords;
    for(uint32 y=0;y<height-2;++y)
    {
        row[0]=row[width-1]=borderPixel;
        con_FillWords(row+1,width-2,fillPixel);
        row+=pitchWords;
    }
    render->unlock();
}
static inline int con_GetTextLineBox(CConsole *p,uint32 index,DRect *rect)
{
    rect->top=p->rect.top+index*p->metrics[254]+5;
    rect->bottom=p->rect.top+(index+1)*p->metrics[254]+1;
    rect->left=p->rect.left+8;
    rect->right=p->rect.right-1;
    return rect->bottom-rect->top>0 && rect->right-rect->left>0;
}

static void con_DrawTextLines(CConsole *p,int count)
{
    int index=0;
    if(count>(int)p->lines.GetSize()) count=(int)p->lines.GetSize();
    if(!p->render) return;
    TextLine *line=p->lines.FindIndex(p->lines.GetSize()-count);
    while(line)
    {
        TextLine *current=p->lines.GetNext(line);
        DRect rect;
        if(con_GetTextLineBox(p,index,&rect))
            con_DrawTextLine(p->render,current->text,&rect,current->color,p->fontPixels,
                p->fontPitch,p->metrics,p->metrics+127,p->metrics[255]);
        ++index;
    }
}
static void con_AddCommand(CConsole *p,char *command)
{
    if(p->history)
    {
        strncpy(p->history[p->historyPosition].text,command,256);
        if(++p->historyPosition>=p->historyCount) p->historyPosition=0;
    }
}
CConCommandBox::CConCommandBox()
{
    text[0]=0;
    color=0xffb4b4;
    backColor=0x1e1e1e;
    borderColor=0xffffff;
    console=0;
    flashTime=500;
}
void CConCommandBox::Term() { console=0; }
// OURS: cursorRect.left is re-read from the local copy after con_GetTextWidth (native stack reload) (strict).
void CConCommandBox::Draw()
{
    if(!console || !console->render) return;
    DRect cursorRect=rect;
    con_DrawTextLine(console->render,text,&cursorRect,color,console->fontPixels,
        console->fontPitch,console->metrics,console->metrics+127,console->metrics[255]);
    cursorRect.left=cursorRect.left+con_GetTextWidth(text,console->metrics+127)+2;
    uint32 phase=timeGetTime()%(flashTime*2);
    if(phase>flashTime) phase=flashTime*2-phase;
    uint32 cursorColor=0x646400|(((phase*255)/flashTime)&255);
    con_DrawTextLine(console->render,"_",&cursorRect,cursorColor,console->fontPixels,
        console->fontPitch,console->metrics,console->metrics+127,console->metrics[255]);
}
void CConCommandBox::OnKeyPress(char key)
{
    int length=(int)strlen(text);
    if (key==8) { if(length>0) text[length-1]=0; }
    else if(length<255) { text[length]=key; text[length+1]=0; }
}
// OURS: native branchless line=(line==lineHead)?0:line in the removal loop (strict).
void con_Term(int removeText)
{
    if(removeText)
    {
        TextLine *line=g_Console.lines.lineHead;
        while(line)
        {
            TextLine *old=line;
            line=line->next;
            line=(line==g_Console.lines.lineHead)?0:line;
            delete old;
        }
        g_Console.lines.RemoveAll();
        con_TermCommandList(&g_Console);
    }
    con_TermFont(&g_Console);
    g_Console.commandBox.Term();
    g_Console.window=0;
    g_Console.commandHandler=0;
    g_Console.render=0;
}
BOOL con_InitBare() { con_AllocateTextLines(&g_Console); return TRUE; }
int con_LoadBackground()
{
    con_FreeBackground(&g_Console);
    int result=1;
    DStream *stream=streamsim_Open("console.pcx","rb");
    if(stream)
    {
        LoadedBitmap *bitmap=pcx_Create(stream);
        if(bitmap)
        {
            g_Console.background=cis_CreateSurfaceFromPcx(bitmap);
            pcx_Destroy(bitmap);
            result=0;
        }
        stream->Release();
    }
    return result;
}
// Native callers ignore the result, but the native body returns success/failure.
// OURS: local visibleLines and native store order (console, visibleLines, top, bottom, left, right) (strict).
BOOL con_Init(DRect *rect,void (*handler)(char *),RenderStruct_t *render)
{
    HWND window=dsi_GetMainWindow();
    con_Term(FALSE);
    g_Console.window=window;
    g_Console.rect=*rect;
    g_Console.commandHandler=handler;
    g_Console.render=render;
    if(!con_InitFont(&g_Console)) { con_Term(TRUE); return FALSE; }
    con_AllocateTextLines(&g_Console);
    int height=g_Console.metrics[254];
    int visibleLines=(g_Console.rect.bottom-g_Console.rect.top)/height-2;
    g_Console.commandBox.console=&g_Console;
    g_Console.visibleLines=visibleLines;
    g_Console.commandBox.rect.top=g_Console.rect.top+visibleLines*height+5;
    g_Console.commandBox.rect.bottom=g_Console.rect.top+(visibleLines+1)*height+1;
    g_Console.commandBox.rect.left=g_Console.rect.left+8;
    g_Console.commandBox.rect.right=g_Console.rect.right-1;
    if(!g_Console.history) con_InitCommandList(&g_Console);
    return TRUE;
}
void con_SetErrorLog(ErrorLogFn fn)
{
    g_Console.errorLog = fn;
}
void con_CycleCommandsBack()
{
    int index = --g_Console.historyPosition;
    if (index < 0)
        index = g_Console.historyPosition = g_Console.historyCount - 1;
    strncpy(g_Console.commandBox.text, g_Console.history[index].text, 256);
}

// OURS: ordinary-C++ body hypothesis for Client.exe RVA 0x15f10 (454 bytes).
// Field names below are role labels for parent normalization, not recovered
// original identifiers. Assumes the parent-provided RenderStruct/DRect ABI.
//
// Assumed RenderStruct offsets from the native listing:
//   width +0x34, height +0x38, format() +0xa4,
//   lock(left,top,right,bottom,WORD**,int*) +0xc4, unlock() +0xc8.
// DRect role offsets: left +0, top +4, right +8, bottom +0xc.

void con_CycleCommandsForward()
{
    int index = ++g_Console.historyPosition;
    if (index >= g_Console.historyCount)
        index = g_Console.historyPosition = 0;
    strncpy(g_Console.commandBox.text, g_Console.history[index].text, 256);
}

void con_Draw()
{
    ClientDE *client=((ClientMgrConsolePrefix *)g_ClientGlob.m_pClientMgr)->clientDE;
    if(!g_Console.fontPixels || !g_Console.render) return;
    if(g_Console.background)
        client->ScaleSurfaceToSurface(client->GetScreenSurface(),g_Console.background,&g_Console.rect,NULL);
    else con_DrawBorderedRect(g_Console.render,g_Console.backgroundColor,g_Console.borderColor,g_Console.rect);
    con_DrawTextLines(&g_Console,g_Console.visibleLines);
    g_Console.commandBox.Draw();
}
void con_DrawSmall(int count)
{
    if(g_Console.fontPixels) con_DrawTextLines(&g_Console,count);
}
// OURS: tail insertion before lineHead (native store order), unsigned lineCount test (native jbe), windows.h OutputDebugStringA import declaration (native IAT hoist) (strict).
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
    if ((uint32)g_Console.lines.lineCount > 0) {
        TextLine *line = g_Console.lines.lineHead;
        line->prev->next = line->next;
        line->next->prev = line->prev;
        if (line == g_Console.lines.lineHead)
            g_Console.lines.lineHead = g_Console.lines.lineHead->next;
        --g_Console.lines.lineCount;
        if (g_Console.lines.lineCount == 0)
            g_Console.lines.lineHead = 0;
        line->color = color;
        strncpy(line->text, text, 255);
        if (g_Console.lines.lineHead) {
            TextLine *head = g_Console.lines.lineHead;
            TextLine *tail = head->prev;
            tail->next->prev = line;
            line->next = tail->next;
            line->prev = tail;
            tail->next = line;
            ++g_Console.lines.lineCount;
        } else {
            line->next = line;
            line->prev = line;
            g_Console.lines.lineHead = line;
            ++g_Console.lines.lineCount;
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
void con_OnKeyPress(char key)
{
    if(key==13)
    {
        if(g_Console.commandBox.text[0])
        {
            con_PrintString(g_Console.commandBox.color,0,g_Console.commandBox.text);
            con_AddCommand(&g_Console,g_Console.commandBox.text);
            if(g_Console.commandHandler) g_Console.commandHandler(g_Console.commandBox.text);
            g_Console.commandBox.text[0]=0;
        }
    }
    else g_Console.commandBox.OnKeyPress(key);
}
