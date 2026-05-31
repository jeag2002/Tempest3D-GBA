#include "m4_render.h"

u16 *g_m4_backbuf;

static inline u16 m4r_pack(u8 a, u8 b)
{
    return (u16)(a | (b << 8));
}

void m4r_set_tunnel_palettes(void)
{
    pal_bg_mem[0] = CLR_BLACK;

    // Azul: 1..7
    pal_bg_mem[1] = RGB15(4, 4, 8);
    pal_bg_mem[2] = RGB15(8, 8, 14);
    pal_bg_mem[3] = RGB15(12, 12, 20);
    pal_bg_mem[4] = RGB15(16, 16, 24);
    pal_bg_mem[5] = RGB15(20, 20, 28);
    pal_bg_mem[6] = RGB15(24, 24, 31);
    pal_bg_mem[7] = RGB15(28, 28, 31);

    // Verde: 8..14
    pal_bg_mem[8]  = RGB15(2, 6, 2);
    pal_bg_mem[9]  = RGB15(4, 10, 4);
    pal_bg_mem[10] = RGB15(6, 14, 6);
    pal_bg_mem[11] = RGB15(8, 18, 8);
    pal_bg_mem[12] = RGB15(11, 22, 11);
    pal_bg_mem[13] = RGB15(15, 26, 15);
    pal_bg_mem[14] = RGB15(20, 30, 20);

    // Amarillo: 15..21
    pal_bg_mem[15] = RGB15(8, 8, 2);
    pal_bg_mem[16] = RGB15(12, 12, 3);
    pal_bg_mem[17] = RGB15(16, 16, 4);
    pal_bg_mem[18] = RGB15(20, 20, 5);
    pal_bg_mem[19] = RGB15(24, 24, 6);
    pal_bg_mem[20] = RGB15(28, 28, 8);
    pal_bg_mem[21] = RGB15(31, 31, 10);

    // Rojo: 22..28
    pal_bg_mem[22] = RGB15(6, 2, 2);
    pal_bg_mem[23] = RGB15(10, 3, 3);
    pal_bg_mem[24] = RGB15(14, 4, 4);
    pal_bg_mem[25] = RGB15(18, 5, 5);
    pal_bg_mem[26] = RGB15(22, 7, 7);
    pal_bg_mem[27] = RGB15(26, 10, 10);
    pal_bg_mem[28] = RGB15(30, 14, 14);
}

void m4r_init(void)
{
    REG_DISPCNT = DCNT_MODE4 | DCNT_BG2;
    g_m4_backbuf = (u16*)vid_page;
    m4r_set_tunnel_palettes();
}

void m4r_flip(void)
{
    vid_flip();
    g_m4_backbuf = (u16*)vid_page;
}

void m4r_clear(u8 color)
{
    static u32 src;
    src = (u32)(color | (color << 8) | (color << 16) | (color << 24));

    REG_DMA3SAD = (u32)&src;
    REG_DMA3DAD = (u32)g_m4_backbuf;
    REG_DMA3CNT = DMA_ENABLE | DMA_SRC_FIXED | DMA_32 | ((M4_W * M4_H) / 4);
}

void m4r_plot(int x, int y, u8 color)
{
    if((unsigned)x >= M4_W || (unsigned)y >= M4_H)
        return;

    {
        int idx = y * M4_W + x;
        u16 *dst = &g_m4_backbuf[idx >> 1];

        if(idx & 1)
            *dst = (*dst & 0x00FF) | (color << 8);
        else
            *dst = (*dst & 0xFF00) | color;
    }
}

void m4r_hline(int x0, int x1, int y, u8 color)
{
    if((unsigned)y >= M4_H)
        return;

    if(x0 > x1)
    {
        int t = x0;
        x0 = x1;
        x1 = t;
    }

    if(x1 < 0 || x0 >= M4_W)
        return;

    if(x0 < 0)     x0 = 0;
    if(x1 >= M4_W) x1 = M4_W - 1;

    {
        u16 packed = m4r_pack(color, color);

        int idx0 = y * M4_W + x0;
        int idx1 = y * M4_W + x1;

        u16 *dst0 = &g_m4_backbuf[idx0 >> 1];
        u16 *dst1 = &g_m4_backbuf[idx1 >> 1];

        if((idx0 >> 1) == (idx1 >> 1))
        {
            u16 val = *dst0;

            if((idx0 & 1) == 0)
                val = (val & 0xFF00) | color;
            else
                val = (val & 0x00FF) | (color << 8);

            if((idx1 & 1) == 0)
                val = (val & 0xFF00) | color;
            else
                val = (val & 0x00FF) | (color << 8);

            *dst0 = val;
            return;
        }

        if(idx0 & 1)
        {
            *dst0 = (*dst0 & 0x00FF) | (color << 8);
            dst0++;
        }

        {
            int tail_even = ((idx1 & 1) == 0);
            u16 *dst = dst0;
            u16 *dst_end = tail_even ? dst1 - 1 : dst1;

            while(dst <= dst_end)
            {
                *dst = packed;
                dst++;
            }

            if(tail_even)
                *dst1 = (*dst1 & 0xFF00) | color;
        }
    }
}

void m4r_line(int x0, int y0, int x1, int y1, u8 color)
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
            m4r_plot(x, y, color);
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
            m4r_plot(x, y, color);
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