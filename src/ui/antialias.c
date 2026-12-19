#include "ui/antialias.h"
#include "ui/draw.h"

/* Values from the GDI+ headers, which are C++ only. */
#define SMOOTHING_ANTIALIAS 4
#define UNIT_PIXEL          2
#define LINE_CAP_ROUND      2

#define ARGB(c) (0xFF000000u | ((DWORD)GetRValue(c) << 16) | \
                 ((DWORD)GetGValue(c) << 8) | GetBValue(c))

typedef struct GdipStartupInput {
    UINT32 version;
    void *debug_callback;
    BOOL suppress_background_thread;
    BOOL suppress_external_codecs;
} GdipStartupInput;

typedef struct GdipApi {
    HMODULE dll;
    ULONG_PTR token;
    int (WINAPI *startup)(ULONG_PTR *, const GdipStartupInput *, void *);
    void (WINAPI *shutdown)(ULONG_PTR);
    int (WINAPI *create_from_hdc)(HDC, void **);
    int (WINAPI *delete_graphics)(void *);
    int (WINAPI *set_smoothing)(void *, int);
    int (WINAPI *create_pen)(DWORD, float, int, void **);
    int (WINAPI *delete_pen)(void *);
    int (WINAPI *set_pen_start_cap)(void *, int);
    int (WINAPI *set_pen_end_cap)(void *, int);
    int (WINAPI *draw_ellipse)(void *, void *, float, float, float, float);
    int (WINAPI *draw_line)(void *, void *, float, float, float, float);
    int (WINAPI *create_fill)(DWORD, void **);
    int (WINAPI *delete_brush)(void *);
    int (WINAPI *fill_ellipse)(void *, void *, float, float, float, float);
    BOOL ready;
} GdipApi;

static GdipApi g_gdip;

void antialias_init(void)
{
    GdipStartupInput input = { 1, NULL, FALSE, FALSE };

    g_gdip.dll = LoadLibraryW(L"gdiplus.dll");
    if (!g_gdip.dll) return;

#define LOAD_SYMBOL(field, name) \
    do { \
        g_gdip.field = (void *)GetProcAddress(g_gdip.dll, name); \
        if (!g_gdip.field) goto fail; \
    } while (0)

    LOAD_SYMBOL(startup, "GdiplusStartup");
    LOAD_SYMBOL(shutdown, "GdiplusShutdown");
    LOAD_SYMBOL(create_from_hdc, "GdipCreateFromHDC");
    LOAD_SYMBOL(delete_graphics, "GdipDeleteGraphics");
    LOAD_SYMBOL(set_smoothing, "GdipSetSmoothingMode");
    LOAD_SYMBOL(create_pen, "GdipCreatePen1");
    LOAD_SYMBOL(delete_pen, "GdipDeletePen");
    LOAD_SYMBOL(set_pen_start_cap, "GdipSetPenStartCap");
    LOAD_SYMBOL(set_pen_end_cap, "GdipSetPenEndCap");
    LOAD_SYMBOL(draw_ellipse, "GdipDrawEllipse");
    LOAD_SYMBOL(draw_line, "GdipDrawLine");
    LOAD_SYMBOL(create_fill, "GdipCreateSolidFill");
    LOAD_SYMBOL(delete_brush, "GdipDeleteBrush");
    LOAD_SYMBOL(fill_ellipse, "GdipFillEllipse");
#undef LOAD_SYMBOL

    if (g_gdip.startup(&g_gdip.token, &input, NULL) == 0) {
        g_gdip.ready = TRUE;
        return;
    }

fail:
    FreeLibrary(g_gdip.dll);
    ZeroMemory(&g_gdip, sizeof(g_gdip));
}

void antialias_shutdown(void)
{
    if (g_gdip.ready) g_gdip.shutdown(g_gdip.token);
    if (g_gdip.dll) FreeLibrary(g_gdip.dll);
    ZeroMemory(&g_gdip, sizeof(g_gdip));
}

/* Returns a GDI+ graphics object for `dc`, or NULL on failure. */
static void *begin_graphics(HDC dc)
{
    void *graphics = NULL;
    if (g_gdip.create_from_hdc(dc, &graphics) != 0) return NULL;
    g_gdip.set_smoothing(graphics, SMOOTHING_ANTIALIAS);
    return graphics;
}

void aa_ring(HDC dc, double cx, double cy, double radius, double width, COLORREF color)
{
    if (!g_gdip.ready) {
        draw_ring(dc, (int)cx, (int)cy, (int)lround(radius), (int)lround(width), color);
        return;
    }

    void *graphics = begin_graphics(dc);
    if (!graphics) return;

    void *pen = NULL;
    if (g_gdip.create_pen(ARGB(color), (float)width, UNIT_PIXEL, &pen) == 0) {
        g_gdip.draw_ellipse(graphics, pen, (float)(cx - radius), (float)(cy - radius),
                            (float)(2 * radius), (float)(2 * radius));
        g_gdip.delete_pen(pen);
    }
    g_gdip.delete_graphics(graphics);
}

void aa_line(HDC dc, double x1, double y1, double x2, double y2, double width, COLORREF color)
{
    if (!g_gdip.ready) {
        draw_line(dc, (int)x1, (int)y1, (int)x2, (int)y2, (int)lround(width), color);
        return;
    }

    void *graphics = begin_graphics(dc);
    if (!graphics) return;

    void *pen = NULL;
    if (g_gdip.create_pen(ARGB(color), (float)width, UNIT_PIXEL, &pen) == 0) {
        g_gdip.set_pen_start_cap(pen, LINE_CAP_ROUND);
        g_gdip.set_pen_end_cap(pen, LINE_CAP_ROUND);
        g_gdip.draw_line(graphics, pen, (float)x1, (float)y1, (float)x2, (float)y2);
        g_gdip.delete_pen(pen);
    }
    g_gdip.delete_graphics(graphics);
}

void aa_dot(HDC dc, double cx, double cy, double radius, COLORREF color)
{
    if (!g_gdip.ready) {
        draw_dot(dc, (int)cx, (int)cy, (int)lround(radius), color);
        return;
    }

    void *graphics = begin_graphics(dc);
    if (!graphics) return;

    void *brush = NULL;
    if (g_gdip.create_fill(ARGB(color), &brush) == 0) {
        g_gdip.fill_ellipse(graphics, brush, (float)(cx - radius), (float)(cy - radius),
                            (float)(2 * radius), (float)(2 * radius));
        g_gdip.delete_brush(brush);
    }
    g_gdip.delete_graphics(graphics);
}
