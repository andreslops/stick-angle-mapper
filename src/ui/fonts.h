/* The application's shared fonts. */
#ifndef UI_FONTS_H
#define UI_FONTS_H

#include "common.h"

typedef struct Fonts {
    HFONT body;             /* body text and edit boxes */
    HFONT label;            /* small caps labels */
    HFONT button;
    HFONT title;
} Fonts;

extern Fonts g_fonts;

void fonts_create(void);
void fonts_destroy(void);

#endif
