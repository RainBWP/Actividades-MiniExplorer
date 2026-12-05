/* progreso.c - Progreso del alumno, manifiesto, limpieza, carpeta del caso y resultado */
#include "app.h"
#include "contenido.h"

static WCHAR g_datos[RUTA];                /* %LOCALAPPDATA%\DetectiveDigital */

const WCHAR *App_CarpetaDatos(void) { return g_datos; }

BOOL App_InitCarpetas(void)
{
    PWSTR local = NULL;
    if (FAILED(SHGetKnownFolderPath(&FOLDERID_LocalAppData, 0, NULL, &local))) return FALSE;
    HRESULT hr = StringCchPrintfW(g_datos, RUTA, L"%ls\\DetectiveDigital", local);
    CoTaskMemFree(local);
    if (FAILED(hr)) return FALSE;
    if (!CreateDirectoryW(g_datos, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return FALSE;
    return TRUE;
}
