#include "tunnel_fill.h"
#include "m4_render.h"
#include "tri.h"

#define TF_FAR_RINGS 6

typedef struct
{
    int cx, cy;
    int rx, ry;
    int z;
} Ring2D;

typedef struct
{
    int x, y;
} Pt2;

static Ring2D g_rings[TF_NUM_RINGS];
static Pt2 g_pts[TF_NUM_RINGS][TF_NUM_SIDES + 1];

static Ring2D g_far_rings[TF_FAR_RINGS];
static Pt2 g_far_pts[TF_FAR_RINGS][TF_NUM_SIDES + 1];

static int g_scroll;
static int g_speed;

static int g_focal;
static int g_tube_radius;
static int g_tube_aspect_y;
static int g_znear;
static int g_dz;
static int g_far_dz;

static int g_panel_len;
static int g_panel_side_shift;

static int g_curve_mode;
static int g_pattern_mode;

// entorno / transición
static int g_env_current;
static int g_env_prev;
static int g_env_target;
static int g_env_transition_active;
static int g_env_transition_front;
static int g_env_transition_width;

// auto-cambio separado
static int g_auto_change_enabled;
static int g_auto_env_period;
static int g_auto_env_counter;
static int g_auto_curve_period;
static int g_auto_curve_counter;

static u32 g_rand_state;

static const int c_lut[TF_NUM_SIDES] =
{
     256,  222,  128,    0, -128, -222,
    -256, -222, -128,    0,  128,  222
};

static const int s_lut[TF_NUM_SIDES] =
{
       0,  128,  222,  256,  222,  128,
       0, -128, -222, -256, -222, -128
};

static inline u32 tf_rand(void)
{
    g_rand_state = g_rand_state * 1664525u + 1013904223u;
    return g_rand_state;
}

static inline int clamp_i(int v, int lo, int hi)
{
    if(v < lo) return lo;
    if(v > hi) return hi;
    return v;
}

static inline int min4(int a, int b, int c, int d)
{
    int m = a;
    if(b < m) m = b;
    if(c < m) m = c;
    if(d < m) m = d;
    return m;
}

static inline int max4(int a, int b, int c, int d)
{
    int m = a;
    if(b > m) m = b;
    if(c > m) m = c;
    if(d > m) m = d;
    return m;
}

static inline int tri_area2(V2i a, V2i b, V2i c)
{
    return (b.x-a.x)*(c.y-a.y) - (b.y-a.y)*(c.x-a.x);
}

static inline int ring_world_phase_from_z(int z)
{
    return (g_scroll + z) / g_panel_len;
}

static inline int world_z_main(int ring_idx)
{
    return g_scroll + g_rings[ring_idx].z;
}

static inline int world_z_far(int ring_idx)
{
    return g_scroll + g_far_rings[ring_idx].z;
}

static inline u8 env_palette_base(int env)
{
    switch(env)
    {
        case M4R_ENV_GREEN:  return 8;
        case M4R_ENV_YELLOW: return 15;
        case M4R_ENV_RED:    return 22;
        default:             return 1;
    }
}

static inline u8 env_shade_to_color(int env, u8 shade)
{
    return env_palette_base(env) + (shade - 1);
}

static void sort_rings_by_z(void)
{
    for(int i = 0; i < TF_NUM_RINGS - 1; i++)
    {
        for(int j = i + 1; j < TF_NUM_RINGS; j++)
        {
            if(g_rings[i].z > g_rings[j].z)
            {
                Ring2D tmp = g_rings[i];
                g_rings[i] = g_rings[j];
                g_rings[j] = tmp;
            }
        }
    }
}

static void sample_curve_center(int z, int *cx, int *cy)
{
    int base_x = 120;
    int base_y = 80;

    int off_x = (z * 22) / 128;
    int off_y = (z * 18) / 128;

    switch(g_curve_mode)
    {
        default:
        case CURVE_STRAIGHT:
            *cx = base_x;
            *cy = base_y;
            break;
        case CURVE_RIGHT:
            *cx = base_x + off_x;
            *cy = base_y;
            break;
        case CURVE_LEFT:
            *cx = base_x - off_x;
            *cy = base_y;
            break;
        case CURVE_UP:
            *cx = base_x;
            *cy = base_y - off_y;
            break;
        case CURVE_DOWN:
            *cx = base_x;
            *cy = base_y + off_y;
            break;
    }
}

static inline u8 base_shade_from_side(int side)
{
    int yv = s_lut[side];

    if(yv <= -180)         return 1;
    else if(yv <=  -60)    return 2;
    else if(yv <=   60)    return 3;
    else if(yv <=  180)    return 5;
    else                   return 6;
}

