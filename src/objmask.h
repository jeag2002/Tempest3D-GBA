#ifndef OBJMASK_H
#define OBJMASK_H

#include <tonc.h>

#define BAND_HEIGHT 4
#define TUNNEL_BANDS 40

void objmask_init(void);
void objmask_build(void);
void objmask_update(void);

#endif