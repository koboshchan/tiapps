#ifndef MPRENDER_H
#define MPRENDER_H
#include "mp.h"
#include <stdbool.h>
/* Draw the expression in the home-style viewport using public OS font calls. */
void mp_prepare_fonts(void);
void mp_reset_frame(void);
void mp_render(const Mp *m,bool insert);
#endif
