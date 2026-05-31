#ifndef TRI_H
#define TRI_H

#include <tonc.h>

typedef struct
{
    int x;
    int y;
} V2i;

void tri_fill(V2i a, V2i b, V2i c, u8 color);

#endif