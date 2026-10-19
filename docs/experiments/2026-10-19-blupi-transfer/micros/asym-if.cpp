// OURS: independent generic C++ allocator witness; no Blood II source text.
struct State { int result, a, b, c, d, e, f, g; };
extern void Observe(State *);
void Test(State *p, int condition)
{
    int result;
    if (condition) result = 17;
    else result = 0;
    p->result = result;
    p->a = 17;
    p->b = 0;
    Observe(p);
    p->c = 17;
    p->d = 0;
    p->e = 17;
    p->f = 0;
    p->g = 17;
}
