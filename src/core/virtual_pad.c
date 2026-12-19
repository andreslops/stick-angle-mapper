#include "core/virtual_pad.h"
#include "core/util.h"

#define VIGEM_DLL_NAME L"ViGEmClient.dll"

/* ---- Minimal ViGEmClient ABI --------------------------------------------- */

typedef void *PVIGEM_CLIENT;
typedef void *PVIGEM_TARGET;
typedef uint32_t VIGEM_ERROR;

#define VIGEM_ERROR_NONE                 ((VIGEM_ERROR)0x20000000u)
#define VIGEM_ERROR_BUS_NOT_FOUND        ((VIGEM_ERROR)0xE0000001u)
#define VIGEM_ERROR_BUS_VERSION_MISMATCH ((VIGEM_ERROR)0xE0000008u)

typedef struct VigemApi {
    HMODULE dll;
    PVIGEM_CLIENT (__cdecl *alloc)(void);
    void (__cdecl *free_client)(PVIGEM_CLIENT);
    VIGEM_ERROR (__cdecl *connect)(PVIGEM_CLIENT);
    void (__cdecl *disconnect)(PVIGEM_CLIENT);
    PVIGEM_TARGET (__cdecl *x360_alloc)(void);
    void (__cdecl *target_free)(PVIGEM_TARGET);
    VIGEM_ERROR (__cdecl *target_add)(PVIGEM_CLIENT, PVIGEM_TARGET);
    VIGEM_ERROR (__cdecl *target_remove)(PVIGEM_CLIENT, PVIGEM_TARGET);
    VIGEM_ERROR (__cdecl *x360_update)(PVIGEM_CLIENT, PVIGEM_TARGET, XUSB_REPORT);
} VigemApi;

/* ---- State (guarded by g_lock) ------------------------------------------- */

static CRITICAL_SECTION g_lock;
static VigemApi g_vigem;
static PVIGEM_CLIENT g_client;
static PVIGEM_TARGET g_target;
static BOOL g_active;

static XUSB_REPORT g_last_sent;
static BOOL g_have_last_sent;

/* ---- Library loading ----------------------------------------------------- */

static BOOL load_library(wchar_t *error, size_t error_capacity)
{
    if (g_vigem.dll) return TRUE;

    wchar_t local_dll[MAX_PATH];
    path_beside_exe(local_dll, MAX_PATH, VIGEM_DLL_NAME);

    g_vigem.dll = LoadLibraryW(local_dll);
    if (!g_vigem.dll)
        g_vigem.dll = LoadLibraryW(VIGEM_DLL_NAME);

    if (!g_vigem.dll) {
        _snwprintf(error, error_capacity,
                   L"ViGEmClient.dll was not found. Put the x64 DLL beside the EXE.");
        return FALSE;
    }

#define LOAD_SYMBOL(field, name) \
    do { \
        g_vigem.field = (void *)GetProcAddress(g_vigem.dll, name); \
        if (!g_vigem.field) goto missing_symbol; \
    } while (0)

    LOAD_SYMBOL(alloc, "vigem_alloc");
    LOAD_SYMBOL(free_client, "vigem_free");
    LOAD_SYMBOL(connect, "vigem_connect");
    LOAD_SYMBOL(disconnect, "vigem_disconnect");
    LOAD_SYMBOL(x360_alloc, "vigem_target_x360_alloc");
    LOAD_SYMBOL(target_free, "vigem_target_free");
    LOAD_SYMBOL(target_add, "vigem_target_add");
    LOAD_SYMBOL(target_remove, "vigem_target_remove");
    LOAD_SYMBOL(x360_update, "vigem_target_x360_update");
#undef LOAD_SYMBOL

    return TRUE;

missing_symbol:
    _snwprintf(error, error_capacity,
               L"ViGEmClient.dll is present, but a required export is missing.");
    FreeLibrary(g_vigem.dll);
    ZeroMemory(&g_vigem, sizeof(g_vigem));
    return FALSE;
}

/* ---- Connection ---------------------------------------------------------- */

static void send_neutral_report(void)
{
    XUSB_REPORT neutral;
    ZeroMemory(&neutral, sizeof(neutral));
    g_vigem.x360_update(g_client, g_target, neutral);
}

