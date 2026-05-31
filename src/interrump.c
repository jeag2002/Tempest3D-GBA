#include "interrump.h"
#include "tunnel.h"



static void set_bg2_top_line(void)
{
    // Estado que queremos para las líneas por encima del horizonte:
    // colapsado al texel negro en (0,0)
    REG_BG2PA = 0;
    REG_BG2PB = 0;
    REG_BG2PC = 0;
    REG_BG2PD = 0;
    REG_BG2X  = 0;
    REG_BG2Y  = 0;
}

static void vblank_isr(void)
{
    // Muy importante:
    // dejar preparados los registros para la primera línea visible del frame
    set_bg2_top_line();
}

static void hblank_isr(void)
{
    int y = REG_VCOUNT;

    if(y < 0 || y >= SCREEN_H)
        return;

    // En HBlank, lo que escribes afecta a la siguiente línea.
    // Por eso usamos y+1.
    int next_y = y + 1;

    if(next_y >= SCREEN_H)
        return;

    if(next_y <= g_tunnel.horizon)
    {
        set_bg2_top_line();
        return;
    }

    REG_BG2PA = g_pa_table[next_y];
    REG_BG2PB = 0;
    REG_BG2PC = 0;
    REG_BG2PD = g_pd_table[next_y];

    REG_BG2X = g_x_table[next_y];
    REG_BG2Y = g_y_table[next_y] + INT_TO_FIX(g_tunnel.advance >> 4);
}

void interrupt_init(void)
{
    irq_init(NULL);
    irq_add(II_VBLANK, vblank_isr);
    irq_add(II_HBLANK, hblank_isr);
}

void hblank_enable(void)
{
    REG_DISPSTAT |= DSTAT_HBL_IRQ;
}