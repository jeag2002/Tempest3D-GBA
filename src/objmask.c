#include "objmask.h"
#include "tunnel.h"

OBJ_ATTR obj_buffer[128];

#define CX 120
#define BAR_TILE_ID 0

static int s_left[TUNNEL_BANDS];
static int s_right[TUNNEL_BANDS];
static int s_enabled[TUNNEL_BANDS];

static inline int clamp_i(int v, int lo, int hi)
{
    if(v < lo) return lo;
    if(v > hi) return hi;
    return v;
}

static void build_black_tiles(void)
{
    u32 *dst = (u32*)tile_mem_obj;
    u32 packed = 0x11111111;

    // 2 tiles negros para sprite 16x8
    for(int row = 0; row < 8; row++)
    {
        dst[row]      = packed;   // tile 0
        dst[8 + row]  = packed;   // tile 1
    }

    pal_obj_mem[0] = CLR_MAG;
    pal_obj_mem[1] = CLR_BLACK;
}

void objmask_init(void)
{
    oam_init(obj_buffer, 128);
    build_black_tiles();

    for(int i = 0; i < 128; i++)
        obj_hide(&obj_buffer[i]);
}

void objmask_build(void)
{
    for(int i = 0; i < TUNNEL_BANDS; i++)
    {
        int y0 = i * BAND_HEIGHT;
        int y_mid = y0 + BAND_HEIGHT/2;

        if(y_mid <= g_tunnel.horizon)
        {
            s_enabled[i] = 0;
            s_left[i] = CX;
            s_right[i] = CX;
            continue;
        }

        s_enabled[i] = 1;

        int dy = y_mid - g_tunnel.horizon;

        int half_width = 4 + dy + (dy * dy) / 64;
        half_width = clamp_i(half_width, 4, 96);

        int left  = CX - half_width;
        int right = CX + half_width;

        left  = (left / 16) * 16;
        right = ((right + 15) / 16) * 16;

        s_left[i]  = clamp_i(left, 0, 240);
        s_right[i] = clamp_i(right, 0, 240);
    }
}



/*
void objmask_build(void)
{
    for(int i = 0; i < TUNNEL_BANDS; i++)
    {
        int y0 = i * BAND_HEIGHT;
        int y_mid = y0 + BAND_HEIGHT/2;

        if(y_mid <= g_tunnel.horizon)
        {
            s_enabled[i] = 0;
            s_left[i] = CX;
            s_right[i] = CX;
            continue;
        }

        s_enabled[i] = 1;

        int dy = y_mid - g_tunnel.horizon;

        if(dy < 12) {
          int half_width = 2 + dy / 2;
          half_width = clamp_i(half_width, 2, 12);

          int left  = CX - half_width;
          int right = CX + half_width;

          left  = (left / 16) * 16;
          right = ((right + 15) / 16) * 16;

          s_left[i]  = clamp_i(left, 0, 240);
          s_right[i] = clamp_i(right, 0, 240);
          continue;
        }

        // Curva más suave: crecimiento cuadrático ligero
        int half_width = 6 + (dy * dy) / 24;
        half_width = clamp_i(half_width, 6, 112);

        int left  = CX - half_width;
        int right = CX + half_width;

        // Cuantización estable a 16 px para que no "baile" tanto
        left  = (left / 16) * 16;
        right = ((right + 15) / 16) * 16;

        s_left[i]  = clamp_i(left, 0, 240);
        s_right[i] = clamp_i(right, 0, 240);
    }
}
*/

static int emit_chain_16(int obj_id, int x0, int x1, int y)
{
    x0 = clamp_i(x0, 0, 240);
    x1 = clamp_i(x1, 0, 240);

    for(int x = x0; x < x1 && obj_id < 128; x += 16)
    {
        obj_set_attr(&obj_buffer[obj_id],
            ATTR0_WIDE | ATTR0_4BPP | (y & 0xFF),
            ATTR1_SIZE_16 | (x & 0x1FF),
            BAR_TILE_ID);
        obj_id++;
    }

    return obj_id;
}

void objmask_update(void)
{
    int obj_id = 0;

    for(int i = 0; i < TUNNEL_BANDS; i++)
    {
        if(!s_enabled[i])
            continue;

        int y = i * BAND_HEIGHT;

        int left_end = clamp_i(s_left[i], 0, 240);
        int right_start = clamp_i(s_right[i], 0, 240);

        if(left_end > 0)
            obj_id = emit_chain_16(obj_id, 0, left_end, y);

        if(right_start < 240)
            obj_id = emit_chain_16(obj_id, right_start, 240, y);

        if(obj_id >= 120)
            break;
    }

    for(int i = obj_id; i < 128; i++)
        obj_hide(&obj_buffer[i]);

    oam_copy(oam_mem, obj_buffer, 128);
}