#ifndef FIXED_H
#define FIXED_H

#include <tonc.h>

typedef s32 fix16;

#define FIX_SHIFT   8
#define FIX_SCALE   (1 << FIX_SHIFT)

#define INT_TO_FIX(n)   ((fix16)((n) << FIX_SHIFT))
#define FIX_TO_INT(x)   ((int)((x) >> FIX_SHIFT))
#define FIX_MUL(a,b)    ((fix16)(((s64)(a) * (b)) >> FIX_SHIFT))
#define FIX_DIV(a,b)    ((fix16)(((s64)(a) << FIX_SHIFT) / (b)))

#endif