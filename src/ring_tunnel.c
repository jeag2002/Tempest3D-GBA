#include "ring_tunnel.h"
#include <string.h>

static RingSample g_rings[RT_NUM_RINGS];

static int g_horizon;
static int g_proj_k;
static int g_scroll;

static const int lut_cos[RT_RING_SIDES] = { 256, 181,   0,-181,-256,-181,   0, 181 };
static const int lut_sin[RT_RING_SIDES] = {   0, 181, 256, 181,   0,-181,-256,-181 };

static inline int clamp_i(int v, int lo, int hi)
{
    if(v < lo) return lo;
    if(v > hi) return hi;
    return v;
}

static inline u16* mode3_fb(void)
{
    return vid_mem;
}

static void put_pixel(int x, int y, u16 color)
{
    if((unsigned)x >= RT_SCREEN_W || (unsigned)y >= RT_SCREEN_H)
        return;

    mode3_fb()[y * RT_SCREEN_W + x] = color;
}

static void clear_screen(u16 color)
{
    m3_fill(color);
}

static void draw_line(int x0, int y0, int x1, int y1, u16 color)
{
    int dx = x1 - x0;
    int dy = y1 - y0;

    int ax = dx >= 0 ? dx : -dx;
    int ay = dy >= 0 ? dy : -dy;

    int sx = (dx >= 0) ? 1 : -1;
    int sy = (dy >= 0) ? 1 : -1;

    int x = x0;
    int y = y0;

    if(ax >= ay)
    {
        int d = ay * 2 - ax;
        for(int i = 0; i <= ax; i++)
        {
            put_pixel(x, y, color);
            if(d > 0)
            {
                y += sy;
                d -= ax * 2;
            }
            d += ay * 2;
            x += sx;
        }
    }
    else
    {
        int d = ax * 2 - ay;
        for(int i = 0; i <= ay; i++)
        {
            put_pixel(x, y, color);
            if(d > 0)
            {
                x += sx;
                d -= ay * 2;
            }
            d += ax * 2;
            y += sy;
        }
    }
}

static void draw_ring(const RingSample *r)
{
    int px[RT_RING_SIDES];
    int py[RT_RING_SIDES];

    for(int i = 0; i < RT_RING_SIDES; i++)
    {
        px[i] = r->cx + (lut_cos[i] * r->radius) / 256;
        py[i] = r->cy + (lut_sin[i] * r->radius) / 256;
    }

    u16 color = RGB15(r->shade, r->shade, r->shade);

    for(int i = 0; i < RT_RING_SIDES; i++)
    {
        int j = (i + 1) & (RT_RING_SIDES - 1);
        draw_line(px[i], py[i], px[j], py[j], color);
    }
}

static void draw_ring_connections(const RingSample *a, const RingSample *b)
{
    int apx[RT_RING_SIDES];
    int apy[RT_RING_SIDES];
    int bpx[RT_RING_SIDES];
    int bpy[RT_RING_SIDES];

    for(int i = 0; i < RT_RING_SIDES; i++)
    {
        apx[i] = a->cx + (lut_cos[i] * a->radius) / 256;
        apy[i] = a->cy + (lut_sin[i] * a->radius) / 256;

        bpx[i] = b->cx + (lut_cos[i] * b->radius) / 256;
        bpy[i] = b->cy + (lut_sin[i] * b->radius) / 256;
    }

    u16 color = RGB15(10, 10, 18);

    for(int i = 0; i < RT_RING_SIDES; i++)
        draw_line(apx[i], apy[i], bpx[i], bpy[i], color);
}

void ring_tunnel_init(void)
{
    REG_DISPCNT = DCNT_MODE3 | DCNT_BG2;

    g_horizon = 48;
    g_proj_k  = 520;
    g_scroll  = 0;
}

void ring_tunnel_update(void)
{
    key_poll();

    if(key_is_down(KEY_UP) || key_is_down(KEY_A))
        g_scroll += 2;
}

static void build_rings(void)
{
    for(int i = 0; i < RT_NUM_RINGS; i++)
    {
        int z = 16 + i * 10 + (g_scroll % 10);

        int radius = g_proj_k / z;
        int cy = g_horizon + (900 / z);

        g_rings[i].cx = 120;
        g_rings[i].cy = cy;
        g_rings[i].radius = clamp_i(radius, 2, 90);
        g_rings[i].shade = clamp_i(4 + i, 6, 28);
    }
}

void ring_tunnel_draw(void)
{
    clear_screen(CLR_BLACK);

    build_rings();

    for(int i = RT_NUM_RINGS - 1; i >= 0; i--)
        draw_ring(&g_rings[i]);

    for(int i = RT_NUM_RINGS - 1; i > 0; i--)
        draw_ring_connections(&g_rings[i], &g_rings[i-1]);
}