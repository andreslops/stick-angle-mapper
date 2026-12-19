/* Small helpers with no application state. */
#ifndef CORE_UTIL_H
#define CORE_UTIL_H

#include "common.h"

double clamp_double(double value, double low, double high);

/* Wraps an angle in degrees into [0, 360). */
double normalize_angle(double degrees);

/* Parses a number that may use a comma as the decimal separator.
   Modifies `text`. Returns FALSE if it does not start with a number. */
BOOL parse_decimal(wchar_t *text, double *value);

/* Builds the full path of a file located in the same folder as the EXE. */
void path_beside_exe(wchar_t *out, size_t capacity, const wchar_t *file_name);

#endif