/* Frees whatever part of a plugged-in connection currently exists. */
static void release_connection(void)
{
    if (g_target && g_vigem.target_free) {
        g_vigem.target_free(g_target);
        g_target = NULL;
    }
    if (g_client) {
        if (g_vigem.disconnect) g_vigem.disconnect(g_client);
        if (g_vigem.free_client) g_vigem.free_client(g_client);
        g_client = NULL;
    }
}

static void describe_connect_error(VIGEM_ERROR code, wchar_t *error, size_t error_capacity)
{
    if (code == VIGEM_ERROR_BUS_NOT_FOUND)
        _snwprintf(error, error_capacity,
                   L"ViGEmBus driver was not found. Install/repair ViGEmBus first.");
    else if (code == VIGEM_ERROR_BUS_VERSION_MISMATCH)
        _snwprintf(error, error_capacity,
                   L"ViGEmClient and ViGEmBus versions are incompatible.");
    else
        _snwprintf(error, error_capacity, L"vigem_connect failed (0x%08X).", code);
}

/* g_lock must be held. */
static BOOL plug_in(wchar_t *error, size_t error_capacity)
{
    if (!load_library(error, error_capacity))
        return FALSE;

    g_client = g_vigem.alloc();
    if (!g_client) {
        _snwprintf(error, error_capacity, L"vigem_alloc() failed.");
        return FALSE;
    }

    VIGEM_ERROR code = g_vigem.connect(g_client);
    if (code != VIGEM_ERROR_NONE) {
        describe_connect_error(code, error, error_capacity);
        /* Never connected, so free the client without disconnecting. */
        g_vigem.free_client(g_client);
        g_client = NULL;
        return FALSE;
    }

    g_target = g_vigem.x360_alloc();
    if (!g_target) {
        _snwprintf(error, error_capacity,
                   L"Could not allocate the virtual Xbox 360 target.");
        release_connection();
        return FALSE;
    }

    code = g_vigem.target_add(g_client, g_target);
    if (code != VIGEM_ERROR_NONE) {
        _snwprintf(error, error_capacity,
                   L"Could not plug in the virtual Xbox controller (0x%08X).", code);
        release_connection();
        return FALSE;
    }

    send_neutral_report();
    g_active = TRUE;
    return TRUE;
}

/* ---- Public API ---------------------------------------------------------- */

void virtual_pad_init(void)
{
    InitializeCriticalSection(&g_lock);
}

void virtual_pad_destroy(void)
{
    DeleteCriticalSection(&g_lock);
}

BOOL virtual_pad_start(wchar_t *error, size_t error_capacity)
{
    EnterCriticalSection(&g_lock);
    BOOL ok = g_active || plug_in(error, error_capacity);
    LeaveCriticalSection(&g_lock);
    return ok;
}

void virtual_pad_stop(void)
{
    EnterCriticalSection(&g_lock);

    if (g_active && g_client && g_target) {
        send_neutral_report();
        g_vigem.target_remove(g_client, g_target);
        g_active = FALSE;
    }
    release_connection();

    LeaveCriticalSection(&g_lock);
}

BOOL virtual_pad_is_active(void)
{
    EnterCriticalSection(&g_lock);
    BOOL active = g_active;
    LeaveCriticalSection(&g_lock);
    return active;
}

void virtual_pad_submit(const XUSB_REPORT *report)
{
    EnterCriticalSection(&g_lock);

    if (g_active && g_client && g_target) {
        if (!g_have_last_sent || memcmp(report, &g_last_sent, sizeof(*report)) != 0) {
            if (g_vigem.x360_update(g_client, g_target, *report) == VIGEM_ERROR_NONE) {
                g_last_sent = *report;
                g_have_last_sent = TRUE;
            }
        }
    } else {
        g_have_last_sent = FALSE;
    }

    LeaveCriticalSection(&g_lock);
}

void virtual_pad_unload_library(void)
{
    if (!g_vigem.dll) return;
    FreeLibrary(g_vigem.dll);
    ZeroMemory(&g_vigem, sizeof(g_vigem));
}