static inline u8 base_far_shade_from_side(int side)
{
    int yv = s_lut[side];

    if(yv <= -180)         return 1;
    else if(yv <=  -60)    return 1;
    else if(yv <=   60)    return 2;
    else if(yv <=  180)    return 2;
    else                   return 3;
}

static inline u8 apply_distance_fade(u8 base, int z)
{
    if(z > g_znear + 6 * g_dz)
    {
        if(base > 2) base -= 2;
        else if(base > 1) base -= 1;
    }
    else if(z > g_znear + 4 * g_dz)
    {
        if(base > 1) base -= 1;
    }

    if(base < 1) base = 1;
    return base;
}

static inline int pattern_value_env(int env, int side, int z, int is_far)
{
    int longitudinal = ring_world_phase_from_z(z);
    int angular = (side >> g_panel_side_shift);

    switch(env)
    {
        // Azul: damero
        case M4R_ENV_BLUE:
            return (longitudinal ^ angular) & 1;

        // Verde: líneas horizontales / anillos
        case M4R_ENV_GREEN:
            if(is_far)
                return (longitudinal >> 2) & 1;
            return (longitudinal >> 1) & 1;

        // Amarillo: bandas longitudinales
        case M4R_ENV_YELLOW:
            if(is_far)
                return ((side / 2) & 1);
            return ((side >> 1) & 1);

        // Rojo: chevron / zigzag diagonal
        case M4R_ENV_RED:
            if(is_far)
                return (((longitudinal >> 1) + side) & 1);
            return (((longitudinal) + (side << 1)) & 2) ? 1 : 0;

        default:
            return (longitudinal ^ angular) & 1;
    }
}

static void begin_env_transition(int new_env)
{
    int far_estimate_world;

    if(g_env_transition_active)
    {
        if(new_env == g_env_target)
            return;
        g_env_prev = g_env_current;
    }
    else
    {
        if(new_env == g_env_current)
            return;
        g_env_prev = g_env_current;
    }

    g_env_target = new_env;
    g_env_transition_active = 1;

    far_estimate_world = g_scroll + g_znear + TF_NUM_RINGS*g_dz + TF_FAR_RINGS*g_far_dz + 24;
    g_env_transition_front = far_estimate_world;
    g_env_transition_width = 64;
}

static inline int env_for_world(int world, int side)
{
    if(!g_env_transition_active)
        return g_env_current;

    if(world < g_env_transition_front)
        return g_env_prev;

    if(world > g_env_transition_front + g_env_transition_width)
        return g_env_target;

    {
        int local = world - g_env_transition_front;
        int cell = ((local >> 2) + side) & 1;
        return cell ? g_env_target : g_env_prev;
    }
}

static void set_manual_env(int env)
{
    begin_env_transition(env);
}

static void random_change_env(void)
{
    int env = (int)(tf_rand() % 4u);

    if(env == g_env_target)
        env = (env + 1 + (int)(tf_rand() % 3u)) & 3;

    set_manual_env(env);
}

static void random_change_curve(void)
{
    g_curve_mode = (int)(tf_rand() % 5u);
}

void tunnel_fill_init(void)
{
    g_scroll = 0;
    g_speed  = 10;

    g_focal         = 84;
    g_tube_radius   = 60;
    g_tube_aspect_y = 208;
    g_znear         = 26;
    g_dz            = 10;
    g_far_dz        = 3;

    g_panel_len        = 16;
    g_panel_side_shift = 1;

    g_curve_mode   = CURVE_STRAIGHT;
    g_pattern_mode = PATTERN_CHECKER;

    g_env_current = M4R_ENV_BLUE;
    g_env_prev    = M4R_ENV_BLUE;
    g_env_target  = M4R_ENV_BLUE;

    g_env_transition_active = 0;
    g_env_transition_front  = 0;
    g_env_transition_width  = 64;

    g_auto_change_enabled = 1;
    g_auto_env_period     = 100;
    g_auto_env_counter    = 0;
    g_auto_curve_period   = 10;
    g_auto_curve_counter  = 0;

    g_rand_state = 0x12345678u;
}

