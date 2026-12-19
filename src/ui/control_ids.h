/* Child window, menu command and timer identifiers of the main window. */
#ifndef UI_CONTROL_IDS_H
#define UI_CONTROL_IDS_H

enum {
    ID_START_STOP = 100,
    ID_RESET = 101,
    ID_TO_TRAY = 102,
    ID_WIN_MIN = 103,
    ID_WIN_CLOSE = 104,

    ID_BIND1 = 110,
    ID_ANGLE1 = 111,
    ID_DIAL1 = 114,

    ID_BIND2 = 120,
    ID_ANGLE2 = 121,
    ID_DIAL2 = 124,

    ID_LEFT_PREVIEW = 130,

    ID_RIGHT_PREVIEW = 140,
    ID_SENS_X_SLIDER = 142,
    ID_SENS_X_EDIT = 143,
    ID_SENS_Y_SLIDER = 144,
    ID_SENS_Y_EDIT = 145,
    ID_INVERT_Y = 146,
    ID_A_BIND = 147,

    ID_TRAY_START_STOP = 2001,
    ID_TRAY_EXIT = 2002
};

enum {
    TIMER_UI = 1,
    TIMER_CAPTURE = 2
};

#endif
