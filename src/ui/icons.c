#include "ui/icons.h"
#include "ui/draw.h"
#include "ui/theme.h"

#define NEEDLE_ANGLE_DEG 23.0

/* Indexed by `running`. */
static HICON g_small[2];
static HICON g_big[2];

static HICON make_icon(int size, BOOL running)
{
    HDC screen = GetDC(NULL);
    HDC memory = CreateCompatibleDC(screen);
    HBITMAP color = CreateCompatibleBitmap(screen, size, size);
    HBITMAP mask = CreateBitmap(size, size, 1, 1, NULL);

    int center = size / 2;
    int radius = size / 2 - 1;
    int stroke = size / 6 < 2 ? 2 : size / 6;
    double angle = NEEDLE_ANGLE_DEG * M_PI / 180.0;

    HGDIOBJ old_bitmap = SelectObject(memory, color);
    PatBlt(memory, 0, 0, size, size, BLACKNESS);
    draw_ring(memory, center, center, radius - stroke / 2, stroke,
              running ? C_BLUE : RGB(96, 96, 110));
    draw_line(memory, center, center,
              center + (int)lround(cos(angle) * radius * 0.65),
              center - (int)lround(sin(angle) * radius * 0.65),
              stroke, running ? C_RED : RGB(140, 70, 78));

    /* The mask makes everything outside the circle transparent. */
    SelectObject(memory, mask);
    PatBlt(memory, 0, 0, size, size, WHITENESS);
    SelectObject(memory, GetStockObject(BLACK_BRUSH));
    SelectObject(memory, GetStockObject(NULL_PEN));
    Ellipse(memory, 0, 0, size + 1, size + 1);
    SelectObject(memory, old_bitmap);

    ICONINFO info;
    ZeroMemory(&info, sizeof(info));
    info.fIcon = TRUE;
    info.hbmMask = mask;
    info.hbmColor = color;
    HICON icon = CreateIconIndirect(&info);

    DeleteObject(color);
    DeleteObject(mask);
    DeleteDC(memory);
    ReleaseDC(NULL, screen);
    return icon;
}

void icons_create(void)
{
    for (int running = 0; running < 2; ++running) {
        g_small[running] = make_icon(GetSystemMetrics(SM_CXSMICON), running);
        g_big[running] = make_icon(GetSystemMetrics(SM_CXICON), running);
    }
}

void icons_destroy(void)
{
    for (int running = 0; running < 2; ++running) {
        if (g_small[running]) DestroyIcon(g_small[running]);
        if (g_big[running]) DestroyIcon(g_big[running]);
    }
}

HICON icons_small(BOOL running)
{
    return g_small[running ? 1 : 0];
}

HICON icons_big(BOOL running)
{
    return g_big[running ? 1 : 0];
}
