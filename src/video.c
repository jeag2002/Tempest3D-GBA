#include "video.h"
#include <string.h>

static void build_tile_solid_8bpp(u8 *dst, u8 color)
{
    // Tile de 8x8, 8bpp => 64 bytes
    for(int i = 0; i < 64; i++)
        dst[i] = color;
}

void video_build_tunnel_tiles(void)
{
    // BG affine: usa tiles 8bpp
    u8 *dst = (u8*)tile_mem[TUNNEL_CBB];

    // tile 0: negro
    build_tile_solid_8bpp(&dst[0 * 64], 0);

    // tile 1
    build_tile_solid_8bpp(&dst[1 * 64], 1);

    // tile 2
    build_tile_solid_8bpp(&dst[2 * 64], 2);

    // tile 3
    build_tile_solid_8bpp(&dst[3 * 64], 3);

    // tile 4
    build_tile_solid_8bpp(&dst[4 * 64], 4);
}

void video_build_tunnel_map(void)
{
    u8 *map = (u8*)se_mem[TUNNEL_SBB];
    memset(map, 0, 2048);

    for(int y = 0; y < 32; y++)
    {
        for(int x = 0; x < 32; x++)
        {
            int idx = y * 32 + x;

            int checker = ((x >> 1) ^ (y >> 1)) & 1;

            if(checker)
                map[idx] = 2;
            else
                map[idx] = 1;

            if((y & 7) == 0)
                map[idx] = 3;

            if((x & 7) == 0)
                map[idx] = 4;
        }
    }

    // Reserva una única celda negra en (0,0)
    map[0] = 0;
}


/*
void video_build_tunnel_map(void)
{
    // En affine BG, el mapa son bytes: 1 byte por entrada
    u8 *map = (u8*)se_mem[TUNNEL_SBB];

    // Limpia 1 screenblock completo
    memset(map, 0, 2048);

    // 32x32 entries para 256x256
    for(int y = 0; y < 32; y++)
    {
        for(int x = 0; x < 32; x++)
        {
            int idx = y * 32 + x;
            u8 tile = 1;

            if((y & 3) == 0)
                tile = 2;

            if((x & 7) == 0)
                tile = 3;

            map[idx] = tile;
        }
    }
}
*/


void video_init(void)
{
    //REG_DISPCNT = DCNT_MODE1 | DCNT_BG2;

    REG_DISPCNT = DCNT_MODE1 | DCNT_BG2 | DCNT_OBJ | DCNT_OBJ_1D;

    // Paleta BG
    /*
    pal_bg_mem[0] = CLR_BLACK;
    pal_bg_mem[1] = RGB15(3, 3, 7);
    pal_bg_mem[2] = RGB15(8, 8, 16);
    pal_bg_mem[3] = RGB15(18, 18, 24);
    pal_bg_mem[4] = RGB15(28, 28, 31);*/

    pal_bg_mem[0] = CLR_BLACK;
    pal_bg_mem[1] = RGB15(3, 3, 7);
    pal_bg_mem[2] = RGB15(8, 8, 16);
    pal_bg_mem[3] = RGB15(18, 18, 24);
    pal_bg_mem[4] = RGB15(28, 28, 31);


    video_build_tunnel_tiles();
    video_build_tunnel_map();

    REG_BG2CNT =
    BG_PRIO(2) |
    BG_CBB(TUNNEL_CBB) |
    BG_SBB(TUNNEL_SBB) |
    BG_WRAP |
    BG_AFF_32x32;

  // 256x256 affine

    // identidad
    REG_BG2PA = 1 << 8;
    REG_BG2PB = 0;
    REG_BG2PC = 0;
    REG_BG2PD = 1 << 8;
    REG_BG2X  = 0;
    REG_BG2Y  = 0;
}