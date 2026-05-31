#ifndef TUNNEL_FILL_H
#define TUNNEL_FILL_H

#include <tonc.h>

#define TF_NUM_RINGS 10
#define TF_NUM_SIDES 12

enum
{
    CURVE_STRAIGHT = 0,
    CURVE_RIGHT,
    CURVE_LEFT,
    CURVE_UP,
    CURVE_DOWN
};

enum
{
    PATTERN_CHECKER = 0,
    PATTERN_BANDS
};

void tunnel_fill_init(void);
void tunnel_fill_update(void);
void tunnel_fill_draw(void);

#endif