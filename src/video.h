#ifndef VIDEO_H
#define VIDEO_H

#include <tonc.h>

#define TUNNEL_CBB      0
#define TUNNEL_SBB      24

void video_init(void);
void video_build_tunnel_tiles(void);
void video_build_tunnel_map(void);

#endif