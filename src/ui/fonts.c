#include "ui/fonts.h"

Fonts g_fonts;

static int CALLBACK mark_found(const LOGFONTW *font, const TEXTMETRICW *metrics,
                               DWORD type, LPARAM found)
{
    (void)font; (void)metrics; (void)type;
    *(BOOL *)found = TRUE;
    return 0;
}

static BOOL is_font_installed(const wchar_t *face)
{
    LOGFONTW query;
    ZeroMemory(&query, sizeof(query));
    query.lfCharSet = DEFAULT_CHARSET;
    wcsncpy(query.lfFaceName, face, LF_FACESIZE - 1);

    BOOL found = FALSE;
    HDC dc = GetDC(NULL);
    EnumFontFamiliesExW(dc, &query, (FONTENUMPROCW)mark_found, (LPARAM)&found, 0);
    ReleaseDC(NULL, dc);
    return found;
}

static HFONT make_font(const wchar_t *face, int height, int weight)
{
    return CreateFontW(height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}

void fonts_create(void)
{
    /* Bahnschrift (Windows 10+) for headings; Segoe UI everywhere else. */
    const wchar_t *heading = is_font_installed(L"Bahnschrift") ? L"Bahnschrift" : L"Segoe UI";

    g_fonts.body   = make_font(L"Segoe UI", -15, FW_NORMAL);
    g_fonts.label  = make_font(heading, -12, FW_BOLD);
    g_fonts.button = make_font(heading, -14, FW_BOLD);
    g_fonts.title  = make_font(heading, -22, FW_BOLD);
}

void fonts_destroy(void)
{
    HFONT fonts[] = { g_fonts.body, g_fonts.label, g_fonts.button, g_fonts.title };
    for (size_t i = 0; i < ARRAYSIZE(fonts); ++i)
        if (fonts[i]) DeleteObject(fonts[i]);
}