void tunnel_fill_update(void)
{
    key_poll();

    g_scroll += g_speed;

    if(key_hit(KEY_LEFT))
        g_curve_mode = CURVE_LEFT;
    else if(key_hit(KEY_RIGHT))
        g_curve_mode = CURVE_RIGHT;
    else if(key_hit(KEY_UP))
        g_curve_mode = CURVE_UP;
    else if(key_hit(KEY_DOWN))
        g_curve_mode = CURVE_DOWN;
    else if(key_hit(KEY_B))
        g_curve_mode = CURVE_STRAIGHT;

    // selección manual de entorno
    if(key_hit(KEY_L))
        set_manual_env(M4R_ENV_BLUE);
    else if(key_hit(KEY_R))
        set_manual_env(M4R_ENV_GREEN);
    else if(key_hit(KEY_A))
        set_manual_env(M4R_ENV_YELLOW);
    else if(key_hit(KEY_SELECT))
        set_manual_env(M4R_ENV_RED);

    // auto-cambio entorno
    if(g_auto_change_enabled)
    {
        g_auto_env_counter++;
        if(g_auto_env_counter >= g_auto_env_period)
        {
            g_auto_env_counter = 0;
            random_change_env();
        }

        g_auto_curve_counter++;
        if(g_auto_curve_counter >= g_auto_curve_period)
        {
            g_auto_curve_counter = 0;
            random_change_curve();
        }
    }

    if(g_env_transition_active)
    {
        int near_world = g_scroll + g_znear;
        if(near_world > g_env_transition_front + g_env_transition_width)
        {
            g_env_current = g_env_target;
            g_env_transition_active = 0;
        }
    }
}

static void build_rings(void)
{
    int cycle = TF_NUM_RINGS * g_dz;
    int phase = g_scroll % cycle;

    for(int i = 0; i < TF_NUM_RINGS; i++)
    {
        int z = g_znear + i * g_dz - phase;

        while(z < g_znear)
            z += cycle;

        g_rings[i].z = z;

        {
            int r = (g_focal * g_tube_radius) / z;
            sample_curve_center(z, &g_rings[i].cx, &g_rings[i].cy);
            g_rings[i].rx = clamp_i(r, 4, 180);
            g_rings[i].ry = clamp_i((r * g_tube_aspect_y) / 256, 4, 150);
        }
    }

    sort_rings_by_z();
}

static void build_points(void)
{
    for(int i = 0; i < TF_NUM_RINGS; i++)
    {
        for(int s = 0; s < TF_NUM_SIDES; s++)
        {
            g_pts[i][s].x = g_rings[i].cx + (g_rings[i].rx * c_lut[s]) / 256;
            g_pts[i][s].y = g_rings[i].cy + (g_rings[i].ry * s_lut[s]) / 256;
        }
        g_pts[i][TF_NUM_SIDES] = g_pts[i][0];
    }
}

static void build_far_rings(void)
{
    int base_z = g_rings[TF_NUM_RINGS - 1].z + g_far_dz;

    for(int i = 0; i < TF_FAR_RINGS; i++)
    {
        int z = base_z + i * g_far_dz;
        g_far_rings[i].z = z;

        {
            int r = (g_focal * g_tube_radius) / z;
            sample_curve_center(z, &g_far_rings[i].cx, &g_far_rings[i].cy);
            g_far_rings[i].rx = clamp_i(r, 1, 48);
            g_far_rings[i].ry = clamp_i((r * g_tube_aspect_y) / 256, 1, 48);
        }
    }
}

static void build_far_points(void)
{
    for(int i = 0; i < TF_FAR_RINGS; i++)
    {
        for(int s = 0; s < TF_NUM_SIDES; s++)
        {
            g_far_pts[i][s].x = g_far_rings[i].cx + (g_far_rings[i].rx * c_lut[s]) / 256;
            g_far_pts[i][s].y = g_far_rings[i].cy + (g_far_rings[i].ry * s_lut[s]) / 256;
        }
        g_far_pts[i][TF_NUM_SIDES] = g_far_pts[i][0];
    }
}

static inline u8 shade_for_side(int side, int ring_idx)
{
    u8 shade = base_shade_from_side(side);
    int world = world_z_main(ring_idx);
    int env = env_for_world(world, side);

    if(pattern_value_env(env, side, g_rings[ring_idx].z, 0) && shade < 7)
        shade++;

    shade = apply_distance_fade(shade, g_rings[ring_idx].z);
    return env_shade_to_color(env, shade);
}

static inline u8 shade_far_side(int side, int ring_idx)
{
    u8 shade = base_far_shade_from_side(side);
    int world = world_z_far(ring_idx);
    int env = env_for_world(world, side);

    if(pattern_value_env(env, side, g_far_rings[ring_idx].z, 1) && shade < 4)
        shade++;

    shade = apply_distance_fade(shade, g_far_rings[ring_idx].z);
    return env_shade_to_color(env, shade);
}

