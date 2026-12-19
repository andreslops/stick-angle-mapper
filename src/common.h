/* Definitions shared by every module. */
#ifndef COMMON_H
#define COMMON_H

/* Windows 10, the oldest supported version. */
#define _WIN32_WINNT 0x0A00
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define APP_TITLE L"Stick Angle Mapper + Mouse Free Look"

#endif
