#include "tri.h"
#include "m4_render.h"

static inline void swap_int(int *a, int *b)
{
    int t = *a;
    *a = *b;
    *b = t;
}

static inline void swap_v(V2i *a, V2i *b)
{
    V2i t = *a;
    *a = *b;
    *b = t;
}

static inline int min3(int a, int b, int c)
{
    int m = a;
    if(b < m) m = b;
    if(c < m) m = c;
    return m;
}

static inline int max3(int a, int b, int c)
{
    int m = a;
    if(b > m) m = b;
    if(c > m) m = c;
    return m;
}

static void fill_bottom_flat(V2i v0, V2i v1, V2i v2, u8 color)
{
    int dy1 = v1.y - v0.y;
    int dy2 = v2.y - v0.y;

    if(dy1 == 0 || dy2 == 0)
        return;

    int x1 = v0.x << 16;
    int x2 = v0.x << 16;

    int dx1 = ((v1.x - v0.x) << 16) / dy1;
    int dx2 = ((v2.x - v0.x) << 16) / dy2;

    for(int y = v0.y; y <= v1.y; y++)
    {
        m4r_hline(x1 >> 16, x2 >> 16, y, color);
        x1 += dx1;
        x2 += dx2;
    }
}

static void fill_top_flat(V2i v0, V2i v1, V2i v2, u8 color)
{
    int dy1 = v2.y - v0.y;
    int dy2 = v2.y - v1.y;

    if(dy1 == 0 || dy2 == 0)
        return;

    int x1 = v2.x << 16;
    int x2 = v2.x << 16;

    int dx1 = ((v2.x - v0.x) << 16) / dy1;
    int dx2 = ((v2.x - v1.x) << 16) / dy2;

    for(int y = v2.y; y >= v0.y; y--)
    {
        m4r_hline(x1 >> 16, x2 >> 16, y, color);
        x1 -= dx1;
        x2 -= dx2;
    }
}

void tri_fill(V2i a, V2i b, V2i c, u8 color)
{
    // Descarte rápido por bounding box
    int min_x = min3(a.x, b.x, c.x);
    int max_x = max3(a.x, b.x, c.x);
    int min_y = min3(a.y, b.y, c.y);
    int max_y = max3(a.y, b.y, c.y);

    if(max_x < 0 || min_x >= M4_W || max_y < 0 || min_y >= M4_H)
        return;

    if(a.y > b.y) swap_v(&a, &b);
    if(a.y > c.y) swap_v(&a, &c);
    if(b.y > c.y) swap_v(&b, &c);

    if(b.y == c.y)
    {
        fill_bottom_flat(a, b, c, color);
    }
    else if(a.y == b.y)
    {
        fill_top_flat(a, b, c, color);
    }
    else
    {
        V2i d;
        int dy = c.y - a.y;
        if(dy == 0)
            return;

        d.y = b.y;
        d.x = a.x + ((b.y - a.y) * (c.x - a.x)) / dy;

        fill_bottom_flat(a, b, d, color);
        fill_top_flat(b, d, c, color);
    }
}