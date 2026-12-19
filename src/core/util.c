#include "core/util.h"

double clamp_double(double value, double low, double high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

double normalize_angle(double degrees)
{
    while (degrees < 0.0) degrees += 360.0;
    while (degrees >= 360.0) degrees -= 360.0;
    return degrees;
}

BOOL parse_decimal(wchar_t *text, double *value)
{
    for (wchar_t *p = text; *p; ++p)
        if (*p == L',') *p = L'.';

    wchar_t *end = NULL;
    double parsed = wcstod(text, &end);
    if (end == text) return FALSE;

    *value = parsed;
    return TRUE;
}

static void exe_directory(wchar_t *out, size_t capacity)
{
    DWORD length = GetModuleFileNameW(NULL, out, (DWORD)capacity);
    if (length == 0 || length >= capacity) {
        wcsncpy(out, L".", capacity - 1);
        out[capacity - 1] = L'\0';
        return;
    }

    /* Cut the path at its last separator. */
    for (wchar_t *p = out + wcslen(out); p > out; --p) {
        if (p[-1] == L'\\' || p[-1] == L'/') {
            p[-1] = L'\0';
            return;
        }
    }
    wcscpy(out, L".");
}

void path_beside_exe(wchar_t *out, size_t capacity, const wchar_t *file_name)
{
    wchar_t directory[MAX_PATH];
    exe_directory(directory, MAX_PATH);
    _snwprintf(out, capacity, L"%ls\\%ls", directory, file_name);
    out[capacity - 1] = L'\0';
}
