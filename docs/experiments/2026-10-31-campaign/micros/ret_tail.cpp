// OURS: micro (lane opus-o2ctx) -- return / destructor-tail structure under /O1 (Server) vs /O2 (Client).
// Shape of clippoly.cpp ClipPolyIntoBox: a local object with an inline destructor (CountAdder), two early guard
// returns, a loop with an early return, a final return. Variants differ only in how the exits are written.
// Hypothesis: /O1 emits one shared destructor+epilogue tail for every `return FALSE` whatever the spelling;
// /O2 duplicates the tail for some exits, so the spelling is visible only in Client.exe.
// Prediction: Server bytes identical across a/b/c (or differ only where control flow differs), Client bytes differ.
// Falsifier: Client a == b == c, or Server differs as much as Client.

typedef unsigned long DDWORD;
typedef int BOOL;
struct Counter { DDWORD a, b; };
void cnt_StartCounter(Counter *p);
DDWORD cnt_EndCounter(Counter *p);

class CountAdder
{
public:
    CountAdder(DDWORD *pNum) { m_pNum = pNum; cnt_StartCounter(&m_Counter); }
    ~CountAdder() { *m_pNum += cnt_EndCounter(&m_Counter); }
    Counter m_Counter;
    DDWORD *m_pNum;
};

struct Poly { int m_Flags; float m_Radius; float m_C[3]; int m_n; float *m_V[40]; };
extern DDWORD g_Calls, g_Ticks;
extern float g_R, g_C[3];

// a: guard return, guard return, loop return, final return (canonical clippoly shape)
BOOL f_a(Poly *p)
{
    float r, dx;
    int i;
    g_Calls++;
    CountAdder count(&g_Ticks);
    if (!(p->m_Flags & 1))
        return 0;
    r = g_R + p->m_Radius;
    dx = g_C[0] - p->m_C[0];
    if (dx * dx > r * r)
        return 0;
    for (i = 0; i < p->m_n; i++)
    {
        if (!p->m_V[i])
            return 0;
    }
    return 1;
}

// b: the same guards nested as blocks (single structured exit for the guards)
BOOL f_b(Poly *p)
{
    float r, dx;
    int i;
    g_Calls++;
    CountAdder count(&g_Ticks);
    if (p->m_Flags & 1)
    {
        r = g_R + p->m_Radius;
        dx = g_C[0] - p->m_C[0];
        if (dx * dx <= r * r)
        {
            for (i = 0; i < p->m_n; i++)
            {
                if (!p->m_V[i])
                    return 0;
            }
            return 1;
        }
    }
    return 0;
}

// c: guard return, then the second guard as else-if with the rest in the else
BOOL f_c(Poly *p)
{
    float r, dx;
    int i;
    g_Calls++;
    CountAdder count(&g_Ticks);
    if (!(p->m_Flags & 1))
        return 0;
    r = g_R + p->m_Radius;
    dx = g_C[0] - p->m_C[0];
    if (dx * dx > r * r)
    {
        return 0;
    }
    else
    {
        for (i = 0; i < p->m_n; i++)
        {
            if (!p->m_V[i])
                return 0;
        }
    }
    return 1;
}

// d: no local object (plain epilogue) -- control for whether the destructor matters
BOOL f_d(Poly *p)
{
    float r, dx;
    int i;
    g_Calls++;
    if (!(p->m_Flags & 1))
        return 0;
    r = g_R + p->m_Radius;
    dx = g_C[0] - p->m_C[0];
    if (dx * dx > r * r)
        return 0;
    for (i = 0; i < p->m_n; i++)
    {
        if (!p->m_V[i])
            return 0;
    }
    return 1;
}
