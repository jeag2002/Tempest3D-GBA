#ifndef TUNNEL_H
#define TUNNEL_H

#include <tonc.h>
#include "fixed.h"

#define SCREEN_W 240
#define SCREEN_H 160


typedef struct
{
    int speed;
    int advance;
    int horizon;

    int map_center_x;
    int map_base_y;
} TunnelState;


extern TunnelState g_tunnel;

// Tablas por scanline
extern s16 g_pa_table[SCREEN_H];
extern s16 g_pd_table[SCREEN_H];
extern s32 g_x_table[SCREEN_H];
extern s32 g_y_table[SCREEN_H];

extern s16 g_halfwidth_table[SCREEN_H];

void tunnel_init(void);
void tunnel_build_tables(void);
void tunnel_update(void);
void tunnel_prepare_frame(void);

#endif