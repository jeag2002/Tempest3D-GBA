#ifndef RING_TUNNEL_H
#define RING_TUNNEL_H

#include <tonc.h>

#define RT_SCREEN_W 240
#define RT_SCREEN_H 160

#define RT_NUM_RINGS     24
#define RT_RING_SIDES    8

typedef struct
{
    int cx;
    int cy;
    int radius;
    int shade;
} RingSample;

void ring_tunnel_init(void);
void ring_tunnel_update(void);
void ring_tunnel_draw(void);

#endif