#ifndef M4_RENDER_H
#define M4_RENDER_H

#include <tonc.h>

#define M4_W 240
#define M4_H 160

enum
{
    M4R_ENV_BLUE = 0,
    M4R_ENV_GREEN,
    M4R_ENV_YELLOW,
    M4R_ENV_RED
};

void m4r_init(void);
void m4r_flip(void);
void m4r_clear(u8 color);
void m4r_plot(int x, int y, u8 color);
void m4r_hline(int x0, int x1, int y, u8 color);
void m4r_line(int x0, int y0, int x1, int y1, u8 color);

// Carga 4 rampas:
//  1..7   azul
//  8..14  verde
// 15..21  amarillo
// 22..28  rojo
void m4r_set_tunnel_palettes(void);

extern u16 *g_m4_backbuf;

#endif