static void draw_quad(V2i a, V2i b, V2i c, V2i d, u8 color)
{
    int min_x = min4(a.x, b.x, c.x, d.x);
    int max_x = max4(a.x, b.x, c.x, d.x);
    int min_y = min4(a.y, b.y, c.y, d.y);
    int max_y = max4(a.y, b.y, c.y, d.y);

    if(max_x < 0 || min_x >= M4_W || max_y < 0 || min_y >= M4_H)
        return;

    {
        int area1 = tri_area2(a, b, c);
        int area2 = tri_area2(a, c, d);

        if(area1 > 1 || area1 < -1)
            tri_fill(a, b, c, color);

        if(area2 > 1 || area2 < -1)
            tri_fill(a, c, d, color);
    }

    m4r_line(a.x, a.y, c.x, c.y, color);
}

static void draw_segment_band(int ring_far, int ring_near, int side)
{
    int nside = side + 1;
    V2i a = { g_pts[ring_far][side].x,   g_pts[ring_far][side].y   };
    V2i b = { g_pts[ring_far][nside].x,  g_pts[ring_far][nside].y  };
    V2i c = { g_pts[ring_near][nside].x, g_pts[ring_near][nside].y };
    V2i d = { g_pts[ring_near][side].x,  g_pts[ring_near][side].y  };
    draw_quad(a, b, c, d, shade_for_side(side, ring_far));
}

static void draw_far_segment_band(int ring_far, int ring_near, int side)
{
    int nside = side + 1;
    V2i a = { g_far_pts[ring_far][side].x,   g_far_pts[ring_far][side].y   };
    V2i b = { g_far_pts[ring_far][nside].x,  g_far_pts[ring_far][nside].y  };
    V2i c = { g_far_pts[ring_near][nside].x, g_far_pts[ring_near][nside].y };
    V2i d = { g_far_pts[ring_near][side].x,  g_far_pts[ring_near][side].y  };
    draw_quad(a, b, c, d, shade_far_side(side, ring_far));
}

static void draw_bridge_to_far(int side)
{
    int nside = side + 1;
    V2i a = { g_pts[TF_NUM_RINGS - 1][side].x,   g_pts[TF_NUM_RINGS - 1][side].y   };
    V2i b = { g_pts[TF_NUM_RINGS - 1][nside].x,  g_pts[TF_NUM_RINGS - 1][nside].y  };
    V2i c = { g_far_pts[0][nside].x,             g_far_pts[0][nside].y              };
    V2i d = { g_far_pts[0][side].x,              g_far_pts[0][side].y               };
    draw_quad(a, b, c, d, shade_far_side(side, 0));
}

static void draw_far_tunnel(void)
{
    build_far_rings();
    build_far_points();

    for(int s = 0; s < TF_NUM_SIDES; s++)
        draw_bridge_to_far(s);

    for(int i = TF_FAR_RINGS - 1; i > 0; i--)
    {
        for(int s = 0; s < TF_NUM_SIDES; s++)
            draw_far_segment_band(i, i - 1, s);
    }
}

static void draw_near_cover(void)
{
    Ring2D cover;
    Pt2 cover_pts[TF_NUM_SIDES + 1];

    int z = g_znear / 2;
    if(z < 8) z = 8;

    cover.cx = g_rings[0].cx;
    cover.cy = g_rings[0].cy;

    {
        int r = (g_focal * g_tube_radius) / z;
        cover.rx = clamp_i((r * 7) / 4, 140, 300);
        cover.ry = clamp_i((((r * g_tube_aspect_y) / 256) * 7) / 4, 120, 240);
    }

    for(int s = 0; s < TF_NUM_SIDES; s++)
    {
        cover_pts[s].x = cover.cx + (cover.rx * c_lut[s]) / 256;
        cover_pts[s].y = cover.cy + (cover.ry * s_lut[s]) / 256;
    }
    cover_pts[TF_NUM_SIDES] = cover_pts[0];

    for(int s = 0; s < TF_NUM_SIDES; s++)
    {
        int nside = s + 1;
        V2i a = { cover_pts[s].x,     cover_pts[s].y     };
        V2i b = { cover_pts[nside].x, cover_pts[nside].y };
        V2i c = { g_pts[0][nside].x,  g_pts[0][nside].y  };
        V2i d = { g_pts[0][s].x,      g_pts[0][s].y      };
        draw_quad(a, b, c, d, shade_for_side(s, 0));
    }
}

void tunnel_fill_draw(void)
{
    {
        int near_world = g_scroll + g_znear;
        int env = env_for_world(near_world, 0);
        m4r_clear(env_shade_to_color(env, 1));
    }

    build_rings();
    build_points();

    draw_near_cover();
    draw_far_tunnel();

    for(int i = TF_NUM_RINGS - 1; i > 0; i--)
    {
        for(int s = 0; s < TF_NUM_SIDES; s++)
            draw_segment_band(i, i - 1, s);
    }
}