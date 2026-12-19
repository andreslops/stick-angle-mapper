#include "ui/keys.h"

const wchar_t *key_name(int vk)
{
    static wchar_t name[80];
    name[0] = L'\0';

    /* Keys that Windows names poorly or not at all. */
    switch (vk) {
        case 0:           return L"Unbound";
        case VK_LBUTTON:  return L"Mouse Left";
        case VK_RBUTTON:  return L"Mouse Right";
        case VK_MBUTTON:  return L"Mouse Middle";
        case VK_XBUTTON1: return L"Mouse X1";
        case VK_XBUTTON2: return L"Mouse X2";
        case VK_SHIFT:    return L"Shift";
        case VK_CONTROL:  return L"Ctrl";
        case VK_MENU:     return L"Alt";
        case VK_LSHIFT:   return L"Left Shift";
        case VK_RSHIFT:   return L"Right Shift";
        case VK_LCONTROL: return L"Left Ctrl";
        case VK_RCONTROL: return L"Right Ctrl";
        case VK_LMENU:    return L"Left Alt";
        case VK_RMENU:    return L"Right Alt";
        case VK_LWIN:     return L"Left Win";
        case VK_RWIN:     return L"Right Win";
        default:          break;
    }

    /* GetKeyNameText takes the scan code in the layout of a key message. */
    UINT scan_code = MapVirtualKeyW((UINT)vk, MAPVK_VK_TO_VSC);
    LONG lparam = (LONG)(scan_code << 16);
    switch (vk) {
        case VK_INSERT: case VK_DELETE: case VK_HOME: case VK_END:
        case VK_PRIOR: case VK_NEXT: case VK_LEFT: case VK_RIGHT:
        case VK_UP: case VK_DOWN: case VK_DIVIDE: case VK_NUMLOCK:
            lparam |= (1 << 24);    /* extended key */
            break;
    }

    if (GetKeyNameTextW(lparam, name, 80) > 0)
        return name;

    _snwprintf(name, 80, L"VK 0x%02X", vk & 0xFF);
    return name;
}

BOOL key_is_reserved(int vk)
{
    return vk == VK_MENU || vk == VK_LMENU || vk == VK_RMENU;
}
