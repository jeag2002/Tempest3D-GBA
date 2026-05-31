#include "tunnel.h"

TunnelState g_tunnel;

s16 g_pa_table[SCREEN_H];
s16 g_pd_table[SCREEN_H];
s16 g_halfwidth_table[SCREEN_H];
s32 g_x_table[SCREEN_H];
s32 g_y_table[SCREEN_H];

static int clamp_int(int v, int lo, int hi)
{
    if(v < lo) return lo;
    if(v > hi) return hi;
    return v;
}


void tunnel_init(void)
{
    g_tunnel.speed        = 0;
    g_tunnel.advance      = 0;
    g_tunnel.horizon      = 16;
    g_tunnel.map_center_x = 128;
    g_tunnel.map_base_y   = 0;
}

void tunnel_build_tables(void)
{
    for(int y = 0; y < SCREEN_H; y++)
    {
        int dy = y - g_tunnel.horizon;
        if(dy < 1)
            dy = 1;

        // menos zoom / más profundidad visible
        int lambda = (256 * 18) / dy;
        if(lambda < 12)   lambda = 12;
        if(lambda > 220)  lambda = 220;

        g_pa_table[y] = (s16)lambda;
        g_pd_table[y] = (s16)lambda;

        g_x_table[y] = INT_TO_FIX(g_tunnel.map_center_x) - ((s32)lambda * (SCREEN_W / 2));

        // más profundidad aparente
        g_y_table[y] = INT_TO_FIX(dy * 6);

        int half_width = 4 + dy + (dy * dy) / 64;
        half_width = clamp_int(half_width, 4, 96);
        g_halfwidth_table[y] = (s16)half_width;
    }
}

void tunnel_update(void)
{
    if(key_is_down(KEY_UP) || key_is_down(KEY_A))
        g_tunnel.speed += 1;
    else
        g_tunnel.speed -= 1;

    g_tunnel.speed = clamp_int(g_tunnel.speed, 0, 48);
    g_tunnel.advance += g_tunnel.speed;
}

void tunnel_prepare_frame(void)
{
}






/*
void tunnel_build_tables(void)
{
    for(int y = 0; y < SCREEN_H; y++)
    {
        if(y <= g_tunnel.horizon)
        {
            g_pa_table[y] = 1 << 8;   // 1.0
            g_pd_table[y] = 1 << 8;
            g_x_table[y]  = INT_TO_FIX(96);
            g_y_table[y]  = INT_TO_FIX(0);
            continue;
        }

        int dy = y - g_tunnel.horizon;

        // Escala más controlada
        int scale = 48 + dy * 2;
        if(scale > 220)
            scale = 220;

        g_pa_table[y] = (s16)scale;
        g_pd_table[y] = (s16)scale;

        // Mantener X bastante estable para que no se "caiga" hacia la derecha
        g_x_table[y] = INT_TO_FIX(96);

        // Y creciente para vender avance en profundidad
        g_y_table[y] = INT_TO_FIX(dy * 3);
    }
}*/
