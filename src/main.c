#include <tonc.h>
#include "m4_render.h"
#include "tunnel_fill.h"

int main(void)
{
    m4r_init();
    tunnel_fill_init();

    while(1)
    {
        vid_vsync();

        tunnel_fill_update();
        tunnel_fill_draw();

        m4r_flip();
    }

    return 0;
}

/*
#include <tonc.h>
#include "ring_tunnel.h"

int main(void)
{
    ring_tunnel_init();

    while(1)
    {
        vid_vsync();
        ring_tunnel_update();
        ring_tunnel_draw();
    }

    return 0;
}
*/

/*
#include <tonc.h>
#include "video.h"
#include "tunnel.h"
#include "interrump.h"
#include "objmask.h"

int main(void)
{
    video_init();
    tunnel_init();
    tunnel_build_tables();

    objmask_init();
    objmask_build();

    interrupt_init();
    hblank_enable();

    while(1)
    {
        vid_vsync();
        key_poll();

        tunnel_update();
        tunnel_prepare_frame();

        objmask_update();
    }

    return 0;
}*/