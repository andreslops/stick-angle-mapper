/* Colours and layout: flat black / blue / red.
   Blue = left stick and primary action, red = mouse look and stop. */
#ifndef UI_THEME_H
#define UI_THEME_H

#include "common.h"

#define C_BG    RGB(0, 0, 0)
#define C_FIELD RGB(15, 15, 15)
#define C_LINE  RGB(40, 40, 40)
#define C_TEXT  RGB(235, 235, 235)
#define C_MUTED RGB(124, 124, 124)
#define C_BLUE  RGB(47, 123, 255)
#define C_RED   RGB(255, 59, 71)
#define NOCLR   CLR_INVALID

/* Main window layout, in client pixels. */
#define CLIENT_W      790
#define CLIENT_H      400
#define HEADER_DRAG_H 56        /* the window can be dragged by this strip */
#define BODY_TOP      70
#define BODY_BOTTOM   380
#define LABEL_ROW_H   26        /* a column label and the gap below it */
#define CONTENT_TOP   (BODY_TOP + LABEL_ROW_H)

#define COL1_X        20        /* macros */
#define COL2_X        290       /* left stick preview */
#define COL3_X        560       /* mouse look */
#define MACRO_BLOCK_H 165

/* Rows of the mouse look column. */
#define SENS_X_ROW_Y 232
#define SENS_Y_ROW_Y 266
#define INVERT_ROW_Y 306
#define A_ROW_Y      342

static inline int macro_block_top(int macro)
{
    return BODY_TOP + macro * MACRO_BLOCK_H;
}

#endif
